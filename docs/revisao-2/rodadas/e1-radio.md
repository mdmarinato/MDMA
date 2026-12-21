# E1-RADIO · preservar o primeiro ataque do arquivo local

Base `608c24e`, firmware anterior `53591f6690e1f04127d9739cadcab09fb9e2a467b6dfaff0a0af5ad5d9edf207`. Imagem com a correção: `cf44cc84bc8a719b61f1dece378ca1b993f9fb586c1789906748740406c80125`, identidade `FM-1_63900001`.

## Falha e contraprova

O player do Hub começava o arquivo enquanto aguardava a resposta de `/title`, com o callback de PCM ainda desinstalado. Na prova Node do código distribuído, o primeiro bloco tinha marcadores estéreo +32767/−32767 e o segundo +16383/−16383. Na base só o segundo entrou no pedido `/pcm`. Isso pode esconder o primeiro ataque de uma faixa mesmo sem saturar a fila do aparelho.

Agora o player aguarda a resposta de título e instala o callback antes de iniciar a mídia. Confere o token após cada espera; se a seleção for cancelada antes da resposta, não inicia nem publica PCM. Não muda o limite de um pedido em trânsito e um bloco recente. A contraprova recebe os dois blocos uma vez e na ordem correta. O teste de cancelamento recebe zero.

## Reteste e limites

- **HOST, passou:** `make quick TESTS="radio-player network-native creative access"`, 4/4. O agente independente repetiu o novo teste na candidata, conferiu o manifesto e não encontrou outro defeito demonstrado no primeiro bloco ou cancelamento.
- **Chromium local, passou:** `CHROMIUM=/caminho/chrome-headless-shell python3 firmware/tests/browser-radio.py`, com HTTP simulado. Pareamento, OCT+ do painel simulado, falha e retry, WAV, PCM estéreo, pausa, retomada e Stop em desktop e viewport móvel. Não equivale à política de reprodução do Safari ou à rede/dispositivo reais.
- **EMU, passou:** E1-SAVE (Vocal, cancelar/confirmar), E7-CLOCK (pulsos TRS, perda/retorno), 1.540.096 frames estéreo exatos contra a base em play/six a 60 e 100 MHz. Regiões de memória inalteradas.
- **Aberto:** repetir a troca imediata de arquivo com PCM antigo ainda pendente no receptor; verificar primeiro bloco após esvaziamento sobre um groove não silencioso. O teste VM não prova o que o receptor físico entrega após reinício manual. Teste de RF e a captura em aparelho ficam em E1-FISICO/T09.
