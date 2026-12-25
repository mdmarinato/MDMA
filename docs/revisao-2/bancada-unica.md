# FM-1 · roteiro de bancada em uma visita

**Planejamento, não resultado.** Todos os ensaios físicos abaixo permanecem pendentes. Não instale firmware só para iniciar a preparação: selecione e autorize a candidata ao fim da rodada de software, anote commit e SHA-256 completos e confirme a imagem que está no aparelho.

## Prepare uma vez

1. Em Linux, no checkout fixado, gere o pacote com `make device-kit`. Siga a [conferência do kit](qualificacao.md#kit-e-ficha-de-48-casos) antes de copiar o ZIP. Use os hashes do pacote e do relatório; não basta confiar no nome do arquivo. Faça uma cópia editável da ficha.
2. Separe FM-1/revisão, alimentação independente, cabos USB de dados e TRS compatível, emissor Bluetooth/BLE, rede Wi-Fi, Reader/Big Screen reais, gravador estéreo e interface com loopback. Prepare sinais A/B distintos e um WAV com ataque inicial marcado. Tenha duas cidades descartáveis e um backup original exportado e conferido fora da bancada.
3. Comece com volume baixo e monitoração/retorno do host desligados. Não provoque perda de alimentação durante gravação da flash. Pare ao ouvir pico/realimentação ou ver travamento, escrita inesperada ou risco ao original. Faça downgrade ou flash somente com autorização e procedimento próprio.

## MDMA 1.2.7 priority checks

Run the new 20 release-specific rows first: 18 OP11 cases (three views × six synth keys), CITY-CAP and CITY-SAVE. Then continue the existing grouped bench below. The generated sheet now contains 72 rows: 52 previous rows (including two MOD and two LINK) plus 20 new rows. Every row starts UNTESTED; retain the exact firmware digest and record missing equipment separately.

## Ordem de execução

| Bloco | Faça enquanto a ligação já está montada |
| --- | --- |
| **1. T09 e T10, primeiro** | T09: sete linhas. Refaça LOOP A antes de cada tentativa; cancele e retire a fonte em WAIT, início e meio; após READY, ouça B em duas emendas. Exija A ou B íntegro, sem trecho parcial nem REC automático, e retorno de groove/SOLO e foco. Extra: solte a fonte imediatamente antes de READY; repita USER/SOLO. T10: 21 linhas com Reader real nas três skins e LIST/MAP/MIXER, incluindo WAIT/REC → EDIT. Conferir fala, Big Screen, Help, foco, saída e privacidade só com dados fictícios. Aproveite para executar a linha SOUND. |
| **2. USB: dados, áudio e MIDI** | Faça SAVE principal, CREATE/REPLACE CITY BACKUP, LOAD e USB RESTORE em tentativas separadas, só em cópias. Confira os avisos de transporte e de SAMPLE/VOCAL; cancelar não grava, e SAVE não torna o áudio da sessão persistente. Depois de a escrita terminar, reinicie e confira BPM, passo, cidade vizinha e original. USB áudio: 2 INPUT, 2 RECOVERY, 2 USB, CHOP/LOOP, monitor ligado/desligado, retorno sem feedback, taxa negociada e saída gravada. USB MIDI: duas notas iguais em origens diferentes; teste CC123 no canal certo e errado, Note Off, remoção/reconexão, foco/MIDI Learn, STOP e ausência de REC. |
| **3. Bluetooth/BLE e TRS** | Bluetooth áudio: 2 INPUT, 2 RECOVERY, 1 BT, 2 RF e 4 DECK. Rode CHOP/LOOP a 44,1 e 48 kHz onde suportado, pausa curta/drenagem, silêncio e ataque, extremos/centro com FX, e BT 100 sem receptor nas três vistas; retorne a OFF. BLE MIDI separado de áudio BT. Em BLE e TRS compare perda antes de Note Off, CC123 por canal, reconexão sem notas ou REC. Com o mestre aplicável, compare STOP, perda, retorno de F8 sozinho e CONTINUE explícito. |
| **4. Wi-Fi/Rádio, duração e medições** | As 2 linhas RF restantes: pausa curta e drenagem total, silêncio→ataque sobre groove. Recomece o mesmo WAV enquanto a fila do anterior ainda tem dados e compare o primeiro ataque com a gravação de referência. Aproveite a mesma gravação para partidas, botões/encoders/LED/LCD, seis faixas + FX e sessão prolongada. Registre temperatura, alimentação, pior atraso e cortes. Se houver sonda, meça picos de pilha e latências gesto→áudio/tela/fala; se usar outra imagem instrumentada, anote o SHA dela separadamente. |

O gerador continua com as **48 linhas originais**: T09 7, T10 21, RF 4, INPUT 4, RECOVERY 4, DECK 4, USB 2, BT 1 e SOUND 1. Numerar por linha, sem substituir os casos. Extras ficam numa folha separada com o mesmo SHA. Caso nenhuma montagem permita induzir uma condição com segurança, marque `BLOQUEADO`, não improvise.

## Janelas longas e Labs

- **T08:** a prova de clock de software não mede atraso nem deriva física. Use a [tomada calibrada de 30 minutos por condição](clock.md#t08--caderno-para-a-bancada). A matriz integral cobre 12 tomadas; se não couber na visita, registre quais condições ficaram pendentes sem abreviar as tomadas.
- **Labs:** afira T01/T02/T06 com a montagem acima quando as dependências estiverem satisfeitas. T03–T05 LINK (100 eventos por condição em T05), T07 RETRO e FOLLOW/TRANSFORM entram apenas se o recurso estiver disponível e aprovado para o ensaio. Separe do aceite Stable; Labs não bloqueia a 1.0 se estiver isolado da candidata.

Por linha, guarde ID, SHA, revisão e taxa, volume/clock/BPM, rota/cabo, skin, gesto, esperado, observado e evidência sem dados privados. Use `PASSOU`, `FALHOU`, `BLOQUEADO` ou `NAO_TESTADO`. Falha crítica interrompe a prova afetada e reabre a validação da imagem corrigida. Não promova a candidata com base só no emulador.
