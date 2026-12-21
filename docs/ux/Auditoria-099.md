# Auditoria de uso · MDMA 0.9.9

A candidata continua em avaliação. A aprovação depende dos resultados da imagem exata. As evidências do emulador usam flash descartável e FM-1 Emu `59842ca`. O agente usuário escolheu gestos sem consultar o código e revisou as telas capturadas. A bancada mediu o áudio e o agente corretor investigou os achados.

## Histórico por imagem

- [9172600f · primeira passagem](https://github.com/mdmarinato/MDMA/actions/runs/50817005484). Em MAP, o músico não descobriu o controle de tempo por OCT. Em MIXER, esperava que PLAY pausasse tudo. MIX.MENU deixava dúvidas sobre duração e escopo da cópia. A bancada passou em 22 de 23. A comparação entre versões confundia mudanças de paleta com perda de edição. As [capturas 040–042](https://github.com/mdmarinato/MDMA/actions/runs/50818165614) mostram o primeiro bumbo removido nos dois lados da migração.
- [df99e1cf · reteste](https://github.com/mdmarinato/MDMA/actions/runs/50819189156). O Help passou a explicar tempo, alternância de bateria e baixo e cópia em RAM. O músico confirmou mudança de cidade, cancelamento e recuperação do MIX A. O teste de migração compara os 96 passos com paletas conhecidas e mantém as validações de flash. Passaram 23 de 23, sem atraso em 63.423 blocos. Margens mínimas de 16,55% a 60 MHz e 37,12% a 100 MHz.
- [df99e1cf · contraprova](https://github.com/mdmarinato/MDMA/actions/runs/50820428674). A tomada acrescentou bumbos, cancelar a seguinte preservou a edição e desfazer recuperou a grade inicial. MIDI Learn recebeu CC 23 após o Help em pausa e reprodução. O formulário de senha mostrou a ação de conexão e voltou à lista ao cancelar. O Help de SOUND ainda aproximava demais duas colunas e o de MIDI repetia LEARN durante a espera.
- [1a079c9d · segunda correção](https://github.com/mdmarinato/MDMA/actions/runs/50820991365). A ajuda distingue a escolha do modo e a entrada na edição da camada. MIDI armado indica como mover o controle e cancelar. O teste de host renderiza a sobreposição com Learn armado. Consulte o último run do PR para a comparação com o manifesto atualizado.

## Roteiro de conferência da última imagem

| Área | Capturas LCD | Critério |
| --- | --- | --- |
| MAP e MIXER | 001–023 | Os gestos ensinados coincidem com o painel |
| MIX A | 024–031 | Cancelar mantém o volume alterado e recuperar restaura o valor |
| LIST | 032–039 | Gravar, guardar e cancelar dão retornos distintos |
| Timbre e modulação | 040–050 | ENV e LFO abrem os bancos e o Help retorna ao foco |
| Advanced | 051–092 | Nove seções, nome de rede, Learn e volta |
| Tools | 093–124 | Sete seções e ajuda para cada foco em SOUND |
| SEQ | 125–133 | Comparar grade inicial, tomada guardada, cancelamento e undo |
| Wi-Fi e MIDI | 134–154 | Conferir formulário de senha e CC 23 depois do GLO |

As capturas registram estados visitados. A suíte de painel complementa a exploração com skins, Global, Vocal, Sample, FX, persistência e reset em flash descartável. Não há cobertura exaustiva das combinações de parâmetros, Hub em navegadores, acessibilidade por voz ou de todas as transições em cada skin. A revisão visual não avalia a qualidade sonora subjetiva.

## Bancada física

Usar backup verificado. Conferir inicialização, ganho e ruído, resposta dos encoders, gravação e restauração após desligar. Verificar USB, MIDI externo, rádio, Bluetooth, rede e bateria em equipamento de teste. Preservar os projetos e credenciais do músico. Registrar a versão e o hash em cada resultado.
