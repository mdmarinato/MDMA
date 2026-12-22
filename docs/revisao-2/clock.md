# E7 · Relógio, FOLLOW e TRANSFORM

**Decisão proposta — adiar o automatismo.** O transporte externo da beta para quando perde o mestre. A continuidade local pedida no §6 da [Revisão 2](../mdma-revisao-2.md) exige uma decisão explícita de produto. O primeiro ensaio útil é retirar os pulsos USB durante um padrão simples, mantendo o áudio conectado. Assim se separa a perda de clock da perda da fonte de áudio.

Escopo de leitura da tag `v0.9.9` em `631b4bc`. Referências relativas a `firmware/src/` salvo indicação. Valores abaixo são cálculos ou previsões verificáveis. T08 físico, análise de músicas e performance integrada permanecem pendentes.

## O que a beta faz

| Observação | Evidência | Consequência a conferir |
| --- | --- | --- |
| GLO seleciona interno, USB ou TRS. Trocar de fonte limpa transporte, contadores e estado de clock, e reaplica a máscara de camadas. | `mdma_panel.c:434–444`, `mdma_advanced_lcd.h:154` | A mudança de mestre pode interromper a posição. Observar os dois sentidos. Monitorar BLE não comprova que ele dirige o motor. |
| Só a porta escolhida controla o sequenciador. Há bloqueio durante `qa_save_pending`. Start (FA) reinicia, Continue (FB) mantém a contagem de passos e zera a janela de BPM, Stop (FC) desliga as camadas. | `dinghy.c:216–246`, `mdma_groove.c:317–323` | Testar Continue entre dois passos. Não assumir reposicionamento arbitrário por Song Position Pointer, sem tratamento de F2 nesse trecho. |
| O primeiro F8 após Start e cada sexto pulso seguinte criam um passo. O áudio lê o total na entrada e consome no máximo um passo externo por chamada, no primeiro frame. | `dinghy.c:236–246`, `mdma_groove.c:314–323,393–407` | Rajadas podem espalhar passos atrasados em blocos consecutivos. Com 256 frames a 44,1 kHz, cada bloco corresponde a 5,805 ms. Isso não inclui a fila MIDI, o DAC nem a latência do host. |
| Após mais de 500 ms sem pulsos no laço principal, `qa_running` e `groove_enabled` vão a zero. A fonte permanece externa. F8 sozinho não rearma o transporte. A interface indica WAIT. | `dinghy.c:602–605,219–246`, `mdma_lcd.c:202`, `mdma_access.h:180–181` | Medir a parada do padrão separada das caudas e notas manuais. Distinguir Stop intencional de perda de sinal. Conferir o anúncio do Reader, que usa o BPM da cidade quando parado. |
| O monitor calcula intervalos suavizados e observa chegadas na thread principal. O motor calcula BPM por divisão inteira de 60000 pelo tempo em ms de 24 intervalos, aceitando 250–1000 ms. | `mdma_midi_monitor.h:8–10,60–84`, `dinghy.c:240–246`, `mdma_qa.c:6` | A 132 BPM, 454 e 455 ms produzem 132 e 131. O valor anterior, inicialmente 132, pode persistir até completar a primeira janela. Medir o som em vez de inferir a fase pela tela. |

Os testes existentes em `firmware/tests/test-midi.c:42–69` cobrem seleção de porta, pulsos, Stop/Continue e bloqueio durante SAVE. O watchdog nativo é conferido separadamente no emulador em [E7-CLOCK](rodadas/e7-clock.md). `firmware/tests/test-integration.c:191–196` injeta ticks no motor. Essas verificações curtas não medem a deriva acústica de 30 minutos.

## Cálculo reproduzível

O período MIDI é `2500/BPM` ms por F8 com 24 pulsos por semínima. Internamente, `mdma_groove.c:315–316,569–571,650–654` usa `p = floor(661500/BPM)` frames por semicolcheia. Com andamento fixo, o swing soma e subtrai o mesmo número em cada par. A 44.100 Hz nominais, o erro de tempo para o mesmo total de passos em 30 minutos é `1800000 × (p × BPM / 661500 − 1)` ms. Sinal negativo indica que o ataque viria mais cedo. A coluna MIDI é a cadência de referência externa. A projeção de erro vale apenas para o motor interno livre.

| BPM | F8 em ms | Frames por passo interno | Frames por 16 passos | Erro em ms/min | Erro em 30 min |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 90 | 27,778 | 7350 | 117600 | 0 | 0 ms |
| 120 | 20,833 | 5512 | 88192 | −5,442 | −163,27 ms |
| 132 | 18,939 | 5011 | 80176 | −4,354 | −130,61 ms |
| 160 | 15,625 | 4134 | 66144 | −5,442 | −163,27 ms |

A taxa física do conversor pode ampliar ou reduzir o erro. Se confirmado, comparar no futuro um acumulador de frações com a referência atual antes de mexer na agenda. Não há razão para estimar o tempo musical por análise de áudio enquanto a referência digital conhecida ainda precisa de validação.

**Interação com SAMPLE.** `mdma_sample_panel.h:42–44` e `mdma_creative.h:246–249` fixam BAR pelo BPM inteiro ao armar. A 120 BPM são 88.200 frames contra 88.192 do padrão local. `mdma_groove.c:472–478`, `mdma_creative.h:163–175,335–350` e `mdma_network_listen.h:101–102,155–160` mostram que o passo zero pode realinhar um loop em reprodução perto da borda, dentro de cerca de 64 frames. Com 132 BPM reais e leitura de 131, BAR pede 80.794 frames contra 80.182 ideais, diferença de 612 frames. Essa diferença supera a janela. Testar a captura na partida e após estabilização, verificar o primeiro retorno do loop e repetir com mudança de BPM. O campo `bar.follow` pertence ao loop local. FOLLOW do projeto é uma análise musical futura no host.

## T08 · caderno para a bancada

1. Fixar imagem, aparelho, versão de host, porta, cabo, taxa real, buffer, cidade, bateria seca, swing e microtempo zerados. Usar um ataque por tempo e acento inequívoco no primeiro tempo. Gravar em canais separados da mesma interface o pulso de referência e a saída do FM-1. Medir antes o desvio entre canais por loopback. Guardar eventos MIDI com relógio monotônico, sem presumir que envio e chegada coincidem.
2. Rodar 30 minutos contínuos para cada BPM da tabela, em interno livre contra referência passiva, USB e TRS como mestres externos separados. São 12 tomadas, seis horas úteis. Usar um único mestre por tomada. Contar 96 F8 por compasso 4/4 externo. Registrar a taxa de captura e índices de frames sem arredondar cada intervalo para ms.
3. Parear ataques pelo índice musical a partir do primeiro tempo. Registrar atraso inicial, BPM observado, erro de fase em ms e fração de tempo, posição de compasso e contagens ausentes ou duplicadas. Ajustar o erro desdobrado `t_FM1 − t_ref` contra minutos para obter a inclinação em ms/min. Reportar p95 e máximo absolutos dos resíduos. Separar trechos com falhas de contagem para que uma perda de compasso não vire falsa deriva.
4. Em tomadas adicionais, testar FA, FC, FB no meio de um passo, relógio concorrente em porta ignorada, rajada, silêncio de 400 e 600 ms, retorno só com F8, depois FB ou FA, troca de mestre e retirada física do cabo. Registrar último passo, indicador, fala, primeiro ataque após retorno, número de passos pulados e tempo de recuperação. Verificar que nenhum pulso volta à origem. Cruzar com T09 e T10.
5. Reprovar travamento, nota presa, duplo disparo, mudança de cidade sem confirmação ou Stop ignorado. Separar conformidade da beta de prontidão para E7. Para Labs, exigir continuidade local indicada na perda involuntária, parada em FC e retomada voluntária sem salto de posição. Antes de classificar sincronismo, combinar limites de fase, deriva e latência por rota a partir das medições. Arquivar por tomada dados brutos, método de compensação, resultado e limitações.

## Ensaio musical posterior a E3–E6

- **FOLLOW no host.** Começar com BPM e primeiro tempo manuais. Comparar faixas autorizadas com grade anotada, síncope, tempo livre, silêncio e mudanças de tonalidade. Registrar BPM, acerto em metade/dobro, primeiro tempo, tonalidade, confiança e recusas. Oferecer prévia, correção e descarte, inclusive ignorar a sincronização. Comparar cópias do estado da cidade antes e depois de recusar. Exigir confirmação antes de aplicar qualquer sugestão.
- **TRANSFORM.** Ouvir B, capturar o motivo, selecionar a cidade em prévia, adicionar bateria, retirar grave de B, tocar baixo e slices, cruzar para A e remover o celular. Repetir desfazendo cada escolha em ordem inversa. Gravar áudio e painel, conferir foco e Reader, continuidade de A e integridade do projeto. Se a retirada do host parar o padrão externo, registrar o ponto exato e repetir com mestre interno.
- **Decisão de escopo.** Manter análise fora da interrupção de áudio. Avaliar uma ponte Ableton Link apenas no host após validar uma rota simples. Nenhum resultado aqui comprova sincronização automática, análise de tonalidade ou controle remoto funcional.

## Análise local de T08

O [analisador](../../tools/t08.py) usa Python 3 sem dependências. Exporte dois CSV da mesma gravação, referência primeiro e FM-1 depois. Cabeçalho literal `beat,frame`, um ataque por linha, por exemplo `1,4410`. O tempo musical começa em 1 e o frame de áudio em 0 na origem comum. Numere pela grade musical conferida com os acentos. Pule índices ausentes e repita o índice de um disparo duplo. Nunca renumere pelo total de ataques detectados.

```sh
python3 tools/t08.py --self-test
python3 tools/t08.py build/ref.csv build/fm1.csv --rate 44100 --beats 3600 --offset 10 > build/t08.json
```

Exemplo de 30 minutos a 120 BPM com a borda final excluída. Substitua a taxa, o total **esperado** e o atraso entre canais em frames, positivo quando o canal do FM-1 chega depois no loopback. O programa subtrai apenas essa calibração. Use arquivos separados por tomada e por retomada intencional.

- Saída 0 indica pareamento completo, 1 indica contagem divergente com relatório e 2 indica entrada inválida. Nenhum desses códigos qualifica o sincronismo.
- Cada segmento contém só tempos consecutivos com um ataque por canal. A posição `j` a partir de zero em `phase_ms` corresponde a `i = first_beat + j`. Em 4/4, compasso `1 + (i-1)//4`, tempo `1 + (i-1)%4`. Fase positiva indica atraso. Sem o primeiro par, o atraso inicial fica nulo.
- Com pelo menos três pares, o relatório inclui BPM pelos extremos, fase em frações do período médio de referência, deriva por mínimos quadrados e resíduos absolutos com p95 por posto e máximo. Confira a duração de cada segmento antes de interpretar a inclinação. O autoteste reproduz matematicamente o truncamento a 120 BPM. A bancada física continua pendente.
