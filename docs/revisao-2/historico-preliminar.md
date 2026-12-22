# MDMA · Revisão 2 — plano técnico preliminar

Base [v0.9.9 Beta](https://github.com/mdmarinato/MDMA/tree/v0.9.9) · `631b4bc4e947cc3ea88745d1c241439ee144cd0a`

O texto da Revisão 2 ainda está pendente. As áreas abaixo são opções de investigação. O escopo depende dos requisitos do documento.

## 1. Registrar e delimitar a revisão

Preservar o original em `docs/mdma-revisao-2.md` em um commit exclusivo. Conferir a cópia byte a byte e revisar o diff contra a tag. Para cada item, registrar seção de origem, comportamento atual, resultado esperado, cenário de teste e dependências. Separar o que a beta já atende e destacar ambiguidades para aprovação.

## 2. Estabelecer a referência antes de editar

Após aprovação, reproduzir os cenários relevantes na beta. Registrar passos, estado inicial, resultado e evidências. Conferir o pacote com `firmware/preview.sha256` e registrar os resultados de `make quick`. Para mudanças de áudio, registrar também o desempenho inicial no FM-1 Emu.

## 3. Organizar entregas por comportamento

Começar pelo menor cenário completo que desbloqueie os demais. Para cada mudança, documentar o caso de teste, implementar em commit isolado e repetir o cenário. Selecionar apenas as linhas aplicáveis.

| Área | Onde começar em firmware/src | Verificação proposta |
| --- | --- | --- |
| Projetos e backups | mdma_project.c, storage.c, mdma_backup.c | Abrir uma cópia de projeto da beta, salvar e restaurar. Comparar parâmetros. Rodar `make quick TESTS="storage project cities"`. |
| Áudio e performance | mdma_voice.c, mdma_performance.c, mdma_returns.c | Repetir a mesma sequência e comparar o som esperado e o custo por bloco. Rodar `make quick TESTS="studio performance export"`. |
| Controles e telas | mdma_panel.c, mdma_lcd.c, mdma_map_lcd.c | Conferir entrada, edição e retorno nas três skins, incluindo LIST, MAP e MIXER quando afetados. Rodar `make quick TESTS="panel lab advanced router usb-playback"`. |

Se houver mudança de formato, definir compatibilidade e recuperação antes de conectar a edição à interface.

## 4. Validar a candidata

Seguir [docs/build.md](https://github.com/mdmarinato/MDMA/blob/v0.9.9/docs/build.md). Rodar a suíte de host com `make test`. Usar um manifesto correspondente à candidata para verificação e emulação. Com EMU_DIR configurado, comparar o relatório com a referência e investigar regressões. Repetir os casos relevantes de docs/hardware.md no FM-1 com a mesma imagem. Registrar resultados e pendências por requisito antes de propor integração.
