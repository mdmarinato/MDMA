---
name: fm1-recovery
description: Investigue perda de projeto, áudio volátil, backup, migração, cancelamento, nota presa ou recuperação de transporte no MDMA. Use para E1-SAVE, E1-MIDI, E1-DADOS e regressões T09.
---

# FM-1 · Preservação e recuperação

Comece pela pergunta do músico. O que vou ouvir ou recuperar se cancelar, retirar a fonte, salvar ou voltar amanhã? Registre a expectativa antes de ler o formato. Use [backup](../../../docs/backup.md), [produção](../../../docs/production.md) e [riscos da beta](../../../docs/revisao-2/stable.md) para localizar hipóteses. Confira no código atual. A Revisão 2 já substituiu o banco único da beta.

## E1-SAVE · primeira rodada só com computador

1. Execute `make quick TESTS="storage project cities creative vocal access"`. Leia os testes existentes antes de ampliar a cobertura. Comece em `firmware/tests/test-storage.c`, `test-project.c`, `firmware/src/mdma_backup.c` e `mdma_help.c`. Localize também o texto de SAVE no LCD e no Reader. Nomeie cada item que a interface dá a entender que será salvo.
2. Faça duas cópias descartáveis de uma cidade. Mude um parâmetro persistente identificável e um passo. Deixe um take SAMPLE pronto e repita em VOCAL LOOP, separadamente. Diferencie configuração, passos e áudio de sessão. Compare o projeto ao vivo, o último confirmado e o estado reaberto. Derive as expectativas do formato e da interface. Não presuma que SAVE exporta áudio.
3. Compare cancelar, confirmar e reiniciar com a mesma flash virtual. Verifique se a cidade vizinha e o backup original ficam intactos. Separe interrupção do transporte prevista de perda de dados. Aponte divergências entre fala, Help, tela e bytes. Se a interface induzir perda, reproduza antes de corrigir a mensagem e reteste o fluxo inteiro.
4. Em MGR6 preserve o original antes de migrar, confira autosave, passos temporários e confirmação de ALL CITIES. Em MGR7 teste o limite de passos, reabertura e compatibilidade. Simule leitura falha, escrita parcial, confirmação interrompida, versão futura e arquivo truncado somente no host. Exija ao menos uma cópia íntegra e nenhuma conversão destrutiva silenciosa. Confira erro, cancelamento e tentativa seguinte.
5. Registre uma linha por ação e versão usando o modelo abaixo. Reaproveite o que os testes realmente cobrem. Se não houver cliente de voz ou aparelho, deixe a experiência correspondente explícita para E1-T10 ou E1-DADOS.

| Versão e ação | Promessa LCD, GLO e Reader | RAM antes e depois | Exportado | Confirmado e reaberto | Original preservado | Evidência |
| --- | --- | --- | --- | --- | --- | --- |
| | | | | | | |

## E1-MIDI · desconexão sem resíduos

- Comece com `make quick TESTS="monitor panel performance bluetooth"` e identifique as lacunas. Examine as origens de Note On, Note Off, STOP, timeout e mudança de foco em `firmware/src/dinghy.c` e `mdma_ble_input.h`. Separe desconectar fisicamente de deixar de receber pulsos.
- Sustente a mesma nota em duas origens ou canais, retire uma antes de Note Off e ouça a cauda prevista. Verifique a outra origem, a próxima nota, a reconexão sem evento e o comando de parada. Repita com MIDI Learn, clock externo e mudança de cidade. Não invente uma política de retomada automática ao perder o mestre.
- Use o teste de sessão isolado antes de mudar um caminho de áudio. Para falha de stream, consulte [fm1-realtime](../fm1-realtime/SKILL.md). Preserve o banco A até a publicação completa de B e confira reconexão sem REC involuntário.

## E1-DADOS · aparelho

Use [fm1-qualification](../fm1-qualification/SKILL.md) e faça somente a parte física autorizada. Exija backup conferido, cidade descartável e alimentação estável. Não provoque queda de energia, corrupção, reset de fábrica ou atualização para simular defeito. Registre o sinal que comprova a restauração e a alternativa de recuo.

**Pare o ensaio afetado** diante de sobrescrita inesperada, nota presa, realimentação ou risco aos originais. Preserve a reprodução mínima sem dados pessoais. Entregue a ficha ao [coordenador](../fm1-cycle/SKILL.md) e mantenha separado qualquer plano futuro de persistência de mídia.
