#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Analyze offline-export.mjs output. Requires NumPy, SciPy and FFmpeg."""
import json
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile


def db(amplitude):
    return round(20 * np.log10(max(abs(amplitude), 1e-12)), 2)


def analyze(path):
    rate, pcm = wavfile.read(path)
    assert rate == 44100 and pcm.ndim == 2 and pcm.shape[1] == 2
    pcm = pcm.astype(float) / 32768
    f, power = signal.welch(pcm, rate, nperseg=4096, axis=0)
    spectrum = power.sum(axis=1)
    result = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(path),
                             "-af", "loudnorm=print_format=json", "-f", "null", "-"],
                            check=True, capture_output=True, text=True)
    stats = json.loads(result.stderr[result.stderr.rindex("{"):result.stderr.rindex("}")+1])
    return dict(lufs=float(stats["input_i"]), true_peak_dbtp=float(stats["input_tp"]),
                sample_peak_dbfs=db(abs(pcm).max()), rms_dbfs=db(np.mean(pcm**2)**0.5),
                correlation=round(np.corrcoef(pcm.T)[0, 1], 4),
                below_150_pct=round(spectrum[f < 150].sum() * 100 / spectrum.sum(), 4),
                above_2000_pct=round(spectrum[f > 2000].sum() * 100 / spectrum.sum(), 4),
                above_5500_pct=round(spectrum[f > 5500].sum() * 100 / spectrum.sum(), 4),
                clipped_frames=int((abs(pcm).max(axis=1) >= 1).sum()))


def reconstruction():
    """Compare two reconstruction paths with a coherent 4 kHz test tone."""
    tone = np.sin(2*np.pi*4000*np.arange(11025)/11025)
    linear = np.interp(np.arange(44100)/4, np.arange(11026), np.r_[tone, 0])
    taps = signal.firwin(31, 0.5, window=("kaiser", 7.5))
    def twice(x):
        return signal.resample_poly(x, 2, 1, window=taps, padtype="wrap")
    def measure(x, delay):
        spectrum = abs(np.fft.rfft(x))*2/len(x)
        return dict(gain_db=db(spectrum[4000]), image_dbc=db(spectrum[7025]/spectrum[4000]),
                    causal_delay_frames=delay)
    return dict(linear=measure(linear, 0), halfband=measure(twice(twice(tone)), 45))


def oversampling():
    """Matched test signals for processing-rate experiments, not device captures."""
    results = {}
    for rate in (11025, 22050, 44100):
        t = np.arange(rate) / rate
        tone = np.sin(2*np.pi*2400*t)
        saturated = np.tanh(2.5*tone)
        spectrum = abs(np.fft.rfft(saturated))
        harmonic = np.arange(1, 1+int(rate/4800))*2400
        residual = np.delete(spectrum, harmonic)
        # Dotted-eighth delay and four real-time-equivalent comb lengths.
        delay = round(rate*.75)
        taps = [round(n*rate/11025) for n in (307,349,397,443)]
        # Keep the fundamental at 110 Hz and a 1.2 kHz corner while
        # varying the nonlinear stage and the time resolution of the taps.
        bass = signal.sawtooth(2*np.pi*110*t)
        filtered = signal.sosfilt(signal.butter(2, 1200, fs=rate, output="sos"), bass)
        bass_out = signal.resample_poly(np.tanh(2*filtered), 44100//rate, 1)
        echoes = np.zeros(rate)
        for n in taps:
            echoes[n::n] += .78**np.arange(1, 1+(rate-1)//n)
        results[rate] = dict(bass_rms_dbfs=db(np.mean(bass_out**2)**.5),
                             echo_energy_db=db(np.linalg.norm(echoes)),
                             tap_error_us=round(max(abs(n/rate-k/11025) for n,k in
                                 zip(taps, (307,349,397,443)))*1e6, 3),
                             delay_seconds=delay/rate, saturation_nonharmonic_dbc=db(np.linalg.norm(residual)/spectrum[2400]),
                             delay_bytes=2*delay, fdn_tap_bytes=2*sum(taps))
    return results


def phrases(records):
    result = {}
    for lane, name in [("1", "Bass"), ("2", "Pluck"), ("3", "Lead")]:
        result[name] = {}
        for legacy in (True, False):
            seq = [r["signatures"][lane] for r in records if r["legacy"] == legacy]
            assert len(seq) == 64
            result[name]["legacy" if legacy else "candidate"] = {
                field: len({json.dumps(s.get(field, s)) for s in seq})
                for field in ("onsets", "intervals", "accents", "combined")}
        # Group scenes with matching onsets within each city for listening tests.
        groups = {}
        for record in records:
            if not record["legacy"]:
                key = record["bank"], tuple(record["signatures"][lane]["onsets"])
                groups.setdefault(key, []).append(record["scene"])
        result[name]["sharedOnsets"] = [
            {"bank": bank, "scenes": scenes}
            for (bank, _), scenes in groups.items() if len(scenes) > 1
        ]
    return result


def main(folder):
    data = dict(voices={p.stem: analyze(p) for p in sorted(folder.glob("*.wav"))},
                reconstruction=reconstruction(), processing=oversampling(),
                phrases=phrases(json.loads((folder / "phrases.json").read_text())))
    print(json.dumps(data, indent=2, allow_nan=False))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
