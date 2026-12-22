# E1-SAVE · alcance do SAVE e recuperação

Base: `c02b291` (PR #41). A referência A é `7e529a5168a4a4c997fb948fc9fb59c0e19c66bf9ba867854235d2079df5ede6`. A imagem deste recorte é `53591f6690e1f04127d9739cadcab09fb9e2a467b6dfaff0a0af5ad5d9edf207`, identidade `FM-1_63900001`. Não houve escrita no aparelho.

## Falha e correção

A revisão de SAVE dizia `ENTIRE PROJECT` ou `ENTIRE SET` sem alertar que SAMPLE e VOCAL ficam fora. A contraprova falhou na base: o teste de SysEx do Reader reconheceu a confirmação de SAVE, mas não encontrou o aviso. A confirmação principal e o Help de SAVE agora mostram `SAMPLE / VOCAL NOT SAVED`. A primeira imagem corrigida passou na prova funcional independente, mas a captura mostrou os glifos encostados na borda do modal. O aviso foi movido para baixo e a imagem recompilada. Nenhuma mudança em formato, áudio, armazenamento ou condições de confirmação.

| Versão e ação | Promessa e resultado da sessão | Gravado e reaberto | Preservação | Evidência |
| --- | --- | --- | --- | --- |
| MGR7, SAMPLE pronto, OCT− | Cancela; o mock continua com take pronto. | Bytes confirmados iguais aos anteriores. RAM mantém BPM e passo pendentes. | Zero erase na cópia. | `test-project.c` e confirmação/Help nas três skins em `test-access.c`. |
| MGR7, VOCAL LOOP, OCT− | Cancela; frase e modo preservados no host, loop continua audível no emulador. | Nenhuma mudança de revisão da flash. | Projeto original intacto. | `test-project.c`; `MDMA_SAVE_WITH_VOCAL_SMOKE=1`. |
| MGR7, SAMPLE ou VOCAL, OCT+ duas vezes | Salva projeto, não a mídia. O host simula a parada sem descarte; no emulador, VOCAL para antes de terminar a escrita. | Editar só a sessão não muda os bytes de projeto. BPM e passo reaparecem após ler a flash da cópia. A RAM fria é modelada explicitamente no host. | Cidade vizinha, seu passo e backup separado intactos. | `test-project.c`, `test-creative.c`, `test-integration.c` e smoke do emulador. |
| MGR7, carregar CITY BACKUP | Troca somente a cidade alvo; não recupera áudio da sessão. | Voltaram o BPM e o passo da versão de backup. | Bytes da cópia e cidade vizinha inalterados. | `test-project.c`. |
| MGR6 e exportação USB | A trilha de regressão exercita cancelamento da conversão, interrupção, restauração e separa exportação ao vivo do último SAVE. | MGR6 íntegro após commit interrompido; MGR7 validado quando a escrita termina. | Testes de falha só em flash virtual. | `test-project.c`, `test-storage.c`, `test-integration.c`. |

## Qualificação deste recorte

- `make quick TESTS="storage project cities creative vocal access"`: 6/6. Os pacotes do Reader são simulados; não houve síntese de fala real nem teste com usuário.
- `MDMA_SAVE_WITH_VOCAL_SMOKE=1 node --single-threaded firmware/tests/test-lcd.mjs "$EMU_DIR" build/mdma-0.9.9-rc2.fwsc build/save-review`: aprovada a sequência cancelamento → confirmação no firmware final. A revisão independente repetiu o teste na imagem final e confirmou que os glifos não tocam a borda. Não cobre captura de SAMPLE físico.
- FM-1 Emu `59842cab93571ad73a763165e5e730c0c946f928`: `jit.js` SHA-256 `0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1`; WASM `02b623a0d59d280ccbd37dc0d491f9b2295bee9f2ed71562fb1d79de61a34de6`.
- Imagem SAVE: `make verify` e `make panel` passaram; 1.540.096 frames estéreo idênticos à referência nos cenários play/six a 60/100 MHz. O executor exige desativar LeakSanitizer.
- Aplicação 500.196 B (+84); código RAM e LOOP 23.856 B, dados e BSS 95.784 B, pool 298.436 B (sem mudança). As medições de pilha física continuam pendentes.

O aceite de SAVE no host não substitui fala e Big Screen reais (E1-T10), captura física (E1-T09), nem SAVE/backup em cópias no aparelho (E1-DADOS). Referências do pacote público permanecem intactas.

Reteste focado na imagem posterior `cf44cc84bc8a719b61f1dece378ca1b993f9fb586c1789906748740406c80125`: aprovado, sem nova implementação neste recorte. Ver [E1-RADIO](e1-radio.md).

Reteste focado também aprovado na imagem posterior `b20a4c5c3917f1b47767afb9d12eac1b5bdb449f412131111dbb8efff28aceaf`. Ver [E1-MIDI](e1-midi.md).

Imagem posterior de E1-USO com nova revisão e novo aviso: teste Vocal SAVE independente aprovado. SHA-256 `1df857300e771981a4ae5eb35d84abc2b94fabb413a910a56b5afda20e8a5df3`.

Reteste focado posterior (SAVE com Vocal) aprovado em `5cc5f4078132c80e601619caed6e5b43d02898232fa65adc5686235c9633f828`. Ver [reinício do Rádio](e1-radio.md#reinício-com-blocos-antigos).

Cobertura na imagem posterior `0a38919da52f042d0a5e4d567155e97c16d7eb3000c35d78e470daa3c7cbe2e5`: SAVE com Vocal. Ver [descoberta da ajuda GLO](e1-uso.md#descobrir-a-ajuda-glo).

Cobertura na imagem combinada `f0557c4cf493a7baafff7b8059357ce6723df3bc78af39601a60ce33774e91d5`: SAVE com Vocal. Ver [fim da sessão USB MIDI](e1-midi.md#fim-da-sessão-usb-midi).

Na branch de integração, a RC `54fce131170905c90286d061f292efaeebadce4c48da145bdf22cc814269ee4a` repetiu Vocal/SAVE e confirmação de backup em software. Ver [registro da RC](../../rc/1.0.md); os casos físicos continuam separados.

Na RC2 `1cdd3492a47cdfc064c107d58d552a6728b054352b16728b14356e7f96bab905`, o reteste confirmou Vocal/SAVE, cancelamento, confirmação de backup e escrituras simuladas. Consulte a [evidência por ambiente](../../rc/1.0.0-rc2.md); sem teste físico.

RC3 `3e81c370e6d28cf62e52bb5cdb27e7f9a7cebda1b1df5435fbd29a403f240c55`: reteste de Vocal/SAVE, backup e proteção da flash no painel. [Registro por ambiente](../../rc/1.0.0-rc3.md), sem aparelho.

RC4 `e7607291a6351ee32d55c2ae839f66ba31af4b88d4e3b45e7d213a7a30bf0dfc`: SAVE com Vocal ativo, cancelamento e backup na imagem; ALL CITIES em teste de host com os três presets originais. [Evidência e limites](../../rc/1.0.0-rc4.md), sem aparelho.

RC5 `0b47c7984d8fa94a455bd47660e32efedf43532c1181686ecae1724307379d43`: build e testes de host; seção de dados idêntica à RC4, sem mudanças no codec de SAVE. [Consolidação](../../rc/1.0.0-rc5.md).

RC8 `a0ca0518d43f608e790f891d6e1975f80c461cfbff7d3f49af28cb56003429d6`: Host de projetos e três skins. No Sample, girar ALGORITHM não apaga clips nem deixa confirmação CLEAR armada. [Relatório](../../rc/1.0.0-rc8.md).

RC9 `f026491741e9dd9909a07fa2225fcacc2adc252083c2b7883ad0cad1d320b6f4` · SAVE com Vocal LOOP, cancelamento, backup e restauração MGR7 passaram. O banco de modulação de sessão fica em RAM. [Provas e limites](../../rc/1.0.0-rc9.md).

1.0.0 `905905979f85efb011b5a5a7af06a7c058af980ff7bd9d2470228353bb62a2e6` · Prova de software no conjunto de host de `make verify`. [Registro por imagem e limites](../../qualification.md). A validação no aparelho segue aberta.
