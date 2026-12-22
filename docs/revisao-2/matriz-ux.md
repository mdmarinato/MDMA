# FM-1 · matriz de primeiro uso e recuperação

**PR 41 · roteiro de ensaio.** Todos os casos começam em `NAO_TESTADO` para cada nova imagem. Esta matriz contém previsões. Os resultados pertencem à ficha de cada rodada. Use os controles de [INPUT e DECK](native-input.md) da imagem de desenvolvimento. Alguns atalhos diferem da beta.

**Antes de revelar os caminhos**, entregue ao explorador a [missão musical](../../.agents/skills/fm1-first-use/SKILL.md) e registre a primeira passagem do [protocolo de uso](../ux/Protocolo-UX.md). Se a pessoa já conhece a solução, registre a autoavaliação e reserve a descoberta independente para outra passagem. Depois, confronte o mapa observado com as rotas abaixo. Inclua qualquer tela ou gesto novo que encontrar.

## Preparação e registro

1. Identifique rodada, data, avaliador, commit, alterações locais e SHA-256 da imagem. Confira a cópia de desenvolvimento com `(cd build && sha256sum -c ../firmware/development.sha256)`. Anote emulador e hashes, clock, modelo do aparelho, sistema, cliente, cabo e periféricos conforme a bancada. Não confunda a imagem do link público com a da branch.
2. Guarde o backup original. Prepare cópias independentes com flash limpa e projeto salvo. Marque cidade, cena, camada, banco, skin, transporte, mapeamentos MIDI e fontes ativas. Use volume baixo e monitoramento da DAW desligado. Limite substituição, restauração, apagamento e migração a cópias descartáveis. Teste reset completo apenas em flash simulada descartável. No aparelho do usuário, cancele as revisões destrutivas e preserve credenciais.
3. Interrompa a situação de risco em caso de pico, realimentação, aquecimento, corrupção ou perda de controle. Não corte alimentação durante escrita. Oculte nomes privados, endereços e códigos nas evidências.
4. Abra uma linha por caso, ambiente e variante. Separe host, emulador, navegador e FM-1 físico. Uma mensagem simulada do Reader só comprova o conteúdo enviado. Registre escuta, leitura humana e desempenho físico em linhas próprias.

| Rodada e SHA-256 | ID e variante | Partida, ambiente e papel | Previsão, gesto e duração | Observado, retorno e frequência | Estado | Evidência e próxima ação |
| --- | --- | --- | --- | --- | --- | --- |
| A preencher | | | | | NAO_TESTADO | |

- `PASSOU` exige observar o critério e a recuperação prevista. `FALHOU` exige registrar a divergência, inclusive se intermitente. Em `BLOQUEADO`, nomeie a dependência e o último estado alcançado. Use `NAO_TESTADO` para o que ficou sem tentativa.
- Identifique variantes por sufixo, por exemplo `UX24-Fractal-MAP-REC`. Desdobre grupos por destino e por ação. Um resultado em uma combinação não cobre as outras. Conte cada estado por ambiente. Relacione uma mesma evidência a mais de um roteiro sem duplicar a execução.
- Para cada rota confira entrada, foco, alteração, limite, confirmação e cancelamento quando existirem, saída, reentrada e persistência. Compare Help pressionado e solto, Reader, LCD, LEDs, parâmetro e som. Verifique se apenas navegar deixou áudio, projeto e foco nos estados previstos.

## O músico prepara e toca

Parta de LIST. SELECT é o encoder. SEL é o botão. K1–K4 são os quatro knobs. Conte as teclas pretas a partir da esquerda. Repita parado e tocando, nas skins Prisma, Classic e Fractal, antes e depois de preparar VOCAL e SAMPLE.

| ID | Caminho e variação | Critério observável |
| --- | --- | --- |
| UX01 | Sem camadas ativas, PLAY/STOP, teclas brancas, pretas 5–10 e 11 duas vezes. Repita com só DRUMS ativo. | PLAY inverte DRUMS e BASS individualmente. As seis teclas ligam ou desligam as respectivas camadas. A 11 silencia e recupera a combinação. Distinga cauda de efeito de nota presa. |
| UX02 | HOME percorre LIST → MAP → MIXER → LIST. Gire SELECT nos dois sentidos em cada vista. Troque de vista em cada linha. | DRUMS → BASS → AMB → PLUCK → LEAD → SPARKS → VOCAL → SAMPLE → DRUMS. Destaque, nome e destino dos controles coincidem. HOME conserva a seleção. |
| UX03 | Pretas 1–4, PRESETS para outra cidade, volte antes da virada. Repita atravessando a virada em outra tela. | INTRO, GROOVE, TENSION e PEAK respondem à última escolha. Em execução, diferencie indicação imediata, destino NEXT, cancelamento e mudança audível no compasso. Compare parado e em GLO ou SAVE. |
| UX04 | Nos seis instrumentos use ALGORITHM para variar, EDIT para SOUND, EDIT + FX para detalhe. Varie SELECT, K1–K4 e OCT±. Segure EDIT e gire PRESETS. | Nome, modo e timbre acompanham a camada. Diferencie empréstimo de timbre de troca de cidade. EDIT volta. OCT± troca camada em SOUND e andamento em MIX. |
| UX05 | Toque FX para MIX → FX → EQ. Segure FX e gire SELECT para escolher banco. Compare ENV e LFO curtos com ENV para mute e LFO para solo prolongados nos instrumentos. | Rótulos e controles mudam juntos. Em LFO, ALGORITHM escolhe a rota. Confira COLOR. Ao soltar mute ou solo volta a combinação anterior. |
| UX06 | Com oito camadas preparadas, segure FX, gire K1–K4 e solte no primeiro tempo. Repita parando. | Verifique Tone, Echo, Space e Drive do LIVE MASTER FX sobre cada camada. Escute ataque, cauda e retorno sem salto. Compare valores persistentes antes e depois. |
| UX07 | MAP → SEL duas vezes. REC curto e depois longo com SELECT e ALGORITHM. | STATIC e LIVE preservam áudio. Toque abre SCOPE. Pressão longa edita movimento X/Y e soltar devolve o foco. |
| UX08 | MIXER → SEL → SELECT → OCT+ para LEVELS, SCOPE, SPACE / FX e ENCODER TEST. MIXER → REC para STORE MIX A. | Observe picos e giros. Saia do teste com REC. Abrir e cancelar o menu com OCT− ou REC preserva a mixagem. |
| UX09 | No menu de MIXER tente RECALL vazio, armazene A e B diferentes com OCT+, cancele uma substituição antes de confirmar e depois repita confirmando. | A/B recuperam camadas, mutes, MIX, FX e EQ correspondentes. Abertura e cancelamento preservam ambos. Os dois slots são de sessão. |

## Composição e edição

| ID | Caminho e variação | Critério observável |
| --- | --- | --- |
| UX10 | LIST num instrumento → SEL → SCALE. Compare SELECT, K1 e 12 brancas. Mude modo por K2 ou ALGORITHM. REC para TUNING. | Raiz e maior ou menor coincidem com o que toca. SELECT e K1 afinam a classe de nota nas camadas tonais. Volte à LIST sem perder a cidade. |
| UX11 | ARP, acorde, K1–K4, SEL ou preta 11, solte as notas. Com DRUMS ligado, ALGORITHM e REC duas vezes. | Ordem, taxa, oitavas e duração seguem os controles. DIRECT e ARP são distinguíveis. FILL entra na fila e pode ser cancelado. Retire clock externo e observe espera e retomada. |
| UX12 | LIST tocando → REC em DRUMS e depois BASS → brancas. Compare OCT+, OCT−, REC e troca de camada antes de confirmar. | OCT+ incorpora os ataques. Os demais caminhos descartam a tomada pendente sem apagar o padrão anterior. Confira RECORD MONITOR ligado e desligado, com MIDI separado. |
| UX13 | SEQ → DRUMS → SELECT para cada pista. Alterne as 16 brancas. Segure um passo, use K1–K4 e ENV para dinâmica, regras e efeitos. REC com passo pressionado. | Compare velocidade, adianto, probabilidade, repetição e trava de FX com a grade e o som. REC limpa só o banco desse passo. Confira mutes 5–10, preta 11 e LFO + pista. |
| UX14 | Em DRUMS, solte passos. K1 gera, K2 à direita escuta, K3 à direita aplica. Compare girar à esquerda e sair. No palco segure SEQ duas vezes com DRUMS tocando. | Prévia preserva o original até aplicar. REC desfaz a aplicação. Diferencie preenchimento enfileirado, cancelado e executado. |
| UX15 | SEQ → OCT± ou K4 sem passo pressionado. Em BASS, PLUCK, LEAD e SPARKS alterne nota, REST, TIE e AUTO. Segure e edite. Toque AMB. | Compare ataques, pausas, ligaduras e retorno ao gerador. AMB toca como drone. Trocar camada com passo solto preserva edições. |
| UX16 | SEQ + OCT− copia. Mude variação e use SEQ + OCT+ para colar. Sem passo pressionado, REC desfaz e SEL refaz. Repita sem espaço. | Compare seis pistas de bateria e, separadamente, notas manuais. AUTO segue o destino. Falta de espaço preserva o original. Confira FREE e a próxima edição possível. |
| UX17 | EDIT + LFO → ROUTES. Experimente quatro slots. EDIT + ENV → ENVELOPE → SEL. REC avança nas ferramentas do Lab. Segure REC e escolha por SELECT. | Confirme fonte, destino, profundidade e taxa. Profundidade zero recupera a base. Compare rota existente, livre e todas ocupadas. Confira foco e som ao sair por HOME. |
| UX18 | SEQ de DRUMS + SEL → MUTES. SELECT escolhe cena, K1 grava ou limpa, K2 recupera. Compare SCOPE e LEVELS no Lab. | O grupo afeta pistas de bateria na virada. Compare grupo vazio, sinal isolado, mix e silêncio com forma de onda e picos. |
| UX19 | Num instrumento segure FX, gire SELECT até STUDIO e solte. Percorra com SELECT os 14 bancos abaixo. Varie um knob por vez e volte ao valor inicial. | Confira os quatro nomes e limites por banco. Compare dois compassos antes e depois, ciclos completos de PHRASE e BASS e a precedência dos passos manuais. Confira o projeto após SAVE. |

Em UX19 registre separadamente DUCK, DYNAMICS, ENERGY, HUMANIZE, MAP, MASTER, SWING, EUCLIDEAN, RHYTHM / FX, COLOR, SPACE, OUTPUT, PHRASE e BASS / SYNTH. Compare MAP com o movimento da vista e DUCK com Advanced → Dynamics. Separe a persistência de [MGR6 e MGR7](../production.md).

## Voz, captura e recuperação de áudio

| ID | Caminho e variação | Critério observável |
| --- | --- | --- |
| UX20 | LIST → VOCAL → EDIT ou REC. SELECT escolhe, OCT+ insere, ENV apaga, REC limpa, SEL aplica e OCT− cancela. FX copia, PRESETS troca cidade, SEQ cola. | Compare texto vazio, palavra válida e limite de 40 caracteres. Cancelar preserva a frase anterior. Confira rascunho e frase de cada cidade até reiniciar. |
| UX21 | VOCAL → ENV alterna MIX e SOUND. ALGORITHM percorre PUNCH, LOOP e BEAT. SEQ → SELECT e OCT+ ou brancas. Compare SEL e PLAY. | Confira pitch, velocidade, clareza e nível. Ouça uma vez, em repetição e por palavra. Em BEAT, SEL arma a voz e PLAY altera bateria e baixo. |
| UX22 | LIST → SAMPLE vazio → ENV. Gire K1–K4 antes da primeira captura. Abra Help e volte. Repita em MIX e com clipe. | SOUND expõe nível, tom, EQ grave e agudo. MIX preserva os quatro controles da faixa. Verifique rótulo, valor e anúncio em cada banco. |
| UX23 | Com SAMPLE vazio, LIST → SEL ou EDIT → Radio → REC → Capture. Volte com OCT− por Radio até SAMPLE. Compare LIST → SAMPLE → REC. | A última rota abre Capture diretamente. Sem conexão, Radio orienta a abrir Wi-Fi. Sem áudio, REC em Capture identifica a fonte necessária. |
| UX24 · T10 | Com SAMPLE vazio e Reader ligado, em cada skin e vista peça W e teste SEL e REC em partidas separadas. Depois abra Help em WAIT e REC e retorne com EDIT. | Em LIST use UX23. Em MAP espere STATIC/LIVE e SCOPE. Em MIXER espere menu e STORE. Registre as 18 combinações de entrada. Em captura ativa identifique fase, instrução de retorno e continuidade da tomada. |
| UX25 · T01/T02 | Capture → SELECT escolhe CHOP ou LOOP, K1 escolhe RADIO / UDP, BLUETOOTH ou USB. Inicie a fonte separadamente. REC, confirme substituição se pedida. Após READY, desconecte, K2 OFF e reproduza. | Isole síntese e entrada com sinais diferentes, por exemplo 440 e 997 Hz. Confira soma mono, duração, velocidade, vazamento e silêncio digital válido. Separe Radio e UDP. Bluetooth a 44,1 e 48 kHz. USB com e sem monitor. |
| UX26 · T09 | Refaça o clipe A antes de cada tentativa de B. Com LOOP tocando no transporte, teste OCT− e perda de fonte em WAIT, no início, no meio e antes de READY. Reconecte e rearme. Repita sem A e com CHOP. | A fica suspenso durante a substituição. Falha ou cancelamento preserva A ou o estado vazio. Não deve tocar B parcial nem rearmar sozinho. Confira SOLO, USER, groove, foco e ausência de pico. Após READY ouça B sozinho por duas emendas de LOOP. |
| UX27 · T06 | Capture → K2 de OFF ao lado FM, centro, BT 100 e volta. Sem Bluetooth, visite as três vistas em BT 100. Recupere em LIST → SAMPLE → REC → K2 OFF. | LCD e Reader identificam DECK. O lado FM some em BT 100 e retorna em OFF. Procure estalos e picos. Durante a tomada K1 fica travado e K2 altera a escuta sem mudar o conteúdo capturado. |
| UX28 | SAMPLE com CHOP → EDIT para recorte e SOUND. SELECT escolhe NORMAL, GRAIN ou LORENZ. SEQ → ALGORITHM para FREE, DERIVE e USER. | Confira início, comprimento, reverso, altura, grãos e controles de LORENZ. Compare K4 em DERIVE com os 16 passos em USER e seus controles de fatia, altura e nível. Teste disparo MIDI no canal 7. |
| UX29 | Capture LOOP parado e tocando. EDIT para o compasso completo. Tente SEQ. No editor do clipe, ENV e OCT−. Confirme CLEAR com OCT+ só em cópia descartável. | Compare início imediato e espera pela virada. LOOP não oferece grade CHOP. O clipe atravessa cidades. Cancelar preserva o áudio. CLEAR confirmado e desligamento eliminam o clipe. |

## GLO, Advanced e Tools

Em LIST toque GLO para Global. Percorra as 19 linhas com SELECT, inclusive as agrupadas abaixo. Abra Advanced por GLO → ADVANCED → OCT+ e por duplo GLO. Nas vistas de palco dê duplo FX para Tools. Nas nove entradas de Advanced e sete de Tools tente SEL antes de OCT+. Confira a dica, entre com OCT+, use OCT− para voltar e reveja a seleção. Saindo do menu, Advanced volta a Global e Tools à vista de origem. Verifique alterações já aplicadas.

| ID | Linha e gesto | Critério observável |
| --- | --- | --- |
| UX30 | GLO → CLOCK, SKIN, CITY COLOR. Mude ALGORITHM e depois PRESETS. | Diferencie clock interno, USB e TRS, cor DEFAULT por cidade e escolha global. Confira as três skins. A última branca em Global pausa e recupera a mistura. |
| UX31 | GLO → SYSTEM → OCT+. SELECT muda detalhes, SEL reinicia medição, GLO volta. | Anote firmware, memória, modo de gravação, margem e blocos atrasados antes e depois da carga. Compare contadores da janela e desde o boot. |
| UX32 | GLO → GENERATE CITY, DELETE CITY e RESET CITIES. OCT+ revisa, OCT− cancela. Em cópia, confirme com OCT+. | Compare limite de oito cidades, originais protegidas, cidade gerada, escopo CURRENT ou ALL e efeito sobre o clipe compartilhado. Cancelar conserva a lista e as alterações. |
| UX33 | GLO → FACTORY RESET → OCT+ → OCT−. Só no emulador descartável, repita com SEL e compare com flash desconhecida. | A revisão identifica a perda. Cancelar preserva dados. Confirmação válida reinicia com padrões. Área principal desconhecida impede apagamento. |
| UX34 | GLO → SCREEN SAVER, IDLE TIME, ANIMATION SPEED, COLORS, SAVER STYLE, START SAVER, WALLPAPER e SILENT STARTUP. | Compare prévia, espera, despertar, imagem ausente e reinício. Confira voz de abertura e proteção durante gravação, confirmação e Reader. RECORD MONITOR segue UX12. |
| UX35 | Advanced → Bluetooth desligado. SELECT escolhe receptor, BLE MIDI ou fones. OCT+ inicia, repita para parear receptor. ENV encerra. | Verifique procura, conexão, ausência, desconexão e retorno em cada função. Espere o encerramento antes de alternar com Wi-Fi. |
| UX36 | Advanced → Wi-Fi em rede privada de teste. SELECT, OCT+, OCT−. Compare OPEN RADIO com UDP AUDIO FROM COMPUTER. | Confira busca vazia, cancelamento de digitação, perda da rede e reconexão. Pare UDP antes de Radio. Diante de falha de alimentação do rádio, pare e registre o aviso. |
| UX37 | Advanced → Radio → OCT+. Com Hub conectado, toque WAV, procure estação, varie K1 e use PLAY + HOME. Compare OCT− e ENV. | Volume de Radio não altera o sinal bruto capturado. Pausa remota mantém transporte local. OCT− volta e ENV na página principal encerra a sessão. Repita sem navegador. |
| UX38 | Advanced → USB Audio. K1 para retorno e K2 para MIX, SYNTH, RADIO e SILENT. Grave no computador com monitor da DAW desligado. | Compare conteúdo, silêncio e ausência de retorno duplicado. A fonte de gravação USB é independente de K1 em Capture. Retire e reconecte o cabo com alimentação independente. |
| UX39 | Advanced → Dynamics. Ajuste profundidade, ataque, soltura e curva. | Confira efeito global e os mesmos valores em STUDIO → DUCK. Compare duas cidades. |
| UX40 | Advanced → MIDI e GLO → MIDI LEARN. SELECT, OCT+, mova um CC. Repita cancelando com OCT−, trocando alvo e removendo com ENV. | Verifique alvo e valor, ausência de aprendizado após sair e recuperação do controle local. Teste queda durante nota sustentada e relógio externo. |
| UX41 | Advanced → Scenes. SELECT e OCT+ para WALK, RANDOM e OFF. Varie K1–K4, duas cenas, um compasso, chance 0% e 100%. | Compare permanência, alternância, escolha aleatória e retorno à cena manual na virada. |
| UX42 | Advanced → MIDI Monitor. K1 para USB, TRS e BLE. SELECT percorre Clock, Sync, Traffic, Notes e Held keys. ENV zera contadores. | Envie Start, pulsos, nota longa, soltura, Stop e Continue. Compare porta, pausa e perda de clock com a fonte. Limpar contadores preserva notas e transporte. |
| UX43 | Advanced → Battery. Compare bateria, USB de dados e carregador. | Diferencie estimativa de nível, alimentação USB e indicação real de carga. |
| UX44 | Tools → Tempo. K1 ajusta BPM, K2 AUTO ou MANUAL, K3 swing. Segure OCT± em MIX e solte. | AUTO retorna ao valor inicial e MANUAL mantém o atingido. Compare BPM por cidade e preferências globais em duas cidades. |
| UX45 | Tools → Sound → Bass Mode, Lead Mode e Layer Edit. ALGORITHM, OCT+ e EDIT. | HOLD e ALIEN acompanham a cidade. O editor abre no instrumento e retorna a Sound. |
| UX46 | Tools → Mixer, EQ e FX. Compare K1–K4 com cada banco do palco nas oito faixas. Em FX use REC por cena e ENV para limpar. | Confira volume zero, pan central, filtro, ressonância, quatro bandas e quatro efeitos. AUTO acompanha cena e cidade na sessão. |
| UX47 | Tools → Sampler vazio e com clipe. REC para Capture, FX no clipe carregado. Tools → Meters com SELECT e K1–K4. | Compare UX22–29. Em Meters isole cada faixa e depois silencie. A primeira barra segue a seleção. L/R e limitador refletem a mistura. Knobs preservam valores. |

## Projetos, clientes e design

| ID | Caminho e variação | Critério observável |
| --- | --- | --- |
| UX48 | SAVE → MAIN SAVE → ALGORITHM para CURRENT CITY ou ALL CITIES. OCT+ revisa, OCT− cancela, OCT+ confirma na revisão. Aguarde verificação e reinicie. | Compare duas cidades editadas. CURRENT pausa autosave e ALL o retoma. Teste captura pendente e conversão de cópia MGR6. Diferencie dados gravados, preferências e material de sessão. |
| UX49 | SAVE → CITY BACKUP → SAVE, LOAD ou DELETE. Cancele cada revisão antes de confirmar em cópia. No emulador inicie segurando HOME. | Confira nome, restauração e independência da cópia principal. No boot seguro confirme bloqueio de escrita e retorno dos dados ao reiniciar normalmente. |
| UX50 | Radio → ALLOW BACKUP → OCT+ e download no Hub. Tente repetir e expirar a autorização. Abra JSON no [City Designer](../backup.md). | Compare autorização única de 30 s, dados atuais e último save. Verifique checksum, conteúdo excluído e recuperação via USB em cópia. Confira imagens temporárias do Hub separadamente. |
| UX51 | [Reader](../accessibility.md) via USB MIDI. W lê a tela, A repete, S interrompe. Gire lentamente e rápido, segure GLO e solte. Repita sem olhar o LCD. | Anote se é possível identificar foco, banco, valor, erro e saída só pela fala. Confira passos de SEQ, confirmações e retorno após desconexão. Registre quando exigiu apoio visual. |
| UX52 | Big Screen e [Live Visual](../live.md) em sessões separadas. Troque skin e vista, faça gravação curta com marcador e desconecte. | Compare quadro, movimento, eventos e sincronismo. Em detalhes Bluetooth, Wi-Fi e Radio exija imagem protegida e fala neutra, sem identificação, texto digitado, endereço ou código. |
| UX53 | Segure GLO em cada contexto, gire e solte. Compare GLO + HOME, FX ou SEL fora e dentro de uma confirmação ou da digitação VOCAL. | Help preserva o parâmetro. Atalhos abrem Radio, Wi-Fi e Bluetooth sem iniciar o serviço. Confirmação e texto em curso ficam protegidos. |
| UX54 | Compare o mesmo gesto nas três skins a 240 × 240 com fundo claro, escuro e personalizado. Inclua nome longo, acento, número extremo, erro, NEXT e medidor ativo. | Título, foco, unidade, ordem de K1–K4, rodapé e aviso permanecem legíveis. Seleção e espera têm pistas além da cor. Capture antes, durante e após o retorno. |

### Contraprova e devolução

- Confira os 14 botões, 16 brancas, 11 pretas, MASTER, SELECT, PRESETS, ALGORITHM e K1–K4. Inverta a ordem de soltura de combinações seguras e gire durante e após a soltura. Compare os dois lados dos limiares do [painel](../../firmware/src/mdma_panel.c) em milissegundos. Use 220 para ENV/LFO, 250 para FX, 275 para passo, 350 para REC em MAP ou Lab e SEQ no palco, 500 para Help. Entre a primeira soltura e o segundo toque compare 300 para FX e 330 para GLO. Registre a duração efetiva.
- Priorize UX26 e UX24 na [bancada de áudio](bancos.md). Vincule o ID à linha correspondente da cópia de `device-template.csv` do kit. Preserve as combinações e a ficha original. O roteiro orienta a investigação e não substitui os [ensaios físicos](../hardware.md).
- Para cada achado informe prioridade, tipo, primeira expectativa frustrada, gesto mínimo, condição, frequência, consequência musical, evidência, hipótese refutável e critério de aceitação. Separe defeito reproduzido, dificuldade de descoberta e preferência. Priorize perda ou pico, depois bloqueio, navegação e legibilidade.
- Como designer, proponha até três melhorias por prioridade. Identifique a convenção aprendida, a divergência e como medir a melhora, por exemplo recuperar o som com as pistas do painel sem reiniciar. Repita de memória após outra tarefa. Informe tempo, ações desfeitas e se resolveu sozinho, com GLO ou com ajuda externa.
- Devolva os IDs ao responsável pela correção. No novo hash, registre o reteste independente do erro, do cancelamento e das rotas vizinhas. Preserve a evidência anterior. Relate separadamente lacunas de software e hardware, próxima ação verificável e decisão limitada ao que foi observado.
