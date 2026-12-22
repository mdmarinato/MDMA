# E8 · Auditoria independente da experiência de captura

**Parecer** — manter a beta como referência. Há uma divergência de uso reproduzível na documentação e uma referência de versão desatualizada. Nenhum defeito P0 ou P1 foi demonstrado neste recorte. A promoção de expansões continua sem evidência. O roteiro abaixo examina o que já existe na beta.

## Escopo e repetição

Parti de uma cópia limpa da tag `v0.9.9` em `631b4bc4e947cc3ea88745d1c241439ee144cd0a`. Escolhi a jornada LIST → SAMPLE → Radio → CAPTURE → substituir ou cancelar, acompanhada pelo Reader. Executei testes existentes antes de consultar relatórios das demais investigações. O ensaio combina testes de painel com estados simulados e testes de áudio em memória. Não houve sessão contínua no aparelho, teste de escuta ou alteração de código.

Linux, GCC 14.2.0, Python 3.12.14 e Node 24.22.3. Na raiz da tag, cada comando concluiu com código 0.

| Comando | Resultado | Duração no host |
| --- | --- | --- |
| `make quick TESTS="access vocal panel project storage router usb-playback capture bluetooth monitor"` | 10/10 | 4,7 s |
| `make quick TESTS="creative advanced"` | 2/2 | 4,2 s |
| `make quick TESTS="advanced creative access"` | 3/3, repetição sem correção | 8,0 s |

Foram 12 suítes distintas. As durações incluem preparação e compilação. Cada chamada substitui o resumo em `build/quick/results.json`. Para arquivar em uma próxima rodada, copiar esse resultado após cada chamada. As linhas citadas a seguir referem-se à tag.

## P2 · O usuário pode sair sem ter iniciado a substituição

O [guia de estações](../stations.md), linha 23, orienta selecionar SAMPLE e pressionar REC para obter o trecho. O [guia do sampler](../creative-tools.md), linhas 26–27, diz para pressionar REC em CAPTURE. Com um clipe pronto, esse último gesto apenas arma a confirmação. Quem aguarda a gravação nesse ponto perde a passagem musical. O áudio anterior permanece protegido.

| Estado inicial | Gesto e efeito observado nos testes ou identificado na fonte |
| --- | --- |
| LIST, SAMPLE vazio | REC abre Radio. Outro REC abre CAPTURE. OCT− retorna a Radio e outro OCT− volta à LIST. Teste de painel em `firmware/tests/test-advanced.c:119–134`. |
| LIST, SAMPLE carregado | REC abre CAPTURE diretamente, conforme `firmware/src/mdma_panel.c:1457–1460`. No editor de clipe, o teste em `test-advanced.c:522–530` também verifica a abertura, o próximo REC que arma a troca e OCT− que desarma. |
| CAPTURE com clipe pronto | Selecionar CHOP ou LOOP antes de confirmar. O primeiro REC arma a troca. O LCD prevê **REC AGAIN TO REPLACE**. Outro REC solicita a gravação se houver fonte pronta. Girar SELECT desarma a confirmação. Ver `mdma_sample_panel.h:33–47`, `mdma_sample_lcd.h:93–97` e `mdma_panel.c:621–632,1087–1089,1121–1127` em `firmware/src`. |
| LOOP aguardando o compasso | Cancelar ou perder a fonte ainda preserva o clipe. O teste `firmware/tests/test-creative.c:149–166` verifica estado, revisão e extremos do PCM. |
| Escrita iniciada | O primeiro processamento invalida a tomada anterior. OCT− descarta a gravação parcial. Ver `firmware/src/mdma_creative.h:198–209,368–375`. O teste `test-creative.c:242–250` exercita perda da fonte durante uma captura, sem recuperação do áudio anterior. |

**Correção documental sugerida** — “Em CAPTURE, escolha o formato. Sem clipe, pressione REC para gravar. Com clipe, pressione REC e confira REC AGAIN TO REPLACE. Pressione REC novamente para substituir ou OCT− para desistir. Ao começar a gravar, você perde a tomada anterior, mesmo se interromper.” Ver [limite de recuperação](investigacao.md#t09--preservar-o-estado-musical). Manter a proteção. Não alterar a lógica por causa desta divergência.

## P3 · Versão indicada no guia do Reader

O título do [guia brasileiro](../leitor-pt-BR.md) identifica 0.9.6 dentro da tag 0.9.9. Confirmar as instruções no aparelho antes de atualizar a versão declarada. A suíte `access` testa quadros, omissão de dados privados, páginas e expiração em `firmware/tests/test-access.c:185–226`. A aprovação não comprova que a fala transmite a distinção entre armar, esperar e gravar.

## Limites para a próxima fiscalização

- **T01 e T02** — `test-capture.c:6–33` injeta uma fonte simulada por vez no caminho de gravação. `test-usb-playback.c` simula EP4, saturação, reinício e 100 segundos de relógios distintos. Nenhum desses resultados demonstra SAMPLE capturando Bluetooth ou USB IN diretamente.
- **T09 e T10** — usar clipe descartável e duas fontes distinguíveis. Repetir com e sem transporte, em Prisma, Classic e Fractal. Filmar LCD e registrar a fala sem credenciais. Comparar OCT− antes de confirmar, durante WAITING e durante RECORDING. Cortar a fonte nos mesmos pontos, verificar o clipe após trocar de cidade e conferir retorno do foco sem reiniciar. Incluir a rota vizinha de remoção ENV → OCT+ e o cancelamento por OCT−.
- **Critério de saída** — os passos do guia devem prever o estado observado após cada gesto. Confirmar material antigo intacto até o início da escrita, descarte explícito depois dela e concordância entre LCD, Reader e som. Guardar hash, ambiente, resultado e prova por caso. Se uma perda ocorrer antes da confirmação, interromper o teste e tratar como potencial P0. Repetir os casos afetados e vizinhos em qualquer imagem corrigida.
