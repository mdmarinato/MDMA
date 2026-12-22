# Revisão 2 · captura e recuperação do áudio

[PR 41](https://github.com/mdmarinato/MDMA/pull/41) · 950a121 → 25415b9 · desenvolvimento FM-1_63900001. A beta pública permanece intacta.

SHA-256 da imagem testada
```
7e529a5168a4a4c997fb948fc9fb59c0e19c66bf9ba867854235d2079df5ede6
```

## Falhas reproduzidas e reteste

| Caso | Como reproduzir | Resultado após correção |
| --- | --- | --- |
| Bluetooth | Reiniciar receptor entre blocos, cancelar e rearmar | Host em 44,1 e 48 kHz rejeita continuidade indevida e aceita nova captura explícita |
| USB | Interromper pacotes durante substituição | Host descarta gravação incompleta e mantém banco anterior |
| SOUND | SAMPLE vazio, ENV, mover K1, segurar GLO | LEVEL responde e ajuda descreve os quatro parâmetros de SOUND |
| DECK | Sem receptor, K2 em BT 100, alternar LIST, MAP e MIXER | As três vistas identificam a causa do silêncio. LIST → SAMPLE → REC → K2 OFF recupera o som |
| Reader | Consultar SAMPLE enquanto aguarda ou grava e voltar com EDIT | Host simula WAIT e REC. Mensagens identificam a fase e EDIT retorna à captura |

[Antes](evidencias/summary.png) · [Depois](evidencias/after.png). Na revisão independente das três rotas de interface não surgiu outro ajuste reproduzível. No emulador a 100 MHz o RMS esquerdo em janelas de meio segundo passou de 0,05977 para zero em BT 100 e voltou a 0,06100 em OFF. A fala real ainda requer aparelho.

## Regressão

- 25/25 rápidos e 9.929 quadros de texto sem colisões. Em make panel os 160 quadros anteriores permaneceram idênticos e cinco foram adicionados.
- PCM interno idêntico em play e six a 60 e 100 MHz, 1.540.096 quadros estéreo somados. O teste não mede o receptor físico.
- Stress de 6.891 blocos por frequência sem estouro. Margens mínimas de 17,82% e 41,59%, abaixo das metas de 25% e 45%. Medir o custo do processamento antes de ampliar a carga.
- Aplicação de 500.112 B, aumento de 1.060 B. Pool livre de 45.628 B. Medir pico de pilha no aparelho.

## Próxima sessão

1. Verificar o hash do kit de desenvolvimento gerado por `make device-kit`. Preservar backup e usar áudio descartável. A ficha tem 48 casos sem execução física.
2. T09 e T10 primeiro. Interromper substituição, reconectar, rearmar e ouvir o banco anterior. Conferir fala, foco e saída nas três skins.
3. T01, T02 e T06 conforme o [guia](native-input.md). Usar tons distintos, verificar vazamento, velocidade, retorno USB, cortes de rádio e picos na mistura.
4. Registrar aparelho, clock, cabo, gravação e resultado por caso. Repetir a revisão independente depois de cada correção. Seguir o [quadro E0–E8](README.md#quadro-de-trabalho). A simulação de T08 ainda exige contraprova de 30 minutos.
