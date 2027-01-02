#!/usr/bin/env python3
"""Listening files of the prototype. prototype_mix.py <render dir> <output dir> <first seed> [more seeds]
Every bass gets the same loudness against the same test drums, every finished file the same total loudness.
Nothing is picked: all four grooves with all three sounds of every given seed are written."""
import json, os, shutil, subprocess, sys
import numpy as np
import hoertest as h
from trims import level
h.BPM = 126; BASS, FINAL, SOLO = -16.5, -17.0, -20.0
src, out, seeds = sys.argv[1], sys.argv[2], sys.argv[3:]
tmp = '/tmp/prototype_mix.wav'; log = []
raw = lambda n: np.fromfile(f'{src}/{n}.raw', np.float32).reshape(-1, 2).astype(float)
def even(x, goal): h.write(tmp, x); return x * 10 ** ((goal - level(tmp)) / 20)
def save(path, x, goal=FINAL):
    x = even(x, goal); os.makedirs(os.path.dirname(path), exist_ok=True); f = path + '.f.wav'; h.write(f, x)
    lufs, peak = h.lufs(f); subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', f, '-c:a', 'pcm_s16le', '-dither_method', 'triangular', path], check=True); os.remove(f)
    log.append({'file': os.path.relpath(path, out), 'lufs': round(lufs, 1), 'peak_dbfs': round(peak, 1), 'seconds': round(len(x) / h.SR, 2)}); assert peak < 0, path
mix = lambda b: even(b, BASS) + h.drums(len(b))
for s in seeds:
    first = s == seeds[0]; top = out if first else f'{out}/6_Weitere_Seeds/Seed{s}'
    for g in range(1, 5):
        for k in range(1, 4):
            b = raw(f'seed{s}_G{g}_S{k}'); save(f'{top}/1_Mit_Testkick/G{g}_S{k}.wav', mix(b))
            if first: save(f'{top}/2_Nur_Bass/G{g}_S{k}.wav', b, SOLO)
        if first:
            for r in 'ABCD':
                for k in range(1, 4): save(f'{top}/3_A_B_C_D/G{g}_{r}_S{k}.wav', mix(raw(f'seed{s}_G{g}_{r}_S{k}')))
        os.makedirs(f'{top}/5_MIDI', exist_ok=True)
        for r in ['', '_A', '_B', '_C', '_D']: shutil.copy(f'{src}/seed{s}_G{g}{r}.mid', f'{top}/5_MIDI/G{g}{r}.mid')
s = seeds[0]; bar = round(240 / h.BPM * h.SR)
for g in range(1, 5): save(f'{out}/4_Direktvergleich/Gleiche_Noten_G{g}_Sounds_1_2_3.wav', np.concatenate([mix(raw(f'seed{s}_G{g}_S{k}'))[:4 * bar] for k in range(1, 4)]))
for k in range(1, 4): save(f'{out}/4_Direktvergleich/Gleicher_Sound_S{k}_Grooves_1_2_3_4.wav', np.concatenate([mix(raw(f'seed{s}_G{g}_S{k}'))[:4 * bar] for g in range(1, 5)]))
json.dump({'bpm': 126, 'key': 'A minor', 'seeds': seeds, 'files': log}, open(f'{out}/messwerte.json', 'w'), indent=1)
for part in ('2_Nur_Bass', ''): L = [x['lufs'] for x in log if ('2_Nur' in x['file']) == bool(part)]; print(part or 'with kick', len(L), 'files, LUFS', min(L), max(L))
print('highest peak', max(x['peak_dbfs'] for x in log))
