#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Two independent HTTP radio decks on a single, explicit stereo AUX output."""
import argparse
from array import array
from collections import deque
import math
import shutil
import subprocess
import sys
from threading import Event, Thread
import time
from urllib.parse import urlsplit

RATE, FRAMES, CHANNELS = 44100, 256, 2
BLOCK_BYTES = FRAMES * CHANNELS * 2
PRIME, CAPACITY, MAX_GAIN = 4, 24, 0.25
SILENCE = bytes(BLOCK_BYTES)
ACK = "RADIO_AB_TO_ONE_AUX_NO_LOOPBACK"


def radio_url(value):
    try:
        u = urlsplit(value)
        if u.scheme in ("http", "https") and u.hostname and u.username is None and u.password is None:
            _ = u.port
            if all(ord(ch) > 32 and ord(ch) != 127 for ch in value):
                return value
    except ValueError:
        pass
    raise argparse.ArgumentTypeError("Use an explicit HTTP(S) station URL without credentials or spaces.")


def decoder_command(executable, url):
    return [executable, "-nostdin", "-hide_banner", "-loglevel", "error",
            "-rw_timeout", "5000000", "-protocol_whitelist", "http,https,tcp,tls",
            "-i", radio_url(url), "-map", "0:a:0", "-vn", "-sn", "-dn",
            "-ac", str(CHANNELS), "-ar", str(RATE), "-c:a", "pcm_s16le", "-f", "s16le", "pipe:1"]


class Decoder:
    """One process and bounded queue per URL; the consumer never blocks."""
    def __init__(self, executable, url):
        self.queue = deque(maxlen=CAPACITY)
        self.stop_requested = Event()
        self.finished = False
        self.process = subprocess.Popen(decoder_command(executable, url), stdin=subprocess.DEVNULL,
                                        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.reader = Thread(target=self._read, daemon=True)
        self.reader.start()

    def _read(self):
        try:
            while not self.stop_requested.is_set():
                if len(self.queue) == CAPACITY:
                    self.stop_requested.wait(0.004)
                    continue
                block = self.process.stdout.read(BLOCK_BYTES)
                if len(block) != BLOCK_BYTES:
                    break
                if not self.stop_requested.is_set():
                    self.queue.append(block)
        except OSError:
            pass
        finally:
            self.finished = True

    def close(self):
        self.stop_requested.set()
        if self.process.poll() is None:
            self.process.terminate()
            try:
                self.process.wait(timeout=2)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait()
        self.reader.join(timeout=1)
        self.process.stdout.close()
        self.queue.clear()


class Deck:
    """Callback-owned state. Changing the input never reuses its old queue."""
    def __init__(self):
        self.owner = None
        self.primed = False
        self.gain = 0.0
        self.last = (0, 0)
        self.state = "parado"

    def take(self, owner):
        if owner is None:
            self.state = "parado"
            return None
        if not self.primed and len(owner.queue) < PRIME:
            self.state = "fim" if owner.finished else "acumulando"
            # Do not release an incomplete prime after an EOF.
            return None
        try:
            block = owner.queue.popleft()
        except IndexError:
            self.primed = False
            self.state = "fim" if owner.finished else "sem dados"
            return None
        self.primed = True
        self.state = "tocando"
        return block

    def mix(self, owner, target, bus):
        changed = self.owner is not owner
        if changed:
            self.owner = owner
            self.primed = False
        if changed and self.gain:
            # An intervening stopped snapshot need not have reached this
            # callback. Fade only the last old frame: never apply old gain
            # to a newly started decoder, even if it is already primed.
            self.state = "troca" if owner is not None else "parado"
            block = None
        else:
            block = self.take(owner)
        if block is None and self.gain == 0.0:
            return
        ramp_to = target if block is not None else 0.0
        delta = (ramp_to - self.gain) / FRAMES
        pcm = None
        if block is not None:
            pcm = array("h")
            pcm.frombytes(block)
        for frame in range(FRAMES):
            gain = self.gain + delta * (frame + 1)
            at = frame * 2
            left, right = self.last if pcm is None else (pcm[at], pcm[at+1])
            bus[at] += left * gain
            bus[at+1] += right * gain
        self.last = (0, 0) if pcm is None else (pcm[-2], pcm[-1])
        self.gain = ramp_to


class Mixer:
    def __init__(self):
        if sys.byteorder != "little":
            raise RuntimeError("Only little-endian PCM16 hosts are supported.")
        self.decks = Deck(), Deck()
        self.fault = None

    def render(self, owners, cross, trims, destination, frames, xrun=False):
        destination[:] = SILENCE if len(destination) == BLOCK_BYTES else bytes(len(destination))
        if self.fault:
            return False
        if xrun or frames != FRAMES or len(destination) != BLOCK_BYTES:
            self.fault = "XRUN" if xrun else "unexpected output format"
            return False
        bus = [0.] * (FRAMES * CHANNELS)
        for deck, owner, weight, trim in zip(self.decks, owners, (1.0-cross, cross), trims):
            deck.mix(owner, MAX_GAIN * weight * trim, bus)
        destination[:] = array("h", (round(v) for v in bus)).tobytes()
        return True


def number(value):
    n = float(value)
    if not math.isfinite(n) or not 0.0 <= n <= 1.0:
        raise ValueError("use um valor de 0 a 1")
    return n


class Inbox:
    """One keyboard writer; STOP and EOF never wait in the regular queue."""
    def __init__(self):
        self.sequence = 0
        self.stop_at = [0, 0]
        self.commands = deque()
        self.done = Event()

    def submit(self, words):
        self.sequence += 1
        if words == ["quit"]:
            self.done.set()
        elif words == ["stop", "a"] or words == ["stop", "b"]:
            self.stop_at[int(words[1] == "b")] = self.sequence
        elif len(self.commands) < 16:
            self.commands.append((self.sequence, words))
        else:
            return False
        return True

    def active(self, owners, started):
        if self.done.is_set():
            return None, None
        stop_a, stop_b = self.stop_at
        return (owners[0] if started[0] >= stop_a else None,
                owners[1] if started[1] >= stop_b else None)


def command_words(line):
    words = line.split()
    if words:
        words[0] = words[0].lower()
        if words[0] in ("start", "stop", "gain", "station") and len(words) > 1:
            words[1] = words[1].lower()
    return words


class Transport:
    """Control thread owns decoders; the callback sees one coherent snapshot."""
    def __init__(self, urls, decoder):
        self.urls = list(map(radio_url, urls))
        self.decoder = decoder
        self.inbox = Inbox()
        self.closing = [None, None]
        self.controls = (None, None), .5, (0., 0.), (0, 0)

    def active(self):
        owners, cross, trims, started = self.controls
        return self.inbox.active(owners, started), cross, trims

    def _detach(self, i, generation):
        owners, cross, trims, started = self.controls
        entries, values, tickets = list(owners), list(trims), list(started)
        old = entries[i]
        entries[i], values[i], tickets[i] = None, 0., generation
        # Publish the detach, mute and new generation before touching the old
        # decoder. The other decoder, trim, and crossfader never change here.
        self.controls = tuple(entries), cross, tuple(values), tuple(tickets)
        if old is not None:
            self.closing[i] = Thread(target=old.close)
            self.closing[i].start()

    def service_stop(self):
        for i, cutoff in enumerate(tuple(self.inbox.stop_at)):
            if self.controls[3][i] < cutoff:
                self._detach(i, cutoff)

    def command(self, ticket, words):
        owners, cross, trims, started = self.controls
        kind = words[0]
        if kind == "cross" and len(words) == 2:
            self.controls = owners, number(words[1]), trims, started
            return None
        if len(words) < 2 or words[1] not in ("a", "b"):
            raise ValueError("comando inválido")
        i = int(words[1] == "b")
        if ticket < self.inbox.stop_at[i] or self.inbox.done.is_set():
            return None
        if kind == "station" and len(words) == 3:
            # Invalid input leaves the sounding deck and generation untouched.
            url = radio_url(words[2])
            self._detach(i, ticket)
            self.urls[i] = url
            return f"{words[1].upper()} selecionado e parado; use start {words[1]}."
        if kind == "gain" and len(words) == 3:
            values = list(trims)
            values[i] = number(words[2])
            self.controls = owners, cross, tuple(values), started
            return None
        if kind == "start" and len(words) == 2:
            if owners[i] is not None:
                raise ValueError("pare o deck antes de reiniciar")
            if self.closing[i] is not None and self.closing[i].is_alive():
                raise ValueError("aguarde o decoder anterior encerrar")
            entries, values, tickets = list(owners), list(trims), list(started)
            entries[i] = self.decoder(self.urls[i])
            values[i], tickets[i] = 0., ticket
            self.controls = tuple(entries), cross, tuple(values), tuple(tickets)
            if ticket < self.inbox.stop_at[i] or self.inbox.done.is_set():
                self._detach(i, self.inbox.stop_at[i])
                return None
            return f"{words[1].upper()} iniciado mudo; confira status antes de subir."
        raise ValueError("comando inválido")

    def close(self):
        self.inbox.done.set()
        for i in range(2):
            self._detach(i, self.controls[3][i])
        for worker in self.closing:
            if worker is not None:
                worker.join()


def live(args):
    import sounddevice as sd

    executable = shutil.which("ffmpeg")
    if not executable:
        raise RuntimeError("ffmpeg must be on PATH.")
    device = sd.query_devices(args.output, "output")
    if sd.query_hostapis(device["hostapi"])["name"] != "Windows WASAPI":
        raise RuntimeError("Choose the explicit FM-1 Windows WASAPI output.")
    wasapi = sd.WasapiSettings(exclusive=True)
    sd.check_output_settings(device=args.output, channels=CHANNELS, dtype="int16",
                             samplerate=RATE, extra_settings=wasapi)
    mixer = Mixer()
    transport = Transport((args.a, args.b), lambda url: Decoder(executable, url))
    inbox = transport.inbox

    def keyboard():
        try:
            for line in sys.stdin:
                words = command_words(line)
                if words and not inbox.submit(words):
                    print("Fila cheia; comando recusado. STOP permanece disponível.", file=sys.stderr, flush=True)
                if inbox.done.is_set():
                    return
        finally:
            inbox.done.set()

    def callback(destination, frames, timestamp, status):
        del timestamp
        sources, position, gains = transport.active()
        if not mixer.render(sources, position, gains, destination, frames, bool(status)):
            raise sd.CallbackAbort

    stream = sd.RawOutputStream(device=args.output, samplerate=RATE, channels=CHANNELS,
                                dtype="int16", blocksize=FRAMES, extra_settings=wasapi,
                                callback=callback)
    try:
        if stream.samplerate != RATE or stream.blocksize != FRAMES:
            raise RuntimeError("Host did not open the required output format.")
        print(f"Saída [{args.output}] {device['name']} · ambos os decks começam mudos.",
              flush=True)
        print("Comandos: start a|b, stop a|b, station a|b URL, gain a|b 0..1, cross 0..1, status, quit.", flush=True)
        Thread(target=keyboard, daemon=True).start()
        stream.start()
        while not inbox.done.is_set() and stream.active:
            transport.service_stop()
            try:
                ticket, words = inbox.commands.popleft()
            except IndexError:
                time.sleep(0.01)
                continue
            try:
                if words == ["status"]:
                    _, cross, trims, _ = transport.controls
                    print(f"A={mixer.decks[0].state} B={mixer.decks[1].state} "
                          f"ganhos={trims} cross={cross:.2f}", flush=True)
                else:
                    notice = transport.command(ticket, words)
                    if notice:
                        print(notice, flush=True)
            except (argparse.ArgumentTypeError, OSError, ValueError) as e:
                print(f"Comando recusado: {e}", file=sys.stderr, flush=True)
        if mixer.fault or not stream.active:
            raise RuntimeError(f"Saída interrompida ({mixer.fault or 'dispositivo'}). Não há rearme automático.")
    except KeyboardInterrupt:
        pass
    finally:
        inbox.done.set()
        try:
            stream.abort()
        finally:
            try:
                stream.close()
            finally:
                transport.close()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--a", type=radio_url, required=True)
    parser.add_argument("--b", type=radio_url, required=True)
    parser.add_argument("--output", type=int, required=True)
    parser.add_argument("--ack", required=True, choices=[ACK])
    args = parser.parse_args(argv)
    if args.output < 0:
        parser.error("Choose a nonnegative, explicit output index.")
    try:
        live(args)
    except (OSError, RuntimeError, ImportError) as e:
        parser.exit(1, f"{e}\n")


if __name__ == "__main__":
    main()
