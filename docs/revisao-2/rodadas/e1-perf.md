# E1-PERF · medir antes de otimizar

**EM_CURSO.** A bancada anterior passou 23/23 na imagem `cf44cc84bc8a719b61f1dece378ca1b993f9fb586c1789906748740406c80125`, sem atrasos. As medições com SPI temporizado abaixo usam a imagem de E1-USO `1df857300e771981a4ae5eb35d84abc2b94fabb413a910a56b5afda20e8a5df3` e FM-1 Emu `59842cab93571ad73a763165e5e730c0c946f928`. Não confundir o piso da suíte (10%/20%) com a meta experimental (25%/45%).

## Corrigir o ensaio

A configuração `fm1_lcd_timed` só afeta o próximo boot do SoC. Antes, o script de orçamento configurava depois do boot; não era uma medição com SPI temporizado. O novo comando configura e identifica a opção explicitamente. A execução padrão conserva o comportamento antigo para comparações; use `MDMA_LCD_TIMED=1` para ligar o SPI temporizado desde a partida.

```sh
MDMA_LCD_TIMED=1 node --single-threaded firmware/tests/audio-budget.mjs \
  "$EMU_DIR" /caminho/para/a/imagem-verificada.fwsc 100 dry
```

## Resultados

| Cenário | MHz | LCD temporizado? | Pior bloco/tempo | Folga | Atrasos |
| --- | ---: | --- | --- | ---: | ---: |
| City | 60 | Não | 4913 · 4.810,375 µs | 17,10% | 0 |
| Dry/PEAK | 60 | Não | 591 · 3.892,667 µs | 32,92% | 0 |
| Stress | 60 | Não | 2279 · 4.768,667 µs | 17,82% | 0 |
| City | 60 | Sim | 321 · 4.835,042 µs | 16,68% | 0 |
| Dry/PEAK | 60 | Sim | 592 · 3.892,792 µs | 32,91% | 0 |
| Stress | 60 | Sim | 6418 · 4.763,542 µs | 17,91% | 0 |
| City | 100 | Sim | 4214 · 3.435,417 µs | 40,80% | 0 |
| Dry/+AMB | 100 | Sim | 126 · 3.572,375 µs | 38,44% | 0 |
| Stress | 100 | Sim | 3973 · 3.363,125 µs | 42,04% | 0 |

A primeira tentativa City a 60 MHz com LCD temporizado foi rejeitada antes de medir: detentes pendentes de três bancos apareceram no banco seguinte, embora a navegação estivesse correta. A inspeção independente mostrou, por exemplo, 79 em vez de 80 no banco 1 e 89 em vez de 88 no banco 2. Com 800 ms emulados adicionais por banco nesse modo, o guard original de 56 controles passou. A espera está fora da janela medida. A repetição registrou 5.513 blocos. Consulte os [dados da rodada](../evidencias/e1-perf-lcd.json).

**Diagnóstico independente.** A 100 MHz, a janela Dry de bateria+baixo ainda estava em modo econômico (stride 2, sem sala) e +AMB já tinha retornado à qualidade normal (stride 1, sala ligada). Assim, o salto não mede o custo isolado de AMB. Ativar o SPI de LCD muda o alinhamento de entrada e blocos; não usar comparação PCM entre configurações diferentes como prova de regressão. A 60 MHz, os picos City e Stress ocorreram com proteções máximas e sala desligada. Roll estava ativo no Stress, não em City. Sala e roll não explicam os dois picos.

**Próxima prova.** Repetir na candidata exata e medir seções do pior bloco em uma imagem diagnóstica: agenda de eventos, hits/roll, mixer/FX e entrega da saída. Compare o mesmo estado, fase e qualidade com e sem AMB. Antes de aceitar qualquer otimização, repita os piores cenários na imagem normal e compare PCM exato nas mesmas condições. Sem medição física de latência, RF ou pico de pilha.

## RC1: controle pareado do custo de LCD

A imagem `54fce131170905c90286d061f292efaeebadce4c48da145bdf22cc814269ee4a` foi validada contra o manifesto antes de medir. No mesmo emulador, mudamos apenas `MDMA_LCD_TIMED` e reiniciamos a máquina para cada caso. O JavaScript coincide com a rodada anterior; o WASM hospedado desta rodada é diferente (`46a47ec9…eddb`). Não misturar as duas distribuições ou atribuir uma revisão Git ao WASM hospedado. Os hashes completos e as 24 janelas estão na [evidência](../evidencias/e1-perf-rc1-lcd.json).

| Cenário | MHz | Folga mínima sem LCD temporizado | Folga mínima com LCD temporizado | Atrasos nos dois |
| --- | ---: | ---: | ---: | ---: |
| City | 60 | 17,05% | 16,61% | 0 |
| Stress | 60 | 17,71% | 17,71% | 0 |
| Dry, pior janela | 100 | 38,18% | 38,39% | 0 |
| Stress | 100 | 42,10% | 41,98% | 0 |

A validação dos 56 controles de City passou com e sem o custo SPI. As janelas superam os pisos de 10% e 20%, mas as piores ficam abaixo das metas experimentais. Mudar a temporização pode deslocar o pico no tempo; não é prova de ganho de CPU nem de equivalência PCM. Esta rodada não edita o DSP e não mede aparelho ou pilha física. Para isolar bateria de vozes e FX, ainda falta instrumentar um mesmo bloco e confirmar fase e qualidade iguais antes de comparar.

Na [RC2](../../rc/1.0.0-rc2.md), City com LCD a 60 MHz mediu 5.513 blocos, pior observação 4.688, 4.818,708 µs e 16,96% de folga, sem atraso. O perfil exportado pelo WASM agrega instruções e acessos de JIT sem distinguir custo por seção ou bloco; portanto não justifica otimização do DSP. Próxima prova: delimitar as seções no simulador e controlar PCM/fase com a mesma imagem, ou usar diagnóstico separado e não misturar suas medições com as da RC.
