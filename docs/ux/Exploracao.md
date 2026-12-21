# MDMA 0.9.9 · exploração de primeiro uso

**Binário examinado** — `f6a87f44259329cca721b654c8c16385569247d08ca02cae5ea347964c80f79d`. Este registro descreve a rodada anterior às correções de descoberta. Para conferir as correções, repetir as ações no novo digest.

## Roteiro reutilizável

Assuma o papel de uma pessoa que acabou de ligar o FM-1. Primeiro tente ouvir um groove, trocar uma camada, criar uma frase e gravar um recorte sem abrir o manual. Use apenas os nomes no painel, o destaque, o rodapé e a ajuda contextual. Se a primeira tentativa falhar, registre o que esperava, a sequência exata, a resposta visível e como se recuperou. Em cada menu, experimente a ação intuitiva antes do atalho indicado. Compare o que acontece com e sem áudio, com Sample vazio e preenchido, com e sem rede, e durante o transporte. Ao encerrar, verifique o que foi preservado. Reserve testes de gravação persistente e apagamento para uma cópia descartável. Classifique os achados por risco de perda, impedimento de uso e esforço para descobrir a solução. Exija uma reprodução independente antes de tratar uma sugestão como defeito.

## O que confundiu no primeiro uso

| Prioridade | Reprodução no emulador | Evidência observada | Critério de aceitação |
|---|---|---|---|
| Alta | Sem Wi-Fi, selecione SAMPLE vazio, toque SEL e segure GLO. | Radio pede OCT+ para abrir Wi-Fi, enquanto a ajuda diz para iniciar a página local e digitar o código. | A primeira ação da ajuda deve acompanhar o estado atual de conexão. Só mostrar o código quando existir. |
| Alta | Compare SAMPLE em LIST com Sampler em dois toques de FX após ligar. | LIST mostra EMPTY. Tools mostra LIVE. OCT+ ali abre a escolha de captura. | Indicar EMPTY enquanto não existir clipe e distinguir captura ativa de reprodução. |
| Média | Entre em cada uma das nove seções de Advanced e sete de Tools. Tente SEL antes de OCT+. | SEL não alterou nenhum dos 16 quadros. OCT+ abriu a seção e OCT− restaurou a tela anterior nas 16 tentativas. | Se SEL não abre, apontar OCT+ como próximo passo. Preservar o retorno à linha selecionada. |
| Média | Segure GLO na LIST inicial. | A ajuda apresenta duplo FX, mas não ensina duplo GLO. A pessoa precisa descobrir o segundo menu em outra tela. | Indicar os dois atalhos de forma simétrica. |
| Média | Em Radio sem áudio, pressione REC e novamente REC. | CAPTURE aceita fonte Radio ou UDP, mas o erro só indica Radio. | Nomear as duas fontes no aviso ou indicar a rota que inicia a entrada. |
| Média | Sem Hub conectado, segure PLAY e toque HOME em LIST. | O transporte mudou e HOME abriu MAP. A pausa remota depende de conexão. | Exibir o atalho de pausa remota quando aplicável e explicar a condição no guia. |

## Cobertura executada

- FM-1 Emu a 100 MHz com LCD temporizado e renderização de áudio. Partidas independentes para os 14 botões do painel, consulta de Help e saída por HOME. Toques individuais nos 27 códigos de teclado de 14 a 40.
- As 19 linhas de GLO com consulta da ajuda, revisão de geração de cidade, tentativa de excluir cidade protegida, revisão de reset da cidade e Factory Reset. OCT− cancelou as confirmações. A confirmação destrutiva permaneceu sem execução nesta rodada.
- As 16 seções de Advanced e Tools com tentativa de SEL, entrada por OCT+, ajuda e retorno por OCT−. Comparei o quadro completo antes e depois do retorno. As 16 imagens coincidiram.
- SAMPLE vazio → Radio → Capture sem fonte → Radio → SAMPLE. VOCAL → SEQ → PUNCH → BEAT → passo → retorno. Em outra partida, limpei a frase no editor, cancelei e observei que SEL voltou a acionar a frase.
- Transporte, mudança de vista, FX longo, Scope, recuperação da ajuda, revisão de SAVE e cancelamento. O recorte transitório de Help observado em um quadro de Scope não persistiu em nova leitura após a atualização do LCD.

**Limites.** Não houve conexão real de Bluetooth, Wi-Fi, USB, MIDI externo ou carregador. A rodada exploratória não abrangeu todas as combinações de gestos, ritmos, memória, skins e periféricos. Em bancada, priorizar uma fonte real, captura concluída, desligamento de Radio e conferência de que o recorte segue independente. Repetir com bateria e USB, anotando o digest exato.

## Reteste após as correções

Firmware `328557d6a94feaf5047cf0439b01a0e2502e8b927787da1a86c321e69348e508`. Repeti os roteiros de primeiro uso no emulador, incluindo as 27 teclas, os 14 botões, os menus, as tentativas de erro e a saída de Scope. Os seis achados acima descrevem a versão anterior.

| Achado | Resultado no novo pacote |
| --- | --- |
| Radio sem Wi-Fi | A tela e o Help mostram OCT+ OPEN WI-FI. A opção de iniciar Radio depende da rede e de um endereço IP. |
| Sampler | O menu mostra EMPTY quando não há clipe. Um clipe retido e parado aparece como STOPPED. |
| SEL nos menus | Nas 16 entradas, só o rodapé mudou. Ao voltar com OCT−, o quadro inteiro coincidiu com o anterior. Em Sampler, também aguardei a dica desaparecer sem mover a seleção. |
| Descoberta | O Help inicial da LIST mostra DOUBLE GLO / FX e ADVANCED / TOOLS juntos. |
| Captura sem sinal | O aviso agora diz PLAY RADIO OR UDP FIRST. |
| PLAY + HOME | A dica de pausa remota fica oculta sem navegador conectado. O gesto conserva a função normal fora da sessão. Ainda é necessário confirmar a pausa com uma fonte real. |

Também corrigi a ordem de navegação nos controles por camada. De SPARKS, gire SELECT para VOCAL, SAMPLE e DRUMS. Faça o caminho inverso. A LIST mantém as oito linhas visíveis nas três skins. Para ouvir pelo Reader, confira que os quatro parâmetros anunciados acompanham a troca de banco MIX, FX e EQ. O teste automatizado verificou as mensagens de Vocal. A inteligibilidade da fala exige escuta no aparelho.

## Teste físico prioritário

1. Compare a LIST em Fractal com o guia, com o transporte parado e tocando. Observe se os medidores continuam na linha certa.
2. Sem rede, confira Help → Radio. Conecte o navegador e repita com áudio. Verifique se PLAY + HOME pausa apenas Radio e se a mesma fonte retorna.
3. Grave CHOP e LOOP. Pause a fonte, alterne as camadas e confirme o estado do clipe e a saída sem perder o foco.
4. Anote a fonte de alimentação e teste USB de dados e carregador separadamente. Registre qualquer falha junto do hash, da skin e do gesto exato.
