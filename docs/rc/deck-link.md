# RC9 · LINK para MDJ e FM Sampler

O [adaptador de bancada](../../tools/e5_deck_midi.py) recebe K1 do MDMA
por USB MIDI e traduz para uma saída MIDI do computador. Só passa CC20
do canal 16 com valor 1 ou 127. Descarta notas, clock, SysEx e os próprios
CCs de saída. Se várias mensagens chegarem juntas, usa apenas o último
sentido válido. Cada execução controla um único destino. Sem áudio,
pareamento automático ou mudança da imagem do FM-1.

## Preparação

1. Rode `python3 -B tools/test_e5_deck_midi.py` ou `make rc-host`.
   Os seis testes usam portas simuladas e cobrem direção, limites, filtro,
   rajadas, seleção do perfil e perda de porta. Para MIDI real, em ambiente
   virtual instale `python -m pip install python-rtmidi==1.5.8`.
2. Comece com USB playback mudo, monitoração de entrada da DAW desligada,
   volume físico baixo e K3 desarmado. Liste as portas com
   `python tools/e5_deck_midi.py --list`. Escolha nomes completos e distintos.
   Primeiro use um monitor MIDI em uma porta virtual de saída, sem retorno
   à entrada. Troque os nomes de exemplo abaixo.
3. Só depois de LINK ready, em GLO → Advanced → USB Audio arme K3 no
   sentido horário. Gire K1 devagar um passo para cada lado. Confirme
   `BF 14 01` e `BF 14 7F` na entrada em hexadecimal. Confira a tradução
   abaixo com PLAY parado e rodando. O ganho USB local deve ficar parado.
   Desarme K3 no sentido anti-horário antes de encerrar com Ctrl+C.

## FM Sampler

```text
python tools/e5_deck_midi.py --input "FM-1 IN" --output "Monitor OUT" --sampler-encoder 0
```

Espere `B0 10 41` e `B0 10 3F`. O índice de 0 a 6 seleciona CC16 a
CC22 no canal 1, valor 64 ± 1, conforme o
[protocolo v1](https://github.com/ferluht/fm1-sampler/blob/e4aa8fa01d905050db07289c4aca394c70c2eaa0/PROTOCOL.md).
O [cliente Android](https://github.com/ferluht/fm1-sampler/blob/e4aa8fa01d905050db07289c4aca394c70c2eaa0/android/app/src/main/java/com/ferluht/fm1sampler/Backend.java)
filtra por nome do dispositivo MIDI e abre as portas de índice zero.
Para o teste real, use uma interface MIDI que o Android reconheça e que
receba a saída do computador. Sem essa interface, registre bloqueio.
O mesmo USB do FM-1 não pode ficar conectado a dois hosts. Escolha no
app uma tela com parâmetro conhecido e confira ida e volta, sem mudança
nos demais parâmetros. Não há LCD remoto, PONG ou emulação de superfície.

## MDJ

```text
python tools/e5_deck_midi.py --input "FM-1 IN" --output "Monitor OUT" --mdj-cc 20
```

Espere `B1 14 01` e `B1 14 00`. O perfil acumula o nível absoluto do
Deck B de 0 a 127, iniciando em zero, sem enviar nada ao abrir. Escolha
um CC livre de 1 a 31. O exemplo exige Learn, sem presumir mapa padrão.
O [MDJ 0.71](https://mdj.mlcmgmt.workers.dev/guide/controls/index.html)
roda em **outro FM-1** e opera como central BLE MIDI. É necessária uma
saída MIDI que anuncie um periférico BLE MIDI. A ponte não cria esse
periférico. Em uma unidade de teste com mapa salvo e Deck B em zero,
use BT e SAVE para conectar e Learn na linha de volume B. Gire K1 uma
vez para cima e uma para baixo. Confira a associação e repita fora de
Learn. Pare se houver salto de volume ou efeito no Deck A. Restaure o
mapa anterior ao sair. A conexão lembrada pode persistir em flash.

## Perda e prova de áudio

Com alimentação independente e ganho externo no mínimo, remova o USB.
K1 deve ficar bloqueado no MDMA até rearme. A ponte verifica a lista de
portas a cada 200 ms e encerra ao detectar remoção, alteração de índice
ou ambiguidade. Um cabo virtual persistente pode ocultar perda BLE ou
reconexão rápida. **A parada do processo não silencia o destino.**
Desarme K3, pare o processo, confira a conexão e zere o Deck B antes
de reiniciar. Não há sincronização do nível após edição externa.

Teste o áudio separadamente, com dois sinais distinguíveis e saídas
independentes em um mixer externo, sem retorno. Com groove local tocando,
confirme que parar a fonte externa preserva o groove e vice-versa.
Registre SHA da RC9, versões, interface, bytes nos dois sentidos de giro,
parâmetro, latência de controle e de áudio separadas e resultado após
reconexão. Portas reais, BLE, app e áudio físico seguem sem validação.
