#!/usr/bin/env python3
"""Three plain drafts: one round bass each, few notes, relaxed. easy.py recipes <dir>, then fit.cpp, then easy.py render <dir> <output dir> <round>"""
import sys
import numpy as np
import hoertest as h, song_draft as s
from recipes import note
SR = h.SR; SWING = .16
R = {'Rund': ({1: 0, 2: -6, 3: -12, 4: -17, 5: -23}, .6, 2, .02, 14, None, 0),
     'Warm': ({1: 0, 2: -3, 3: -8, 4: -10, 6: -18}, .6, 1, .015, 14, None, 0),
     'Weich_gezupft': ({1: 0, 2: -7, 3: -5, 4: -12, 5: -15, 6: -20}, .6, 2.5, .025, 26, None, 0)}
# second round: around the favourite "Rund"
R |= {'Rund_tief': ({1: 0, 2: -9, 3: -11, 4: -20}, .6, 3, .025, 14, None, 0),
      'Rund_kurz': ({1: 0, 2: -5, 3: -14, 4: -14, 5: -22}, .6, 2, .015, 30, None, 0),
      'Rund_offen': ({1: 0, 2: -7, 3: -9, 4: -15, 5: -18, 6: -24}, .6, 1.5, .03, 8, None, 0)}
SETS = {'1': ['Rund', 'Warm', 'Weich_gezupft'], '2': ['Rund_tief', 'Rund_kurz', 'Rund_offen']}
G = {'Rund': [[(2, 1.6, 0, 1), (6, 1.6, 0, .9), (10, 1.6, 0, 1), (14, 1.6, 0, .9)], [(2, 1.6, 0, 1), (6, 1.6, 0, .9), (9, .7, 0, .55), (10, 1.6, 3, 1), (14, 1.6, -2, .95)]],
     'Warm': [[(3, 1.5, 0, .9), (6, 2.6, 0, 1), (11, .8, 0, .7), (14, 1.7, -2, .95)], [(3, 1.5, 0, .9), (6, 2.6, 0, 1), (10, 3.6, 3, .95)]],
     'Weich_gezupft': [[(2, .8, 0, .95), (3, .6, 0, .6), (5, 2.7, 0, 1), (13, 2.6, 0, .95)], [(2, .8, 0, .95), (3, .6, 0, .6), (5, 2.7, 0, 1), (9, 4.8, -2, .95)]],
     'Rund_tief': [[(2, 1.7, 0, 1), (6, 3.4, 0, .95), (14, 1.7, 0, .95)], [(2, 1.7, 0, 1), (6, 3.4, 0, .95), (11, .7, -2, .6), (12.8, 2.9, -2, .95)]],
     'Rund_kurz': [[(2, .9, 0, 1), (5, .8, 0, .65), (6, 1.3, 0, .95), (10, .9, 0, 1), (14, 1.3, 3, .95)], [(2, .9, 0, 1), (5, .8, 0, .65), (6, 1.3, 0, .95), (10, .9, -2, .95), (14, 1.3, 0, .95)]],
     'Rund_offen': [[(0, 1.6, 0, .9), (3, 2.4, 0, 1), (10, 1.6, 0, .95), (14, 1.6, 0, .85)], [(0, 1.6, 0, .9), (3, 2.4, 0, 1), (10, 1.6, 3, .95), (13, 2.5, -2, .95)]]}
if __name__ == '__main__':
    if sys.argv[1] == 'recipes':
        for n, r in R.items(): note(*r).astype(np.float32).tofile(f'{sys.argv[2]}/{n}.raw')
    else:
        for i, n in enumerate(SETS[sys.argv[4]], 1):
            x = np.fromfile(f'{sys.argv[2]}/{n}_e.raw', np.float32).astype(float); score = [(b * 16 + a + SWING * (a % 2), l, p, v, 'b') for b in range(8) for a, l, p, v in G[n][b % 2]]
            s.mix(s.play({'b': x}, score, int(round(8 * 16 * s.STEP * SR)), {'b': (0, .02)}), f'{sys.argv[3]}/{i}_{n}.mp3')
