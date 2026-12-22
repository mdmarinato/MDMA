# E1-MIDI · liberar nota sem matar a outra origem

Base da contraprova: `53591f6690e1f04127d9739cadcab09fb9e2a467b6dfaff0a0af5ad5d9edf207`. A correção foi integrada sobre E1-RADIO, `745b45f`, e testada em `b20a4c5c3917f1b47767afb9d12eac1b5bdb449f412131111dbb8efff28aceaf`.

- **Falha confirmada em emulador:** Nota 48, canal MIDI 2, pela entrada TRS. CC123 no outro canal não deve soltar a nota. No canal certo, a base ainda soava (RMS 0,02277 depois da janela de cauda), embora Note Off explícito levasse a 0,000067. O monitor contava o CC como soltura sem limpar a pilha real.
- **Correção:** CC123 remove somente as notas sustentadas dessa porta e canal, sem ação sobre transporte, foco, REC ou MIDI Learn. A pilha distingue IDs MIDI de teclas locais e do ARP, inclusive a nota 0. A soltura mantém a nota válida mais recente de outra origem e não silencia caudas à força. CC120, remoção física de USB e política de detecção de cabo TRS não foram alterados.
- **HOST, passou:** `make quick`, 26/26 na imagem combinada. O teste de desempenho mantém a mesma nota em duas origens, além de ARP local; tenta canal incorreto, repete a soltura e verifica a preservação das demais notas.
- **EMU, passou independentemente:** `MDMA_MIDI_RELEASE_SMOKE=1 node --single-threaded firmware/tests/test-lcd.mjs "$EMU_DIR" build/mdma-0.9.9-rc2.fwsc`. RMS sustentado 0,02899; outro canal 0,03158; CC123 endereçado 0,000183; Note Off 0,000004. Uma só entrada virtual: não comprova duas portas físicas. E1-SAVE e E7-CLOCK focados aprovados nesta imagem.
- **Pendente:** USB, TRS e BLE com nota sustentada e desligamento/reconexão; preparar duas origens com notas iguais, perder somente uma sem Note Off e verificar a outra, foco, clocks concorrentes, MIDI Learn, ausência de REC e retorno voluntário. Distinguir desconexão física, CC120/123 e STOP. O caminho BLE já produz Note Off no reset; a auditoria não encontrou equivalente para USB MIDI. Não inferir soltura por silêncio em TRS.

Sem flash, publicação ou mudança no manifesto público.

Reteste focado posterior (soltura CC123 com isolamento de canal) aprovado em `5cc5f4078132c80e601619caed6e5b43d02898232fa65adc5686235c9633f828`. Ver [reinício do Rádio](e1-radio.md#reinício-com-blocos-antigos).

Cobertura na imagem posterior `0a38919da52f042d0a5e4d567155e97c16d7eb3000c35d78e470daa3c7cbe2e5`: soltura CC123 e clock TRS. Ver [descoberta da ajuda GLO](e1-uso.md#descobrir-a-ajuda-glo).


## Fim da sessão USB MIDI

Imagem combinada `f0557c4cf493a7baafff7b8059357ce6723df3bc78af39601a60ce33774e91d5`, com a ajuda GLO de E1-USO. A prova de host em Dinghy fixado falha contra a base sem ação de perda: a nota USB continua sustentada e ainda é dona do gate. Na contraprova corrigida, a soltura devolve o gate à origem BLE, depois a TRS e à tecla local quando estas soltam. MIDI Learn e transporte mestre de TRS permanecem como estavam. Se o USB era o mestre, interrompe o playback, mantém a posição já contabilizada e só volta com START/CONTINUE explícito: F8 sozinho não rearma.

Conclusões de software:

- Reset do barramento, desconfiguração e suspensão observada marcam uma fronteira da sessão USB. A lógica de USB MIDI não depende do modo alternativo do áudio USB. O ISR só delimita a sessão; o consumidor faz a soltura, descarta os eventos USB anteriores à fronteira e não joga fora os eventos TRS na mesma fila.
- O teste dedicado cobre `Note On` e `START` USB antigos, `Note Off` TRS no meio, duas perdas antes de o consumidor drenar a fila, perda em fila vazia e retomada do contador após wrap. A nota USB nova só passa depois de consumir a notificação de perda. `make quick TESTS="usb-midi-session monitor panel performance bluetooth usb-playback"` e o teste dedicado de MIDI de `make verify` foram conferidos em checkout Dinghy novo. Reteste independente aprovou ambos os testes.
- A detecção por frame congelado é uma aproximação: não distingue cabo removido de host adormecido. Se suspensão e retomada aparecem no mesmo poll, a opção conservadora descarta o EP1 pendente; ainda é preciso provar comportamento do primeiro pacote novo no aparelho. Ataques de disparo único já tocados podem ter cauda. Não foi testada no emulador a entrega de eventos do periférico USB.
- Imagem combinada: 27/27 rápidos; GLOBAL, CITY BACKUP, SAVE/Vocal, CC123 e clock TRS passaram no emulador. PLAY/six, 60 e 100 MHz: 1.540.096 frames estéreo idênticos à base `5cc5f4078132c80e601619caed6e5b43d02898232fa65adc5686235c9633f828`.
- Bancada física ainda pendente: desligar/reconectar USB com alimentação independente, verificar primeira nota explícita, STOP/CONTINUE, áudio USB em paralelo e no alternativo de áudio sem desligar o MIDI; perda de BLE e comportamento TRS sem Note Off seguem distintos.

Na branch de integração, a RC `54fce131170905c90286d061f292efaeebadce4c48da145bdf22cc814269ee4a` repetiu fila USB no host, CC123 e clock TRS em software. Ver [registro da RC](../../rc/1.0.md); os casos físicos continuam separados.

Na RC2 `1cdd3492a47cdfc064c107d58d552a6728b054352b16728b14356e7f96bab905`, o reteste confirmou quick USB MIDI e painel com soltura por canal/origem. Consulte a [evidência por ambiente](../../rc/1.0.0-rc2.md); sem teste físico.

RC3 `3e81c370e6d28cf62e52bb5cdb27e7f9a7cebda1b1df5435fbd29a403f240c55`: reteste de sessão USB no host e release por canal/origem no painel. [Registro por ambiente](../../rc/1.0.0-rc3.md), sem aparelho.

RC4 `e7607291a6351ee32d55c2ae839f66ba31af4b88d4e3b45e7d213a7a30bf0dfc`: Release por origem em host e MIDI RELEASE no painel emulado. ARP de Vocal não emite a nota MIDI do synth no teste de host. [Evidência e limites](../../rc/1.0.0-rc4.md), sem aparelho.

RC5 `0b47c7984d8fa94a455bd47660e32efedf43532c1181686ecae1724307379d43`: host e comparação de ELF sem mudanças na rotina MIDI. Reader e notas físicas seguem pendentes. [Consolidação](../../rc/1.0.0-rc5.md).

RC8 `a0ca0518d43f608e790f891d6e1975f80c461cfbff7d3f49af28cb56003429d6`: Liberação de portas no host e Reader alinhado com o banco exibido. MIDI e Reader físicos seguem abertos. [Relatório](../../rc/1.0.0-rc8.md).

RC9 `f026491741e9dd9909a07fa2225fcacc2adc252083c2b7883ad0cad1d320b6f4` · Host e painel passaram para liberação de notas e sessão. O adaptador usa portas simuladas. USB, TRS e BLE físicos em aberto. [Provas e limites](../../rc/1.0.0-rc9.md).

1.0.0 `905905979f85efb011b5a5a7af06a7c058af980ff7bd9d2470228353bb62a2e6` · Prova de software no conjunto de host de `make verify`. [Registro por imagem e limites](../../qualification.md). A validação no aparelho segue aberta.
