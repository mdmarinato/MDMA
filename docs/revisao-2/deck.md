# E3 e E4 · DECK, recaptura e histórico

[Retomada](README.md) · [Proposta de produto](../mdma-revisao-2.md) · fonte `v0.9.9` · caminhos relativos a `firmware/`.

**Decisão sugerida.** Depois de E2, investigar separadamente um crossfader linear com uma única entrada B e a gravação de SYNTH local. Deixar RETRO desligado. O espaço livre de cada região é menor que um segundo de áudio no formato do LOOP a 132 BPM. T06 e T07 estão bloqueados para as expansões. Os resultados abaixo vêm da leitura da beta, dos registros publicados de CI e de cálculos, sem medidas novas no aparelho.

## E3 · Onde separar A e B

- `patches/usb.patch:15–42` chama `app_audio`, depois `capture_render`, aplica o volume principal, alimenta a gravação USB e só então soma reprodução USB. Usar o sinal final do alto-falante para reenviar B ao computador criaria um caminho de retorno. No primeiro experimento, preferir B Bluetooth já validado e deixar o monitor USB fora da prova.
- `src/mdma_capture.h:21–40` combina rede e Bluetooth até na rota de isolamento. Em `src/mdma_network_listen.h:169–190`, o take é capturado antes do ganho de Rádio, mas o SAMPLE em reprodução é somado ao mesmo par de canais da rede antes da saturação. Usar RADIO como B confundiria o take com a fonte. Subtrair depois do corte de pico não recupera os sinais originais.
- **Contrato proposto** — A recebe o instrumento e o SAMPLE local uma vez. B recebe somente a entrada escolhida. O produtor consome cada fila uma vez por bloco, com ganhos e destino fixados no início do bloco. O mixer usa apenas os frames dessa chamada. Se SAMPLE for atribuído a B no futuro, excluir de A. Testar a identidade de A e B por tons distintos. O modo desligado deve conservar no mesmo cenário a saída digital da beta, inclusive USB.
- `src/mdma_router.h:9–18,37–50` edita EQ de quatro bandas por faixa e controles da cidade ou de sessão. `src/mdma_session_fx.h:83–127` processa EQ e efeitos de sessão a cada quatro frames, com interpolação. Reaproveitar os valores desses controles para o DJ de três bandas mudaria o timbre das faixas. Reservar estado próprio e volátil para a prova. Medir primeiro só a transição e acrescentar EQ e FX em ensaios separados.

### Interação proposta em 240 × 240

Preservar por padrão LIST → MAP → MIXER → LIST. Em MIXER, SEL e REC já abrem ferramentas. Oferecer entrada opcional pela lista de ferramentas, preservando ENV para SOUND/MIX de SAMPLE e VOCAL (`src/mdma_panel.c:1413–1419,1631–1642`). Proposta de tela para validar nas três skins e com Reader:

```text
DECK     FOCO B     DJ
A  LOCAL      B  BT
A  ▰▰▰▰       B  ▰▰
A ─────●────────── B
LOW    MID    HIGH    XF
  0      0       0    35%
SEL confirmar   HOME sair
```

SELECT percorre foco e banco. SEL aplica. HOME descarta seleção pendente e recupera o painel local sem salto de ganho. Manter MIX com Volume, Pan, Filter e Resonance. K4 em DJ é global. Usar só deltas novos e esperar cruzamento do valor em MIDI absoluto. Na perda de B, silenciar B com rampa, manter o ganho atual de A e sinalizar a ação de retorno a A. Impedir retomada automática de B em volume alto. GLO explica o foco e PLAY anuncia o destino. Sem promessa de saída CUE independente.

### T06 · protocolo e critérios de avanço

1. Repetir a mesma cidade, taxa, relógio, ganho e duração com a beta, DECK desligado, transição simples, dois EQs e por fim FX. Incluir Cidade 16 a 60 e 100 MHz, troca rápida de banco, HOME, GLO, Reader, desconexão de B e reconexão (T09/T10). Salvar áudio digital, telas e estado antes/depois.
2. Medir extremos e centro com silêncio, uma entrada de cada vez, tons independentes, cópias iguais e polaridade invertida. Com ganhos lineares `1−x` e `x`, sinais iguais em fase conservam o nível sem EQ. Opostos se anulam no centro. Fontes independentes de mesma potência caem cerca de 3 dB no centro. Potência constante com cópias iguais soma cerca de +3,01 dB. Conferir pico antes da saturação e no DAC, contagem de cortes, nível RMS, vazamento e descontinuidade durante varredura. Começar em nível baixo.
3. Exigir zero novos atrasos, duplicações e recortes nos vetores sem sobrecarga. Medir p95, p99 e pior bloco, inclusive ao editar. `tests/audio-budget.mjs:16–32` registra máximo e atrasos, sem fornecer a distribuição. O prazo simulado é 5.802,67 µs. A Cidade 16 atingiu 4.842,96 µs a 60 MHz no [ensaio da beta](https://github.com/mdmarinato/MDMA/actions/runs/50893774750/job/157096420286), deixando 959,71 µs nessa carga. Como triagem provisória, reservar pelo menos metade dessa folga na mesma cena, com teto de 5.322,81 µs. Validar limites em E0 físico antes de aceitar o custo. Se exceder, testar a transição sem EQ e deslocar processamento secundário para o host.

## E4 · REC sem recirculação

**Ponto crítico.** `src/mdma_creative.h:198–224,368–394` permite cancelar enquanto armado. Porém, ao iniciar o processamento, invalida o take antes de gravar o primeiro grupo de frames. `src/mdma_network_listen.h:60–69,136–139` cancela na perda de fonte sem restaurar o conteúdo invalidado. Existe uma janela entre o primeiro frame recebido e o primeiro byte escrito. Testar cancelamento nessa janela. `tests/test-creative.c:121–166` cobre andamento de 60 a 240 BPM e cancelamento ou perda enquanto armado. Esses casos não demonstram recuperação após início da captura.

**Definições propostas.** SYNTH grava a saída local de `app_audio` antes da soma externa, com ganho de gravação explícito e sem SAMPLE. MASTER grava a mistura pós-volume antes do monitor USB, excluindo o próprio SAMPLE de destino e suas caudas. O MASTER proposto difere do que se ouve com monitor USB ativo. Rotular a exclusão antes de REC. Se o usuário quiser imprimir o SAMPLE anterior, exigir origem imutável e destino separado. Bloquear essa opção enquanto faltar espaço.

Armar → confirmar substituição volátil → esperar fonte válida → acumular o primeiro grupo → substituir ao escrever → publicar somente o take completo. Até a primeira escrita conservar conteúdo, revisão e posição anteriores. Depois dela, com buffer único, avisar previamente que cancelar perde o take anterior e descartar a captura parcial. Nunca reproduzir um trecho incompleto. No T09, remover a fonte em cada transição, parar transporte e repetir REC. Verificar que um impulso do SAMPLE antigo não reaparece no take novo nem cresce em gravações sucessivas. O anel não deve escrever em flash.

### Três orçamentos de histórico

O [job da beta](https://github.com/mdmarinato/MDMA/actions/runs/50893774750/job/157096420286) em “Run make build” registra o SHA-256 de [preview.sha256](../../firmware/history/preview.sha256). Para reproduzir a consulta, usar `gh run view 50893774750 --log`. As sobras estáticas são **720 B** em RAMTEXT (24.576 − 23.856), **2.584 B** em dados/BSS (98.304 − 95.720) e **5.692 B** no pool (344.064 − 338.372). As regiões são distintas. O relatório em `docs/qualification.md:7–17` refere-se à imagem anterior. `firmware/memory_report.py` mede reserva de pilha e não seu pico.

Cálculos para 4/4 a 132 BPM, 80.182 frames a 44.100 Hz. Em cada alternativa, preservar o take atual. Os números excluem metadados, alinhamento, proteção contra sobrescrita e filas.

| Alternativa | Custo adicional de um compasso | Decisão com o mapa atual |
| --- | ---: | --- |
| PCM16 mono local | 160.364 B | O pool inteiro disponível comportaria só 2.846 frames, cerca de 64,5 ms |
| Mono compactado do LOOP, um byte a cada quatro frames | 20.046 B | Mesmo usando toda a sobra do pool, limite teórico de 516 ms. Um segundo take de capacidade integral requer 20.480 B |
| PCM16 estéreo no host | 320.728 B no host | Nenhum anel adicional no FM-1 se a rota USB existente servir. Medir filas, comandos e transferência. Sem host, conservar o take local |

`src/mdma_creative.h:81–116,246–249,335–359,370–394` sobrepõe CHOP (4.096 valores PCM16, cerca de 372 ms) e LOOP numa única união de 20.480 B. O período do LOOP é o maior entre 4 e o arredondamento para cima de frames/20.480. A 129 BPM, são 16.410 bytes a 8.820 Hz. A 130 BPM, 20.354 bytes a 11.025 Hz. Essa mudança de fidelidade deve entrar na escuta. Reusar a união para um histórico contínuo apagaria o take ativo.

### T07 · sequência para o futuro anel

1. Gerar impulsos identificáveis antes e depois da fronteira, no início e fim do compasso e em posições internas. Disparar com anel vazio, parcialmente cheio e após uma e duas voltas, em capacidade menos um, exata e mais um frame. Repetir a 60, 129, 130, 132 e 240 BPM. Sem fase confiável mostrar segundos.
2. Fixar o contador de frames no disparo e conferir a janela semiaberta do último compasso completo. Se houver menos histórico, indicar insuficiência. Proteger a janela enquanto o produtor avança. Conferir ordem, duração e limites antes do fade de 64 frames e da interpolação, que podem ocultar impulsos nas bordas. Comparar a saída com referência sujeita à mesma redução e compactação.
3. Registrar bytes por região, pico das pilhas, atraso por bloco, erro RMS, conteúdo agudo e ruído entre impulsos. Repetir sob carga de T06 e interromper a transferência. Exigir zero janela sobrescrita, zero frame extra ou ausente na duração final, nenhuma regressão de transporte e preservação do take até confirmação. Sem reserva de RAM demonstrada, restringir RETRO ao host.
