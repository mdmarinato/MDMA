# Retomada do MDMA 0.8.6-rc2

Branch local `unified`, base `f4600c1` do PR 29. Oficial 0.8.5. Não publicar sem aprovação e validação física.

O pedido é manter o sintetizador ativo em Advanced, com Prisma e Classic, ENV curto, OCT+ para entrar ou aceitar e OCT- para voltar ou cancelar. A implementação nativa está em firmware/src/mdma_{advanced_lcd,router,bluetooth,network,usb}*, mdma_panel.c e dinghy.c. O build usa apenas os drivers do router fixado e o decodificador SBC. O código antigo de firmware/advanced é referência histórica da RC1.

## Como continuar

1. Conferir `git status -sb` e `git log -2 --oneline`. Preservar alterações posteriores ao checkpoint. O diretório é /workspace/MDMA.
2. Conferir helper fm1_usb_set_ep4_rx em firmware/patches/usb.patch, src e teste. Recompilar com `python3 firmware/build.py build --candidate 0.8.6-rc2`. Arquivos de saída em build/. Não usar download anterior da RC1.
3. Executar `make quick` e `make check`. Primeira rodada rápida passou 13/13, com 2556 telas e nenhuma colisão. Revalidar após ajustes finais de fonte, HAL e rede. Teste físico e emulação completa pendentes.
4. Ver docs/advanced.md e docs/hardware.md. Validar no aparelho após backup, volume baixo. Testar especialmente continuidade do som ao ligar o rádio, Wi-Fi WPA2 e UDP, Bluetooth SBC, USB duplex, MIDI, gravação silenciosa e recuperação. Bluetooth e Wi-Fi alternam o rádio. O DSP opera no sintetizador. As seis rotas de saída e os visualizadores antigos ainda não têm paridade.

## Estado final do checkpoint

Compilação concluída com o helper USB e todos os drivers nativos. Ajuste final do Wi-Fi compilado. Buscar redes e alternar o rádio não devem gravar na flash. Arquivo, SHA256SUMS e memória em [downloads/v0.8.6-rc2](downloads/v0.8.6-rc2). SHA-256 `022c1c94c442bacad9b157df989f86b93ecdf8202abd995a467c42bb4a04e453`. Imagem 450552 de 581564 bytes. Após as correções, Advanced e USB passaram novamente, assim como o novo teste network-native com rádio simulado. As 14 suítes passaram em rodadas separadas. Os testes no FM-1 continuam pendentes. Não houve publicação. O manifesto candidate.sha256 mantém a RC1 histórica. Para recompilar a RC2, usar o comando explícito acima.

## Retomada após PR 31

A branch local unified incorpora o PR 29 (f4600c1) e main até df1baf5 (PR 31, documentação). O ajuste final do Wi-Fi e a imagem com hash iniciado por 022c1c94 substituem a compilação anterior. A verificação de links e checksums passou. Próxima etapa é a validação física. Nenhum push ou lançamento foi feito.
