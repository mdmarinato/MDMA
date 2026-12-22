# Entre Frequências · plano de retomada

[RETOMADA · fila atual, skills e próxima rodada](../../RETOMADA.md) · `make resume`

**Última entrega** — [INPUT e DECK · 25415b9](auditoria-native.md) · [bancos, fila e testes](bancos.md). [Investigação da beta](investigacao.md) · [Prompt de retomada](retomar.md).

**Objetivo musical** — capturar um compasso do celular, tocar por cima, retirar a fonte externa e continuar com o trecho local. A primeira incerteza é se o trecho gravado contém só a fonte escolhida.

## Abrir em outra sessão

Em uma pasta nova, use os comandos abaixo. Se já houver checkout, confira o estado local antes de trocar de branch e preserve o trabalho em andamento.

```sh
git clone --branch feature/mdma-revisao-2 https://github.com/mdmarinato/MDMA.git MDMA-revisao-2
cd MDMA-revisao-2
git status -sb
git log --oneline 631b4bc4e947cc3ea88745d1c241439ee144cd0a..HEAD
git diff --name-status 631b4bc4e947cc3ea88745d1c241439ee144cd0a HEAD
sha256sum docs/revisao-2/original.md.txt
```

- O mantenedor escolheu explicitamente a [v0.9.9 Beta](https://github.com/mdmarinato/MDMA/tree/v0.9.9) após a criação inicial sobre v0.8.5. A branch avançou até a beta sem commit de merge. A referência de firmware é [preview.sha256](../../firmware/history/preview.sha256).
- [Original](original.md.txt) — preserve os bytes de “MDMA — Entre Frequências · Revisão 2.md”. SHA-256 `78c80d433ea3b7efac2971efbf3ae79396954aecb69857f8c0c5eabe1f925658`. O commit `ea3890a` contém o arquivo com a extensão original. A cópia textual evita que o verificador interprete o endereço privado de exportação.
- [Edição de leitura](../mdma-revisao-2.md) — inicialmente somente a linha 3 mudou; após a retirada da Release 0.9.9, os links de referência da edição de leitura passaram a apontar para a tag e o digest histórico. O original continua intacto. Leia §§1–6 para produto, §§7–8 para etapas e testes, §11 para contratos. Os prompts dos §§9 e 12 são material para uso futuro. A investigação original ficou preservada. A imagem de desenvolvimento tem manifesto próprio.

## Escopo original da investigação

Em [capture_render](../../firmware/src/mdma_capture.h), o caminho de isolamento chama `mdma_network_mix` e `mdma_bt_mix` sobre o mesmo buffer. O rótulo RADIO sozinho não comprova isolamento de Bluetooth no SAMPLE. Verificar quais fontes podem estar ativas juntas e onde o sampler lê os dados antes de propor outro buffer.

1. **E0** — rastrear Rádio, Bluetooth, USB IN e síntese até SAMPLE, USB OUT e DAC. Para cada ligação, registrar símbolo, produtor, consumidor, taxa, canais, formato, ganho, ordem, contexto de execução e vida útil. Marcar filas que perderiam dados com uma segunda leitura.
2. Separar evidência do código, emulador e FM-1 físico. Registrar lacunas e propor limites para pior bloco, p95, p99, atrasos, RAM simultânea, pilha e latência. Consultar [build](../build.md), [qualificação](../qualification.md) e [hardware](../hardware.md). Reproduzir a referência somente dentro do escopo autorizado.
3. **Primeiro teste futuro de INPUT** — tocar tons distintos no celular e no sintetizador, monitorar ambos e inspecionar o take local após desconectar. Repetir nas duas taxas de T01. Anotar vazamento e variação de velocidade. Se o take incluir síntese, localizar a primeira soma antes de avançar para USB.

## Quadro de trabalho

O quadro descreve critérios para avançar. A cobertura de investigação está no [relatório](investigacao.md). T01–T10 remetem ao §8. A distribuição abaixo é uma sugestão de execução.

| Etapa | Depende de | Evidência para decidir |
| --- | --- | --- |
| E0 · referência | autorização da rodada | Mapa de áudio, identidade da imagem, limites e matriz por ambiente |
| E1 · Stable | E0 | Regressão da beta nas três skins, Reader, projetos e recuperação. T09 e T10 sem falha crítica |
| E2 · INPUT | E0 | Bluetooth isolado em T01. Depois USB com e sem monitor em T02, sem retorno duplicado |
| E3 · DECK | E2 | A interno e B externo. T06 nos extremos e centro, sem pico perigoso. Desligado reproduz a referência |
| E4 · RESAMPLE | E2 e RAM medida | Recaptura local antes de RETRO. T07 na volta do anel e T09 durante captura. Adiar histórico se faltar reserva |
| E5 · LINK | Prova MIDI após E0, integração após E2 e E3 | T03–T05 e T09 por dispositivo. Separar gesto–som de ida e volta. Recuperar controle local ao perder o cabo |
| E6 · STUDIO | E5 e rota física estável | Validar player, biblioteca, gravação e looper em incrementos. Medir latência e reconexão em cada plataforma |
| E7 · TRANSFORM | E3–E6 e confirmação do músico | T08 por 30 minutos. Medir deriva, pausa e retomada. Validar retorno ao relógio local |
| E8 · revisão independente | Fim de cada rodada | Reproduzir falhas, conferir correções e registrar decisão, riscos e reversão |

Manter expansões em Labs, isoladas e desativáveis. Para cada experimento, usar R0 para comparar a hipótese com a alternativa mais simples, R1 para carga e R2 para dados e acessibilidade. Usar R3 ao avaliar promoção para Stable. Registrar ambientes sem evidência como “não testado”.

## Como encerrar e retomar

Acrescente uma entrada por rodada ao final deste arquivo. Atualize o estado no topo e em [RETOMADA](../../RETOMADA.md). Registre a referência testada e links relativos para evidências sem dados pessoais ou credenciais.

> Data e etapa · escopo autorizado · commit e hash da imagem · ambiente · hipótese e limite · passos · esperado e observado · evidências · decisão e reversão · pendências · próxima ação.

**Mensagem pronta para outra sessão**

> Na branch feature/mdma-revisao-2, leia RETOMADA.md e docs/revisao-2/README.md. Confira o histórico desde a beta e o último registro. Resuma o que está comprovado e proponha uma única próxima ação dentro do pedido atual. Preserve o original e as alterações locais.

## Registro

- Preparação documental sobre `631b4bc` — original arquivado, proposta navegável e plano consolidados. O [plano preliminar](historico-preliminar.md) foi arquivado como histórico. As orientações preliminares anteriores foram substituídas pelo roteiro do documento recebido. Nenhum teste funcional das expansões. A investigação foi autorizada na rodada seguinte.
- Investigação E0–E8 a partir de `206e8b9` — escopo de leitura e testes sem mudança de código. [Resultados](investigacao.md), [medições reproduzíveis](medicoes.md) e [auditoria independente](auditoria.md). Priorizar 09a, 09b e 10a. Aguardam decisão a recuperação do take e os limites de carga. Nenhuma expansão liberada.
- Revisão sobre `e397300` — [T09 e estado musical](investigacao.md#t09--preservar-o-estado-musical). Separar transporte ativo de SOLO. Decidir a política de take único após 09a, 09b e 10a. Sem validação física nova.
- PR 41 — [bancos e medições](bancos.md). Próxima bancada T09 e T10 no FM-1. Validar a rede antes de ativar novas fontes.
- Checkpoints `95aeddd` e `a2ecca0` — [três faixas e alocação estática](bancos.md#checkpoints-do-pr-41). Salvar cada avanço validado em um commit no PR 41 e atualizar o registro com resultado, limite e próximo teste.

## Continuidade do áudio

[Skill de engenharia em tempo real](../../.agents/skills/fm1-realtime/SKILL.md) · [Medições](evidencias/retomada-audio.json) · [PR 41](https://github.com/mdmarinato/MDMA/pull/41)

Para retomar, use o pedido abaixo.

> Use $fm1-realtime no MDMA. Escolha a falha de maior impacto musical ainda sem cobertura. Reproduza antes de corrigir, obtenha uma revisão independente, compare com a imagem anterior e publique os checkpoints no PR 41. Diferencie testes no host, FM-1 Emu e aparelho.

| Checkpoint | Resultado |
| --- | --- |
| `b4cd238` e `336ac1e` | Skill e critérios de performance de DJ. |
| `3815f13` | Wi-Fi e Bluetooth deixam de tocar um frame antigo ao retomar depois de faltar áudio. O descarte acontece apenas quando o mixer em execução precisa de dois frames para interpolar e recebe menos. |
| `d905d74` | Testes de reposição entre chamadas preservam a última amostra válida e a fase em UDP e Bluetooth. |
| `3961513` | Comparação exata de PCM. Uma diferença injetada no índice 15 foi detectada no frame 7, canal direito, com saída 1. O modo baseline continua informativo. |

**Host.** A regressão original foi reproduzida com sinais distinguíveis em HTTP e Bluetooth. A retomada real, a espera inicial e a reposição a tempo são casos distintos. Cobertura de Bluetooth a 44,1 e 48 kHz. Repetir com `make quick TESTS="network-native bluetooth creative access usb-playback"`.

**Emulador.** Com a imagem de `904d6bc` preservada em build/pre-skill, execute os comandos abaixo após `make verify`. Use os hashes das medições para distinguir os arquivos. Os quatro cenários play e six reproduziram 1.411.072 frames estéreo idênticos. Nenhum prazo perdido nos 13.782 blocos de estresse. Sem alteração nas margens de CPU ou na RAM. A aplicação cresceu quatro bytes. Estes cenários verificam o DSP interno e não exercitam o enlace físico.

```sh
for mhz in 60 100; do
  node firmware/tests/compare-audio.mjs "$EMU_DIR" build/pre-skill/mdma-0.9.9-rc2.fwsc build/mdma-0.9.9-rc2.fwsc "build/exact$mhz" exact "$mhz"
  node firmware/tests/audio-budget.mjs "$EMU_DIR" build/mdma-0.9.9-rc2.fwsc "$mhz" stress
done
```

**Próxima bancada.** Em volume baixo, transmitir um tom, interromper a fonte até a fila esvaziar e retomar com silêncio digital seguido de um ataque conhecido. Gravar os dois canais e conferir o primeiro frame, o atraso e a presença de cliques. Repetir com pausa curta sem esvaziamento e com groove ativo. Medir Wi-Fi e Bluetooth separadamente. A correção não recupera pacotes perdidos nem elimina o intervalo sem dados.

### PLAY and lane transitions · 67f3ebb

The previous exact audit skipped the first 84 blocks per key. A one-sample change at right frame 7 after PLAY passed on 1514de5. Run `make quick TESTS=exact` to reproduce the new checks for PLAY, the last lane, identical output and the historical baseline window. Exact frame zero now starts at PLAY after boot. The original 2,756 blocks after the gestures remain covered.

Same-image repeatability on FM-1 Emu with the verified development image `a40333f6146348cc89e78d69f5fb5fde914c8eaa376a2611373a98a3e8808e22` at each of 60 and 100 MHz produced 363,520 identical stereo frames for play and 406,528 for six. Total 1,540,096. The live regression at 100 MHz recorded 1,380 blocks, zero overruns and a worst block of 3,402.17 µs. All 21 quick tests and make check passed. Only host tools changed.

Next, run T09 with disposable takes and T10 with Reader on hardware before promoting Stable. Keep INPUT in Labs until the isolated take can be replayed with the phone disconnected.

### Take recovery and device kit · 0190b2e

Use `make device-kit` on the PR branch. Copy the resulting `build/mdma-device-kit.zip` to a separate folder. Check SHA256SUMS before using the internal FM-1 image. Save results in a copy of device-template.csv. The 29 rows start untested. Use disposable material, independent power, low monitor gain and separate stereo recording. Stop on feedback or unexpected project changes. Do not install this image as a public update.

- **Sampler on device firmware.** On 69cdd14, starving the network after 15 frames of a replacement block could leave 241 frames silent (5.46 ms at 44.1 kHz). The mixer now resumes the old take at the first missing frame. Idle playback also avoids repeated writes to phase and priming state. Host T09 matched three full 44,100-frame stereo cycles with Radio muted, including cancellation before the downbeat, explicit disconnection and natural starvation. Check audible recovery with real inserts and active Radio separately.
- **Labs only.** 3f09f55 ramps DECK over 64 frames. In the opposite-polarity test the maximum change fell from 64,000 to 1,000 sample units per frame. 95352aa tests isolated BT and USB snapshots after conversion, two replay cycles after disconnection and 1,542 interrupted replacements. These short synthetic banks hold 5,120 stereo frames each. The device sampler still records network audio. The hardware sheet excludes the host prototypes.
- **Reproduce.** Run `make quick TESTS="creative network-native deck input capture exact"`. Save the verified image from 69cdd14 before rebuilding. Run the exact comparisons above using that file as reference. 8ebe9ad checks both measured channels for finite energy and rejects short measured blocks. Startup remains outside this check.

| FM-1 Emu, 40 s stress | Worst block | Margin | Experimental goal | Overruns | Exact play + six |
| --- | ---: | ---: | ---: | ---: | ---: |
| 60 MHz | 4,809.88 µs | 17.11% | 25% | 0 / 6,891 | 770,048 identical frames |
| 100 MHz | 3,383.79 µs | 41.69% | 45% | 0 / 6,891 | 770,048 identical frames |

The candidate SHA-256 is `a7524bbe4828c170ec2bd59a9030174c647db9351e8154f042d36fb1e1a61ccb`. Application and RAM sizes stayed unchanged. The previous 60 MHz peak was 4,795.54 µs. Neither margin reached its goal. Profile dense FX at 60 MHz before changing DSP. The emulated internal mix does not test network recovery, RF latency or stack peaks.

### Receiver integration · a60b772

Run `make quick TESTS="creative input-bt input-usb input deck bluetooth usb-playback"`. The two extra host builds turn on one experimental callback each. Default builds omit both. The development image remains byte-identical to 0190b2e.

- **Bluetooth** — 71534c4 exposes interpolated stereo before the receiver's half gain. The fixture drives 44.1 and 48 kHz, counter wrap, synth and USB monitor isolation, DECK return and a short final buffer. One read head serves monitoring and capture.
- **USB** — 4a0b8af sends EP4 playback frames to the experiment before monitor and master gain. Startup buffering, digital silence, suspension, re-enumeration, link loss and starvation have separate controls. USB monitoring remains outside the host send.
- **LOOP** — a60b772 exercises the production mono bar codec with mocked source readiness and controls. Each receiver records 44,100 frames at 240 BPM. Interrupt a replacement after 22,016 frames and verify bank identity, revision and two complete playbacks including the seam fade. The stereo PCM experiment remains separate. No new source selector is available on the device.
- **Timing** — 3daa091 samples the high-water mark after each emulator callback. In the same stress run per clock, the first observations below the 25% and 45% goals were at relative block counts 37 and 39. The worst observations were at 2,624 and 3,972 respectively. These are observation boundaries, not exact ISR timestamps. Peaks and overrun counts matched the previous table.

Historical plan before 25415b9 — invalidate Bluetooth capture when the session changes entirely between mixer callbacks. Require a new arm before accepting replacement data. Measure callback cost, RF recovery and real insert continuity before enabling either source in a device build.

## 25415b9 · INPUT e DECK

A imagem de desenvolvimento já oferece Bluetooth e USB. A [auditoria](auditoria-native.md) registra a proteção contra interrupções e a revisão de uso. Comece por T09 e T10 no aparelho. Preserve a beta.
