# E0 · identidade, memória e prazos da beta

[Conclusões](investigacao.md) · [Mapa dos buffers](audio.md) · [Protocolo original](../mdma-revisao-2.md) · [Reprodução oficial](../build.md)

## Qual imagem foi examinada

- Tag remota e local `v0.9.9` em `631b4bc4e947cc3ea88745d1c241439ee144cd0a`. A branch começou esta investigação em `206e8b97685135934cdbdfb9a46d4b40fba805f9`. O diff desde a tag continha exclusivamente Markdown e a cópia textual do anexo.
- O pacote publicado à época (Release removida) tinha 612.252 bytes. SHA-256 `73f0a8ca62c257fe4d45bc111c621584ab7d1989ec1dd95abfd8a8b200bbff55`. Comparação histórica com [preview.sha256](../../firmware/history/preview.sha256) e com a compilação da [tag de código-fonte](https://github.com/mdmarinato/MDMA/tree/v0.9.9), não um link de download do pacote. Não usar a RC1 nem os números da imagem anterior `328557…` em [qualification.md](../qualification.md).
- Testes em clones temporários separados da branch, Linux x86-64, Node 24.22.3, GCC 14.2, toolchain JieLi 20260730.1 e SDK `d179b4484759423312073f5fbb232501aa491047`. Dois avisos de inicialização com chaves no receptor Bluetooth externo, em `bt_receiver_page.c:39` e `bt_receiver_reconnect.c:102`.
- O [job oficial](https://github.com/mdmarinato/MDMA/actions/runs/50893774750/job/157096420286) usa FM-1 Emu `59842cab93571ad73a763165e5e730c0c946f928`. Consultei o log desse commit. O download do arquivo de artefatos do CI respondeu 403. A release pública, a compilação local e o log possibilitaram o confronto. O [emulador hospedado](https://joakimeriksson.github.io/fm1-emu/) usado localmente é identificado pelos hashes abaixo, sem inferir versão pela URL.

| Arquivo | SHA-256 local |
| --- | --- |
| fm1_web.wasm | `46a47ec952a75825e5f1aac87e8f9b3a2e30fdfcaa94f15debdd8a130398eddb` |
| jit.js | `0ed468667f668f3c471038ce6ba5cb4ac10bff51cb05b3b459552210e5d531d1` |

## Memória por região

| Região | Usado em B | Capacidade em B | Restante em B |
| --- | ---: | ---: | ---: |
| Aplicação | 496.036 | 581.564 | 85.528 |
| Código RAM e loop | 23.856 | 24.576 | 720 |
| Dados e BSS | 95.720 | 98.304 | 2.584 |
| Pool | 338.372 | 344.064 | 5.692 |

O ELF local, via `readelf -sW build/symbols/*/dinghy.elf`, mostra `isolated` 2.048 B, `samples` e `btr_pcm` 32.768 B cada, `clip_store` 20.480 B e `screen_queue` 24.576 B. São objetos já ligados. Não somar novamente nem trocar regiões sem conferir o linker. Uma cópia estéreo de 256 frames em int32 consumiria mais 2.048 B e deixaria 536 B se alocada em BSS. Priorizar uma visão do bloco com validade limitada à chamada.

Os símbolos `_ustack_lo/top` delimitam 0x01c74100–0x01c7a000 (24.320 B) e `_sstack_lo/top` delimitam 0x01c7a100–0x01c7c000 (7.936 B). São intervalos entre símbolos. O pico efetivo de pilha, o uso dinâmico de heap e o consumo do aplicativo externo permanecem desconhecidos. Medir marca máxima em condições de captura, display, reconexão, notas e tráfego simultâneos antes de reservar memória.

## Distribuição local no FM-1 Emu

Sonda externa em memória, lançada por Node via entrada padrão. Usou o contador existente de [dinghy.patch](../../firmware/patches/dinghy.patch) e o princípio de [audio-budget.mjs](../../firmware/tests/audio-budget.mjs). Nenhuma alteração no arquivo de firmware. Em cada janela, zero atrasos, zero pedidos curtos e zero blocos descartados por multiplicidade. Tempos de serviço da interrupção em microssegundos simulados. A duração real do processo no computador não entra no cálculo.

| MHz | Estado | Blocos | p50 | p95 | p99 | Máximo |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 60 | Repouso | 1.378 | 173,42 | 177,50 | 177,67 | 177,67 |
| 60 | PLAY | 1.378 | 1.837,50 | 1.946,21 | 1.988,67 | 2.435,92 |
| 60 | PLAY + quatro teclas de camada | 1.379 | 3.328,25 | 3.735,17 | 3.831,17 | 3.869,00 |
| 100 | Repouso | 1.379 | 97,67 | 100,08 | 100,17 | 100,21 |
| 100 | PLAY | 1.378 | 1.775,33 | 1.929,92 | 2.691,29 | 3.162,79 |
| 100 | PLAY + quatro teclas de camada | 1.379 | 3.011,96 | 3.275,50 | 3.306,58 | 3.326,00 |

Para reproduzir, iniciar uma instância limpa por clock, boot do FWSC, JIT (1,16), ahead 1024 e LCD temporizado. Cada pedido usa `fm1_render(128,50000000)`. Aquecer por 2.068 pedidos. Localizar a única assinatura ativa `0b111da942a711f7` com contador positivo em +12. Medir 2.757 pedidos por estado, na ordem acima. Entre estados, acionar primeiro a tecla 12, depois a sequência 29, 31, 34, 36, sempre com 42 pedidos pressionada e 42 solta. Conferir silêncio em repouso e pico não nulo em PLAY. Antes de cada pedido, ler o contador e zerar apenas o máximo de telemetria em +8 na instância emulada. Ler novamente a memória WASM após cada render, pois uma visão antiga foi invalidada na primeira tentativa, descartada. Quando o contador avançar exatamente uma unidade, dividir o máximo por 24. Conferir a variação de atrasos em +16 e ordenar amostras por janela. Usar o posto inteiro superior de q × N. As janelas excluem os gestos de mudança. Não inferir percentis de City ou de rádio a partir delas.

## Referência oficial para confronto

Log de `gh run view 50893774750 --log`, etapa Audio and migration. O CI reportou 23/23, 63.422 blocos e zero atrasos. A tabela preserva os picos em µs e a margem mínima de cada cenário.

| Workload | 60 MHz peak | Margin | Blocks | 100 MHz peak | Margin | Blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dry | 3,890.54 µs | 32.95% | 6,206 | 3,579.38 µs | 38.31% | 6,208 |
| EQ | 3,994.50 µs | 31.16% | 6,206 | 3,538.21 µs | 39.02% | 6,208 |
| Roll | 4,249.71 µs | 26.76% | 1,379 | 2,970.00 µs | 48.82% | 1,378 |
| Stress | 4,804.38 µs | 17.20% | 6,891 | 3,382.92 µs | 41.70% | 6,891 |
| Lab | 4,653.08 µs | 19.81% | 2,068 | 3,095.08 µs | 46.66% | 2,067 |
| Studio | 4,838.00 µs | 16.62% | 2,067 | 3,173.25 µs | 45.31% | 2,068 |
| City 16 | 4,842.96 µs | 16.54% | 5,512 | 3,441.08 µs | 40.70% | 5,513 |
| Live | 4,302.88 µs | 25.85% | 1,380 | 3,401.04 µs | 41.39% | 1,380 |

## Limites sugeridos para aprovação pelo mantenedor

- **Tempo** — o teste usa 256 × 544 / 24 = 5.802,67 µs. Usar a mesma convenção do contador. Proponho zero atrasos inclusive nas edições e pelo menos 15% de margem no pior cenário dos dois clocks. Isso dá teto de 4.932,27 µs. Em City 16 a 60 MHz restam apenas 89,31 µs até esse teto. Repetir três vezes sob a mesma carga e examinar p95 e p99 se subirem mais de 5% sobre a respectiva referência. Esses limites são propostas de triagem.
- **RAM** — como primeira restrição de projeto, preservar pelo menos metade da folga de cada região SRAM, arredondada para cima. Isso admite acréscimos de até 360, 1.292 e 2.846 B respectivamente. Exigir folga medida de pelo menos 25% em cada pilha no pior caso físico. Até essa leitura, evitar novas cópias de bloco em pilha.
- **Gesto e retorno** — para o primeiro ensaio com cabo, propor gesto–som p95 até 20 ms e máximo 40 ms. Para ida e volta, p95 até 30 ms e máximo 60 ms. Orçamentos separados para identificar o custo de uma interação e de duas direções. Registrar pelo menos 100 eventos por condição, compensação da interface à parte. Não aplicar esse alvo ao Bluetooth sem calibração.
- **Acesso** — propor p95 até 100 ms para a mudança visual e até 300 ms para o começo da fala com fila vazia. Repetir com fila ocupada e medir profundidade e perdas. Zero comandos de parada, cancelamento ou Note Off perdidos. A fala deve descrever a ação da tela atual em todos os casos T10.

## Verificações para reproduzir

Em checkout separado da tag, com dependências do [guia de build](../build.md), executar em sequência. Para repetir o ensaio local, preparar EMU_DIR com os dois arquivos identificados acima.

```sh
make doctor
make verify
(cd build && sha256sum -c ../firmware/preview.sha256)
readelf -sW build/symbols/*/dinghy.elf
make bench
make report
make panel
CHROMIUM=/usr/bin/chromium python3 firmware/tests/browser-radio.py
CHROMIUM=/usr/bin/chromium python3 firmware/tests/browser-editor.py
CHROMIUM=/usr/bin/chromium python3 firmware/tests/browser-audio.py "$EMU_DIR" build/mdma-0.9.9.fwsc
```

## Resultados locais de navegador

- **Rádio** — Chromium com fixture local passou pareamento, busca, favoritos, indisponibilidade, parada, PCM estéreo e layout móvel. Sem rádio físico.
- **Editor** — após disponibilizar Firefox no ambiente descartável, Chromium 156.0.8078.79 e Firefox 153.0 passaram os testes com SysEx simulado, migração, WAV, exportação de stems, MIDI e largura móvel.
- **Produção de áudio em navegador** — 1.378 blocos por navegador a 100 MHz simulados. Cada execução deu pico 0,36139 e zero `late`, `short` ou `starved`. A velocidade no host sob carga paralela foi 0,587× em Chromium e 0,064× em Firefox. O p99 por requisição foi 33,3 e 162 ms, com 867 e 2.710 lacunas simuladas, respectivamente. Esses resultados impedem concluir que a reprodução web sustentaria tempo real nesta máquina. São medidas do custo do emulador no navegador. Repetir sem concorrência antes de comparar navegadores. Não extrapolar para o FM-1 ou Oboe.

## Fechamento da execução local

**Reprodução confirmada** — `make doctor`, `make test`, `make verify`, `make bench`, `make report` e `make panel` terminaram com código 0. O checksum publicado passou e `cmp` confirmou igualdade byte a byte entre a compilação e o arquivo da release. Nenhuma modificação rastreada nos clones de teste. Os dois comandos de host compartilharam o destino do log. Seus códigos de saída foram verificados separadamente. Para evitar linhas sobrepostas, não usar esse log combinado como contagem de testes.

- [Resultado bruto do emulador](evidencias/emulador.json) — 23/23 em 321,2 s. Zero atrasos em 31.709 blocos a 60 MHz e 31.713 a 100 MHz. A tabela gerada localmente por `make report` coincidiu linha a linha com a tabela do CI acima. Os [percentis](evidencias/distribuicao.txt) são de um ensaio separado, sem somar as janelas à contagem oficial.
- [Relatório de memória](evidencias/memoria.json) — regiões e símbolos da imagem recompilada. Os limites da seção de orçamentos são propostas, sem aprovação física.
- [Painel](evidencias/painel.txt) — oito linhas de LIST nas três skins, 19 linhas GLO, retorno de ajuda, SAMPLE vazio, VOCAL, FX, persistência, SAVE, cancelamento e proteção de setor alheio no reset simulado. A suíte de host registrou 9.845 quadros de painel e ajuda sem colisão de texto nem extrapolação. Isso não cobre todas as 288 observações propostas em E1, nem a escuta do Reader.
- [Navegadores](evidencias/navegadores.jsonl) — os três testes de navegador acima retornaram 0. Ver a ressalva de velocidade. A confirmação sobre o áudio analógico, os tempos reais do aparelho e as portas físicas continua em aberto.
