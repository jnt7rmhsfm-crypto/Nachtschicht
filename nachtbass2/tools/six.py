#!/usr/bin/env python3
"""Six drafts: own sounds (recipes.py, fitted with fit.cpp) in the liked groove of draft 4 and in four related grooves. six.py <dir with fitted notes> <output dir>"""
import json, os, sys
import numpy as np
import hoertest as h, song_draft as s
SR = h.SR
KIT = lambda k: {'chop': f'{k}_chop', 'dark': f'{k}_dark', 'fall': f'{k}_fall', 'pull': f'{k}_fall', 'low': f'{k}_low', 'organ': f'{k}_organ'}
BEND = {'chop': (0, .02), 'dark': (0, .02), 'fall': (0, .02), 'pull': (3, .1), 'low': (0, .02), 'organ': (0, .02)}
A = s.FORM[:8]
# related grooves: same language (pair of chops, falling long note, pulled answer), other places and other bar starts
B = [[(0, 1.5, 0, .9, 'low'), (3, .8, 0, .9, 'dark'), (6, 2.7, 0, 1, 'fall'), (10, .6, 0, .6, 'chop'), (11, .8, 0, .9, 'chop'), (14, 1.6, 0, .95, 'dark')],
     [(2, .8, 0, .95, 'dark'), (3, .6, 0, .6, 'chop'), (6, 2.7, 3, 1, 'fall'), (10, 5.5, -2, 1, 'pull')],
     [(0, 1.5, 0, .9, 'low'), (3, .8, 0, .9, 'dark'), (6, 2.7, 0, 1, 'fall'), (10, .6, 0, .6, 'chop'), (11, .8, 0, .9, 'chop'), (14, 1.6, 3, .95, 'organ')],
     [(2, .8, 0, .95, 'dark'), (6, 3.7, -4, 1, 'pull'), (10, 2.6, -2, .95, 'fall'), (13, .6, -2, .6, 'chop'), (14, 1.7, 0, .95, 'dark')]]
C = [[(2, .9, 0, 1, 'organ'), (3, .6, 0, .6, 'chop'), (5, .8, 0, .85, 'organ'), (7, 2.6, 0, 1, 'low'), (11, .6, 0, .6, 'chop'), (13, .9, 3, .95, 'organ'), (14, 1.7, 0, .9, 'fall')],
     [(2, .9, 0, 1, 'organ'), (3, .6, 0, .6, 'chop'), (5, .8, 0, .85, 'organ'), (7, 2, 0, 1, 'low'), (10, 5.5, -2, 1, 'pull')],
     [(1, .6, 0, .6, 'chop'), (2, .9, 0, 1, 'organ'), (5, .8, 0, .85, 'organ'), (7, 2.6, 0, 1, 'low'), (11, .6, 0, .6, 'chop'), (13, .9, 3, .95, 'organ'), (14, 1.7, 0, .9, 'fall')],
     [(2, .9, 0, 1, 'organ'), (5, 2.7, 0, 1, 'fall'), (9, .8, -2, .9, 'dark'), (10, .6, -2, .6, 'chop'), (11, 2.7, -2, 1, 'low'), (14, .9, 3, .9, 'organ')]]
D = [[(3, 3.6, 0, 1, 'pull'), (7, .6, 0, .6, 'chop'), (10, .8, 0, .95, 'dark'), (13, 2.7, 0, 1, 'fall')],
     [(3, 3.6, 0, 1, 'pull'), (7, .6, 0, .6, 'chop'), (9, .8, 3, .9, 'dark'), (10, .6, 3, .6, 'chop'), (11, 4.7, -2, 1, 'pull')],
     [(2, .8, 0, .9, 'dark'), (3, 3.6, 0, 1, 'pull'), (10, .8, 0, .95, 'dark'), (13, 2.7, 0, 1, 'low')],
     [(3, 2.6, 0, 1, 'fall'), (7, .6, 0, .6, 'chop'), (9, 6.7, -4, 1, 'pull')]]
F = [[(1, .6, 0, .6, 'chop'), (2, .8, 0, .95, 'dark'), (3, .6, 0, .6, 'chop'), (6, .8, 0, .95, 'dark'), (7, .6, 0, .6, 'chop'), (9, 2.6, 0, 1, 'fall'), (13, .6, 0, .6, 'chop'), (14, 1.7, 0, 1, 'low')],
     [(1, .6, 0, .6, 'chop'), (2, .8, 0, .95, 'dark'), (3, .6, 0, .6, 'chop'), (6, .8, 0, .95, 'dark'), (7, .6, 0, .6, 'chop'), (9, .8, 3, .9, 'organ'), (10, .6, 3, .6, 'chop'), (11, 4.7, -2, 1, 'pull')],
     [(2, 1.6, 0, 1, 'low'), (5, .6, 0, .6, 'chop'), (6, .8, 0, .95, 'dark'), (7, .6, 0, .6, 'chop'), (9, 2.6, 0, 1, 'fall'), (13, .6, 0, .6, 'chop'), (14, 1.7, 0, 1, 'low')],
     [(1, .6, 0, .6, 'chop'), (2, .8, 0, .95, 'dark'), (5, 3.6, -4, 1, 'pull'), (10, .8, -2, .9, 'dark'), (11, .6, -2, .6, 'chop'), (12.9, 2.8, -2, 1, 'fall')]]
SET = [('k1', A, 'Groove wie Probe A'), ('k2', A, 'Groove wie Probe A'), ('k1', B * 2, 'beginnt auf der Eins'), ('k2', C * 2, 'kurze helle Töne im Wechsel'), ('k1', D * 2, 'viel Platz, lang gezogen'), ('k2', F * 2, 'rollend mit Chops')]
if __name__ == '__main__':
    src, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True); key = []
    for i, (kit, form, how) in enumerate(SET, 1):
        score = [e for n, b in enumerate(form) for e in s.bar(n, *b)]
        for a, b in zip(score, score[1:]): assert a[0] + a[1] <= b[0] + .01, (i, a, b)
        x = s.play({k: np.fromfile(f'{src}/{f}_e.raw', np.float32).astype(float) for k, f in KIT(kit).items()}, score, int(round(len(form) * 16 * s.STEP * SR)), BEND); s.mix(x, f'{out}/{i:02}.mp3'); key.append(dict(no=f'{i:02}', kit=kit, how=how))
    json.dump(key, open(f'{out}/key.json', 'w'), ensure_ascii=False, indent=1)
