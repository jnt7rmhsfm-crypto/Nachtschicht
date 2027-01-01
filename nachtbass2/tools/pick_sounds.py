#!/usr/bin/env python3
"""Picks the set of candidates that differ most, one per type, among those that pass the limits.
pick_sounds.py <pool dir> <folder with reference one-shots in C> <how many>
Only differences are measured. Whether a sound is good is decided by listening."""
import glob, sys
from multiprocessing import Pool
import numpy as np
from measure_sounds import describe, load
def one(p): return describe(load(p))
if __name__ == '__main__':
    d, rf, want = sys.argv[1], sys.argv[2], int(sys.argv[3]); L = [l.strip().split(';') for l in open(f'{d}/list.txt')]
    with Pool() as p: D = p.map(one, [f'{d}/note_{n[0]}.wav' for n in L], 32)
    R = [describe(load(p)) for p in sorted(glob.glob(rf + '/*_C.wav'))]; RV = np.array([r['v'] for r in R])
    V = np.array([x['v'] for x in D]); T = np.array([int(n[0].split('_')[0]) for n in L]); ref = np.abs(V[:, None] - RV[None]).mean(2).min(1)
    organ = T == 6
    ok = np.array([np.isfinite(x['v']).all() and (x['low'] > -9 or o) and x['high'] < -26 and x['mid'] < (-2 if o else -4) and x['env'][-1] > -20 and (x['mid'] > -45) for x, o in zip(D, organ)])
    ok &= np.array([x['dirt'] < (-17 if t in (10, 11, 12) else -24) for x, t in zip(D, T)])     # no noise or beating between the harmonics, falling notes smear a little
    ok &= ref < 6.5                                                        # not further from the references than they are from each other
    I = np.where(ok)[0]; print('bestanden', len(I), 'von', len(L), 'Arten', len(set(T[I]))); M = np.abs(V[I][:, None] - V[I][None]).mean(2).astype(np.float32); Ti = T[I]
    rng = np.random.default_rng(1); best = (-1, None)
    for start in range(60):
        s = [int(rng.integers(len(I)))]
        while len(s) < want:
            m = M[s].min(0) - .15 * ref[I]; m[np.isin(Ti, Ti[s])] = -9; j = int(m.argmax())
            if m[j] == -9: break
            s.append(j)
        for _ in range(6):
            for k in range(len(s)):
                rest = s[:k] + s[k + 1:]; m = M[rest].min(0) - .15 * ref[I]; m[np.isin(Ti, Ti[rest])] = -9; s[k] = int(m.argmax())
        q = M[np.ix_(s, s)][np.triu_indices(len(s), 1)]; 
        if q.min() > best[0]: best = (q.min(), s, q.mean())
    s = sorted(best[1], key=lambda j: Ti[j]); print('kleinster Abstand %.1f, Mittel %.1f' % (best[0], best[2]))
    w = np.abs(RV[:, None] - RV[None]).mean(2)[np.triu_indices(len(R), 1)]; print('Vorlagen: kleinster %.1f, Mittel %.1f' % (w.min(), w.mean()))
    for j in s: x = D[I[j]]; print(f"{L[I[j]][0]:6} {L[I[j]][1]:26} tief {x['low']:5.1f} mitte {x['mid']:5.1f} hoch {x['high']:5.1f} Rest {x['dirt']:5.1f} Verlauf {' '.join(f'{v:.0f}' for v in x['env'])} naechste Vorlage {ref[I[j]]:.1f}")
    print('picks', ' '.join(L[I[j]][0].replace('_', ':') for j in s))
