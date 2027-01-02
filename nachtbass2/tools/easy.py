#!/usr/bin/env python3
"""Three plain drafts: one round bass each, few notes, relaxed. easy.py recipes <dir>, then fit.cpp, then easy.py render <dir> <output dir>"""
import sys
import numpy as np
import hoertest as h, song_draft as s
from recipes import note
SR = h.SR; SWING = .16
R = {'Rund': ({1: 0, 2: -6, 3: -12, 4: -17, 5: -23}, .6, 2, .02, 14, None, 0),
     'Warm': ({1: 0, 2: -3, 3: -8, 4: -10, 6: -18}, .6, 1, .015, 14, None, 0),
     'Weich_gezupft': ({1: 0, 2: -7, 3: -5, 4: -12, 5: -15, 6: -20}, .6, 2.5, .025, 26, None, 0)}
G = {'Rund': [[(2, 1.6, 0, 1), (6, 1.6, 0, .9), (10, 1.6, 0, 1), (14, 1.6, 0, .9)], [(2, 1.6, 0, 1), (6, 1.6, 0, .9), (9, .7, 0, .55), (10, 1.6, 3, 1), (14, 1.6, -2, .95)]],
     'Warm': [[(3, 1.5, 0, .9), (6, 2.6, 0, 1), (11, .8, 0, .7), (14, 1.7, -2, .95)], [(3, 1.5, 0, .9), (6, 2.6, 0, 1), (10, 3.6, 3, .95)]],
     'Weich_gezupft': [[(2, .8, 0, .95), (3, .6, 0, .6), (5, 2.7, 0, 1), (13, 2.6, 0, .95)], [(2, .8, 0, .95), (3, .6, 0, .6), (5, 2.7, 0, 1), (9, 4.8, -2, .95)]]}
if __name__ == '__main__':
    if sys.argv[1] == 'recipes':
        for n, r in R.items(): note(*r).astype(np.float32).tofile(f'{sys.argv[2]}/{n}.raw')
    else:
        for i, n in enumerate(R, 1):
            x = np.fromfile(f'{sys.argv[2]}/{n}_e.raw', np.float32).astype(float); score = [(b * 16 + a + SWING * (a % 2), l, p, v, 'b') for b in range(8) for a, l, p, v in G[n][b % 2]]
            s.mix(s.play({'b': x}, score, int(round(8 * 16 * s.STEP * SR)), {'b': (0, .02)}), f'{sys.argv[3]}/{i}_{n}.mp3')
