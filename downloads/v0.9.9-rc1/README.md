# MDMA 0.9.9 · candidata 1 para o FM-1

[Baixar firmware](mdma-0.9.9.fwsc) · [SHA256SUMS](SHA256SUMS) · [Auditoria](../../docs/ux/Auditoria-099.md) · [Bancada automática](https://github.com/mdmarinato/MDMA/actions/runs/50821903270)

**Aguardando teste físico.** RC1 identifica este arquivo no GitHub. O aparelho mostra 0.9.9. A imagem é a mesma da [revisão auditada](https://github.com/mdmarinato/MDMA/tree/a450e4347016c5a774652e67c272bc0aeb735e8f), com 612.252 bytes. Preserve este diretório ao preparar uma candidata posterior.

```text
1a079c9d5929ecb9df70e1909391f2b564e16dc2f9eccbb1110ac59a3d3b9aae  mdma-0.9.9.fwsc
```

## Ficha de bancada

Data ____ · Unidade ____ · Versão anterior ____ · Saída de áudio ____ · Cabo e host ____ · Responsável ____

Marque apenas o que passou. Anote falhas e itens sem equipamento pelo ID no fim. Use um projeto descartável. Comece com MASTER baixo e sem amplificação alta.

### Antes de instalar

- [ ] **P1 · Backup.** Exporte suas cidades para JSON e abra uma cópia no [editor](../../docs/backup.md) para conferir nomes e conteúdo. Preserve o original e o firmware anterior. O JSON não inclui credenciais, preferências globais, Sample, Vocal ou ajustes temporários de FX por cena.
- [ ] **P2 · Identidade.** Compare o código acima com o resultado de `Get-FileHash .\mdma-0.9.9.fwsc -Algorithm SHA256` no Windows, `shasum -a 256 mdma-0.9.9.fwsc` no macOS ou `sha256sum mdma-0.9.9.fwsc` no Linux. Se divergir, pare.
- [ ] **P3 · Instalação.** Use alimentação estável e cabo USB de dados. No [atualizador](https://thefirmwarehub.com/firmware/mdma), selecione o arquivo local conferido. Verifique o alvo `FM-1_63770001`. Não desconecte durante a gravação. Confirme 0.9.9 e o produto USB `MDMA FM-1` após reiniciar. Em caso de falha, consulte [recuperação](../../docs/install.md#recovery) antes de qualquer nova gravação.

### Primeiro ensaio

- [ ] **A1 · Partida.** Ligue duas vezes. Ouça a introdução e interrompa a segunda com um controle. Verifique estalo inicial, travamento, tela incompleta e primeira resposta de GLO.
- [ ] **A2 · Controles.** Toque todas as teclas e acordes. Varra SELECT, PRESETS, ALGORITHM e os quatro knobs nos dois sentidos. Procure saltos, inversões e notas presas. Em LIST, passe por SPARKS, VOCAL e SAMPLE e volte a DRUMS.
- [ ] **A3 · Help.** Segure GLO em LIST, MAP e MIXER. Solte e confira foco e valores. Em MAP, confira OCT no banco MIX. PLAY alterna bateria e baixo, outras camadas podem continuar tocando.
- [ ] **A4 · Gravação.** Com PLAY ativo, espere o compasso. Fotografe a grade DRUMS em SEQ. Volte a LIST, toque REC, grave golpes em espaços vazios e guarde com OCT+. Confira a grade. Cancele outra tomada com OCT−. A primeira deve permanecer. Em SEQ sem segurar passos, REC desfaz e SEL refaz.
- [ ] **A5 · Mixagem.** Em MIXER, SEL abre MIX.MENU. Guarde MIX A com OCT+, saia com OCT− e altere o volume. Cancele RECALL A e confira que a mudança continua. Confirme RECALL A e ouça o volume original. A/B são temporários.
- [ ] **A6 · Modulação e FX.** Em uma camada audível, altere ataque e decaimento com ENV. Ative uma fonte LFO, escolha destino e varie profundidade e velocidade. Confira a modulação de ouvido. Segure FX, gire um knob e solte. O primeiro movimento deve controlar o efeito correto e a soltura deve encerrar o gesto.
- [ ] **A7 · Persistência.** Pause Rádio, finalize capturas e confira a cidade. Em SAVE, cancele uma vez com OCT−. Reabra, selecione a gravação do projeto de teste e confirme com OCT+ duas vezes. Espere a verificação terminar. Desligue, ligue e compare cidade, passos e mix. Em caso de erro de gravação, pare e preserve o backup.

### Uso prolongado e conexões

- [ ] **B1 · Áudio.** Toque por 20 minutos com camadas, trocas de cidade, cenas, FX e edição durante playback. Registre o contador de blocos atrasados em System antes ____ e depois ____. Esperado incremento zero, sem cortes, ruído inesperado ou reinício.
- [ ] **B2 · Tela e energia.** Confira Prisma, Classic e Fractal, foco, legibilidade, LEDs e retorno do protetor de tela. Alterne bateria, USB de dados e carregador. Verifique as transições de estado. A porcentagem é estimada.
- [ ] **B3 · Vocal e Sample.** Teste PUNCH, LOOP e BEAT. Grave uma fonte audível em SAMPLE, pause a fonte e ouça o trecho. Inicie recaptura e cancele antes do sinal. O trecho anterior deve continuar disponível. Sample e Vocal não persistem após desligar.
- [ ] **B4 · MIDI.** Com transporte parado e depois tocando, arme Learn em VOLUME, segure GLO e gire SELECT. Solte GLO. O mesmo alvo deve continuar em WAITING. Envie CC 23, confira a associação e teste nota ligada e solta, clock, remoção e reconexão do cabo.
- [ ] **B5 · USB e Bluetooth.** Teste reprodução e gravação USB, pare o host e reconecte. Confira fones Bluetooth e BLE MIDI separadamente. Registre latência percebida, canal ausente ou áudio preso.
- [ ] **B6 · Wi-Fi e Rádio.** Em rede de teste de 2,4 GHz, use GLO nos campos de nome e senha. Confira a ação de DONE e o cancelamento. Conecte e reproduza uma estação. Segure PLAY e toque HOME para pausar e retomar sem mudar a página ou o groove. Não registre senhas.
- [ ] **B7 · Recuperação.** Em unidade ou projeto descartável, exporte, restaure uma cópia e compare as cidades após reiniciar. Não faça reset de fábrica no aparelho de uso diário. Consulte os [testes adicionais](../../docs/hardware.md) para uma unidade de bancada.

## Decisão

| ID | Passou, falhou ou pendente | Passos e frequência | Resultado, evidência e impacto |
| --- | --- | --- | --- |
| | | | |
| | | | |
| | | | |

**Interrompa a oficialização** em caso de perda de dados, gravação inválida, travamento, reinício inesperado, nota presa, pico de volume ou falha reproduzível de áudio. Registre cidade, camada, skin, conexões, sequência mínima e vídeo curto sem dados privados. Repita a partir de uma partida limpa se for seguro.

Resultado final ☐ aprovar ☐ corrigir e repetir ☐ aguardar equipamento  
Pendências e riscos aceitos _____________________________________  
Responsável e data _____________________________________________
