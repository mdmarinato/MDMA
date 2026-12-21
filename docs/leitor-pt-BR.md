# Como ouvir os menus do MDMA 0.9.6

O FM-1 Reader lê os controles em inglês pelo computador. Funciona nas skins Prisma, Classic e Fractal. A fala sai pelo computador e fica fora da gravação USB do sintetizador.

1. Ligue o FM-1 ao computador por um cabo USB de dados. Deixe o volume baixo.
2. Abra o [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) no Chrome ou Edge. Selecione **Connect** e permita o acesso a MIDI e System Exclusive (SysEx) para essa página.
3. Em **Who reads it**, escolha **My own screen reader** se já usa NVDA, JAWS ou VoiceOver. Para ouvir sem outro leitor, escolha **This page’s voice**. Ajuste **Speed** e **Volume**.
4. No FM-1, pressione **GLO** e gire **SELECT** devagar. Confira se ouve o item destacado. Pressione **GLO** duas vezes para abrir Advanced. Entre com **OCT+**, volte com **OCT-** e segure **GLO** para ouvir a ajuda.
5. Na página do leitor, pressione **W** para ler a tela inteira, **A** para repetir a última fala ou **S** para interromper. Se os atalhos interferirem no seu leitor, desmarque **Single-letter keys** e use os botões equivalentes.

## Se não ouvir nada

Confira a saída de som do computador. Feche programas que estejam usando a porta MIDI, troque o cabo USB e tente **Connect** ou **Look again**. O Reader usa USB MIDI. O modo BLE MIDI não precisa estar ligado.

## Privacidade e ampliação

O [Big Screen](https://github.com/pfkellogg/fm1-big-screen) amplia a tela. Os detalhes de Wi-Fi, Bluetooth e Rádio ficam ocultos no espelhamento. O Reader anuncia informações limitadas nessas telas e omite senhas, endereços, códigos e nomes de dispositivos. Pode ser necessário apoio visual para digitar dados da rede.

Desconecte o leitor antes de atualizar o firmware. Consulte o [guia técnico em inglês](accessibility.md) e o [projeto FM-1 Reader](https://github.com/charlesvestal/fm1-reader).
