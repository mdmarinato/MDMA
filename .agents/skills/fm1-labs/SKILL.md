---
name: fm1-labs
description: Planeje, implemente quando solicitado e teste um experimento do MDMA para FM-1 na Revisão 2. Use para E2 INPUT, E3 DECK, E4 RESAMPLE e RETRO, E5 LINK USB e MIDI, E6 STUDIO ou E7 clock, FOLLOW e TRANSFORM. Mantenha a 1.0 independente de Labs.
---

# FM-1 Labs

Comece pelo gesto do músico e pelo resultado que ele deve ouvir. Escolha uma hipótese por vez. Se o pedido for só de análise, entregue o próximo ensaio reproduzível. Se houver escopo de implementação, faça a menor mudança desativável que permita decidir a hipótese.

## Localize o ponto de partida

1. Consulte a [fila de trabalho](../../../RETOMADA.md#fila-de-trabalho) e a etapa no [plano de Labs](../../../docs/revisao-2/labs.md). Use o ID elegível no ambiente disponível. No Dot ou Codex sem descoberta de skills, abra `.agents/skills/fm1-labs/SKILL.md` e `docs/revisao-2/labs.md` na raiz do repositório. Com acesso só de leitura, identifique o SHA consultado e separe inspeção de execução.
2. Confira a revisão local, o PR ativo, alterações locais e a identidade da imagem. Preserve a beta v0.9.9 e a imagem anterior verificada fora de `build/` antes de recompilar. Use `firmware/development.sha256` para a imagem de Labs. O nome do pacote pode se repetir.
3. Distinga **implementado** no SHA consultado, **medido** em cada ambiente e **proposto**. Compare com E0 e com o checkpoint anterior em condições equivalentes. Confirme no código qualquer conclusão herdada de uma investigação da beta.

## Conduza a prova

- Registre etapa, dependência, alternativa mais simples, limite de aceitação e a observação que faria abandonar a hipótese. Comece por T09 e T10 ao validar INPUT e DECK no aparelho. Se faltar equipamento, registre o bloqueio físico e faça as contraprovas independentes possíveis no host ou no emulador. Para Labs só no computador, verifique a elegibilidade de `E5-MIDI` ou `E7-CLOCK`.
- Mapeie origem, consumidor, taxa, canais, ganho, dono e vida útil do buffer. Separe captura, monitor, envio e relógio. Leia cada receptor uma vez. Preserve o banco ativo até a publicação completa. Mantenha filas limitadas e preserve Stop, Note Off e cancelamento. Deixe alocação, esperas, arquivos, desenho e logs fora da interrupção de áudio.
- Reproduza a falha na referência antes de corrigir. Compare recurso desligado, ligado e sob carga. Inclua perda, reconexão, cancelamento e retorno ao controle local. Use `fm1-realtime` para áudio e memória, `fm1-first-use` para gestos, LCD e Reader, `fm1-recovery` para projetos e `fm1-qualification` para os critérios de validação.
- Trabalhe com cópias descartáveis, monitor baixo, monitoração de entrada desligada no host e mídia autorizada. Pare diante de pico, realimentação, aquecimento, risco aos dados ou gravação indevida. Remova segredos e identificadores de qualquer evidência compartilhada. Confira as licenças antes de incorporar dependências.

## Deixe um resultado verificável

Entregue uma linha por teste, ambiente e condição com commit, SHA-256 da imagem, gesto, esperado, observado, métrica antes e depois, limite, evidência e estado `PASSOU`, `FALHOU`, `BLOQUEADO` ou `NAO_TESTADO`. Registre o motivo de lacunas, o impacto musical, a reversão, o reteste e o próximo passo. Uma simulação bem-sucedida mantém a prova física pendente.

Encaminhe a revisão E8 e o registro ao ciclo `fm1-cycle`. A 1.0 segue seu próprio roteiro. Mantenha o experimento isolado se faltar prova crítica, houver P0 ou P1 aberto, o orçamento for excedido ou a recuperação falhar. Respeite o escopo autorizado para escrita, uso de aparelho, Git e publicação. A conclusão do ensaio por si só não autoriza instalar, integrar ou publicar.
