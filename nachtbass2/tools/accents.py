#!/usr/bin/env python3
"""A base bass that runs almost all the time, and short accents from other bass sounds above it. accents.py recipes <dir>, then fit.cpp, then accents.py render <dir> <output dir>
Each draft: four bars of the base alone, then eight bars with the accents. The accents have nothing below 130 Hz, so the base keeps the low end."""
import sys
import numpy as np
import hoertest as h, song_draft as s
import easy
from recipes import note
SR = h.SR
R = {'Akz_Pluck':  ({2: 0, 4: -6, 6: -9, 8: -14, 10: -18}, .12, 1, .01, 50, None, 0),
     'Akz_Hohl':   ({2: 0, 6: -7, 10: -13, 14: -19}, .10, 1, .01, 40, None, 0),
     'Akz_Orgel':  ({2: 0, 3: -3, 4: -6, 8: -11}, .15, 0, .01, 20, None, 0),
     'Akz_Knurr':  ({2: 0, 3: -2, 4: -3, 5: -5, 6: -7, 7: -9, 8: -12}, .18, 1, .01, 50, None, 0)}
# accents per bar, four bars long: step, length, pitch against the root, velocity, sound
A = {'1_Plucks': ('1_Tief_rollend', [[(4, .8, 12, 1, 'Akz_Pluck'), (9, .8, 12, .8, 'Akz_Pluck'), (12, .8, 12, 1, 'Akz_Pluck')]] * 3 + [[(4, .8, 12, 1, 'Akz_Pluck'), (8, 1.4, 3, 1, 'Akz_Knurr'), (12, 1.4, 0, 1, 'Akz_Knurr')]]),
     '2_Hohl': ('2_Tief_warm', [[(3, .8, 12, 1, 'Akz_Hohl'), (11, .8, 12, .9, 'Akz_Hohl')], [(3, .8, 12, 1, 'Akz_Hohl'), (8, .8, 15, 1, 'Akz_Hohl'), (11, .8, 12, .9, 'Akz_Hohl')]] * 2),
     '3_Antwort': ('3_Tief_rollend', [[(5, .8, 12, .7, 'Akz_Orgel')], [(8, .9, 12, 1, 'Akz_Orgel'), (9, .8, 12, .7, 'Akz_Orgel'), (12, 1.4, 10, 1, 'Akz_Orgel')], [(5, .8, 12, .7, 'Akz_Orgel')], [(4, 1.4, 0, 1, 'Akz_Knurr'), (8, .9, 12, 1, 'Akz_Orgel'), (12, 1.4, 15, 1, 'Akz_Orgel')]])}
LEVEL = {'Akz_Pluck': .36, 'Akz_Hohl': .36, 'Akz_Orgel': .36, 'Akz_Knurr': .42}; ROOT = -5
if __name__ == '__main__':
    d = sys.argv[2]
    if sys.argv[1] == 'recipes':
        for n, r in R.items(): note(*r).astype(np.float32).tofile(f'{d}/{n}.raw')
    else:
        load = lambda n: np.fromfile(f'{d}/{n}_e.raw', np.float32).astype(float)
        def highpass(x): F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); return np.fft.irfft(F / (1 + (115 / np.maximum(f, 1)) ** 8), len(x))
        def body(x): F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); return np.fft.irfft(F * (1 + (10 ** (5 / 20) - 1) / (1 + (100 / np.maximum(f, 1)) ** 6)), len(x))      # overtones 5 dB up, like a higher Biss level
        smp = {n: highpass(load(n)) for n in R}; N = int(round(12 * 16 * s.STEP * SR)); sw = lambda b, a: b * 16 + a + easy.SWING * (a % 2)
        for name, (base, acc) in A.items():
            g = easy.G[base]; low = s.play({'b': body(load(base[2:]))}, [(sw(b, a), l, p + ROOT, v, 'b') for b in range(12) for a, l, p, v in g[b % 2]], N, {'b': (0, .02)})
            top = s.play(smp, [(sw(b, a), l, p + ROOT, v * LEVEL[k], k) for b in range(4, 12) for a, l, p, v, k in acc[b % 4]], N, {k: (0, .02) for k in smp})
            s.mix(low + top, f'{sys.argv[3]}/{name}.mp3'); on = np.abs(top[:, 0]) > 1e-3; print('   accents against base, dB', round(10 * np.log10(np.mean(top[on] ** 2) / np.mean(low ** 2)), 1))
