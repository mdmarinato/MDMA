# Labs · do primeiro take à performance sem celular

[Fila de trabalho](../../RETOMADA.md#fila-de-trabalho) · [Skill fm1-labs](../../.agents/skills/fm1-labs/SKILL.md) · [Quadro E0–E8](README.md#quadro-de-trabalho) · [Proposta, §§4–8 e 11](../mdma-revisao-2.md)

**Próxima prova no FM-1** — interromper uma substituição de LOOP sem perder o trecho anterior (T09). Conferir se a pessoa consegue identificar a fase, cancelar e voltar à captura com Reader nas três skins (T10). Depois medir o isolamento de cada fonte e a transição do mixer. A 1.0 segue a qualificação de Stable independentemente das expansões de Labs.

## O que já existe

Referência pública [v0.9.9, `631b4bc`](medicoes.md). O recorte abaixo descreve o firmware experimental `25415b9` do PR 41. Confira o [SHA-256 da imagem](../../firmware/history/development.sha256) e a [auditoria dessa revisão](auditoria-native.md) antes de reutilizar um resultado. Os estudos de DECK, LINK e clock partem da beta. As observações antigas sobre banco único e ausência de seletor foram superadas no PR.

| Situação | Evidência e alcance |
| --- | --- |
| Implementado em E2 | [SAMPLE](native-input.md) grava CHOP ou LOOP mono de RADIO / UDP, BLUETOOTH ou USB. K1 seleciona a fonte e fica travado durante a captura. [Dois bancos voláteis](bancos.md) preservam o take anterior até completar a substituição. SAVE não arquiva o áudio. |
| Implementado em E3 | Na tela de captura, K2 controla o balanço entre FM (instrumentos, SAMPLE e rede) e Bluetooth RX com rampa de até 64 frames. OFF restaura a mistura normal. O monitor USB entra depois do envio de gravação ao computador. |
| Medido no host | A [auditoria](auditoria-native.md) registra 25 testes rápidos, recuperação de Bluetooth a 44,1 e 48 kHz, perda de pacotes USB e estados de Reader simulados. As provas estéreo de laboratório não alteram o formato mono do sampler. |
| Medido no FM-1 Emu | Na comparação da auditoria, 1.540.096 frames estéreo internos idênticos em play e six. No estresse, zero estouros em 6.891 blocos por frequência. Margens mínimas de 17,82% a 60 MHz e 41,59% a 100 MHz, abaixo das metas experimentais de 25% e 45%. Medir o custo antes de acrescentar DSP. |
| Pendente no aparelho | A ficha de `4326d1d` contém 48 casos físicos sem resultado. Faltam, entre outros, escuta, RF, fala real, retorno USB, alimentação e picos de pilha. Cada nova combinação de aparelho, sistema, cabo, taxa e versão exige registro próprio. |
| Proposto | Banco DJ com EQ por lado, RESAMPLE, RETRO, sessão LINK, aplicativo STUDIO, FOLLOW e TRANSFORM. Os testes internos chamados `studio` e o campo `bar.follow` cobrem outras funções. |

## Preparar uma rodada

Escolha uma pergunta e o ID elegível na fila de trabalho. O estado da fila descreve o andamento da tarefa. O resultado de cada ensaio fica na evidência. Registre a referência, a hipótese, o resultado que a refutaria e os limites de vazamento, latência, fase, CPU e RAM aplicáveis. Os valores de [E0](medicoes.md) são propostas de triagem. Anote limites ainda sem decisão. Compare a referência, o recurso desligado, ligado e sob pressão com a mesma cidade, taxa, clock, ganho e duração.

Para o host, na raiz do repositório, selecione apenas os controles pertinentes. Preserve os resultados anteriores antes de repetir `make quick`, que reutiliza `build/quick/`.

```sh
make quick TESTS="creative capture network-native input input-bt input-usb bluetooth usb-playback deck access"
python3 tools/t08.py --self-test
```

O primeiro comando combina testes de código nativo e protótipos de host. O segundo confere o analisador de clock. Para PCM bruto, painel e estresse a 60 e 100 MHz, siga [continuidade do áudio](README.md#continuidade-do-áudio). Para a bancada autorizada, gere o kit com `make device-kit`, extraia `build/mdma-device-kit.zip` em pasta separada e confira `sha256sum -c SHA256SUMS` nela. Trabalhe em uma cópia de `device-template.csv`. A [ficha](../../firmware/tests/device-sheet.py) cobre parte dos ensaios. Registre casos adicionais à parte.

Use backup preservado, cidade descartável, volume baixo e alimentação independente ao retirar o cabo. Desligue monitoração e retransmissão no host. Prepare 440 Hz na síntese, 997 Hz na fonte, silêncio digital, impulsos e música autorizada. Grave os canais separadamente. Interrompa diante de pico, realimentação, aquecimento, risco de perda, gravação imprevista ou falha de recuperação. Nunca corte energia durante escrita ou atualização.

## E2 · INPUT

Use E0 e o [mapa de áudio da beta](audio.md) como referência. Priorize **E1-T09** e **E1-T10**. A fila libera **E2-BT** e **E2-USB** após E1-T09. Comece por LIST → SAMPLE → REC. Use SELECT para CHOP, K1 para Bluetooth já conectado e K2 em OFF. Pressione REC para gravar. Só confirme substituições em cópias descartáveis. Use Rádio como controle e repita em LOOP com o transporte parado e tocando. Faça a rodada USB em separado. Em [Bluetooth](../../firmware/src/mdma_bluetooth_service.h) e [USB](../../firmware/src/mdma_usb.h), o sampler recebe o mesmo frame interpolado do monitor antes do ganho. Preserve uma leitura por receptor e distinga fonte escolhida, fila pronta, silêncio válido e perda de sessão.

1. **T09** — grave um LOOP reconhecível. Confirme a substituição por outro tom. Cancele com OCT− e, em tentativas separadas, esgote a fila ou desconecte na espera, no início, no meio e imediatamente antes de READY. Refaça o original antes de cada tentativa. Confira áudio, revisão, SOLO e transporte. Até a conclusão, só o take antigo pode voltar. Depois de READY, ouça o novo por duas voltas. Reconectar exige novo REC. Compare uma pausa curta com esgotamento total seguido de silêncio e ataque. Registre o primeiro frame, cortes e cliques.
2. **T10** — em Prisma, Classic e Fractal, compare LIST, MAP e MIXER com SAMPLE vazio, WAIT, REC e READY. Registre LCD, ajuda GLO, fala do Reader, foco, valor e destino real de SEL, REC e EDIT. Durante espera ou gravação, EDIT deve retornar à captura sem reiniciar. Confira cancelamento e saída sem revelar dados privados.
3. **T01** — grave com a síntese tocando e repita com ela muda a 44,1 e 48 kHz na fonte Bluetooth. Desconecte após READY e ouça o take sozinho. Compare a frequência e a duração com a referência. Meça o nível residual de 440 Hz em relação ao de 997 Hz. Inverta a polaridade de um canal para evidenciar o possível cancelamento na soma mono.
4. **T02** — repita com USB IN e monitor local mudo e ativo. O take deve permanecer isolado nos dois casos. Antes de reproduzir o take, confira se o áudio USB aparece uma única vez na saída com monitor ativo e desaparece com o monitor mudo. Nos dois casos, o envio direto ao host deve excluir o próprio retorno. Compare SYNTH e MIX, registre taxas reais por direção e guarde a gravação do host.

Se aparecer áudio indevido, localize a primeira soma e restrinja a experiência à fonte que passou. Não use o nome RADIO na saída USB como prova do conteúdo gravado em SAMPLE.

## E3 · DECK

**E3-DECK** requer E2-BT e E2-USB. Comece pelo [balanço nativo](../../firmware/src/mdma_capture.h). Em **T06**, varie K2 de OFF para FM, centro, BT 100 e de volta a OFF. Compare cada lado sozinho, tons independentes, sinais iguais, polaridade invertida e silêncio. Registre pico antes da saturação e na saída, RMS, recortes, degraus entre frames, CPU e atrasos. Varie K2 durante a captura e confirme que o conteúdo escolhido por K1 não muda.

Retire a fonte B (Bluetooth) e repita T09 e T10. Sem Bluetooth, BT 100 silencia FM. Confira o aviso nas três vistas e recupere o som por LIST → SAMPLE → REC → K2 OFF. Compare o PCM em OFF com a referência. A [prova de dois EQs e FX](deck.md) exige medições adicionais em etapas separadas. Preserve MIX e o foco local. Se exceder a margem, mantenha só a transição simples. Pré-escuta independente requer saídas comprovadamente separadas.

## E4 · RESAMPLE e RETRO

**E4-LOCAL** requer E2-BT, E2-USB e E1-FISICO para dimensionar a memória. Pode avançar sem o mixer completo. Prove primeiro SYNTH local sem SAMPLE. Depois experimente MASTER após o volume, antes do monitor USB, excluindo o SAMPLE de destino e suas caudas. Informe a exclusão antes de REC. Grave sucessivamente com um impulso no take antigo. Reprove reaparecimento ou crescimento do impulso. Repita T09 sem sacrificar o banco ativo.

**E4-RETRO** é opcional após E4-LOCAL. Recalcule os [três orçamentos](deck.md#três-orçamentos-de-histórico) com o mapa da imagem testada. A 132 BPM em 4/4, 80.182 frames a 44,1 kHz demandam 160.364 B em PCM16 mono, 20.046 B no formato reduzido de LOOP ou 320.728 B em PCM16 estéreo no host, antes de filas e metadados. Os 45.628 B livres no pool de `25415b9` são uma leitura estática. Meça simultaneamente buffers, proteção da janela, alinhamento, pilhas e reserva por região. Não reutilize os dois bancos nem grave o anel em flash.

**T07** — fixe o contador ao disparar. Em anel vazio ou parcial, sinalize histórico insuficiente se a janela não couber. Após uma e duas voltas, use impulsos numerados para conferir o primeiro e o último frame antes do fade. Teste capacidade menos um frame, exata e mais um, inclusive a 129 e 130 BPM, onde muda a redução. Verifique duração, ordem, erro RMS e qualidade contra referência com a mesma codificação. Exija zero sobrescrita e zero frame faltante ou extra. Sem fase confiável, mostre segundos. Mantenha RETRO desligado por padrão e indique quando ativo. Sem reserva comprovada, adie o histórico local e avalie o host.

## E5 · LINK

**E5-MIDI** pode começar após E0. Teste no host o mapeamento com deltas conhecidos. Para atribuir os eventos ao painel, capture a saída do FM-1 real. **E5-LINK** exige E3-DECK e E5-MIDI. Siga [um encoder, um WAV e um cabo](link.md) primeiro no Mixxx em computador, depois no telefone em modo host. Comece com o firmware existente e uma cidade tocando. O gesto esperado é um giro de K1 que muda somente o ganho remoto e produz uma resposta audível pelo mesmo cabo.

- **T03** — registre o tráfego sem gestos, valide a porta com uma tecla e mapeie cada controle nos dois sentidos. Guarde evento, instante, página e valores local e remoto. MIDI Learn recebe eventos. A emissão de K1 exige registro próprio. Se faltar, preserve T04 e proponha apenas um CC relativo com foco remoto explícito, sem eco nem edição local simultânea.
- **T04** — com um cabo de dados, confirme enumeração, alimentação, MIDI, som estéreo de volta uma vez e gravação simultânea sem recirculação. Registre interfaces, taxas abertas, conversões e buffers. Um hub alimentado constitui outra condição.
- **T05** — após comprovar o gesto, meça marcador físico até mudança audível. Em outra tomada, meça ida e volta por impulso na saída física e entrada independente. Use relógio comum, calibre a interface e preserve valores brutos. Registre pelo menos 100 eventos por condição, perdas, mediana, p95, máximo, resolução e método.
- **T09** — retire o cabo em ensaios distintos durante nota sustentada, captura e sincronismo. Verifique soltura, foco local, continuidade e ausência de pico, REC ou PLAY espontâneo. Refaça com o app suspenso e após reconexão. Registre falta de alimentação separadamente.

**Contrato proposto** — se a prova simples passar, separe CONTROL, STATE, AUDIO e CLOCK. Negocie versão, capacidades comuns, sessão revogável, rota única e um mestre. Uma versão principal incompatível deve manter o controle local. USB IN e LINK por USB compartilham a entrada. A cada conexão, exija estado completo antes de aceitar comandos. Numere as mensagens por sessão. Confirme duplicatas sem reaplicar o delta, peça novo estado em lacunas e descarte IDs expirados. Teste mensagens truncadas, ordem invertida, fila cheia e perda do sinal de vida. Meça o tempo de expiração. Ao perder a sessão, libere notas, descarte pendências e devolva o foco local. Até comprovar interoperabilidade, limite a experiência ao mapeamento ou ao controle local.

## E6 · STUDIO

**E6-STUDIO** requer E5-LINK e rota física estável. Compare duas opções. Na web, use Web Audio, AudioWorklet e Web MIDI em origem segura. No Android, use MIDI e Oboe. Em ambas, teste o mesmo WAV, play, cue, loop, volume por encoder, forma de onda resumida e retorno estéreo. Teste iOS e iPadOS separadamente. Repita T03–T05 e T09 ao perder foco, bloquear tela, receber interrupção, trocar taxa e reconectar. Registre CPU, memória, bateria e perdas. Se a reprodução em segundo plano falhar, restrinja essa plataforma à biblioteca ou edição.

Reabra a sessão com versão, ID e integridade da mídia, taxa e pontos de loop em frames. Simule arquivo ausente, truncado ou trocado por outro de mesmo nome, disco cheio e interrupção antes de confirmar a cópia temporária. Preserve a versão anterior, abra a cidade sem o host e mantenha a pista ausente sinalizada e muda até relocalização confirmada. REC deve permanecer desarmado. Só depois avalie gravação explícita, slices, pitch, stretch e looper, uma pista por vez. Meça processamento contínuo separadamente da edição offline.

## E7 · Clock, FOLLOW e TRANSFORM

**E7-CLOCK** pode começar no host. Rode o autoteste de T08 e a [análise de clock](clock.md) com pulsos conhecidos. Injete uma perda e uma duplicata e confira a separação dos trechos antes de estimar a deriva. O [transporte atual](../../firmware/src/dinghy.c) pode parar o padrão se ficar mais de 500 ms sem pulsos após detectar o mestre externo. Manter o andamento local com indicação de perda e retomada voluntária é uma proposta de Labs.

**E7-SET** requer E3-DECK, E4-LOCAL, E5-LINK, E6-STUDIO, E7-CLOCK e confirmação do músico.

1. **T08** — grave referência e saída no mesmo relógio por 30 minutos a cada andamento de 90, 120, 132 e 160 BPM. Separe interno livre, USB e TRS, um mestre por tomada. Calibre o atraso entre canais. Guarde eventos MIDI e CSV de ataques por índice musical. Use o [analisador](../../tools/t08.py) para conferir atraso inicial, fase, posição, perdas, duplicatas, deriva em ms/min e resíduos. Em outras tomadas, teste Start, Stop, Continue, pausas de 400 e 600 ms, retorno só com pulsos e troca de mestre. Corte primeiro só o clock, depois o cabo em T09. Preserve Stop explícito. Se a fase falhar, mantenha ajuste manual.
2. **FOLLOW** — com o relógio validado, compare sugestões do host a faixas autorizadas com grade e tonalidade anotadas. Inclua síncope, andamento livre e silêncio. Registre confiança, BPM, primeiro tempo, tonalidade, erros e recusas. Ofereça prévia, metade/dobro, ajuste e rejeição. Compare a cidade antes e depois de recusar. Exija confirmação para aplicar.
3. **TRANSFORM** — ouça B, capture um motivo, escolha a cidade em prévia, introduza bateria, corte o grave externo, toque baixo e slices, cruze para FM e remova o celular. Registre áudio, painel, foco e Reader. Confira continuidade do trecho local. Repita desfazendo cada decisão e compare o projeto inicial. Se a retirada parar o padrão, anote o primeiro ataque perdido e repita com mestre interno.

## Decisão e evidência

Registre uma linha por tentativa, ambiente e condição. Use `PASSOU` para critério atendido com evidência, `FALHOU` para divergência observada, `BLOQUEADO` para impedimento identificado e `NAO_TESTADO` para caso ainda sem execução. O valor inicial `UNTESTED` da ficha equivale a `NAO_TESTADO`. Preserve o modelo original.

> Data e responsável · etapa e ID · host, emulador ou aparelho · revisão e SHA-256 · sistema, app, cabo, energia, taxa e clock · rota e gesto · critério · observado e medidas antes/depois · evidência sanitizada · estado e motivo · gravidade · reversão e próximo teste.

- **Carga** — registre p95, p99, pior bloco, margem, atrasos e perdas de eventos. Indique métricas indisponíveis. Exija zero novos atrasos. Reprove qualquer perda de dados ou realimentação. Sob pressão, reduza a atualização visual, suspenda análise opcional e bloqueie novos efeitos pesados com aviso. Preserve transporte, áudio, Reader, Stop, Note Off e cancelamento.
- **Privacidade e licenças** — pareamento local explícito, permissões por função e revogação visível. Não inicie microfone, captura ou envio de projetos automaticamente. Separe controle de atualização, reset, backup, espelho e Reader. Antes de adotar SysEx próprio, verifique a autorização do identificador e os limites de mensagem. Retire credenciais, endereços, nomes e mídia privada dos registros. Confira [GPL-3.0-only e créditos](../licenses.md) e [avisos da plataforma](../../firmware/notices/README.md). Antes de incorporar bibliotecas, codecs ou mídia, registre fonte, versão, licença, compatibilidade, avisos e condições de distribuição.
- **Revisão E8** — a cada rodada, reproduza a falha na referência, repita o caso e rotas vizinhas após a correção e ensaie a volta à versão anterior com cópias dos projetos. Registre o que permanece incerto. P0 ou P1 aberto, prova crítica pendente, recuperação insegura ou limite excedido impedem promover a função. Documente a decisão sobre P2 e P3. Após E7-SET, faça a revisão independente **E8-LABS** por função e registre a decisão sobre RETRO. A promoção exige revisão de documentação, créditos e validação física das rotas afetadas. Não implica publicação.
