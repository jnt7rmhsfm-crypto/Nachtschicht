#!/usr/bin/env python3
"""Stems and notes for the listening page. prototype_page.py <render dir> <page dir> <seed>
Every stem carries 0.25 s of the loop before and after itself, so the page loops inside the file and MP3 padding is never heard."""
import json, os, subprocess, sys
import numpy as np
import hoertest as h
from trims import level
h.BPM = 126; BASS, TOTAL = -16.5, .64
src, out, seed = sys.argv[1:4]; pad = h.SR // 4; os.makedirs(out + '/a', exist_ok=True)
raw = lambda n: np.fromfile(f'{src}/{n}.raw', np.float32).reshape(-1, 2).astype(float)
def stem(name, x):
    assert abs(x[:, 0] - x[:, 1]).max() < 1e-4, name + ' is not mono'
    x = (np.concatenate([x[-pad:], x, x[:pad]]) * TOTAL)[:, 0].astype(np.float32)
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(h.SR), '-ac', '1', '-i', '-', '-c:a', 'libmp3lame', '-b:a', '160k', '-map_metadata', '-1', f'{out}/a/{name}.mp3'], input=x.tobytes(), check=True)
grooves = [g for g in json.load(open(f'{src}/grooves.json')) if g['id'].startswith(f'seed{seed}_')]; n = 0; loud = []
for g in range(1, 5):
    for k in range(1, 4):
        i = f'seed{seed}_G{g}_S{k}'; both = raw(i); h.write('/tmp/page.wav', both); gain = 10 ** ((BASS - level('/tmp/page.wav')) / 20); n = len(both)
        stem(f'g{g}s{k}f', raw(i + '_f') * gain); stem(f'g{g}s{k}a', raw(i + '_a') * gain)
        h.write('/tmp/page.wav', (both * gain + h.drums(n)) * TOTAL); loud.append(h.lufs('/tmp/page.wav'))
stem('kick', h.drums(n))
json.dump({'seconds': n / h.SR, 'pad': pad / h.SR, 'bpm': h.BPM, 'grooves': [{k: g[k] for k in ('family', 'form', 'roles')} for g in grooves]}, open(f'{out}/grooves.json', 'w'), separators=(',', ':'))
print('loudness', min(l for l, _ in loud), max(l for l, _ in loud), 'peak', max(p for _, p in loud))
