# Labs · fronteiras da integração após RC2

Estes incrementos rodam no computador. Não acrescentam canais, buffers,
protocolo de transporte, aplicativo móvel ou DSP ao firmware. A imagem
[RC2](1.0.0-rc2.md) conserva o SHA verificado; o software host é opt-in.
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
