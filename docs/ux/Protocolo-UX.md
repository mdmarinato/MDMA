# MDMA • teste de primeiro uso

Atue como músico que recebeu o FM-1 emprestado cinco minutos antes de um ensaio. Você conhece um sequenciador, mas nunca usou o MDMA. Use o firmware compilado e registre seu SHA-256, o ambiente e o estado inicial. No emulador, use uma imagem de dados descartável. No aparelho real, não apague dados, não mude credenciais e não grave por cima de um projeto.

## Primeira passagem • descubra

Comece sem manual. Use apenas o que a tela, as luzes, os nomes dos controles e o Help permitem inferir. Antes de cada gesto novo, anote o resultado esperado. Registre a primeira tentativa, inclusive as erradas. Se recorrer ao manual ou ao código, marque o ponto exato em que precisou de ajuda.

1. Consiga som, silencie tudo e volte a tocar. Escolha outra cidade e recupere a anterior. Explique o que se manteve.
2. Encontre as oito camadas, altere um timbre e equilibre duas camadas. Teste a passagem entre as três últimas e o retorno à primeira nos dois sentidos.
3. Grave uma ideia, cancele outra, copie um padrão e tente recuperá-lo. Diga o que foi salvo, o que está só em memória e que ação pode apagar trabalho.
4. Crie uma frase, descubra como repetir e editar passos. Busque uma fonte de áudio, capture um som e tente tocá-lo com a fonte pausada. Se faltar hardware ou sinal, pare nessa fronteira e registre o motivo.
5. Encontre ajuda, tempo, bateria, MIDI, cor, configurações de áudio e diagnóstico. Volte ao ponto de partida sem reiniciar. Tente distinguir controles por cidade, globais e temporários.

## Segunda passagem • tente quebrar sua hipótese

Faça um mapa de estados. Cubra todos os botões, SELECT e SEL separadamente, ALGORITHM, PRESETS, os quatro knobs e as teclas. Varie toque, toque duplo, pressão longa, combinação documentada, liberação em ordem inversa e giro rápido. Inclua as três skins, reprodução ativa e parada, projeto limpo e carregado e estados vazio, ocupado, indisponível e cancelado.

Para cada seção, verifique abertura, foco inicial, limites, volta, Help pressionado e solto, persistência e efeitos colaterais. Confira que navegar não alterou a cidade, o áudio ou dados salvos sem indicação. Compare os pixels da seleção, títulos, rodapé e medidores com a ação real. Teste uma segunda vez a partir de um estado conhecido. Só então compare com o guia e o código.

## Entrega

Por achado, registre prioridade, pré-condição, sequência mínima, expectativa, resultado observado, frequência, evidência, correção mínima e teste que falharia antes dela. Priorize perda de dados e som inesperado, depois bloqueios, navegação e legibilidade. Separe defeito confirmado, dificuldade de descoberta e preferência. Inclua uma matriz com o que passou, falhou e não foi exercitado. Não converta estados inacessíveis em aprovações. Deixe pelo menos uma hipótese que a equipe possa refutar no aparelho.

## Prompt de execução para a candidata 0.9.9

Sua missão é decidir, com evidência repetível, se uma pessoa consegue tocar, editar, gravar e recuperar trabalho no FM-1 com esta imagem. Execute o ciclo abaixo. A unidade de qualificação é o SHA-256 do firmware. O número 0.9.9 sozinho não identifica o que foi testado.

**Papéis.** O agente usuário opera o painel e escreve o relatório. O agente responsável pela correção reproduz os achados, altera o mínimo necessário, acrescenta regressões e devolve a imagem compilada. O agente usuário decide se a correção passou. Use outro agente apenas quando houver trabalho independente, como diagnosticar uma bancada desatualizada enquanto o usuário explora o instrumento.

1. **Fixe a partida.** Anote commit, alterações locais, hash do firmware e do emulador, skin, cidade, transporte, fonte de áudio, estado da flash e periféricos disponíveis. Preserve duas partidas independentes: instalação limpa e projeto salvo. Use cópias descartáveis para substituição, reset e migração.
2. **Faça música antes de consultar código.** Comece a primeira passagem deste roteiro. Para cada tarefa nova, registre a primeira ação intuitiva e o resultado esperado; consulte o Help segurando GLO, solte e tente de novo. Marque o ponto em que foi necessário sair do instrumento para procurar instruções. Identifique o que um iniciante consegue descobrir sozinho.
3. **Construa a matriz do instrumento.** Enumere telas e controles a partir da navegação observada; depois confronte o inventário com o código, para descobrir caminhos omitidos. Inclua LIST/MAP/MIXER, oito camadas, timbre, escala, ARP, SEQ, cenas, cidades, Lab/Studio, Vocal, CHOP/LOOP, bancos e master FX, SAVE, GLO, todas as entradas de Advanced e Tools, Help, Reader e interfaces Hub. Para cada família registre entrada, edição, confirmação, cancelamento, saída, foco de retorno e persistência. Use identificadores de evidência para cada grupo. Estados válidos: aprovado, falhou, bloqueado ou não exercitado.
4. **Cruze as fronteiras de maior risco.** Faça ida e volta, gire durante e logo após a liberação, teste os dois lados dos limiares de toque duplo e hold. Interrompa a captura antes e depois do primeiro frame; retire a fonte. Troque de cidade durante playback e compare som, nome do modo, foco, LEDs, medidores e anúncio. Teste perda de fonte, ausência de rede, salvar/cancelar, reiniciar com flash preservada e recuperação de backups. Cubra cada skin e reaproveite estados equivalentes. Nunca extrapole um teste simulado para o hardware.
5. **Audite a interface por tarefa.** Registre separadamente descoberta, informação de estado, foco e ordem de navegação, feedback temporal, agrupamento dos controles, legibilidade, acessibilidade e recuperação de erro. Diga qual ação ficou difícil e qual consequência isso teve. Para uma melhoria de design, descreva um critério observável de aceitação antes de propor texto ou layout.
6. **Passe cada achado ao corretor.** Use uma linha por problema, com ID, prioridade, hash, pré-condição, gesto mínimo e temporização, expectativa, observação, frequência, evidência, risco e critério de reteste. Marque hipótese, defeito reproduzido ou melhoria de uso. O corretor devolve causa, alteração, teste que falhava antes e hash novo. Resultado inconsistente exige investigar o instrumento, a preparação e a asserção separadamente.
7. **Repita sem desperdiçar rodadas.** A cada imagem nova, reteste os IDs abertos e seus fluxos vizinhos; use a suíte automatizada para as superfícies compartilhadas. Compartilhe deltas e caminhos para os logs. Guarde capturas para estados novos ou falhas. Não faça agentes repetirem a mesma varredura. Na imagem final, repita a exploração com um roteiro de uso diferente e rode a qualificação completa.
8. **Feche com critérios verificáveis.** Encerre a rodada de software quando o agente usuário fizer uma passagem independente na última imagem, sem encontrar nova alteração acionável, todos os achados reproduzidos estiverem retestados e a cobertura disponível estiver registrada. Qualquer nova correção reabre o ciclo. Um bloqueio externo encerra apenas o teste afetado. Informe falhas e lacunas pelo nome; use “qualificação parcial” quando faltar uma verificação. Aprovação em bancada física e decisão de publicação são etapas distintas.

**Entrega.** Escreva em português. Abra o relatório com a decisão para esta imagem e seus limites. Inclua a matriz, o histórico dos IDs por rodada, a contagem de testes executados, os hashes e um roteiro curto de bancada física. Forneça firmware local, checksum e relatório juntos. Registre uma sugestão não reproduzida como hipótese até existir evidência para alterá-la.

## Retomada e contraprova

Ao retomar o PR #38, confira primeiro a [qualificação](../qualification.md), a ponta da branch e o manifesto. Resolva divergências antes de reutilizar evidências. Leia apenas as linhas abertas da matriz e os arquivos alterados desde a última rodada. Preserve o histórico completo em disco. Se o ambiente mudar, confira a disponibilidade das evidências antes de marcar cobertura herdada.

**Teste o aprendizado em três tentativas.** Registre por tarefa se conseguiu sozinho, se conseguiu depois do GLO ou se precisou de ajuda externa. Após outra tarefa, tente novamente de memória. Anote onde procurou primeiro, qual indicação levou ao erro e quantas ações precisou desfazer. Separe falta de descoberta, instrução errada, erro de execução e dificuldade de recuperação. Verifique também se abrir a ajuda preservou o que estava em andamento.

**Faça uma passagem independente.** Entregue ao agente usuário apenas a imagem identificada, o estado inicial e objetivos musicais, sem revelar as correções esperadas. Peça que prepare uma apresentação, mude de ideia durante a execução e recupere o projeto após reiniciar. Depois de registrar a exploração livre, revele os IDs anteriores para o reteste dirigido. Se a equipe tiver só um agente, identifique a autoavaliação e deixe a passagem independente pendente.

**Economize contexto.** Em cada troca envie apenas o hash, IDs novos ou reabertos, passos mínimos, evidência e lacunas. Agrupe sintomas pela causa depois de reproduzir cada um. Se duas rodadas repetirem o mesmo bloqueio, investigue a dependência e avance nas famílias acessíveis. Preserve o bloqueio na decisão final. Nenhuma contagem de rodadas substitui os critérios de encerramento.

| Rodada e hash | Tarefa e estado | Descoberta e repetição | ID e efeito no uso | Evidência | Próxima ação e responsável |
| --- | --- | --- | --- | --- | --- |
| A preencher | | | | | |

## Rodada de consistência após a RC1

Atue como músico em ensaio e faça uma passagem independente. Comece sem manual. Aprenda o controle em LIST e preveja o que vai acontecer antes de repetir em MAP e MIXER. Segure GLO, solte, tente novamente. Compare a tela, o som, o parâmetro realmente alterado e o foco de retorno. Registre a imagem pelo hash, o gesto, a primeira expectativa frustrada e a captura que sustenta a conclusão.

1. Em cada skin, gire SELECT de SPARKS até VOCAL, SAMPLE e DRUMS e volte. Troque de vista com HOME em cada uma. Teste SAMPLE vazio e com áudio. Compare os quatro knobs do MIX com os respectivos controles de Tools. Teste o centro do pan e volume zero. Alterne SOUND por ENV nas duas camadas de sessão. Compare o comportamento de OCT em MIX e SOUND.
2. Teste SEL e REC em cada vista. Verifique cancelamento, substituição e recuperação de MIX A e B. Confirme que apenas abrir o menu preserva a mixagem. Confira a primeira barra de METERS contra as oito seleções, inclusive em silêncio.
3. Explore ARP, SEQ, escalas, Lab, Studio, FX, SAVE, Global, Advanced e Tools. Teste o retorno de uma confirmação sem gravar. Com dados descartáveis, confira rádio, rede, MIDI, Hub e Reader. Registre as dependências que faltaram. Separe leitura de código, evidência de painel, medição e ensaio físico.
4. Entregue até três propostas por prioridade. Cada uma deve indicar o gesto afetado, a convenção que o músico aprendeu, a consequência da divergência e um teste de aceitação. Preserve diferenças intencionais entre edição de som e performance. O responsável pela integração deve justificar o que aceitou, adiou ou descartou.
