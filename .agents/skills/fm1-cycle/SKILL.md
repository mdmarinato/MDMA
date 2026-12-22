---
name: fm1-cycle
description: Retome a Revisão 2 do MDMA, escolha uma tarefa, coordene exploração, correção e reteste e deixe um checkpoint verificável no PR ativo.
---

# Uma rodada por vez

## Sincronizar

Leia [RETOMADA.md](../../../RETOMADA.md). Confira `git status -sb`, `make resume REMOTE=1` e o [PR #41](https://github.com/mdmarinato/MDMA/pull/41). Se fechado, identifique a continuação autorizada antes de enviar mudanças. Sem rede use `make resume` e registre o que não pôde verificar.

Para a integração 1.0, use `feature/mdma-1.0-rc` nos comandos abaixo e trate o PR #41 como histórico. Confira a branch de destino antes de enviar mudanças.

Se o checkout divergir, confirme a URL de origin. Execute `git fetch origin refs/heads/feature/mdma-revisao-2` e `git log --left-right --oneline HEAD...FETCH_HEAD`. Faça avanço rápido apenas na branch correta e limpa com `git merge --ff-only FETCH_HEAD`. Havendo trabalho local, preserve-o e use outra pasta. Sem checkout, clone com `git clone -b feature/mdma-revisao-2 https://github.com/mdmarinato/MDMA.git`.

## Loop

1. Priorize risco aos dados e à audição, travamento, regressão musical, acessibilidade e depois atrito de uso. Retome primeiro IDs com falha ou em curso. Escolha uma linha viável e abra `python3 tools/retomar.py --rodada ID`. Se a ficha existir, continue nela. Leia apenas a skill indicada e a evidência necessária.
2. Com delegação autorizada, use um explorador sem contexto das correções e um responsável pela mudança. Para exploração livre forneça somente imagem, hash, estado inicial, limites e objetivo musical. Peça que aprenda pelo GLO. Revele a matriz e os IDs depois. Sem outro agente, declare autoavaliação. Paralelize apenas investigações independentes e separe arquivos, builds e logs. Só o coordenador grava no Git.
3. Reproduza o gesto mínimo. Registre esperado, observado, frequência, consequência e condição de aceite. Distinga hipótese de falha. Faça o teste falhar na base, corrija a causa e repita a mesma prova e fluxos vizinhos. Se não houver defeito, registre cobertura e avance sem alterar o produto por hábito.
4. Siga [fm1-qualification](../fm1-qualification/SKILL.md) para mudanças de firmware. Preserve imagem anterior e manifestos públicos. Reteste em rota diferente na imagem final. Novo achado acionável reabre o ciclo. Falta de equipamento bloqueia só a prova afetada. Não simule aprovação nem repita uma tentativa idêntica sem dado novo.
5. Copie a ficha revisada de `build/rodadas/` para `docs/revisao-2/rodadas/`. Remova dados pessoais. Registre ID, SHA-256, resultado por ambiente, comandos e próxima ação. Atualize Estado e Registro na fila com o caminho simples do relatório a partir da raiz. Ao mudar a imagem, reabra resultados afetados e justifique qualquer cobertura herdada.
6. Selecione arquivos explícitos com `git add`, revise o diff, execute `make check`, `make resume` e `git diff --cached --check`. Faça commit por avanço validado, push normal para a branch ativa e atualize o PR com evidência, limites e próximo teste. Confirme o SHA remoto. Sem permissão de escrita, preserve o commit local e informe a pendência.
7. Continue enquanto houver tarefa autorizada e executável. Ao faltar contexto, salve a evidência e o passo exato de retomada. Só conclua o escopo após revisão independente na última imagem sem ajuste acionável. Diferencie encerramento de software, validação física e decisão de lançamento. Sem flash, merge na main ou publicação sem autorização.
