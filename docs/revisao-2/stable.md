# E1 · Estabilidade, recuperação e acessibilidade

**Decisão proposta** — manter a qualificação da 1.0 em aberto. A leitura da beta revelou uma instrução conflitante para quem usa Reader e uma fronteira de perda do take na recaptura. As duas merecem contraprova antes de ampliar o sampler.

Referência `v0.9.9` · `631b4bc`. As linhas abaixo pertencem a `firmware/src/` e os testes citados a `firmware/tests/`. Esta análise estática identifica o que as asserções cobrem. A execução de suítes deve ser conferida no relatório da rodada. A [qualificação histórica](../qualification.md) separa imagens com o mesmo número. Não atribuir à beta atual as contagens de outro hash.

## Riscos que afetam o músico

### E1-01 · Take anterior na interrupção de captura · prioridade alta

Em `mdma_creative.h:198–223,368–400`, armar a substituição suspende a disponibilidade. O primeiro processamento efetivo da nova captura zera `clip_valid`. Se a fonte sumir durante a gravação, `mdma_network_listen.h:60–78,134–139` interrompe e sinaliza perda, sem restaurar a validade anterior. O cancelamento também distingue espera de gravação. O LCD avisa “REC AGAIN TO REPLACE”, “OCT- CANCEL” ou “OCT- DISCARD RECORDING” conforme o estado (`mdma_sample_lcd.h:83–97`).

- **Evidência limitada** — `test-creative.c:151–166` verifica preservação na espera pela cabeça do compasso. Essa asserção não cobre a perda durante a sobrescrita.
- **Contraprova T09** — usar um take A descartável reconhecível, confirmar a substituição por B e cortar o fluxo primeiro em WAITING, depois em RECORDING e finalmente após LOOP READY. Restaurar A antes de cada ensaio. Repetir cancelando por OCT−. Conferir revisão, áudio reproduzido, estado de captura e aviso. Antes da primeira escrita, esperar A íntegro. Após concluir, esperar B íntegro. Durante a escrita, verificar se o usuário entende que pode ficar sem ambos e se o instrumento impede tocar material parcial.
- **Decisão** — definir se a substituição confirmada pode ser destrutiva. Caso seja aceitável, avaliar aviso explícito no painel e na fala. Caso precise ser reversível, exigir orçamento de memória ou cópia externa verificada antes de prometer recuperação. Risco identificado, sem atribuição de regressão.

### E1-02 · SAVE e o alcance do backup · prioridade alta

A exportação ao vivo usa `project_encode`. A operação USB 7 lê a versão confirmada na flash, distinta da operação 1 com edições atuais. A restauração recebe blocos em RAM e valida tamanho, sequência e CRC antes de pedir escrita (`mdma_backup.c:3–9,31–69`). O [guia de backup](../backup.md) exclui dados de sessão SAMPLE e VOCAL do projeto. O diálogo de SAVE explica cidades, MGR7, autosave e passos em RAM, sem uma garantia de preservar áudio (`mdma_lcd.c:885–935`, `mdma_help.c:404–414`). **Tratar o take como volátil** até haver exportação de mídia comprovada.

| Ensaio em cópias descartáveis | Resultado necessário | Evidência de partida |
| --- | --- | --- |
| Abrir MGR6, editar e cancelar SAVE ALL. Repetir confirmando e reiniciando | Sem conversão silenciosa. MGR7 confirmado recupera cidades e passos. Preservar MGR6 fora da bancada | `test-project.c:175–211,245–246` e [migração](../production.md) |
| Carregar cidade, mudar andamento e timbre, comparar projeto ao vivo e gravado, restaurar backup da cidade | Identificar exatamente o que é substituído. Verificar cidade vizinha, seleção e FX após reinício | `mdma_backup.c:31–46`, `mdma_lcd.c:894–900` |
| Simular falha de leitura, apagamento, página e confirmação em flash virtual | Manter uma cópia válida e bloquear nova escrita insegura. Guardar imagem antes/depois | `storage.c:106–137`, `test-storage.c:67–89`, `test-project.c:196–211` |
| Importar cópia de formato futuro e cópia truncada | Rejeitar sem sobrescrever os originais. Distinguir incompatibilidade de arquivo incompleto | Pendente de contraprova por formato, mesmo com CRC válido |
| Salvar durante VOCAL LOOP e com SAMPLE pronto. Reiniciar e reabrir | Comparar áudio, parâmetros e texto com o inventário de itens prometidos. Confirmar aviso de volatilidade | Mídia vinculada, movida ou ausente só será testável quando houver referência persistente |

### E1-03 · Reader orienta um atalho diferente do painel · prioridade alta para uso sem visão

**Divergência estática confirmada.** `mdma_sample_panel.h:8` inclui MAP e MIXER no predicado de SAMPLE. Sem clip, `mdma_access.h:166–168` anuncia “Empty. Sel or record opens Radio.” em todas essas vistas. Entretanto, `mdma_panel.c:1413–1415,1438–1444,1544–1563,1631–1641,1746` reserva SEL e REC às vistas. O Help distingue os casos em `mdma_help.c:69–83,111–119`.

| SAMPLE vazio | SEL | REC curto | Caminho comum para Rádio |
| --- | --- | --- | --- |
| LIST | Rádio | Rádio | EDIT |
| MAP | Alterna estático e ao vivo | Scope | EDIT |
| MIXER sem calibração | Menu de mix | Menu de armazenamento | EDIT |

**Reteste T10** — partir de SAMPLE vazio em LIST, avançar com HOME e pedir leitura integral com W em cada vista. Registrar texto SysEx, fala, Help e destino de cada botão em tentativas separadas. Repetir com clip válido e comparar. Uma opção de baixo custo é anunciar EDIT como caminho comum para Rádio com SAMPLE vazio. Condição de aceite proposta: todo atalho anunciado executa a ação prometida na vista atual. Falta verificar o áudio do cliente e a frequência em uso real.

### E1-04 · Desconexão com nota ou transporte ativo · prioridade alta

O timeout de clock externo acima de 500 ms para `qa_running` e `groove_enabled` e conserva a fonte selecionada (`dinghy.c:602–605`). Trocar a fonte manualmente reinicializa contadores (`mdma_panel.c:434–444`). O caminho de notas discrimina fonte e canal (`dinghy.c:275–295`). BLE tem liberação própria em `mdma_ble_input.h:1–38`. A parada do clock isoladamente não demonstra que uma nota USB foi liberada.

**T09** — manter alimentação independente. Ensaiar separadamente USB, BLE e TRS com nota sustentada, cortando a comunicação antes do Note Off. Repetir com clock em andamento, com e sem STOP, e reconectar sem novas notas. Conferir silêncio após a cauda prevista, ausência de pico e captura involuntária, resposta local e seleção de fonte. Separar o tempo até parada do tempo até o próximo comando local aceito. Registrar se foi preciso escolher clock interno. Não afirmar nota presa sem reprodução.

## Roteiro de regressão por interface

Seguir o [protocolo de primeiro uso](../ux/Protocolo-UX.md) com um operador independente. A leitura de código desta rodada já revelou atalhos ao investigador. Manter a descoberta inicial separada da repetição guiada.

1. Começar em HOME, segurar e soltar GLO. Partir de instalação limpa e, em outro ensaio, de projeto carregado. Registrar tela, cidade, transporte, skin e foco ao retornar.
2. Para Prisma, Classic e Fractal, passar em LIST, MAP e MIXER por oito camadas nos dois sentidos antes e depois de VOCAL e SAMPLE. São **288 observações de foco** para um ciclo completo (3 × 3 × 8 × 2 × 2). Repetir os extremos com transporte ativo. Comparar seleção, LEDs, LCD, nome lido e parâmetro realmente alterado. `test-advanced.c:790–837` cobre a transição pelas duas faixas de sessão e o retorno ao início com mocks.
3. Em MIX testar volume, panorama, filtro e ressonância. Alternar ENV, SOUND e MIX, testar OCT± e a volta ao primeiro instrumento. Em FX e EQ variar um parâmetro por vez e desfazer. Comparar os vizinhos antes/depois. Ver `mdma_panel.c:343–365,1416–1419` e `test-access.c:130–140`.
4. Interromper bend de tempo com SAVE ou troca de faixa em AUTO e MANUAL. `test-panel.c:214–223` espera 120 e 180 BPM respectivamente na sua configuração. Repetir com restauração de cidade, cancelamento e ajuda contextual.
5. **Privacidade T10** — usar só valores fictícios. Em Wi-Fi, Rádio e Bluetooth conferir a descrição completa, repetição, interrupção e saída. O resumo privado oculta caracteres e informa comprimento na senha (`mdma_access.h:26–30,65–127`). Verificar também Big Screen, transições rápidas e reconexão. Não arquivar senhas, nomes de rede, códigos ou identificadores. `test-access.c:142–154,189–191,221–226` testa mensagens, ocultação e expiração. Usar [Reader real](../leitor-pt-BR.md) para avaliar compreensão, fala residual e ordem de foco.

## Registro mínimo e liberação

Para cada tentativa, anotar ID, hash da imagem, ambiente e versão, skin, pré-condição, temporização, esperado, observado, repetições, evidência sanitizada e estado. Separar falha de firmware, limitação do cliente e dificuldade de descoberta. A fala real, a retirada física do cabo, o áudio analógico e a recuperação no equipamento continuam pendentes. A decisão de Stable exige contraprova dos riscos, revisão independente dos resultados e reteste das áreas vizinhas após qualquer correção.
