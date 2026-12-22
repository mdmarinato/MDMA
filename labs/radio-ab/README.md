# Rádio A/B · mixer experimental no host

Dois links de rádio, dois decodificadores FFmpeg e dois buffers PCM16 estéreo
de capacidade fixa. A/B têm ganho e STOP separados; o crossfader linear
não aumenta B automaticamente se A cair. A saída é **um** estéreo AUX.
O groove e o transporte do FM-1 continuam locais. Isso **não** adiciona
dois canais de rádio nativos, cue em fones, dois EQs ou captura por deck
no FM-1. O segundo anel nativo de 49.152 B excederia a reserva atual de
45.628 B no pool, mesmo antes dos metadados.

## Provas sem dispositivo

```sh
python3 -B labs/radio-ab/test_radio_ab.py
# Opcional com FFmpeg instalado: só servidor HTTP próprio em loopback.
python3 -B labs/radio-ab/test_radio_ab.py --ffmpeg-loopback
```

Os testes validam preservação estéreo, rampa, crossfader, perda A/B,
substituição sem herdar ganho, STOP mesmo com fila cheia e mute após XRUN.
O teste com FFmpeg decodifica dois WAV estéreo servidos simultaneamente
no próprio host. Não depende de rádio público, conta, cabo ou placa.

## Windows WASAPI de bancada

Requer CPython, FFmpeg no PATH e Python SoundDevice. O software não instala
dependências, não abre estação sem comando `start`, não detecta a rota
automaticamente, não reabre a saída e não requer MIDI, captura ou
permissão para gravar projetos. Mantenha desligados loopback e monitor
do sistema/DAW. Não execute o AUX Remote DSP concorrendo pela mesma saída.
Em Windows, `python -m sounddevice` lista as portas. Escolha o índice de
saída WASAPI do FM-1 explicitamente e confirme a ligação física.

```powershell
python labs/radio-ab/radio_ab.py --a 'URL_HTTP_A' --b 'URL_HTTP_B' --output INDICE --ack RADIO_AB_TO_ONE_AUX_NO_LOOPBACK
```

Com volume físico baixo e retorno USB começando mudo: `start a`, `start b`,
`status`, `gain a 0.2`, `gain b 0.2`, `cross 0.5`. Depois de confirmar
as rotas, vá aos extremos (`cross 0` e `cross 1`). `stop a` deve deixar B
intacto na posição atual, sem reequilibrar. `start a` começa novamente
mudo. Para trocar só A sem fechar a saída, use `station a URL_HTTP_NOVA`: a URL é validada, A para, o ganho de A volta a zero e B não muda. Use `start a` após o encerramento do decoder anterior e suba o ganho deliberadamente. Caminho e parâmetros da URL preservam maiúsculas. `quit` termina. Em qualquer pico ou retorno inesperado, mute o USB
no próprio FM-1 antes de seguir; em falha de formato/XRUN, rearme manual.

A soma digital dos decks não ultrapassa 25% da escala PCM (aprox. −12 dBFS)
antes de somar com o groove no aparelho. Não é garantia de nível acústico.
A rampa usa um bloco; a fila de cada deck aceita até 24 blocos de 256 frames.
O tempo de buffer do decodificador, rede ou driver não foi medido. HLS com
arquivos locais e playlists criptografadas não fazem parte do recorte
validado; não adapte o comando para aceitar URLs privadas ou com credenciais.
Nenhum endpoint Windows ou FM-1 foi testado neste checkpoint.
