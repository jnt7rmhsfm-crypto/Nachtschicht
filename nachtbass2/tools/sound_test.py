#!/usr/bin/env python3
"""Renders the picked sounds for rating. sound_test.py <candidates program> <output dir> sound:variant ...
Two bars of bass alone, then four bars with the same drums for all. Order is shuffled with a fixed seed."""
import json, os, random, subprocess, sys
import numpy as np
import hoertest as h
from trims import level
if __name__ == '__main__':
    program, out, picks = sys.argv[1], sys.argv[2], sys.argv[3:]; random.Random(2).shuffle(picks); os.makedirs(f'{out}/audio', exist_ok=True); w = f'{out}/work'; os.makedirs(w, exist_ok=True)
    lines = subprocess.run([program, 'make', w, *picks], capture_output=True, text=True, check=True).stdout.splitlines(); open(f'{w}/list.txt', 'w').write('\n'.join(lines)); key = []
    for line, pick in zip(lines, picks):
        no, name, phrase = line.split(';'); b = h.read(f'{w}/phrase_{no}.wav'); d = h.drums(len(b)); d[:len(b) // 3] = 0
        x = b * 10 ** ((-16.5 - level(f'{w}/phrase_{no}.wav')) / 20) + d; h.write(f'{w}/m.wav', x); x *= 10 ** ((-18 - h.lufs(f'{w}/m.wav')[0]) / 20); h.write(f'{out}/audio/{no}.mp3', x)
        l, pk = h.lufs(f'{out}/audio/{no}.mp3'); j = np.abs(np.diff(b[:, 0])).max() / np.abs(b).max(); key.append(dict(no=no, pick=pick, type=name, phrase=phrase)); print(no, pick, name, '|', phrase, f'| {len(x) / h.SR:.1f} s {l:.1f} LUFS peak {pk:.1f} step {j:.2f}', 'finite' if np.isfinite(x).all() else 'NOT FINITE')
    json.dump(key, open(f'{out}/key.json', 'w'), ensure_ascii=False, indent=1)
