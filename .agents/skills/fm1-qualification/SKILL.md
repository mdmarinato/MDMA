---
name: fm1-qualification
description: Qualifique uma imagem MDMA para FM-1 quando o pedido envolver build reproduzível, regressão, A/B de PCM, FM-1 Emu, kit de bancada, testes físicos ou passagem de Labs para Stable.
---

# Qualificação do FM-1

Consulte a [fila de trabalho](../../../RETOMADA.md#fila-de-trabalho) e use o [roteiro de qualificação](../../../docs/revisao-2/qualificacao.md) na raiz do repositório. Se o pedido não delimitar um cenário, confira a última [auditoria](../../../docs/revisao-2/auditoria-native.md) e escolha o primeiro risco crítico sem evidência no ambiente disponível. Priorize T09 e T10 no aparelho. Em E1-FISICO, inclua a sessão prolongada e os casos fora do CSV.

1. **Defina a prova.** Identifique a função, o gesto, o resultado esperado, a condição que o reprovaria e o limite acordado. Anote revisão do código, alterações locais, SHA-256 da referência e da candidata. Preserve a imagem anterior antes de compilar. Diferencie o manifesto de desenvolvimento do manifesto da beta pública.
2. **Reproduza.** Comece com o teste de host mais curto. Para uma correção, confirme que o mesmo controle expõe a falha na base e passa na nova imagem ou implementação. Repita cancelamento, reconexão e rotas vizinhas com a função ligada e desligada. Para documentação, valide links e comandos sem exigir um novo firmware.
3. **Confira a imagem.** Para firmware, use `make verify` e confira o hash de `build/memory.json` e do pacote. Valide o painel, o tempo por bloco e o PCM bruto em `exact` a 60 e 100 MHz quando aplicável. Separe números medidos de metas experimentais. Consulte [$fm1-realtime](../fm1-realtime/SKILL.md) para investigar uma divergência.
4. **Delimite a bancada.** Verifique o kit e trabalhe em cópias do CSV. Sem equipamento ou cliente adequado, registre o impedimento. Nunca deduza fala, latência física, rádio, pico de pilha ou integridade do take só pela simulação. Não instale uma imagem nem execute operações destrutivas sem autorização.
5. **Entregue o parecer.** Para cada caso e ambiente, informe comando ou gesto, identidade da imagem, esperado, observado, medida, caminho da prova sanitizada e estado `PASSOU`, `FALHOU`, `BLOQUEADO` ou `NAO_TESTADO`. Inclua risco P0–P3, lacunas, reversão e próximo teste reproduzível. Encaminhe ao ciclo de auditoria. A qualificação termina com uma decisão por função e não autoriza merge, tag ou publicação.
