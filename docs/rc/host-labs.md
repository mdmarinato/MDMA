# Labs · fronteiras da integração após RC2

Estes incrementos rodam no computador. Não acrescentam canais, buffers,
protocolo de transporte, aplicativo móvel ou DSP ao firmware. A imagem
[RC3](1.0.0-rc3.md) é verificada separadamente; o software host é opt-in.
Rode `make rc-host` no checkout. Com FFmpeg instalado, rode
`make radio-ab-loopback`; ele cria apenas um servidor de fixtures em
127.0.0.1, sem consultar emissoras reais.

| Frente | Resultado no host | Próximo gate, sem extrapolar |
| --- | --- | --- |
| Rádio A/B | [Mixer](../../labs/radio-ab/README.md) com dois decodificadores HTTP(S), ganho e interrupção por deck, crossfader linear, um AUX PCM16. Dois fluxos HTTP locais foram decodificados juntos; parar A não interrompeu B. | Confirmar Windows WASAPI e o DAC, sem feedback, com groove local. Cue, EQ por fonte e dois decks dentro do FM-1 não existem nesta entrega. |
| E4 LOCAL | [Recaptura](../../tools/e4_local_resample_host.py) só com SYNTH pré-retorno explicitamente identificado, 20.480 B por payload, A preservado até confirmar B inteiro. AUX, loopback, perda/rearmar de fonte e blocos inválidos não publicam. | Demonstrar o tap correto, owner, codec, RAM e perda física antes de mover esse contrato para o firmware. RETRO continua opcional no host. |
| E5 LINK | [Modelo de sessão](../../tools/e5_link_session_host.py) com versão, pareamento explícito no modelo, estado autoritativo antes de controle, idempotência, lacuna bloqueada, expiração e nova sessão. | Não foi definido fio/SysEx, implementado app ou demonstrada ligação de um cabo. Separar latências T05, confirmar T03/T04/T09 por plataforma. |
| E6 STUDIO | [Sessão offline](../../tools/e6_studio_session_host.py) com biblioteca por SHA, cue/loop em blocos e linha de gravação que não recebe o monitor. Valida e publica um WAV novo exclusivamente (falha limpa se o volume não aceitar hard link); originais não são sobrescritos. | Player interativo, looper/multifaixa, live I/O e migração real não existem nesse recorte. Os resultados dependem da rota E5-LINK. |
| E7 FOLLOW/TRANSFORM | [Modelo offline](../../tools/e7_follow_host.py): estima clock estável sem alterar o transporte, invalida ao perder pulsos, exige confirmação local para a prévia e mantém desfazer local após queda do telefone. | Dispositivo, app, proposta musical automática e apresentação ao vivo não estão integrados. Medir T08 físico, não inferir acerto de fase. |

## Tentativas descartadas

- Duplicar o anel nativo de Rádio de 49.152 B excede sozinho a reserva
  de 45.628 B em pool. Não reduzir o buffer de A sem prova de rede e
  áudio, nem reaproveitar o crossfader nativo que também altera o groove.
- Uma primeira revisão de Rádio A/B encontrou uma troca direta de decoder
  que podia transferir ganho ao primeiro bloco novo. A regressão agora
  exige rampa somente do último frame antigo, início mudo e STOP fora da
  fila de comandos. Ainda não se prova tempo acústico de parada.
- Gravar diretamente o nome final do take podia expor arquivo parcial se
  a escrita falhasse. A prova de STUDIO agora simula falha antes da
  publicação, confere que não aparece WAV incompleto e permite repetir.

## Bancada

Use os [48 casos de base](../revisao-2/bancada-unica.md) na ordem prevista.
Os [extras da integração](bancada-extras.md) não substituem T09/T10 e não
bastam para promover a Stable. Nenhum desses casos foi executado no FM-1.

## Comandos novos na RC3

- **Rádio A/B**: `station a URL` (ou `station b URL`) troca só o deck
  escolhido sem reabrir o AUX. URL inválida não corta a estação atual.
  Uma troca válida desliga o deck, preserva o outro e exige novo `start`
  com ganho a zero. Teste: `make radio-ab-loopback` com três fontes de
  loopback e sem acesso a estações externas.
- **LINK**: `python -B tools/e5_link_stdio_host.py --self-test` testa dois
  processos. `--serve --allow-local-control` ativa um peer JSON Lines
  local com no máximo 512 bytes por mensagem e 4.096 requisições, sem
  socket nem dispositivo. Exemplo em uma sessão recém-iniciada:

```json
{"op":"hello","major":1,"minor":0,"capabilities":["control","state"]}
{"op":"snapshot","session":"s1"}
{"op":"control","session":"s1","seq":1,"target":"deckB.gain","delta":1}
```

Use o ID da resposta READY e um cliente que processe as respostas; o
timeout é de 1 s por padrão e a vida da sessão é mantida por heartbeat.
Nenhum comando afeta o FM-1, USB ou gravação. O contrato não é SysEx e
não deve ser exposto à rede.

- **STUDIO**: `python -B tools/e6_studio_cli.py --self-test` verifica cue,
  loop, captura explícita e destino novo por subprocesso. Em Windows ou
  Linux com Python, use cópias PCM16 estéreo 44,1 kHz; no PowerShell obtenha
  o SHA com `(Get-FileHash .\origem.wav -Algorithm SHA256).Hash.ToLower()`.
  Saída deve ser um WAV novo em filesystem que aceite hard links.

```text
python -B tools/e6_studio_cli.py render --source origem.wav --sha256 SHA_MINUSCULO --start 0 --end 2048 --cue 0 --frames 44100 --output loop.wav
python -B tools/e6_studio_cli.py record --source captura.wav --sha256 SHA_CAPTURA --output take.wav
```

O primeiro exemplo requer uma origem com pelo menos 2.048 frames. O modo
`record` recebe um arquivo de captura descartável, não abre microfone, e
não soma saída de monitor. Não é player ao vivo, looper nativo ou app.

### Prova LINK → Deck B (host, offline)

`python3 -B tools/e5_deck_bridge_test.py --self-test` encadeia o
`LinkSession` ao mixer Rádio A/B existente, com dois streams PCM sintéticos
e um encoder virtual. Antes do opt-in e snapshot, nenhum detente altera B.
Lacuna ou timeout derruba B a zero após a rampa; só uma nova sessão armada
localmente volta a controlá-lo. Quando B fica mudo, o PCM de A bate com o
mixer de referência isolado. Essa prova não lê mídia externa, não abre
dispositivos e não implementa MDJ, FM Sampler ou SysEx.
