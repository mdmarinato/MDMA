# E0 e E2 · O que chega ao take, ao computador e ao DAC

**Conclusão da investigação** — na v0.9.9 o SAMPLE grava PCM de rede, inclusive com o volume de Rádio zerado. O seletor MIX/SYNTH/RADIO/SILENT escolhe a gravação enviada ao computador. Mudar esse seletor não habilita CHOP de Bluetooth ou USB. A primeira prova de INPUT deve comparar o conteúdo do take local com o sinal do telefone, depois de desligar a fonte.

Escopo de evidência — leitura da tag `631b4bc`, das dependências fixadas e execução de cinco testes de host. Sem medição física, modificação do motor ou validação de T01/T02 no aparelho. Linhas abaixo relativas a `firmware/src/`, exceto caminhos indicados. Consulte a [proposta original](../mdma-revisao-2.md) §§3, 4, 8 e 11.

## Caminho atual de um bloco

```text
                                              ┌─ CHOP ou LOOP → RAM
HTTP ou UDP → anel → interpolação ────────────┤  (antes do volume)
                                              └─ volume da fonte ─┐
RAM → reprodução SAMPLE → filtros e insert ────────────────────────┴─ N
Bluetooth RX → SBC → anel → interpolação e meia escala ───────────── B
app_audio → groove / vocal ───────────────────────────────────────── S

ISR ALNK0       S, N, B → capture_render → mistura local → MASTER e corte
                                 │                            │
                                 └─ isolado ou mistura ◄──────┘
                                      → uac_tap → USB para o host
                                                              │ mistura local
USB do host → EP4 OUT → anel → interpolação e ganho de monitor ─┘
                                       ↓
                     saída local → eventual BT TX → I²S / DAC
```

O desenho representa a ordem lógica. N, B e S são contribuições, não três buffers reservados. No modo MIX o envio aponta para a própria mistura após MASTER. Nos modos isolados usa outra área. BT TX observa a saída em paralelo quando compilado. O DAC continua recebendo o bloco local. Ordem em `firmware/patches/usb.patch:15–42`, `firmware/patches/dinghy.patch:23–50` e `mdma_capture.h:14–40`.

### Contrato observado por fronteira

| Rota | Produção e consumo | Dados, ganho e duração |
| --- | --- | --- |
| Síntese S | `fm1_alnk0_irq` zera a metade livre de `abuf`. `app_audio` chama `groove_audio` ou renderiza VOCAL na saída curta. `capture_render` recebe essa mesma metade. Ver `dinghy.c:51–81` | 256 frames L/R em int32 a 44,1 kHz nominal, cerca de 5,805 ms por metade. Duas metades totalizam 4.096 bytes. O produtor perde a posse ao entregar ao I²S. SAMPLE entra depois |
| Rede N | Primeiro plano via `receive_audio` (UDP) ou `hub_audio` (HTTP), mutuamente exclusivos. `audio_write` publica `write_at`. ISR via `mdma_network_mix` avança `read_at`. Ver `mdma_network_listen.h:7–57,71–96,111–154,169–198` | PCM16 LE L/R, 44,1 kHz nominal. 8.192 frames circulares, 32 KiB. Partida com 2.048 UDP ou 4.096 HTTP. Ajuste de fase por ocupação. HTTP com volume suavizado e UDP em ganho unitário. Soma com SAMPLE antes do fator 2.048/4.096 |
| SAMPLE | Na mesma ISR, `clip_process` recebe a rede interpolada sem volume. Em reprodução, volta por N, mesmo se a rede estiver desligada. Primeiro plano lê a forma de onda válida. Ver `mdma_creative.h:81–103,139–155,198–224,246–250,335–402` | Uma união de 20.480 bytes em RAM até substituição, limpeza ou reinício. CHOP mono int16 de 4.096 amostras a 11.025 Hz, cerca de 372 ms. LOOP mono de 4 tempos, período mínimo de quatro frames e compressão de amplitude em 8 bits. O tempo de reprodução segue o número de frames capturados |
| Bluetooth RX B | `mdma_bt_poll` atende o receptor. O decodificador publica PCM por `btr_pcm_put`. ISR via `mdma_bt_mix` interpola, soma e publica `btr_r`. Ver `mdma_bluetooth_service.h:69–105`, `mdma_bluetooth.c:65–86` | SBC → PCM16 estéreo 44,1 ou 48 kHz → relógio local. Anel de 8.192 frames, alvo de 6.144 no caminho de um núcleo. Cerca de 139 ou 128 ms de PCM no alvo, sem contar telefone e codec. Meia escala. Faltando o segundo frame, desarma a leitura. A memória pode ser cedida ao transmissor quando o receptor está inativo |
| USB para host | ISR chama `uac_tap` em grupos de 32 frames. Serviço USB retira pacotes de `ua_ring` por `uac_packet`, EP4 IN. Ver `firmware/patches/usb.patch:31–35,89–97` e Dinghy abaixo | PCM16 estéreo 44,1 ou 48 kHz, conversão na saída para 48. Anel de 512 frames. `isolated` de 2.048 bytes é reutilizado a cada render. Envio inclui MASTER da fonte selecionada, antecede monitor USB |
| USB do host | Serviço USB via `mdma_usb_receive` copia do DMA para `mdma_usb_ring` no EP4 OUT. ISR via `mdma_usb_mix` consome uma vez. Ver `mdma_usb.h:5–88`, `firmware/patches/usb.patch:91–97,159–164` | PCM16 L/R a 44,1 kHz, até 184 bytes por pacote. 1.024 frames no anel, partida com 512. Interpolação por ocupação, ganho MASTER × nível do monitor. O rótulo DUPLEX 48 descreve a gravação do host, sem mudar a entrada para 48 kHz |
| Saída local | A ISR aplica MASTER Q12 e limita a ±32.767 antes da gravação USB. O retorno USB soma e limita novamente. Seguem `mdma_source_capture` se ativo e deslocamento de 7 bits no buffer I²S. Ver `firmware/patches/usb.patch:15–42` | Mesmo ritmo e canais de S, entrega à plataforma por metade. A ordem digital não mede o nível analógico no fone |

Dependências consultadas em leitura, antes dos patches da tag. [Dinghy platform.c](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/firmware/src/platform.c#L105-L107) define taxa e bloco. [Dinghy usb.c](https://github.com/zvenson/dinghy/blob/ea1b6bf5973b11f9b4b806d08155602aaa0b505e/firmware/src/usb.c#L970-L1174) define envio e conversão, com o anel declarado antes da linha 95. [Audio Router bt_receiver_pcm.c](https://github.com/maxravedj/fm1-audio-router/blob/db71f370aa3b327e298b818855ba952dd3b9948f/src/bt/br/bt_receiver_pcm.c#L62-L110) define a fila clássica e seu produtor. Revisões em `firmware/prepare-dinghy.sh:5,18–22` e `firmware/build.py:23–24,129–144`. Os tamanhos de fila permitem estimar ocupação, nunca latência fim a fim.

## Três riscos para a primeira implementação

1. **RADIO também pode conter o próprio SAMPLE.** Em MIX sai S + N + B. Em SYNTH sai S. Em RADIO sai N + B. Em SILENT sai zero. N inclui o take tocando. A combinação descreve os sinais possíveis, sem atestar simultaneidade de Wi-Fi e SBC no hardware. Reutilizar RADIO como fonte isolada pode regravar o take. Testar com rede parada e apenas um CHOP local, comparando a gravação no host nos quatro modos.
2. **A escolha de gravação pode mudar o som local em picos.** Em MIX/SILENT a soma com S satura dentro de `mdma_network_mix` antes de MASTER. Em SYNTH/RADIO a soma com S vem depois dessa saturação. Exemplo calculado para um canal, S = 24.000, N após ganho = 12.000, B = 0, MASTER = 2.048. Resultado local previsto de 16.383 contra 18.000. Conferir em carga controlada com saída física atenuada. O teste de captura existente substitui o mixer por uma soma simples e não cobre esse caso.
3. **Monitor USB mudo descarta dados.** Em `mdma_usb.h:57–68`, nível zero, suspensão ou mudança de época reinicia o leitor. Inserir REC depois dessa condição perderia a entrada com monitor desligado. Separar validade do fluxo e ganho de escuta. Preservar a limpeza de dados antigos numa nova sessão.

## E2 · Menor experimento com resultado decisivo

**Primeiro Bluetooth CHOP.** A condição `listening && primed` em `mdma_creative.h:210` pertence à rede. Mesmo que se autorize o botão, a saída antecipada em `mdma_network_listen.h:111` e o tratamento de perda nas linhas 136–139 continuam ligados à rede. O Bluetooth é somado depois. Proposta de menor custo para uma prova futura — usar o par interpolado de B antes da meia escala e entregar a média mono ao único gravador. Comparar o custo com uma cópia temporária de 256 frames estéreo int16 (1 KiB por bloco reservado). Só adotar a cópia se o consumidor exigir vida útil maior. Não repetir a leitura de B, N ou USB. Não reter ponteiros para a fila após publicar o cursor.

**Estado por fonte.** Fixar origem e geração da sessão ao armar. Distinguir conectado, PCM pronto, silêncio válido, espera pelo compasso, escrita, concluído e perdido. Publicar número de frames válidos e taxa por bloco. Perda de rede só deve cancelar um take dessa origem. Não selecionar outra fonte na queda. Para LOOP, cancelar antes da primeira escrita deve preservar o take anterior. A partir de `mdma_creative.h:370–385`, a união já começa a ser reaproveitada. Recuperação integral após essa fronteira exigiria outra estratégia. Mostrar essa diferença no Reader e nas três skins.

**Depois USB.** Consumir a fila uma única vez com REC ou monitor ativo. Derivar o PCM interpolado antes de aplicar volume. Preservar o envio ao host antes do retorno e testar a reprodução posterior do take separadamente. A gravação de um take reproduzido é diferente da recirculação imediata do monitor.

| Ensaio futuro | Procedimento e evidência | Critério de decisão |
| --- | --- | --- |
| T01 · controle e CHOP | Usar Rádio com WAV conhecido como controle, volume em zero e depois audível. Em outra sessão, Wi-Fi desligado, RX SBC a 44,1 e 48 kHz confirmados. Enviar tom de 997 Hz igual nos dois canais e tocar referência local distinta, por exemplo 440 Hz. Repetir sem síntese, com PCM silencioso válido e com queda. Parar as fontes antes de ouvir o take em tom neutro | Comparar espectro, duração e frequência com o controle do mesmo caminho. O tom local deve ficar no piso de fundo medido sem síntese. Confirmar que a frequência não muda na troca de taxa. Silêncio válido produz silêncio e ausência de fluxo desarma |
| T01 + T09 · LOOP | Após CHOP, armar um compasso a 120 BPM. Cancelar antes da primeira escrita, depois interromper na metade em outra tentativa. Retomar a fonte sem novo comando e testar desconexão após conclusão | Take anterior intacto no primeiro caso. Na queda durante escrita, sem publicação parcial nem rearme automático. Loop completo de 88.200 frames nominais continua localmente |
| T02 + T09 · USB | Host sem monitor de software, saída a 44,1 kHz, gravação a 44,1 e 48 quando disponível. Repetir tom e impulso com nível local zero e depois baixo. Registrar ao mesmo tempo saída física e USB do FM-1. Interromper o cabo e reconectar | Mesmo conteúdo no take nos dois níveis. Zero cópias do retorno ao vivo no host, zero no fone com monitor mudo e uma com monitor aberto. Sem dados antigos na retomada. Separar a janela em que o SAMPLE volta a tocar |

Guardar WAVs de referência autorizados, ganho, taxa negociada, alinhamento temporal, piso de ruído, espectros, estado do take, p95/p99/máximo por bloco e atrasos de cada cenário contra a mesma beta. Fixar tolerâncias com o controle antes da comparação. Sem essa medição não há custo incremental demonstrado nem aprovação de INPUT.

## Reexecução local

GCC Debian 14.2.0, executáveis temporários, sem alterações nos testes. **5 de 5 passaram** sem diagnóstico dos sanitizadores. `capture` simula as somas por fonte, `bluetooth` exercita o leitor com dados sintéticos, `usb-playback` simula EP4, `network-native` verifica o caminho nativo com infraestrutura simulada e `creative` inclui cancelamento e 181 durações de LOOP. Eles não encadeiam o receptor Bluetooth físico ou USB ao SAMPLE.

```sh
set -e
tmp=$(mktemp -d)
for t in capture bluetooth usb-playback network-native creative
do
  cc -Werror=implicit-function-declaration -O1 -std=gnu11 \
    -fsanitize=undefined,address -fno-sanitize-recover -Ifirmware/src \
    "firmware/tests/test-$t.c" -lm -o "$tmp/$t"
  "$tmp/$t"
done
```
