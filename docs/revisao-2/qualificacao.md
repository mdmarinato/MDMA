# Qualificação de uma imagem do FM-1

Use este roteiro na Revisão 2 para decidir o que uma imagem permite afirmar. Comece pela [fila de trabalho](../../RETOMADA.md#fila-de-trabalho), pela [auditoria de INPUT e DECK](auditoria-native.md) e pelos [controles desta imagem](native-input.md). Os resultados da [beta pública](medicoes.md) e os [dados de 25415b9](evidencias/25415b9.json) servem de referência histórica.

## Escolha da prova

| Pergunta | Primeiro ensaio | Limite da conclusão |
| --- | --- | --- |
| O código preserva o take ao perder a fonte? | Host com sinais distinguíveis, falha na base e reteste na correção | As filas simuladas não medem o receptor |
| O mix interno mudou ou perdeu prazo? | A/B exato e carga a 60 e 100 MHz | O emulador mede esses gestos e clocks |
| O músico recupera o áudio e o foco? | T09 e T10 no FM-1 com Reader, tela e gravação estéreo sincronizados | Vale para o equipamento, a rota e a imagem testados |
| A função pode entrar em Stable? | Regressão, contraprova física, reversão e revisão final por função | Aprovação de engenharia não publica firmware |

## Ambiente e host

Execute os blocos na raiz em uma mesma sessão Bash dedicada. Se um comando falhar, guarde a saída, verifique o código de retorno e suspenda os passos dependentes. Continue as verificações independentes. Para consultar o projeto sem terminal, leia os manifestos e relatórios no repositório e registre a limitação.

Use Linux x86-64, Git, Make, Python 3.12 com Pillow, Node.js 22 ou superior, compilador C com ASan e UBSan, curl, tar, xz e sha256sum. Veja as [dependências fixadas](../build.md#reproduce-the-build). Os testes rápidos e `make check` funcionam sem rede. `make doctor` verifica o ambiente local. `make test` executa a suíte de host sem JieLi ou SDK, mas precisa buscar dependências. As compilações usam GitHub e podem baixar o compilador e o SDK para o cache do MDMA. Registre a procedência se usar `JIELI_TOOLCHAIN` ou `AC79_SDK` locais.

```bash
set -euo pipefail
mkdir -p build
run=$(mktemp -d "$PWD/build/qualificacao.XXXXXXXX")
echo "$run"
git rev-parse HEAD
git status --short --branch
node --version
python3 --version
cc --version
make check
make quick TESTS="creative network-native bluetooth usb-playback input input-bt input-usb deck access advanced exact"
cp build/quick/results.json "$run/foco.json"
make quick TESTS=""
cp -R build/quick "$run/quick"
make doctor
```

Use apenas o recorte necessário na triagem. O segundo `make quick` remove o filtro e substitui o resumo anterior. Confira `exitCodes` e `failed` no JSON e os logs individuais. O caso rápido `exact` injeta uma diferença sintética para testar o comparador. A comparação entre imagens exige o emulador. Anote opções dos sanitizadores e qualquer redução de cobertura. A rodada de `25415b9` usou `ASAN_OPTIONS=detect_leaks=0`.

## Identidade da imagem

No PR 41 a ordem em [build.py](../../firmware/build.py) é `development`, `preview`, `candidate`, `release`. O [manifesto de desenvolvimento](../../firmware/history/development.sha256) identifica a imagem interna e [preview.sha256](../../firmware/history/preview.sha256) identifica a v0.9.9 Beta. O nome `mdma-0.9.9-rc2.fwsc` se repete entre revisões. Compare os bytes pelo SHA-256.

**Referência A.** Antes de reconstruir, preserve fora dos destinos sobrescritos a imagem conhecida, seu manifesto, a memória e as provas que precisar reutilizar. Se faltar A, este exemplo recupera o lado anterior da auditoria `950a121` → `25415b9`. Troque a revisão pela base da correção em exame, com manifesto de desenvolvimento próprio. O exemplo requer o objeto Git local e compila em outra árvore.

```bash
base_rev=950a121
git rev-parse "$base_rev^{commit}" > "$run/base.commit"
mkdir "$run/base"
git archive "$base_rev" | tar -x -C "$run/base"
make -C "$run/base" build
(cd "$run/base/build" && sha256sum -c ../firmware/development.sha256)
read -r hash_a nome_a < "$run/base/firmware/development.sha256"
a="$run/base/build/$nome_a"
```

**Imagem B.** Para reproduzir o checkpoint, use o bloco abaixo. Se a fonte mudou de propósito, execute primeiro `make build`, compare duas compilações independentes e examine o diff, o pacote e a memória. Encaminhe ao responsável pela mudança qualquer atualização de `firmware/development.sha256`. Preserve os manifestos públicos. Não substitua uma referência para fazer uma divergência desaparecer.

```bash
make verify
read -r hash_b nome_b < firmware/development.sha256
b="$PWD/build/$nome_b"
(cd build && sha256sum -c ../firmware/development.sha256 && sha256sum -c SHA256SUMS)
cp build/host.log build/memory.json firmware/development.sha256 "$b" "$run/"
python3 - "$hash_b" <<'PY'
import json, sys
from pathlib import Path
m = json.loads(Path("build/memory.json").read_text())
if m["sha256"] != sys.argv[1]:
    raise SystemExit("memory.json pertence a outra imagem")
for name, row in m["regions"].items():
    print(name, row["bytes"], "B usados,", row["limit"] - row["bytes"], "B livres")
print("Reservas de pilha em bytes", m["stack_reserved"])
PY
```

`make verify` inclui checagem de referências, compilação, confronto com o manifesto e suíte de host. Uma falha pode deixar uma imagem antiga em `build/`. Compare o uso e a folga de cada região com A e os [orçamentos E0](medicoes.md). Consulte os símbolos correspondentes em `build/symbols/<sha256>/`. O pool livre e a reserva de cada pilha são medidas diferentes.

## FM-1 Emu e regressão

Se já houver uma distribuição confiável, exporte `EMU_DIR` com o caminho absoluto da pasta que contém `jit.js` e `fm1_web.wasm`. Para preparar outra máquina com Rust, Cargo e rustup, use a revisão do [FM-1 Emu](https://github.com/joakimeriksson/fm1-emu/tree/59842cab93571ad73a763165e5e730c0c946f928) usada no CI.

```bash
git clone --no-checkout https://github.com/joakimeriksson/fm1-emu.git "$run/emu"
git -C "$run/emu" checkout --detach 59842cab93571ad73a763165e5e730c0c946f928
rustup target add wasm32-unknown-unknown
bash "$run/emu/web/build.sh"
export EMU_DIR="$run/emu/web/dist"
```

Registre os dois hashes reais. O WASM pode variar entre compilações. Rode A e B com o mesmo par de arquivos. Para uma nova compilação com host e emulação completos, use `make emulator` em lugar de `make verify` seguido de `make bench`. O comando `make bench` usa o pacote já verificado e ignora edições posteriores nas fontes.

```bash
sha256sum "$EMU_DIR/jit.js" "$EMU_DIR/fm1_web.wasm" | tee "$run/emulador.sha256"
make bench
make report | tee "$run/tempos.md"
cp -R build/bench "$run/bench"
make panel
cp -R "build/panel/$hash_b" "$run/painel"
```

Verifique o hash e todas as tarefas em `build/bench/results.json`. Na falha, conserve também o log da tarefa em `build/bench/`. Compare as mesmas capturas de A e B e revise cada alteração esperada em LIST, MAP e MIXER nas três skins. Capture à parte as rotas ausentes em `make panel`.

**A/B exato.** Confirme os dois hashes antes de cada comparação. Hashes iguais testam repetibilidade. O trecho abaixo compara o PCM interno e mede também a carga de seis faixas em cada imagem.

```bash
printf '%s  %s\n' "$hash_a" "$a" "$hash_b" "$b" | sha256sum -c -
for mhz in 60 100
do
  node firmware/tests/compare-audio.mjs "$EMU_DIR" "$a" "$b" "$run/ab-$mhz" exact "$mhz" \
    2>&1 | tee "$run/exact-$mhz.log"
  node firmware/tests/audio-budget.mjs "$EMU_DIR" "$a" "$mhz" stress > "$run/stress-A-$mhz.log"
  node firmware/tests/audio-budget.mjs "$EMU_DIR" "$b" "$mhz" stress > "$run/stress-B-$mhz.log"
done
```

- **PCM preservado** exige saída 0 e `identical=true` em `play` e `six` nos dois clocks. O [comparador](../../firmware/tests/compare-audio.mjs) inclui os gestos desde PLAY, antes de igualar RMS ou gravar os WAVs. Na divergência guarde o primeiro frame, canal, valores, pico, DC e clipping. Se a mudança sonora era intencional, avalie-a separadamente com critérios prévios. O modo `baseline` é informativo.
- **Carga** exige zero atrasos inclusive em edição. Anote carga, duração, blocos, `maxUs`, `budgetUs`, margem, `editing` e `overruns`. O [executor](../../firmware/tests/run.py) exige pelo menos 10% a 60 MHz e 20% a 100 MHz, sem arredondar os tempos. Os alvos de 25% e 45% em `stress` são experimentais. Declare quando ficarem abaixo da meta mesmo com saída 0. Só informe p95 ou p99 com distribuição medida.

## Kit e ficha de 48 casos

`make device-kit` executa `verify` novamente. Execute em série e preserve os logs anteriores. O bloco abaixo verifica o pacote extraído contra o manifesto da branch, confere o relatório e cria uma cópia de trabalho sem tocar no [modelo](../../firmware/tests/device-sheet.py). O arquivo `SHA256SUMS` do kit cobre o firmware. Guarde também o digest do ZIP para detectar alteração em trânsito.

```bash
make device-kit
cp build/mdma-device-kit.zip "$run/"
(cd "$run" && sha256sum mdma-device-kit.zip > kit.sha256)
python3 -m zipfile -e "$run/mdma-device-kit.zip" "$run/kit"
(cd "$run/kit" && sha256sum -c SHA256SUMS)
python3 - "$run/kit" <<'PY'
from collections import Counter
from pathlib import Path
import csv, hashlib, json, sys
kit = Path(sys.argv[1])
digest, name = Path("firmware/development.sha256").read_text().split()
if hashlib.sha256((kit / name).read_bytes()).hexdigest() != digest:
    raise SystemExit("Imagem divergente")
if json.loads((kit / "memory.json").read_text())["sha256"] != digest:
    raise SystemExit("Relatório de outra imagem")
with (kit / "device-template.csv").open(newline="") as f:
    rows = list(csv.DictReader(f))
expected = dict(T09=7, T10=21, RF=4, INPUT=4, RECOVERY=4, DECK=4, USB=2, BT=1, SOUND=1)
if len(rows) != 48 or Counter(r["case"] for r in rows) != expected:
    raise SystemExit("Rever a cobertura da ficha")
for r in rows:
    if r["sha256"] != digest or r["result"] != "UNTESTED":
        raise SystemExit("Ficha de outra imagem ou já preenchida")
    r["result"] = "NAO_TESTADO"
with (kit.parent / "resultados.csv").open("x", newline="") as f:
    out = csv.DictWriter(f, fieldnames=list(rows[0]))
    out.writeheader()
    out.writerows(rows)
print(digest, len(rows), "casos preparados")
PY
```

Crie uma nova cópia por aparelho, transporte e repetição. Identifique cada linha por número, `case`, `setup` e `gesture`. O código sozinho se repete. Preencha `device`, `clock`, `source and cable`, `observed`, `recording` e `result`. Associe data, operador, sistema, cliente, taxa negociada, alimentação, BPM, skin e posição do transporte. Mantenha os arquivos pessoais fora do Git.

## Bancada física

**Antes de tocar**, valide o backup em cópia descartável e confira a revisão do FM-1 e a identidade da imagem instalada. O kit atual é interno. Obtenha autorização específica para instalar firmware. Use alimentação independente, volume baixo, sons próprios distintos A e B e gravador estéreo externo. Desative o retorno da DAW. SAMPLE é volátil e SAVE não arquiva o take. Pare imediatamente diante de realimentação, pico perigoso, travamento ou alteração inesperada de projeto. Preserve a evidência antes de retomar.

| Ordem e linhas da ficha | Procedimento e critério |
| --- | --- |
| T09 · 7 | Refaça LOOP A antes de cada tentativa com inserts ligados. Arme B e confirme a troca. Em WAITING, início e meio de RECORDING, teste OCT− e perda da fonte até esgotar a fila em tentativas separadas. A deve voltar íntegro, sem B parcial nem mudança de revisão. Confira groove e SOLO. Após LOOP READY, retire a fonte e ouça B sozinho por duas emendas. |
| T10 · 21 | Com SAMPLE vazio, use W e depois SEL ou REC em tentativas distintas nas vistas LIST, MAP e MIXER de Classic, Prisma e Fractal. São 18 casos. Compare LCD, Help, fala do [Reader real](../leitor-pt-BR.md), destino, foco e saída. Nas três linhas restantes confira WAIT e REC e volte por EDIT sem reiniciar a captura. |
| RF · 4 | Com groove ativo, separe Wi-Fi e Bluetooth. Compare pausa curta com reposição a tempo e esgotamento completo. Retome com silêncio digital seguido de ataque conhecido. Grave L/R e meça primeiro ataque, latência, cortes e cliques. Após esgotamento nenhum fragmento do tom antigo deve reaparecer. |
| INPUT e RECOVERY · 8 | Cruze Bluetooth e USB com CHOP e LOOP. Selecione a fonte em K1, K2 OFF e síntese audível. Desconecte após READY e confira a soma mono isolada. Depois interrompa B no meio e reconecte. A deve continuar disponível até nova gravação explícita concluída. |
| USB e BT · 3 | Grave USB com monitor a zero. Em outro ensaio perca um pacote durante a substituição. Em Bluetooth interrompa, reconecte, cancele e rearme. Sem regravação automática, retorno duplicado ou take parcial. |
| DECK e SOUND · 5 | Varra K2 de OFF a FM, centro, BT e de volta. Confira extremos, ganho, picos e cliques. Sem receptor em BT 100, confira o aviso visual e falado em cada vista e recupere o som em LIST → SAMPLE → REC → K2 OFF. Em SAMPLE vazio confira controles de SOUND e Help. |

### Lacunas fora das 48 linhas

Registre cada variação em anexo com o mesmo hash. Repita com transporte parado e ativo quando aplicável. Sem evidência do estado pretendido, como WAITING ou perda de um único pacote, registre a limitação. Não aprove pelo silêncio, pela revisão do banco ou pela ausência de falha aparente.

- **T09 e T10** — Corte B imediatamente antes de READY e teste A em USER e SOLO. Interrompa separadamente nota sustentada e clock nas portas compatíveis, com e sem STOP. Confira caudas, Note Off, foco e retomada local. Repita o Reader sem visão, com take válido, cancelamento, três skins e campos privados fictícios. Verifique espelhamento, fala residual e segredos. Consulte a [matriz de uso](matriz-ux.md).
- **E1-FISICO** — Compare partida fria, reinício e retorno do repouso com e sem USB. Verifique áudio inicial, botões, encoders, LEDs e LCD. Teste MIDI Learn, notas e desconexão em USB, BLE e TRS, uma porta por vez. Na sessão prolongada, fixe a duração antes do ensaio, alterne cidades e telas, reconecte Wi-Fi e Rádio e repita com seis faixas e FX. Anote tempo decorrido, alimentação, aquecimento, falhas, atraso de comandos, blocos perdidos e estado final. Preserve o último gesto e a tela sanitizada se houver reinício inesperado.
- **T01, T02 e T06** — Repita Bluetooth a 44,1 e 48 kHz onde suportado. Meça velocidade e vazamento. Use Rádio como controle, USB com e sem monitor e gravação no host. Confira os envios MIX, SYNTH, RADIO e SILENT. Teste extremos e centro sob FX com sinais em fase, opostos e silêncio. Identifique partes ainda experimentais ou indisponíveis.
- **Pilha e latência** — Meça a marca máxima de uso de cada pilha no aparelho com instrumentação validada, respeitando as áreas vivas. Registre método, hash instrumentado, limite, pico e folga em bytes. Combine captura, rádio, USB, MIDI, espelhamento e trocas de tela conforme as rotas suportadas. Meça pior bloco, perdas, gesto até som, LCD e início da fala. Sem sonda, o pico físico fica pendente.
- **Projetos e reversão** — Em cópias, teste migração, SAVE cancelado e confirmado, reinício, restauração e retorno à versão anterior. Simule falhas de escrita em flash virtual. Preserve originais e confira cidades vizinhas. Confira [backup](../backup.md) e o [roteiro de hardware](../hardware.md) para a versão correspondente.
- **Demais protocolos** — Para LINK, separe T03 MIDI, T04 USB bidirecional e T05 gesto–som e ida e volta, com pelo menos 100 eventos por condição, mediana, p95 e máximo. Para RETRO, T07 requer conferir os limites do anel com impulsos. Para [T08](clock.md), grave referência e instrumento por 30 minutos por condição e meça atraso, deriva em ms/min, pausa e retomada. `python3 tools/t08.py --self-test` só valida o analisador.

## Parecer por função

Registre um estado por tentativa e ambiente. Use `PASSOU` quando o critério for observado e documentado, `FALHOU` quando o resultado contrariar o esperado, `BLOQUEADO` quando faltar uma condição necessária e `NAO_TESTADO` para o que ainda não foi executado. Indique a condição de desbloqueio. Preserve o resultado anterior quando repetir. Uma nova imagem exige novo vínculo com o hash e reteste das rotas afetadas e vizinhas.

**[Labs](labs.md)** mantém a experiência isolada e desativável, com hipótese e limite de encerramento. INPUT e DECK presentes na imagem interna continuam sujeitos à qualificação. A 1.0 pode avançar com experimentos isolados fora da candidata. **Stable** exige comparação com E0, função ligada e desligada, orçamentos acordados atendidos, regressão física das rotas afetadas, projetos recuperáveis, reversão ensaiada, documentação, licenças e créditos revisados. Confronte a hipótese e o diff com a revisão E8 antes da decisão R3 do [plano](../mdma-revisao-2.md).

Recuse a promoção com P0 aberto (risco físico ou aos dados), P1 aberto (falha funcional importante), teste crítico pendente ou orçamento excedido. Registre decisão explícita para P2 (uso ou consistência) e P3 (acabamento). Informe o que foi realmente medido, a prova sanitizada, os riscos restantes e a próxima contraprova. O ciclo de auditoria cuida do registro e do Git.
