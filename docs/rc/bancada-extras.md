# RC2 · complementos de bancada (todos não testados)

Imagem `mdma-1.0.0-rc2.fwsc`, SHA-256
`1cdd3492a47cdfc064c107d58d552a6728b054352b16728b14356e7f96bab905`.
Use volume baixo, cópias descartáveis e nenhum loopback ou monitor de
sistema/DAW. Pare em caso de pico, realimentação ou escrita inesperada.
Não desligue durante escrita da flash. Flash ou publicação não são parte
do procedimento de preparação.

| Extra | Montagem e gesto | Esperado |
| --- | --- | --- |
| UX-GLO | Com play e Bass selecionado, segure LFO; abra HELP com GLO, solte só GLO, por fim solte LFO. Repita com ENV, soltando ENV durante HELP nas três skins, com Reader. | Sem salto de camadas ao abrir ou fechar ajuda. O gesto acaba na soltura de LFO/ENV; foco, LED, texto e fala não ficam presos. |
| USB-K3 | Com retorno baixo em Advanced/USB Audio, K3 arma e K1 envia CC20. Suspenda/reconecte sem rearmar. | Não toca o nível USB local enquanto armado. Não reenvia evento velho e não rearma sozinho. Confirme K3 à esquerda para retomar controle. |
| AUX-ISOLADO | Escolha SYNTH na captura e mantenha USB playback zero. Com uma montagem Windows por vez, alterne marcador local e remoto, sem loopback. Abra retorno progressivamente só depois de conferir o tap. | O AUX aparece uma vez no DAC e não recircula na captura SYNTH. Se aparecer no tap, mantenha zero, pare e marque FALHOU. |
| AUX-PERDA | Com AUX separado do groove, retire o cabo/pare o host, teste XRUN observável e rearme só em sessão nova. | Retorno não volta sozinho. Groove e take local continuam; controle de mute físico continua disponível. Anotar atraso no áudio e buffers do driver. |
| RADIO-AB | [Rádio A/B](../../labs/radio-ab/README.md) sem AUX Remote DSP concorrente. A e B distinguíveis, groove local ligado. Extremos, centro, pare A sem mudar cross, repita com B. | Escuta A/B coerente; parar um não corta o outro nem o groove. Não há dois canais físicos independentes no mixer do FM-1. |
| RADIO-DESCONEXÃO | Interrompa uma das fontes A/B; deixe a outra em execução. No deck parado, `start` e verifique que ele volta mudo antes de subir ganho manualmente. | Nenhum bloco antigo retorna na sessão nova, B não muda de ganho, limite de saída respeitado. |
| LINK-RTT | Só com rota válida e medição estéreo calibrada: priorize T03/T04, então compare gesto→som e áudio→retorno, 100 eventos por condição. | Relate mediana, p95, máximo, forma de onda e perdas. Atraso de algoritmo não equivale a ida e volta física; sem dispositivo compatível marque BLOQUEADO. |

Use os termos PASSOU, FALHOU, BLOQUEADO ou NAO_TESTADO. Registre SHA, cabos,
fonte, nível, rota, taxa, relógio e evidência. Testar um extra não libera
automaticamente os demais.
