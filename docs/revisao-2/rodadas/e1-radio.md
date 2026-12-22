# E1-RADIO · preservar o primeiro ataque do arquivo local

Base `608c24e`, firmware anterior `53591f6690e1f04127d9739cadcab09fb9e2a467b6dfaff0a0af5ad5d9edf207`. Imagem com a correção: `cf44cc84bc8a719b61f1dece378ca1b993f9fb586c1789906748740406c80125`, identidade `FM-1_63900001`.

## Falha e contraprova

O player do Hub começava o arquivo enquanto aguardava a resposta de `/title`, com o callback de PCM ainda desinstalado. Na prova Node do código distribuído, o primeiro bloco tinha marcadores estéreo +32767/−32767 e o segundo +16383/−16383. Na base só o segundo entrou no pedido `/pcm`. Isso pode esconder o primeiro ataque de uma faixa mesmo sem saturar a fila do aparelho.

Agora o player aguarda a resposta de título e instala o callback antes de iniciar a mídia. Confere o token após cada espera; se a seleção for cancelada antes da resposta, não inicia nem publica PCM. Não muda o limite de um pedido em trânsito e um bloco recente. A contraprova recebe os dois blocos uma vez e na ordem correta. O teste de cancelamento recebe zero.

## Reteste e limites

- **HOST, passou:** `make quick TESTS="radio-player network-native creative access"`, 4/4. O agente independente repetiu o novo teste na candidata, conferiu o manifesto e não encontrou outro defeito demonstrado no primeiro bloco ou cancelamento.
- **Chromium local, passou:** `CHROMIUM=/caminho/chrome-headless-shell python3 firmware/tests/browser-radio.py`, com HTTP simulado. Pareamento, OCT+ do painel simulado, falha e retry, WAV, PCM estéreo, pausa, retomada e Stop em desktop e viewport móvel. Não equivale à política de reprodução do Safari ou à rede/dispositivo reais.
- **EMU, passou:** E1-SAVE (Vocal, cancelar/confirmar), E7-CLOCK (pulsos TRS, perda/retorno), 1.540.096 frames estéreo exatos contra a base em play/six a 60 e 100 MHz. Regiões de memória inalteradas.
- Na etapa seguinte, a [contraprova de reinício](#reinício-com-blocos-antigos) cobre a fila antiga no host. Ainda não comprova entrega no aparelho.

## Reinício com blocos antigos

Imagem atual `5cc5f4078132c80e601619caed6e5b43d02898232fa65adc5686235c9633f828`. Em reinício do mesmo WAV, o navegador descarta callbacks da geração antiga, mas a base conservava 3.841 quadros antigos no receptor. Em prova independente, o primeiro quadro após o novo título ainda continha o tom antigo (+11000/−11000 sobre um groove independente de +123/−123).

Cada `TITLE` autenticado inicia agora uma sessão HTTP limpa, inclusive para o mesmo título. Reutiliza o reset existente do stream HTTP, sem derrubar UDP. Não adiciona pedido extra e ocorre antes do ACK que libera o primeiro bloco novo. O controle remoto de pausa/retomada continua separado.

- A/B independente com a pilha TCP: título incorreto retorna 403 sem reset; título idêntico válido faz exatamente um reset antes de aceitar o novo bloco. A base falhou na asserção de reset. Pause/Resume e limites de TCP foram preservados.
- `make quick TESTS="network-native creative radio-player"`: 3/3. No mixer real, a faixa local não muda enquanto o primeiro bloco novo prepara a fila. Na saída seguinte aparecem só o sample novo e o groove. O reset preserva a cauda de UDP e a interpolação de fronteira. Os testes existentes cruzam fila cheia, wraparound, silêncio e reconexão.
- Emulação da imagem: 1.540.096 frames estéreo play/six idênticos à revisão de primeiro uso em 60/100 MHz; retestes focados SAVE, backup, CC123 e clock aprovados. Aplicação 500.432 B (+8); regiões RAM e pool iguais.
- RF, cliques reais, latência e saída física após reiniciar o WAV ainda pendentes na [bancada agrupada](../bancada-unica.md).

Cobertura na imagem posterior `0a38919da52f042d0a5e4d567155e97c16d7eb3000c35d78e470daa3c7cbe2e5`: Reteste de PLAY/six exato, sem alterações no rádio ou em USB. Ver [descoberta da ajuda GLO](e1-uso.md#descobrir-a-ajuda-glo).

Cobertura na imagem combinada `f0557c4cf493a7baafff7b8059357ce6723df3bc78af39601a60ce33774e91d5`: PCM interno em PLAY/six e testes de host. Ver [fim da sessão USB MIDI](e1-midi.md#fim-da-sessão-usb-midi).

Na branch de integração, a RC `54fce131170905c90286d061f292efaeebadce4c48da145bdf22cc814269ee4a` repetiu rotas independentes, testes de host e PCM local em software. Ver [registro da RC](../../rc/1.0.md); os casos físicos continuam separados.

Na RC2 `1cdd3492a47cdfc064c107d58d552a6728b054352b16728b14356e7f96bab905`, o reteste confirmou quick de rede/Rádio, teste completo de host e comparação PCM local. Consulte a [evidência por ambiente](../../rc/1.0.0-rc2.md); sem teste físico.

RC3 `3e81c370e6d28cf62e52bb5cdb27e7f9a7cebda1b1df5435fbd29a403f240c55`: reteste de testes offline de rede/Rádio e comparação PCM local. [Registro por ambiente](../../rc/1.0.0-rc3.md), sem aparelho.

RC4 `e7607291a6351ee32d55c2ae839f66ba31af4b88d4e3b45e7d213a7a30bf0dfc`: PCM A isolado com LINK de B e captura/recuperação por fonte no host. Comparação PLAY/SIX de duas imagens não mede a estação no aparelho. [Evidência e limites](../../rc/1.0.0-rc4.md), sem aparelho.

RC5 `0b47c7984d8fa94a455bd47660e32efedf43532c1181686ecae1724307379d43`: teste offline adicional de resultados de Wi-Fi; sem troca de driver ou alteração do código de rádio. [Consolidação](../../rc/1.0.0-rc5.md).

RC8 `a0ca0518d43f608e790f891d6e1975f80c461cfbff7d3f49af28cb56003429d6`: Host de rede, Rádio A/B e rotas. K4 continua monitor local × BT; RADIO/UDP continua fonte de Capture em K3. [Relatório](../../rc/1.0.0-rc8.md).

RC9 `f026491741e9dd9909a07fa2225fcacc2adc252083c2b7883ad0cad1d320b6f4` · Host de rádio, troca HTTP com FFmpeg e cancelamento de captura passaram. Verificar perda da fonte na bancada. [Provas e limites](../../rc/1.0.0-rc9.md).

1.0.0 `905905979f85efb011b5a5a7af06a7c058af980ff7bd9d2470228353bb62a2e6` · Prova de software no conjunto de host de `make verify`. [Registro por imagem e limites](../../qualification.md). A validação no aparelho segue aberta.
