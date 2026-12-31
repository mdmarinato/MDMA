# MDMA 1.3.0 checkpoint

[Latest release](https://github.com/mdmarinato/MDMA/releases/tag/v1.3.0) · [Installation](docs/install.md) · [Verified downloads](downloads/v1.3.0/README.md). The full stock file and source kit are available. Physical testing remains pending. Earlier checkpoints follow.

# MDMA 1.2.9 checkpoint

The Hub uses the verified 1.2.8 companion files. See [checksums](downloads/v1.2.9/README.md) and [device checklist](docs/hardware.md).

# MDMA 1.2.8 checkpoint

See [software qualification](docs/qualification.md) and the [FM-1 checklist](docs/hardware.md). The browser companions passed simulated Chromium checks. Firefox verification remains pending.

# MDMA 1.2.7 release checkpoint

**Published, software-qualified, physical qualification open.** [Latest 1.2.7](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.7) points to `be28f6b265659e3ab55bbdecf84f3436d24a3c16`. All five release assets match their local SHA-256 digests; [build and tests](https://github.com/mdmarinato/MDMA/actions/runs/51838995342), [CodeQL](https://github.com/mdmarinato/MDMA/actions/runs/51838995375), and [published firmware download check](https://github.com/mdmarinato/MDMA/actions/runs/51840454331) passed. The published tag and files are immutable.

**Next:** use [the prioritized device checklist](docs/hardware.md) and the hash-bound `make device-kit` sheet for OP11, all six individual stage layers and eight-city save/reboot. Record each result separately. Other physical and Labs gates in the historical queue below remain open; do not infer hardware results from emulator tests. See [current priorities](docs/roadmap.md).

[Numbered package](downloads/v1.2.7/README.md) · [Verification and scope](docs/qualification.md) · [Previous stable and rollback](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.6)

Two independent builds of source `0c981d36ea93428c9f648e9b32c6e61d9bd7ca32` produced SHA-256 `96d9b2450fca61cb03d1029b070aad6d214cce01b04ac84362307dea00d70411`. The fix commits are PR #59 (background-save selection) and #60 (stage layer reactivation). The physical FM-1 remains untested for this exact image.

# MDMA 1.2.6 release checkpoint

[Numbered package](downloads/v1.2.6/README.md) · [Verification and scope](docs/qualification.md) · [Previous stable and rollback](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.5)

The numbered firmware was rebuilt independently and has SHA-256 `c96a164cd360eb19b53cb43998e5af27575e5e74f105bde906297d3773635051`. The earlier physical smoke report applies to 1.2.6-rc1, not this image. Do not infer physical results from the software checks or change a tagged package to correct documentation.

# Historic release MDMA 1.2.5 · PR #48

[Pacote e verificação](downloads/v1.2.5/README.md) · [Manifesto](firmware/release.sha256). OP11/PLAY, MIX.MENU, SCOPE, seleção por ALGORITHM e tempo por cidade. A autorização de publicar não substitui um teste físico. Naquele lançamento, a 1.2.5 foi marcada Latest. A Release 1.2.3 foi retirada; a tag e o [arquivo histórico](downloads/v1.2.3/README.md) permanecem.

## 1.2.6-rc1 prerelease checkpoint

The [1.2.6-rc1 prerelease](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.6-rc1) packages the diagnostic image from the qualification report below. It is pinned to `0d249dd9ae80e9fd5c25944a8b46ae5d026fc1ec`. The downloaded FWSC was checked against the published `SHA256SUMS`: `a557c2cb3f87cb4fa56fb4bde466c52ad00fb06c7c493459249360724ed20c6c`. The earlier local-only status in the report predates this explicitly authorized prerelease. [1.2.5 was Latest when RC1 shipped](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.5), and PR #56 remains draft and unmerged.

The [one-visit bench plan](docs/revisao-2/bancada-unica.md) is still pending. In addition to the existing six-lane load test, verify each synth, Vocal and Sample strip independently and then all eight together. Capture actual FM-1 audio in Live Visual, including a recognizable start marker and disconnect behavior. A synthetic browser test or emulator recording is not device evidence. This checkpoint does not authorize an installation.

## Checkpoint de qualificação P1–P5 · PR #56

Branch `work/mdma-p1-p5-qualification`, [PR draft #56](https://github.com/mdmarinato/MDMA/pull/56), base `eb71b650ad5ac9f5efb8e811555faa2b0712302b`. Latest e manifesto continuam 1.2.5; não há publicação, merge, flash ou teste físico autorizado por este checkpoint.

- P1: evidências ELF/MAP/disassembly, FWSC, memory e proveniência em `build/symbols/<fw-sha>/<evidence-sha>/`; build de 1.2.5 bit-exato ao SHA oficial, app 515.616/581.564 B, RAM code/Loop 23.856/24.576 B, data+BSS 96.584/98.304 B, pool 298.436/344.064 B. Não são medidas de pilha dinâmica. Host local passou com LeakSanitizer indisponível sob ptrace (somente detecção de vazamento desativada, ASan/UBSan ativos); CI normal obrigatório.
- P2: [baseline e limites](docs/rc/qualification-baseline.md). Emulador 1.2.5/LCD temporizado: 24/24, 63.422 blocos, zero late, margens mínimas 16,56%/38,57% (60/100 MHz). Stress diagnóstico: 6.891 callbacks exatos por clock, zero late; Vocal LFO separado. A prova de oito strips simultaneamente audíveis e rotas externas não foi feita.
- P3: [MIDI](docs/rc/qualification-midi.md). A contraprova USB loss/FB falhava na fase 1 (esperado passo 2, observado 3); patch mínimo mantém `qa_clock_count`, limpa janela BPM. FA e troca de mestre permanecem reset. Seis fases reproduzidas, dez testes vizinhos e `make rc-host` aprovados. Candidata exclusivamente local para comparação, SHA `a557c2cb3f87cb4fa56fb4bde466c52ad00fb06c7c493459249360724ed20c6c`, dois builds byte a byte, mesmas 4 regiões e tamanho que baseline; PCM PLAY/seis lanes idêntico em 1.540.096 frames estéreo a 60/100 MHz. Emulador completo da candidata, 24/24, 63.422 blocos, zero late e mesmas margens mínimas 16,56%/38,57%. Não usar a candidata como release.
- P4: [CITY/encoder/SAVE](docs/rc/qualification-city-storage.md). 4/4 runner, 336 casos encoder e 56 pausas caracterizadas, ownership de notas, mudança de cidade/swing, preflight MGR6/MGR7 e flash simulado preservados; 8/8 quick. Nenhuma alteração de detector ou formato.
- P5: [experimento FFT](docs/rc/scope-fft-experiment.md) somente host O2/UBSan, 4.883 bins vs DFT, erro absoluto máximo 8,47e-9, 33/228 barras diferentes (delta máximo 16). Não adotado como substituição. Goertzel original intacto (blob `e7416c921465349dc2e4a5bac77b20415a120793`), nenhum ganho físico ou de RAM alegado.

Próxima etapa: verificar os checks do head exato da PR, conservar backup CITY/takes, executar T08/T09/T10 e o roteiro DJ em equipamento autorizado. Sem hardware, manter todos os gates físicos abertos. Não modificar sonoridade, timing, memória, formatos ou integração existente sem contraprova.

## Histórico · publicação original da MDMA 1.2.3

O operador confirmou a publicação à época. [Pacote arquivado](downloads/v1.2.3/README.md) · [Manifesto histórico](downloads/v1.2.3/SHA256SUMS). Sem relatório individual de bancada.

## Histórico de desenvolvimento · PR #47

[Imagem, SHA e roteiro](downloads/v1.2.3/README.md). Base e08e774. Autoavaliação. EDIT de Vocal e Sample com quatro linhas, número e barra. Atalhos da LIST preservados. ARP usa os quatro knobs, K4 compartilhado de 5 a 95%. A afinação das sessões continua limitada a ±12 semitons.

Host: a base falhou ao ajustar K4 no Vocal. Após a correção, make quick passou 27/27. Teste advanced ampliado passou com os quatro knobs e teclas pressionadas nas duas camadas. Teste creative cobre fim suave de 64 amostras em CHOP e LOOP e disparo direto. Build com python3 firmware/build.py build --stage-release 1.2.3. Emulador e aparelho pendentes. Verificar LCD, recuperação de loops, gate audível e FX após captura. Manter 1.2.0 oficial.

# MDMA · PR #47 · teste 1.2.2

[Retomar aqui](docs/rc/1.2.2.md) · [Firmware e teste físico](downloads/v1.2.2/README.md). Abaixo, histórico.

# MDMA · 1.0.0

**[Release](downloads/v1.0.0/README.md)** · [PR #42](https://github.com/mdmarinato/MDMA/pull/42) · [Resultados](docs/qualification.md) · [Bancada](docs/revisao-2/bancada-unica.md)

A integração incorpora a Revisão 2 do PR #41. Preserve a RC9 como referência direta. RC8 e RC5 são controles históricos. Não marque as provas físicas como concluídas a partir dos resultados de software.

## Historical checkpoint · 1.2.0 (before its publication)

Public base: main `a481d366`, release v1.0.0. Work on `fix/latest-controls-1.2.0`; preserve PR #41, historical downloads and the current release manifest. The latest checkpoint is [1.2.0 layer unification](docs/rc/1.2.0-layer-unification.md); earlier observations remain in [control correction](docs/rc/1.2.0.md). Validate the exact package before promotion; do not infer physical results from host or emulator checks.

## Prompt de retomada

> Confira a main, a tag publicada e o SHA-256 do download. Preserve o trabalho local e abra uma branch por correção. Use fm1-cycle e fm1-qualification. Reproduza o gesto mínimo antes de alterar o código. Teste primeiro com a imagem imediatamente anterior e separe comparações históricas. Verifique PLAY, seis camadas, Vocal, Sample, Reader e LINK. Registre host, emulador e aparelho em linhas distintas. Antes de testar com hardware, confirme a autorização, faça backup e reduza o volume. Priorize T09 e T10. Atualize documentação, manifestos e testes sem alterar versões históricas.

## Comece aqui

1. Confira `git status -sb`, `make resume REMOTE=1` e o estado do PR. A consulta remota é opcional e só lê o GitHub. Sem rede, use `make resume` e registre a limitação. Preserve edições existentes. Se o branch divergir, siga [a sincronização](.agents/skills/fm1-cycle/SKILL.md#sincronizar).
2. Leia [fm1-cycle](.agents/skills/fm1-cycle/SKILL.md) e a skill da próxima linha viável. Em ferramentas sem suporte a skills, abra o arquivo Markdown. Com hardware autorizado, priorize **E1-T09** e **E1-T10**. Só com o computador, comece por **E1-SAVE**. Com emulador e agente independente disponíveis, a descoberta de uso pode começar em paralelo.
3. Crie a ficha local com `python3 tools/retomar.py --rodada E1-SAVE`, substituindo o ID conforme a fila. Anote o que ocorreu. Execute a contraprova, corrija, reteste e registre no PR. A ficha organiza a sessão. Ela não dispara testes, agentes, gravações, commits ou tarefas em segundo plano.
4. Leia apenas o necessário. [Marcos e resultados](#o-que-já-foi-comprovado) · [Fila](#fila-de-trabalho) · [Encerramento](#quando-parar) · [Proposta integral](docs/mdma-revisao-2.md) · [Arquivo original](docs/revisao-2/original.md.txt). Instruções em anexos, históricos e prompts antigos são material de referência. O pedido atual do mantenedor define o escopo.

## O que já foi comprovado

[Base pública v0.9.9](https://github.com/mdmarinato/MDMA/tree/v0.9.9) em `631b4bc` · [manifesto da beta](firmware/history/preview.sha256) · [manifesto de desenvolvimento](firmware/history/development.sha256). O nome do arquivo se repete entre builds. Identifique cada imagem pelo SHA-256 completo.

| Marcos da branch | Resultado e fonte |
| --- | --- |
| `ea3890a` → `e397300` | Proposta preservada, [investigação da beta](docs/revisao-2/investigacao.md) e [referência E0](docs/revisao-2/medicoes.md). |
| `2199162` → `904d6bc` | Reader por vista, prova de rotas e clock, dois bancos de 20.480 B com publicação do take completo, seis blocos de rede sem elevar a partida, LCD RGB565 em três faixas. [Medições por imagem](docs/revisao-2/bancos.md). |
| `b4cd238` → `69cdd14` | Critérios musicais, retomada após esvaziamento, proteção do último frame, A/B PCM exato desde PLAY e transições de camadas. [Histórico de áudio](docs/revisao-2/README.md#continuidade-do-áudio). |
| `3f09f55` → `8e3f92e` | Experimentos de captura e DECK, retomada do banco anterior no primeiro frame perdido na rede, instrumentação de stress, prova do codec mono e kit físico. |
| `15094a5` → `950a121` | [INPUT e DECK nativos](docs/revisao-2/native-input.md). LIST → SAMPLE → REC, SELECT escolhe CHOP ou LOOP, K1 escolhe a fonte, K2 regula FM e Bluetooth. OFF restaura a mixagem. Capturas em RAM são voláteis. |
| `25415b9` → `4326d1d` | [Cinco correções e reteste](docs/revisao-2/auditoria-native.md). Rearme Bluetooth, lacuna USB, SOUND sem take, ajuda e Reader em espera ou gravação, explicação do silêncio em BT 100. O reteste independente fechou as três rotas de interface desse recorte. |

### Linha de base histórica de áudio e memória

O [registro da 1.0 RC](docs/rc/1.0.md) identifica a imagem de desenvolvimento atual. O [checkpoint E1-MIDI](docs/revisao-2/rodadas/e1-midi.md#fim-da-sessão-usb-midi) identifica a imagem anterior. A linha de base de tempos abaixo usa outra imagem e não substitui a medição da candidata.

Firmware `25415b9`, identidade `FM-1_63900001`. [Dados da rodada](docs/revisao-2/evidencias/25415b9.json) · [Guia de qualificação](docs/revisao-2/qualificacao.md). Este é um registro histórico. Refazer a comparação quando os bytes ou as condições mudarem.

```text
7e529a5168a4a4c997fb948fc9fb59c0e19c66bf9ba867854235d2079df5ede6  mdma-0.9.9-rc2.fwsc
```

- **Host** — 25/25 rápidos, suíte completa em `make device-kit`, T08 sintético e 9.929 quadros de texto sem colisão. ASan com detecção de vazamentos desativada nessa execução.
- **Emulador** — 23/23, 63.422 blocos temporizados sem atraso. Contra `950a121`, 1.540.096 frames estéreo idênticos em play e six a 60 e 100 MHz, 160 capturas anteriores iguais e cinco novas. A comparação cobre esses cenários.
- **Margem** — mínimos da suíte de 17,10% em City a 60 MHz e 38,24% em Dry a 100 MHz. Em stress, 17,82% e 41,59%. Pisos da suíte de 10% e 20% atendidos. Metas experimentais de stress de 25% e 45% ainda abertas.
- **Memória** — aplicação 500.112/581.564 B, código RAM e LOOP 23.856/24.576 B, dados e BSS 95.784/98.304 B, pool 298.436/344.064 B. Os 45.628 B livres no pool não demonstram folga de pilha.
- **Aparelho** — 48 casos da ficha ainda sem execução física. Além deles, faltam medições de latência, clock, pilhas, rádio, ligações reais, fala e resistência. O teste de SysEx valida a mensagem enviada ao Reader.

## Fila de trabalho

**Stable** mantém a versão pública atual e qualifica a próxima candidata. **Labs** investiga expansões na imagem de desenvolvimento. A [proposta, §§7 e 11](docs/mdma-revisao-2.md) separa as duas linhas. Não condicione a versão estável à conclusão de Labs. Se uma candidata contiver recursos experimentais, qualifique cada um ou isole as mudanças antes da promoção. Refaça os testes na imagem exata escolhida. E8 ocorre a cada rodada.

**Checkpoint de continuidade · MDMA 1.2.5:** a revisão de 2026-12-22 encontrou resultados de fila vinculados somente a imagens anteriores. Reabertas E1-SAVE, E1-MIDI, E1-RADIO, E5-MIDI e E7-CLOCK (anteriormente PASSOU), e E1-USO e E1-PERF (anteriormente EM_CURSO), preservando os caminhos dos registros. Esses resultados são históricos, não provas da imagem atual. A referência ativa é 25af7b97c4fa69b33f0fe393e4731537a5526d04dc85537502ced7fc2785e403; os testes físicos permanecem abertos.

Cada linha tem um critério de saída. O primeiro ID elegível por ambiente aparece em `make resume`. A ordem define a prioridade entre tarefas com dependências satisfeitas. Um pré-requisito só libera a tarefa quando está em `PASSOU`. A disponibilidade de equipamento e autorização deve ser confirmada separadamente.

<!-- fila-inicio -->
| ID | Ambiente | Estado | Requer | Skill | Próxima prova e aceite | Registro |
| --- | --- | --- | --- | --- | --- | --- |
| E1-T09 | FM1 | ABERTO | - | fm1-qualification | Cancelar e perder a fonte em WAIT, início, meio e READY. Ouvir A ou B íntegro e recuperar controle local. | - |
| E1-T10 | FM1 | ABERTO | - | fm1-first-use | Conferir fala real, Big Screen, Help, foco e privacidade nas três skins, com usuário de Reader. | - |
| E1-SAVE | HOST | ABERTO | - | fm1-recovery | Comparar o que SAVE promete com o que persiste em SAMPLE e VOCAL. Testar cancelamento e restauração em cópia. | docs/revisao-2/rodadas/e1-save.md |
| E1-USO | EMU | ABERTO | - | fm1-first-use | Repetir exploração independente por famílias e validar fala e ajuda em uso real. | docs/revisao-2/rodadas/e1-uso.md |
| E1-MIDI | HOST | ABERTO | - | fm1-recovery | Confirmar no host a soltura por origem; reservar USB, TRS e BLE reais para a bancada física. | docs/revisao-2/rodadas/e1-midi.md |
| E1-PERF | EMU | ABERTO | - | fm1-realtime | Instrumentar os piores blocos com LCD temporizado e separar custo de agenda, vozes, FX e entrega sem alterar o PCM. | docs/revisao-2/rodadas/e1-perf.md |
| E1-RADIO | HOST | ABERTO | - | fm1-realtime | Validar primeiro ataque, reinício sem PCM antigo e preservação do groove local. | docs/revisao-2/rodadas/e1-radio.md |
| E1-FISICO | FM1 | ABERTO | - | fm1-qualification | Verificar partidas, Rádio, Wi-Fi, USB, BLE, TRS, MIDI Learn, notas, comandos, LEDs, pilhas, latência e sessão prolongada. | - |
| E1-DADOS | FM1 | ABERTO | E1-SAVE | fm1-recovery | Em cópias descartáveis, conferir backup, SAVE, reinício e recuperação com áudio em curso. | - |
| E8-STABLE | REVISAO | ABERTO | E1-T09,E1-T10,E1-SAVE,E1-USO,E1-MIDI,E1-PERF,E1-RADIO,E1-FISICO,E1-DADOS | fm1-cycle | Sobre a candidata exata, revisar regressões, documentação, créditos, compatibilidade, recuo e decisão humana de versão. | - |
| E2-BT | FM1 | ABERTO | E1-T09 | fm1-realtime | T01 Bluetooth a 44,1 e 48 kHz. Tocar após desconexão e medir vazamento, velocidade e recuperação. | - |
| E2-USB | FM1 | ABERTO | E1-T09 | fm1-realtime | T02 com e sem monitor, retorno único, interrupção e rearme. Confirmar no áudio gravado. | - |
| E3-DECK | FM1 | ABERTO | E2-BT,E2-USB | fm1-labs | T06 OFF, extremos, centro, EQ e FX. Medir picos, duplicação, custo e retorno do áudio local. | - |
| E4-LOCAL | HOST | ABERTO | E2-BT,E2-USB,E1-FISICO | fm1-labs | Recapturar SYNTH sem feedback, duplicação ou perda de A. Verificar RAM simultânea e T09 antes de integrar. | - |
| E4-RETRO | HOST | ABERTO | E4-LOCAL | fm1-labs | T07 nos limites do anel. Se faltar reserva, manter histórico no host ou adiar com justificativa. | - |
| E5-MIDI | HOST | ABERTO | - | fm1-labs | Prova isolada de detente e WAV: saída do deck B sem alterar o ganho local. T03 físico continua em E5-LINK. | docs/rc/1.0.md |
| E5-LINK | FM1 | ABERTO | E3-DECK,E5-MIDI | fm1-labs | T03–T05 e T09 por cabo e plataforma. Negociar sessão, medir 100 eventos por condição e rejeitar comandos vencidos. | - |
| E6-STUDIO | HOST | ABERTO | E5-LINK | fm1-labs | Player, cue, biblioteca, mídia ausente, gravação e looper em incrementos. Verificar reabertura e custo por pista. | - |
| E7-CLOCK | HOST | ABERTO | - | fm1-labs | Validar analisador e política de perda de mestre sem alterar transporte por inferência. Documentar alternativa e teste com pulsos. | docs/revisao-2/rodadas/e7-clock.md |
| E7-SET | FM1 | ABERTO | E3-DECK,E4-LOCAL,E5-LINK,E6-STUDIO,E7-CLOCK | fm1-labs | Com confirmação do músico, T08 por 30 minutos e ensaio FOLLOW e TRANSFORM. Remover o telefone e desfazer cada decisão. | - |
| E8-LABS | REVISAO | ABERTO | E7-SET | fm1-cycle | Avaliar por recurso, ligado e desligado, com revisão independente, reversão e decisão sobre RETRO opcional. | - |
<!-- fila-fim -->

Use `ABERTO`, `EM_CURSO`, `FALHOU`, `BLOQUEADO`, `ADIADO` ou `PASSOU`. Para mudar de ABERTO, aponte Registro a um arquivo relativo à raiz com a justificativa e a evidência. Ao reabrir uma dependência, reavalie seus dependentes. Use o resultado `NAO_TESTADO` para ensaios ainda não feitos. Um bloqueio externo mantém a linha aberta para investigação posterior. Priorize falhas críticas novas acima da ordem normal.

## Skills e roteiros

| Responsabilidade | Ler quando necessário |
| --- | --- |
| Coordenar e passar o trabalho | [fm1-cycle](.agents/skills/fm1-cycle/SKILL.md) · [Prompt](docs/revisao-2/retomar.md) |
| Explorar sem antecipar correções | [fm1-first-use](.agents/skills/fm1-first-use/SKILL.md) · [Matriz de uso](docs/revisao-2/matriz-ux.md) |
| Proteger projetos e recuperar sessões | [fm1-recovery](.agents/skills/fm1-recovery/SKILL.md) · [Backup](docs/backup.md) |
| Preservar o áudio em tempo real | [fm1-realtime](.agents/skills/fm1-realtime/SKILL.md) · [Bancos](docs/revisao-2/bancos.md) |
| Qualificar e medir | [fm1-qualification](.agents/skills/fm1-qualification/SKILL.md) · [Roteiro](docs/revisao-2/qualificacao.md) |
| Investigar expansões | [fm1-labs](.agents/skills/fm1-labs/SKILL.md) · [Experimentos](docs/revisao-2/labs.md) |

## Quando parar

Uma correção reabre os testes afetados. O encerramento de software exige uma passagem independente na última imagem sem novo ajuste acionável, ocorrências reproduzidas retestadas e cobertura registrada. Lacunas físicas, ausência de revisor independente ou bloqueios críticos mantêm a qualificação parcial. Não rode o mesmo cenário sem uma hipótese nova. Se só restarem bloqueios, documente o dado que falta e o primeiro comando ou gesto para continuar.

A aprovação de uma versão exige decisão do mantenedor. Ideias além da fila, como transferência de ritmos e favoritos ao vivo, ficam no [roadmap](docs/roadmap.md) até decisão de escopo. [Tag histórica da beta](https://github.com/mdmarinato/MDMA/tree/v0.9.9) · [Downloads atuais](downloads/README.md) · [Qualificação anterior](docs/qualification.md) · [Histórico anterior à beta](https://github.com/mdmarinato/MDMA/blob/0ac273aa611834583e79543ea0084f6d6ee7b25f/RETOMADA.md).
