#!/usr/bin/env python3
"""How different the candidates are. measure_sounds.py <dir> [folder with reference one-shots in C]"""
import glob, subprocess, sys
import numpy as np
SR = 48000; E = 29 * 2 ** (np.arange(0, 21) / 3)
def load(p):
    d = open(p, 'rb').read()
    if d[20:22] == b'\x03\x00' and d[36:40] == b'data' and d[24:28] == (SR).to_bytes(4, 'little'): return np.frombuffer(d[44:], np.float32).reshape(-1, 2).mean(1).astype(float)     # our own renders
    return np.frombuffer(subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', p, '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], capture_output=True).stdout, np.float32).astype(float)
def tone(x, a, b):
    s = x[int(a * SR):int(b * SR)]; F = np.abs(np.fft.rfft(s * np.hanning(len(s)), 1 << 16)) ** 2; f = np.fft.rfftfreq(1 << 16, 1 / SR)
    return F, f, np.array([F[(f >= u) & (f < v)].sum() for u, v in zip(E, E[1:])])
def describe(x):
    total = tone(x, 0, .28)[2].sum(); parts = [np.maximum(10 * np.log10(tone(x, a, b)[2] / tone(x, a, b)[2].sum() + 1e-9), -35) for a, b in ((0, .08), (.1, .26))]
    env = np.array([20 * np.log10(np.sqrt(np.mean(x[int(t * SR):int((t + .025) * SR)] ** 2)) + 1e-9) for t in (.01, .05, .1, .17, .25)]); env -= env.max()
    F, f, _ = tone(x, 0, .28); g = lambda a, b: 10 * np.log10(F[(f >= a) & (f < b)].sum() / F.sum() + 1e-9)
    F2, f2, _ = tone(x, .1, .3); h = np.zeros(len(f2), bool)                  # noise: what lies between the multiples of 32.7 Hz
    for k in range(1, 90): h |= np.abs(f2 - 32.703 * k) < 9
    return dict(v=np.concatenate([*parts, np.repeat(np.maximum(env, -25) * .6, 3)]), low=g(28, 120), mid=g(250, 1000), high=g(1000, 9000), dirt=10 * np.log10(F2[~h & (f2 > 150)].sum() / F2.sum() + 1e-9), env=env)
if __name__ == '__main__':
    d = sys.argv[1]; L = [l.strip().split(';') for l in open(f'{d}/list.txt')]; D = [describe(load(f'{d}/note_{n[0]}.wav')) for n in L]
    dist = lambda a, b: np.mean(np.abs(a['v'] - b['v'])); M = np.array([[dist(a, b) for b in D] for a in D])
    refs = {p.split('/')[-1].split('-', 1)[1][:-6]: describe(load(p)) for p in sorted(glob.glob(sys.argv[2] + '/*_C.wav'))} if len(sys.argv) > 2 else {}
    for i, (n, x) in enumerate(zip(L, D)):
        o = sorted((M[i, j], L[j][0]) for j in range(len(L)) if j != i)[:2]; r = min(((dist(x, v), k) for k, v in refs.items()), default=(0, ''))
        print(f"{n[0]} {n[1]:26} tief {x['low']:5.1f} mitte {x['mid']:5.1f} hoch {x['high']:5.1f} Rest {x['dirt']:5.1f} | Verlauf {' '.join(f'{v:.0f}' for v in x['env'])} | aehnlich {o[0][1]}:{o[0][0]:.1f} {o[1][1]}:{o[1][0]:.1f} | Vorlage {r[1][-18:]}:{r[0]:.1f}")
    u = M[np.triu_indices(len(L), 1)]; print(f'Mittel {u.mean():.1f} kleinster {u.min():.1f}')
    if refs: R = list(refs.values()); w = [dist(a, b) for i, a in enumerate(R) for b in R[i + 1:]]; print('Vorlagen untereinander: Mittel', round(np.mean(w), 1), 'kleinster', round(min(w), 1))
