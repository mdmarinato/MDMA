# Revisão 2 · dois bancos e continuidade de áudio

[PR 41](https://github.com/mdmarinato/MDMA/pull/41) · [Estado e próxima bancada](README.md) · [Imagem de desenvolvimento](../../firmware/development.sha256)

A v0.9.9 Beta continua sendo a referência pública. O sufixo `0.9.9-rc2` identifica a imagem interna de ensaio da Revisão 2. O empacotador aceita um dígito por componente da versão. Não instalar como atualização pública. Os resultados de [E0–E8](investigacao.md) descrevem a beta anterior.

## O que muda para quem toca

Com um take pronto, pressione REC, confira a confirmação e pressione REC novamente. Enquanto B está pendente, o sampler suspende a reprodução de A. OCT− ou perda da fonte antes da conclusão preserva A. Ao terminar, B assume o lugar de A. Só então a revisão aumenta, SOLO sai e o modo volta a FREE. Uma captura interrompida sem A deixa o sampler vazio. CLEAR continua destrutivo. Os dois bancos são voláteis. SAVE, desligamento e troca de projeto não oferecem arquivo ou desfazer do áudio.

**P0** — [captura](../../firmware/src/mdma_creative.h) escreve no banco inativo e troca ponteiros na interrupção de áudio. Sem alocação dinâmica, cópia integral ou flash no processamento. CHOP mantém PCM16 mono com média de quatro frames. LOOP mantém a compactação e o período variável da beta. A comparação de fidelidade é contra a beta. A gravação local continua tendo resolução diferente do sinal estéreo de origem.

**P1 e P2** — [DECK no host](../../firmware/tests/test-deck.c) testa isolamento antes do ganho, silêncio válido, mudança de sessão, destino USB, saturação, transição e cancelamento. Bluetooth e USB IN como fontes do SAMPLE permanecem pendentes. A rede ainda fornece a captura no aparelho.

**P3 e P4** — [USB](../../firmware/tests/test-usb-playback.c) cobre suspensão e reenumeração no host. [T08](clock.md) mede ataques indexados. LINK completo, gravação física de 30 minutos e FOLLOW ainda dependem de validação.

## Checkpoints do PR 41

| Commit | Mudança | Pool livre |
| --- | --- | ---: |
| `1b0bec6` | Dois bancos, seis blocos de rede, LCD em duas faixas | 7.228 B |
| `95aeddd` | Três faixas de 80 linhas e espelhamento com endereços absolutos | 45.628 B |
| `a2ecca0` | Recorte antecipado de texto e formas, verificação dos buffers no ELF | 45.628 B |

O [registro atual](evidencias/faixas.json) usa `1b0bec6` como referência direta. O nome interno do arquivo permanece igual. Identifique as imagens pelo SHA-256. Para reproduzir o A/B, compile `1b0bec6` em uma pasta separada com `make build` e use o arquivo gerado como primeiro argumento de firmware em compare-audio.mjs. Confira o hash de referência antes de medir.

As 158 capturas do painel coincidiram byte a byte com as de `1b0bec6` em ambas as versões de três faixas. Executar `make panel` com o mesmo EMU_DIR em cada checkout e comparar as pastas de cada hash em build/panel com `diff -qr`.

Os quatro testes play e six em 60 e 100 MHz reproduziram 1.411.072 frames estéreo idênticos. Em 40 segundos por clock, o pior bloco passou de 4.799,42 para 4.795,54 µs a 60 MHz e de 3.406,88 para 3.383,75 µs a 100 MHz. Zero estouros em 13.782 blocos. As margens de 17,36% e 41,69% ficam abaixo das metas experimentais de 25% e 45%. Uma execução por cenário não demonstra ganho sustentado de CPU. Medir também latência de tela no FM-1 com áudio, transporte e espelhamento ativos.

A aplicação ocupa 496.548 B, o pool 298.436 B. Dados, pilhas reservadas e região do primeiro LOOP mantêm os mesmos tamanhos. A tela usa 38.400 B para 240 × 80 pixels RGB565. Cada faixa contém duas transferências DMA e cinco linhas de blocos de espelhamento. O recorte de texto conserva o avanço do cursor, os acentos e a fala. A cópia de uma foto de descanso de até 124 × 124 pixels cabe na área reutilizada.

O [verificador de memória](../../firmware/memory_report.py) exige seção, tamanho e ausência de sobreposição entre oito buffers. Contraprovas com bancos sobrepostos, canvas maior e buffer de áudio na seção incorreta foram rejeitadas. Manter alocação estática. Não reduzir pilhas sem medir os picos físicos. Preservar as filas simultâneas de rede, Bluetooth e USB, os dados de salvamento e ambas as codificações de áudio. Não há necessidade de um alocador dinâmico ou de reduzir as cores.

## Histórico de memória de 1b0bec6

| Região em bytes | Beta | Revisão 2 | Livre na Revisão 2 |
| --- | ---: | ---: | ---: |
| Aplicação | 496.036 | 496.512 | 85.052 |
| Código em RAM e primeiro banco | 23.856 | 23.856 | 720 |
| Dados e BSS | 95.720 | 95.752 | 2.552 |
| Pool | 338.372 | 336.836 | 7.228 |

O [LCD](../../firmware/src/mdma_lcd.c) reutiliza 76.800 B para duas faixas RGB565 de 160 e 80 linhas. A primeira transferência termina antes de reutilizar o espaço. O alinhamento respeita blocos DMA de 40 linhas e blocos de espelhamento de 16. O segundo passe recorta o desenho e evita repetir a leitura de tela. Fundos personalizados permanecem no formato original. Uma paleta de 256 cores foi descartada porque as capturas arquivadas não cobrem todas as combinações possíveis.

Dos 38.400 B liberados, o segundo banco ocupa 20.480 B e a [fila estéreo](../../firmware/src/mdma_network_listen.h) recebe mais 16.384 B. Sobram 1.536 B adicionais. A capacidade passa de quatro para seis blocos HTTP de 2.048 frames. A partida continua em 4.096 frames para HTTP e 2.048 para UDP. A fila maior pode aumentar o atraso durante rajadas. Ao lotar, rejeita o bloco novo inteiro. A rede não garante entrega. O pico das pilhas e o tempo extra de desenho no LCD físico continuam pendentes.

## Evidência de 1b0bec6 e comparação com a beta

Usar [dependências do projeto](../build.md) e os hashes do [FM-1 Emu](evidencias/emulador.json). Em uma pasta de desenvolvimento, obter a imagem pública em `build/base` e conferir seu hash antes de comparar.

```sh
make verify
make quick TESTS="network-native creative access mobile panel"
python3 tools/t08.py --self-test
(cd build/base && sha256sum -c ../../firmware/preview.sha256)
make panel EMU_DIR="$EMU_DIR"
for mhz in 60 100; do
  node firmware/tests/compare-audio.mjs "$EMU_DIR" build/base/mdma-0.9.9.fwsc build/mdma-0.9.9-rc2.fwsc "build/ab-$mhz" baseline "$mhz"
  node firmware/tests/audio-budget.mjs "$EMU_DIR" build/mdma-0.9.9-rc2.fwsc "$mhz" stress
done
```

- Host — captura em 181 andamentos. Codificação conferida byte a byte a 60, 120, 130 e 240 BPM. Aborto após meia captura e um frame antes do fim. Sem evento antigo no take novo. Inserções desde o primeiro frame reproduzido. A fila aceita seis blocos, mantém os dados ao rejeitar o sétimo e coincide com a referência linear em 61.440 frames estéreo. Reader com 27 combinações de página, skin e gesto.
- [Emulador e resultados brutos](evidencias/bancos.json) — PCM bruto idêntico à beta em play e six, 352.768 frames estéreo por cenário em 60 e 100 MHz. Estresse de 40 segundos por frequência, 6.891 blocos por execução, zero estouros. Pior bloco de 4.799,42 µs a 60 MHz e 3.406,88 µs a 100 MHz para um prazo de 5.802,67 µs.
- Painel — 48 capturas LIST, GLOBAL e STAGE idênticas às da beta no emulador. O teste de DMA temporizado, os atalhos e a proteção dos projetos passaram. A duração física do redesenho ainda precisa ser medida.
- Aparelho — sem aprovação física. Em T09, refazer A antes de cada corte. Confirmar A em WAITING, no meio de B e imediatamente antes de READY. Confirmar B completo depois de READY. Conferir SOLO, USER, ausência de pico e retorno do foco. Repetir T10 nas três skins, inclusive sem visão. Medir filas, latência, cortes e tempo de resposta com Rádio, espelhamento, USB, MIDI e mudanças de tela. Não expor projetos ou takes insubstituíveis.
