#!/usr/bin/env python3
"""Mixes the six drafts. preview.py <preview program> <output dir> [round2]. Same kick, each draft its own percussion."""
import os, subprocess, sys, tempfile
import numpy as np
import hoertest as h
from trims import level
PERC = ['..x...x...x...x.', '...x..x....x..x.', '..x..x....x..x..', '.x....x..x....x.', '......x..x......', '...x......x..x..']   # rim per sixteenth
if __name__ == '__main__':
    program, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        for i, line in enumerate(subprocess.run([program, sys.argv[3] if len(sys.argv) > 3 else 'loops', d], capture_output=True, text=True, check=True).stdout.splitlines()):
            no, bpm, name = line.split(';'); h.BPM = float(bpm); b = h.read(f'{d}/{no}.wav'); n = len(b); step = 15 / h.BPM * h.SR
            perc = np.zeros(n); t = np.arange(int(.05 * h.SR)) / h.SR; f = [1700, 820, 1150, 1400, 620, 950][i]
            hit = np.sin(2 * np.pi * f * t) * np.exp(-t / .009) * np.minimum(1, t / .0005)
            for k in range(int(round(n / step))):
                if PERC[i][k % 16] == 'x': perc[(int(k * step) + np.arange(len(t))) % n] += .07 * hit
            x = b * 10 ** ((-16.5 - level(f'{d}/{no}.wav')) / 20) + h.drums(n) + perc[:, None]
            h.write(f'{d}/m.wav', x); x *= 10 ** ((-15 - h.lufs(f'{d}/m.wav')[0]) / 20); h.write(f'{d}/m.wav', x); l, pk = h.lufs(f'{d}/m.wav')
            file = f"{no}_{name.replace(', ', '_').replace(' ', '_')}"; h.write(f'{out}/{file}.mp3', x); os.replace(f'{d}/{no}.mid', f'{out}/{file}.mid')
            print(file, f'{bpm} BPM, {n / h.SR:.1f} s, {l:.1f} LUFS, peak {pk:.1f} dB', 'finite' if np.isfinite(x).all() else 'NOT FINITE')
