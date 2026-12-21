# Entre Frequências · investigação E0–E8 sobre a v0.9.9

**Parecer** — manter a beta como referência. A próxima bancada deve testar a substituição de um take descartável interrompida em dois momentos. Isso decide quanto de memória será preciso para proteger o músico antes de ampliar as entradas. A rodada cobriu investigação e testes do que já existe. O firmware permanece inalterado. Não houve promoção para Stable.

## Onde começar

| Etapa | O que a investigação resolveu | O que falta para avançar |
| --- | --- | --- |
| [E0 · Medições](medicoes.md) e [mapa do sinal](audio.md) | Identidade da imagem, custo por região, tempos simulados e ordem das somas | Medir pilhas, picos e atrasos sob rádio e USB físicos |
| [E1 · Estabilidade](stable.md) | Na espera de LOOP o take anterior tem proteção. No início da gravação a validade muda. SAVE não arquiva o áudio da sessão | T09 e T10. Comparar voz, LCD e gesto em MAP e MIXER antes de qualificar a 1.0 |
| [E2 · INPUT](audio.md) | SAMPLE recebe dados da rede. O seletor de captura USB altera o que chega ao computador. Bluetooth e USB exigem pontos de leitura próprios | T01, depois T02. Demonstrar isolamento em arquivo local após desconexão |
| [E3 · DECK](deck.md) | Separar A e B antes da soma e manter uma leitura de cada fila. A posição de saturação importa | T06. Comparar bypass, centro e extremos sem duplicação nem salto de ganho |
| [E4 · RESAMPLE](deck.md) | Um segundo LOOP integral excede o pool livre em 14.788 B antes de reservar margem | T07. Decidir entre take único com aviso, cópia externa ou redução da janela. Nenhum segundo buffer aprovado |
| [E5 · LINK](link.md) | K1 já muda o monitor local. O código examinado não demonstra CC remoto do encoder | T03–05 e T09. Medir MIDI e áudio separadamente e juntos no mesmo cabo |
| [E6 · STUDIO](link.md) | O Hub existente permite testar WAV via rede. A experiência completa do aplicativo ainda é proposta | Comparar navegador e Android com o mesmo WAV, interrupções e retorno à sessão |
| [E7 · TRANSFORM](clock.md) | A perda de clock externo por mais de 500 ms interrompe o transporte. O erro nominal interno depende do BPM | T08. Gravar 30 minutos com uma referência externa e separar atraso, deriva e retomada |
| [E8 · Revisão independente](auditoria.md) | Testes de painel e sampler, confirmação omitida em guias e versão do Reader | Repetir a jornada na unidade física. Reabrir a auditoria a cada mudança |

## Ordem de decisão para o mantenedor

1. **Preservar o que o músico acabou de tocar.** A confirmação de substituição e a possibilidade de recuperar a tomada são decisões diferentes. Na espera, cancelar deve preservar A. A partir do primeiro processamento de B, a beta pode invalidar A antes da primeira escrita do novo áudio. O risco envolve material volátil. Não foi demonstrada corrupção de projetos salvos. Antes de prometer desfazer, escolher entre substituição destrutiva com aviso e uma cópia recuperável comprovada.
2. **Corrigir primeiro a expectativa de uso.** A revisão independente encontrou a etapa “REC AGAIN TO REPLACE” ausente em instruções de uso. Em paralelo, a leitura de código indica que o Reader pode anunciar abertura de Radio onde MAP e MIXER têm ações próprias. Se reproduzido sem visão, tratar como bloqueio de acessibilidade. A ausência de colisões gráficas nos testes não avalia a exatidão da fala.
3. **Dar ao sampler uma fonte por vez.** Começar por Bluetooth isolado, com síntese audível só no monitor. Tocar o take sem telefone e verificar frequência, andamento e vazamento. Repetir com USB IN mesmo com monitor mudo. O teste de rádio atual é controle positivo. Ainda não existe equivalência demonstrada entre as três entradas.
4. **Só então decidir o tamanho da expansão.** Testar um crossfader simples antes dos EQs. Manter RETRO longo no host como alternativa. A prova MIDI pode caminhar em paralelo depois da referência. Reservar LINK completo e FOLLOW para depois das medições físicas.

## Ficha de bancada pronta para a próxima sessão

Começar em volume baixo, com backup de projetos, mídia descartável e alimentação independente. Não usar reset de fábrica. Registrar hash da imagem, revisão do FM-1, host, cabo, taxa negociada, skin, cidade e andamento. Usar dois sons distinguíveis A e B. Refazer A antes de cada linha. Guardar gravações e logs sem credenciais.

| Caso | Procedimento | O que observar | Estado |
| --- | --- | --- | --- |
| 09a | LOOP A pronto, iniciar substituição por B e interromper em WAITING | Reproduzir A integral e confirmar revisão inalterada | Cobertura parcial no host |
| 09b | Repetir com corte logo após RECORDING e no meio da captura | Anotar se resta A, B parcial ou silêncio e se o aviso explicou a consequência | Risco estático, físico pendente |
| 09c | Repetir com OCT− e depois com perda de fonte após READY | Distinguir descartar de cancelar. Conferir B completo após READY | Físico pendente |
| 10a | SAMPLE vazio em LIST, MAP e MIXER. Ouvir Reader e testar SEL e REC separadamente nas três skins | Para cada um dos 18 casos, registrar fala, destino, foco e volta. Falha se fala e gesto divergirem | Físico pendente |
| 09d | Desconectar com nota e depois clock ativo, sem captura | Conferir Note Off, retorno do foco local, STOP, reconexão e ausência de pico | Físico pendente |

**Critério de interrupção** — parar se houver risco para o equipamento, alteração de projeto alheio ao ensaio ou realimentação. Salvar evidência antes de repetir. Nunca usar uma gravação insubstituível para testar 09b.

## Cobertura por ambiente

Os protocolos T01–T10 da [Revisão 2](../mdma-revisao-2.md) estão distribuídos na tabela inicial. Nenhum dos dez recebeu aprovação física integral. As evidências locais e de CI cobrem funções existentes. As expansões propostas não foram implementadas.

| Ambiente | Evidência disponível | Pendente |
| --- | --- | --- |
| Linux x86-64 | Compilação, testes de host e navegadores em ambiente controlado | USB físico, Mixxx, MIDI e áudio real |
| FM-1 Emu | Reprodução de pacote, tempos e rotas de painel, ver [medições](medicoes.md) | Limitações do modelo para RF, fonte de alimentação, DAC e USB |
| FM-1 físico | Sem aparelho conectado nesta rodada | T01–T10 conforme recursos existentes ou futura candidata |
| Android, iOS e iPadOS | Análise dos caminhos e do contrato proposto | Cada combinação de dispositivo, adaptador, permissões e sessão |
| Windows e macOS | Roteiro de compatibilidade | Enumeração simultânea, Reader, retorno e reconexão |

**Retomada** — leia as [medições](medicoes.md) e a [auditoria](auditoria.md), compare o Git com a tag e escolha a primeira linha pendente da ficha. Sem aparelho, a próxima decisão útil é documentar a política de substituição. Qualquer correção, protótipo ou integração depende de um novo pedido. Atualize o [registro](README.md) com a evidência e o próximo passo.

## T09 · preservar o estado musical

Revisão de arquitetura sobre `e397300`, com segunda leitura independente. Evidência estática da v0.9.9. Nenhum ensaio novo em hardware ou emulação.

**O que se perde e quando.** Em [clip_process](../../firmware/src/mdma_creative.h#L368), a primeira execução de captura após a espera invalida A, desativa CHOP e SOLO e muda o padrão para FREE. A escrita de PCM só ocorre após acumular frames em CHOP ou [LOOP](../../firmware/src/mdma_creative.h#L335). [Cancelar](../../firmware/src/mdma_creative.h#L198) ou [perder a fonte](../../firmware/src/mdma_network_listen.h#L60) depois dessa transição não restaura esses campos. A revisão do clipe só aumenta na conclusão. Logo, revisão inalterada também pode significar captura interrompida sem take válido. Isso não demonstra exclusão das notas USER ou alteração no projeto salvo.

**Como evitar uma falsa aprovação.** O [painel](../../firmware/src/mdma_sample_panel.h#L41) pede espera de LOOP conforme o transporte selecionado. SOLO sozinho não satisfaz essa condição. Separar os ensaios abaixo, com material descartável, fonte de rede pronta e volume baixo. Recriar A antes de cada tentativa. Testar OCT− e perda de fonte em tentativas distintas.

| Ensaio | Preparação | Evidência necessária |
| --- | --- | --- |
| 09a · espera | CHOP A com padrão USER identificável, groove interno ativo, armar LOOP B logo após o primeiro tempo | Confirmar WAITING antes do corte. Conferir retorno de A, padrão, foco e continuidade do groove. Sem WAITING observado, registrar inconclusivo. |
| 09b · imediato | CHOP A em USER e SOLO interno, groove parado, confirmar LOOP B | Registrar se SOLO segue ativo até a confirmação, início de RECORDING, áudio das outras faixas, modo, fala e possibilidade de reproduzir A após interrupção. Não exigir WAITING. |
| Controle | Mesma sequência até READY, depois retirar a fonte | Reproduzir B inteiro sem rede e verificar se reconectar inicia alguma gravação indevida. |

Gravar LCD, fala e saída em sincronia. A tela não identifica o frame exato da primeira escrita. Se o painel impedir um estado, registrar o caminho bloqueado. Não inferir o conteúdo da memória pela fala ou pelo silêncio.

**Política recomendada, pendente de decisão.** Manter um take e a confirmação já existente. Antes do segundo REC, avisar em texto e voz que iniciar a gravação substitui A sem desfazer. Durante WAITING, cancelar deve preservar A e o estado musical. Após o início, uma interrupção deve informar se há take utilizável e exigir nova ação para gravar. Nunca publicar áudio parcial como READY. A proteção até a primeira escrita em [DECK](deck.md) é uma proposta futura. Com 5.692 B livres no [pool](evidencias/memoria.json), não reservar outro LOOP de 20.480 B. Se a recuperação integral for requisito, bloquear substituição até validar cópia externa e restauração sem alterar o projeto original.
