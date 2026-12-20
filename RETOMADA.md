# Retomada do MDMA 0.8.6-rc2

Branch local `unified`, base `f4600c1` do PR 29. Oficial 0.8.5. Não publicar sem aprovação e validação física.

O pedido é manter o sintetizador ativo em Advanced, com Prisma e Classic, ENV curto, OCT+ para entrar ou aceitar e OCT- para voltar ou cancelar. A implementação nativa está em firmware/src/mdma_{advanced_lcd,router,bluetooth,network,usb}*, mdma_panel.c e dinghy.c. O build usa apenas os drivers do router fixado e o decodificador SBC. O código antigo de firmware/advanced é referência histórica da RC1.

## Como continuar

1. Conferir `git status -sb` e `git log -2 --oneline`. Preservar alterações posteriores ao checkpoint. O diretório é /workspace/MDMA.
2. Conferir helper fm1_usb_set_ep4_rx em firmware/patches/usb.patch, src e teste. Recompilar com `python3 firmware/build.py build --candidate 0.8.6-rc2`. Arquivos de saída em build/. Não usar download anterior da RC1.
3. Executar `make quick` e `make check`. Primeira rodada rápida passou 13/13, com 2556 telas e nenhuma colisão. Revalidar após ajustes finais de fonte, HAL e rede. Teste físico e emulação completa pendentes.
4. Ver docs/advanced.md e docs/hardware.md. Validar no aparelho após backup, volume baixo. Testar especialmente continuidade do som ao ligar o rádio, Wi-Fi WPA2 e UDP, Bluetooth SBC, USB duplex, MIDI, gravação silenciosa e recuperação. Bluetooth e Wi-Fi alternam o rádio. O DSP opera no sintetizador. As seis rotas de saída e os visualizadores antigos ainda não têm paridade.
