# E1-USO · montar o groove, mudar de ideia, recuperar

Exploração independente e sem manual sobre `53591f6690e1f04127d9739cadcab09fb9e2a467b6dfaff0a0af5ad5d9edf207`, FM-1 Emu a 120 MHz. Contraprova e correção sobre o checkpoint E1-MIDI, na imagem `1df857300e771981a4ae5eb35d84abc2b94fabb413a910a56b5afda20e8a5df3`. Não é a travessia completa da matriz.

| Gesto observado | Resultado e limite |
| --- | --- |
| HOME → PLAY, SELECT, SEQ e duas teclas | INTRO iniciou bateria e baixo; SELECT mudou foco sem ativar camada. A tecla preta mudou a cena e a branca editou um passo. Primeiro gesto confundiu o explorador; ajuda contextual lista as teclas pretas. |
| PRESETS → fila de Ibiza → OCT+ → volta a Búzios | A edição reapareceu; o mesmo gesto a desfez. |
| Toque / segure GLO | Toque curto abriu 19 linhas de configuração. Pressão de cerca de 800 ms mostrou ajuda momentânea e soltar voltou a LIST. Falta verificar como o público descobre o gesto sem manual. |
| SAVE → CITY BACKUP → OCT+ | A base dizia `MAIN SAVE UNCHANGED`, mas não avisava que confirmar pararia o groove. Confirmação parou a reprodução e mudou a revisão da flash emulada de 0 para 18. |
| Editar outro passo → LOAD BACKUP → OCT−, depois confirmar | A revisão avisou que substituiria edições; cancelar preservou o novo passo. Confirmar recuperou quatro passos, sem nova escrita; PLAY retomou. Não foi testado reinício do aparelho. |

**Correção delimitada.** Quando o transporte ou mídia de sessão está ativo, a revisão de SAVE mostra `PLAYBACK WILL STOP` sem substituir o aviso de escopo ou mídia volátil. Quando parado, a mensagem não aparece. Não mudou a lógica de gravação ou transporte.

**Reteste.** `make quick TESTS="access project performance"`: o teste Reader falhou sem o aviso e passou após a correção. Asserções nas três skins com áudio simulado ativo e parado. `MDMA_BACKUP_DURING_PLAY_SMOKE=1 node --single-threaded firmware/tests/test-lcd.mjs "$EMU_DIR" build/mdma-0.9.9-rc2.fwsc`: reteste independente confirmou que o aviso é legível, OCT− não escreve nem para, e confirmação para PLAY e grava backup MGR7 no slot correto. A rota vizinha de SAVE principal com Vocal confirma os dois avisos juntos e sem sobreposição.

**Próxima rodada.** Testar descoberta de GLO e repetir por outra rota nos grupos ainda não cobertos da [matriz](../matriz-ux.md). Rodar fala real e privacidade no aparelho em T10. Não declarar encerramento de primeiro uso por este recorte.

Reteste focado posterior (backup durante reprodução) aprovado em `5cc5f4078132c80e601619caed6e5b43d02898232fa65adc5686235c9633f828`. Ver [reinício do Rádio](e1-radio.md#reinício-com-blocos-antigos).


## Descobrir a ajuda GLO

Na imagem anterior, tocar GLO abria GLOBAL/CLOCK, mas essa tela não indicava a pressão longa. Um explorador independente conferiu a lacuna em Prisma e Fractal, com a música em reprodução. A contraprova do pacote enviado ao Reader falhou porque faltava o aviso.

A imagem `0a38919da52f042d0a5e4d567155e97c16d7eb3000c35d78e470daa3c7cbe2e5` mantém `SELECT ROW    ALGORITHM VALUE` e acrescenta `HOLD GLO FOR HELP` em uma segunda linha em CLOCK. Avisos de armazenamento, safe boot, preferências pendentes e eventos continuam prioritários. Não mudam o toque, a pressão longa, o toque duplo, atalhos, modos privados nem confirmações.

- **HOST:** Reader simulado nas três skins recebe o aviso uma vez, não repete em tela estável e respeita aviso de armazenamento. `make quick TESTS=access`.
- **EMU:** a sequência GLOBAL passou pelos 19 itens e confirmou retorno à mesma linha depois de Help. Um segundo percurso independente confirmou ambas as linhas legíveis em Prisma/Fractal e reprodução contínua em HOME/GLOBAL; flash não escreveu por causa da ajuda. O teste Classic foi de layout/Reader no host, não avaliação visual independente.
- **Contraprovas vizinhas:** SAVE com Vocal, CITY BACKUP, soltura de nota e clock TRS passaram no emulador; PLAY/six a 60 e 100 MHz mantiveram 1.540.096 frames estéreo idênticos ao firmware anterior. Não se concluiu a matriz de primeiro uso nem fala física.

Cobertura na imagem combinada `f0557c4cf493a7baafff7b8059357ce6723df3bc78af39601a60ce33774e91d5`: GLOBAL e backup durante reprodução. Ver [fim da sessão USB MIDI](e1-midi.md#fim-da-sessão-usb-midi).
