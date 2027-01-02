#!/usr/bin/env python3
"""Two independent layers: the base bass and a second full bass with its own sound and its own pattern. two_layers.py recipes <dir>, then fit.cpp, then two_layers.py render <dir> <output dir>
Each draft: 4 bars base alone, 4 bars second bass alone, 8 bars both."""
import sys
import numpy as np
import hoertest as h, song_draft as s
import easy
from recipes import note
SR = h.SR; ROOT = -5; LEVEL = .85
R = {'L2_Saegezahn': ({1: 0, 2: -3, 3: -5, 4: -7, 5: -9, 6: -11, 7: -13, 8: -15, 10: -18}, .25, 2, .02, 45, None, 0),
     'L2_Orgel': ({1: 0, 2: -1, 3: -4, 4: -5, 6: -9, 8: -14}, .22, 1, .012, 18, None, 0),
     'L2_Hohl': ({1: 0, 3: -4, 5: -8, 7: -12, 9: -17}, .20, 3, .02, 35, None, 0)}
# second bass, two bars: step, length, pitch against the root, velocity. An octave above the base
P = {'1_Saegezahn': ('1_Tief_rollend', [(3, .9, 12, 1), (4, .7, 12, .6), (7, 1.7, 15, 1), (10, .9, 12, .85), (19, .9, 12, 1), (20, .7, 12, .6), (23, 1.7, 10, 1), (26, 2.7, 12, .95)]),
     '2_Orgel': ('2_Tief_warm', [(8, .9, 12, 1), (9, .7, 12, .6), (11, .9, 15, .95), (12, 1.6, 12, 1), (16, 1.5, 10, .95), (19, 1.6, 12, 1), (24, .9, 12, 1), (27, .9, 7, .85), (28, 2.7, 10, 1)]),
     '3_Hohl': ('3_Tief_rollend', [(0, .9, 12, 1), (3, .9, 12, .7), (6, .9, 15, 1), (9, .9, 12, .75), (12, 1.6, 10, 1), (18, .9, 12, 1), (21, .9, 12, .7), (24, .9, 15, 1), (27, 2.6, 12, .95)])}
def body(x): F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); return np.fft.irfft(F * (1 + (10 ** (5 / 20) - 1) / (1 + (100 / np.maximum(f, 1)) ** 6)), len(x))
if __name__ == '__main__':
    d = sys.argv[2]
    if sys.argv[1] == 'recipes':
        for n, r in R.items(): note(*r).astype(np.float32).tofile(f'{d}/{n}.raw')
    else:
        load = lambda n: np.fromfile(f'{d}/{n}_e.raw', np.float32).astype(float); N = int(round(16 * 16 * s.STEP * SR)); sw = lambda b, a: b * 16 + a + easy.SWING * (a % 2)
        for name, (base, pat) in P.items():
            low = s.play({'b': body(load(base[2:]))}, [(sw(b, a), l, p + ROOT, v, 'b') for b in range(16) if b not in range(4, 8) for a, l, p, v in easy.G[base][b % 2]], N, {'b': (0, .02)})
            top = s.play({'a': load('L2_' + name[2:])}, [(sw(b, a), l, p + ROOT, v * LEVEL, 'a') for b in range(4, 16, 2) for a, l, p, v in pat], N, {'a': (0, .02)})
            s.mix(low + top, f'{sys.argv[3]}/{name}.mp3'); e = lambda x: 10 * np.log10(np.mean(x[N // 2:] ** 2)); print('   second bass against base, dB', round(e(top) - e(low), 1))
