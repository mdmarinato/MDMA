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
