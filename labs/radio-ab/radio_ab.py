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
    owners = (None, None)
    urls = (args.a, args.b)
    cross, trims = 0.5, (0.0, 0.0)
    started = (0, 0)
    controls = owners, cross, trims, started
    inbox = Inbox()
    closing = [None, None]

    def stop(i):
        nonlocal owners, trims, controls
        old = owners[i]
        entries, values = list(owners), list(trims)
        entries[i], values[i] = None, 0.0
        owners, trims = tuple(entries), tuple(values)
        controls = owners, cross, trims, started
        if old is not None:
            closing[i] = Thread(target=old.close)
            closing[i].start()

    def keyboard():
        try:
            for line in sys.stdin:
                words = line.strip().lower().split()
                if words and not inbox.submit(words):
                    print("Fila cheia; comando recusado. STOP permanece disponível.", file=sys.stderr, flush=True)
                if inbox.done.is_set():
                    return
        finally:
            inbox.done.set()

    def callback(destination, frames, timestamp, status):
        del timestamp
        sources, position, gains, generations = controls
        if not mixer.render(inbox.active(sources, generations), position, gains,
                            destination, frames, bool(status)):
            raise sd.CallbackAbort

    stream = sd.RawOutputStream(device=args.output, samplerate=RATE, channels=CHANNELS,
                                dtype="int16", blocksize=FRAMES, extra_settings=wasapi,
                                callback=callback)
    try:
        if stream.samplerate != RATE or stream.blocksize != FRAMES:
            raise RuntimeError("Host did not open the required output format.")
        print(f"Saída [{args.output}] {device['name']} · ambos os decks começam mudos.",
              flush=True)
        print("Comandos: start a|b, stop a|b, gain a|b 0..1, cross 0..1, status, quit.", flush=True)
        Thread(target=keyboard, daemon=True).start()
        stream.start()
        while not inbox.done.is_set() and stream.active:
            for i, cutoff in enumerate(tuple(inbox.stop_at)):
                if owners[i] is not None and started[i] < cutoff:
                    stop(i)
            try:
                ticket, words = inbox.commands.popleft()
            except IndexError:
                time.sleep(0.01)
                continue
            try:
                command = words[0]
                if words == ["status"]:
                    print(f"A={mixer.decks[0].state} B={mixer.decks[1].state} "
                          f"ganhos={trims} cross={cross:.2f}", flush=True)
                elif command == "cross" and len(words) == 2:
                    cross = number(words[1])
                elif len(words) >= 2 and words[1] in ("a", "b"):
                    i = int(words[1] == "b")
                    if ticket < inbox.stop_at[i]:
                        continue
                    if command == "gain" and len(words) == 3:
                        values = list(trims)
                        values[i] = number(words[2])
                        trims = tuple(values)
                    elif command == "start" and len(words) == 2:
                        if owners[i] is not None:
                            raise ValueError("pare o deck antes de reiniciar")
                        if closing[i] is not None and closing[i].is_alive():
                            raise ValueError("aguarde o decoder anterior encerrar")
                        entries = list(owners)
                        values = list(trims)
                        generations = list(started)
                        entries[i] = Decoder(executable, urls[i])
                        values[i], generations[i] = 0.0, ticket
                        trims, started, owners = tuple(values), tuple(generations), tuple(entries)
                        print(f"{words[1].upper()} iniciado mudo; confira status antes de subir.", flush=True)
                    else:
                        raise ValueError("comando inválido")
                else:
                    raise ValueError("comando inválido")
            except (OSError, ValueError) as e:
                print(f"Comando recusado: {e}", file=sys.stderr, flush=True)
            controls = owners, cross, trims, started
        if mixer.fault or not stream.active:
            raise RuntimeError(f"Saída interrompida ({mixer.fault or 'dispositivo'}). Não há rearme automático.")
    except KeyboardInterrupt:
        pass
    finally:
        inbox.done.set()
        controls = (None, None), cross, (0., 0.), started
        try:
            stream.abort()
        finally:
            try:
                stream.close()
            finally:
                for decoder in owners:
                    if decoder is not None:
                        decoder.close()
                for worker in closing:
                    if worker is not None:
                        worker.join()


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
