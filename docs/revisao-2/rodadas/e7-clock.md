# E7-CLOCK · analisador e perda de mestre

Base funcional e imagem de desenvolvimento: `53591f6690e1f04127d9739cadcab09fb9e2a467b6dfaff0a0af5ad5d9edf207`. Esta rodada não mudou o firmware, transporte, política de mestre ou lançamento.

- **HOST, passou:** `python3 tools/t08.py --self-test`. Conserva a tomada sintética de 30 minutos a 44,1 kHz. O novo ensaio percorre a CLI com dois CSV a 48 kHz, 10 tempos e offset de 100 frames: resultado limpo 0 e atraso de 10 ms; tempo 4 ausente no FM-1 e duplicação do tempo 7 na referência resultam em saída 1, oito pares e segmentos 1–3, 5–6 e 8–10. O segmento curto não tem ajuste. Os segmentos longos têm 120 BPM, sem deriva ou resíduo. Frames decrescentes são rejeitados com saída 2. O analisador recebe ataques indexados, não os pulsos F8 brutos.
- **EMU, passou:** `MDMA_CLOCK_LOSS_SMOKE=1 node --single-threaded firmware/tests/test-lcd.mjs "$EMU_DIR" build/mdma-0.9.9-rc2.fwsc`. Em GLO → CLOCK, selecionar TRS. Injetar 24 pulsos F8 por tempo no UART. Nada toca só com F8; START acende PLAY, a pausa curta o conserva, a pausa longa o apaga. F8 isolado não retoma; CONTINUE explícito retoma; STOP prevalece sobre pulsos subsequentes e REC continua apagado. Não é medição do limiar exato, da fase de retomada, nem de USB físico.
- **Alternativa de Labs:** manter a parada da imagem atual. Antes de considerar manter o tempo no relógio local, distinguir perda do mestre de STOP deliberado, indicar o estado no LCD e Reader, e exigir retorno explícito sem salto. Não adotar por inferência a partir de um ensaio sintético.
- **FM-1, não testado:** deriva acústica, fase, latência e rotas USB/TRS em T08. O [caderno da bancada](../clock.md#t08--caderno-para-a-bancada) continua sendo o próximo ensaio físico.

A prova de transporte não fecha E1-MIDI: notas, perda de origem, MIDI Learn e foco têm critérios próprios.

Reteste focado na imagem posterior `cf44cc84bc8a719b61f1dece378ca1b993f9fb586c1789906748740406c80125`: aprovado, sem nova implementação neste recorte. Ver [E1-RADIO](e1-radio.md).

Reteste focado também aprovado na imagem posterior `b20a4c5c3917f1b47767afb9d12eac1b5bdb449f412131111dbb8efff28aceaf`. Ver [E1-MIDI](e1-midi.md).

Imagem posterior de E1-USO: o smoke focado de clock TRS manteve a política. SHA-256 `1df857300e771981a4ae5eb35d84abc2b94fabb413a910a56b5afda20e8a5df3`.

Reteste focado posterior (perda de clock TRS e retomada) aprovado em `5cc5f4078132c80e601619caed6e5b43d02898232fa65adc5686235c9633f828`. Ver [reinício do Rádio](e1-radio.md#reinício-com-blocos-antigos).

Cobertura na imagem posterior `0a38919da52f042d0a5e4d567155e97c16d7eb3000c35d78e470daa3c7cbe2e5`: clock TRS. Ver [descoberta da ajuda GLO](e1-uso.md#descobrir-a-ajuda-glo).

Cobertura na imagem combinada `f0557c4cf493a7baafff7b8059357ce6723df3bc78af39601a60ce33774e91d5`: perda de clock TRS e retomada. Ver [fim da sessão USB MIDI](e1-midi.md#fim-da-sessão-usb-midi).

Na branch de integração, a RC `54fce131170905c90286d061f292efaeebadce4c48da145bdf22cc814269ee4a` repetiu prova sintética de T08 e perda/retomada de TRS em software. Ver [registro da RC](../../rc/1.0.md); os casos físicos continuam separados.

Na RC2 `1cdd3492a47cdfc064c107d58d552a6728b054352b16728b14356e7f96bab905`, o reteste confirmou quick/rc-host T08 e painel com perda e retomada TRS. Consulte a [evidência por ambiente](../../rc/1.0.0-rc2.md); sem teste físico.

RC3 `3e81c370e6d28cf62e52bb5cdb27e7f9a7cebda1b1df5435fbd29a403f240c55`: reteste de T08 sintético e pausa/retomada TRS emulada. [Registro por ambiente](../../rc/1.0.0-rc3.md), sem aparelho.

RC4 `e7607291a6351ee32d55c2ae839f66ba31af4b88d4e3b45e7d213a7a30bf0dfc`: T08 sintético e pausa/retomada TRS emulada; teste de host distingue parada durante WAIT de perda da fonte. [Evidência e limites](../../rc/1.0.0-rc4.md), sem aparelho.

RC5 `0b47c7984d8fa94a455bd47660e32efedf43532c1181686ecae1724307379d43`: T08 sintético em make rc-host; código de clock idêntico à RC4. [Consolidação](../../rc/1.0.0-rc5.md).

RC8 `a0ca0518d43f608e790f891d6e1975f80c461cfbff7d3f49af28cb56003429d6`: T08 sintético e reprodução com o controle de formato separado da captura. Clock físico segue aberto. [Relatório](../../rc/1.0.0-rc8.md).

RC9 `f026491741e9dd9909a07fa2225fcacc2adc252083c2b7883ad0cad1d320b6f4` · Modelo FOLLOW no host e perda do clock no painel passaram. Não houve medição física de pulsos. [Provas e limites](../../rc/1.0.0-rc9.md).

1.0.0 `905905979f85efb011b5a5a7af06a7c058af980ff7bd9d2470228353bb62a2e6` · Prova de software no conjunto de host de `make verify`. [Registro por imagem e limites](../../qualification.md). A validação no aparelho segue aberta.
