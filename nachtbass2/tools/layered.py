#!/usr/bin/env python3
"""Layered sounds: clean mono sub, mid layer with its own filter movement, short knock. layered.py <layers program> <output dir> [names...]
Only the mids are saturated, the kick ducks mostly the sub, bass and percussion swing together.
The layering happens here, offline. The plugin has one voice so far and needs a second one before it can play these."""
import json, os, random, subprocess, sys
import numpy as np
import hoertest as h
SR, BPM, SWING = h.SR, 128, .28
MID = dict(sub=0, biss=1, bissHp=100, velFilter=.9, aDecay=.6, aSustain=.6, aRelease=.03, fDecay=.27, detune=.06, reso=.2, glide=.12)
SUB = dict(sub=1, biss=0, subWarm=0, aDecay=1.5, aSustain=.9, aRelease=.04, punch=.05, glide=.12)
KNOCK = dict(sub=0, biss=1, bissHp=140, model=4, farbe=.7, catchOct=1, fBase=900, fEnv=.1, fDecay=.05, pitchEnv=10, pitchDecay=.01, aDecay=.09, aSustain=.03, aRelease=.01, velFilter=.5, detune=0)
# name: mid settings, mid level, knock level (dB against the sub), saturation of the mids, sub changes, groove
S = {
 'Saw-Pluck':        (dict(fBase=110, fEnv=.75, fDecay=.12, reso=.3, aDecay=.5, aSustain=.4), 1, -14, 1.3, dict(aDecay=.7, aSustain=.6), 'push'),
 'Hohles Rechteck':  (dict(wave=1, catchOct=1, fBase=300, fEnv=.4, fDecay=.3, detune=0), -3, -18, 1.0, {}, 'bounce'),
 'Quint-Orgel':      (dict(model=6, farbe=.9, catchOct=1, fBase=900, fEnv=.25, aDecay=.5, aSustain=.5, detune=0), 2, -14, 1.2, dict(level=-3, aDecay=.6, aSustain=.5), 'organ'),
 'Runde Orgel':      (dict(model=6, farbe=.1, fBase=170, fEnv=.35, fDecay=.4, aDecay=1.2, aSustain=.8, detune=0), 3, -24, 1.0, dict(level=-6), 'held'),
 'FM-Klopfer':       (dict(model=4, farbe=.95, catchOct=1, fBase=1500, fEnv=.15, aDecay=.16, aSustain=.06, pitchEnv=5, pitchDecay=.02, detune=0), 2, -8, 1.3, dict(aDecay=.3, aSustain=.25), 'knock'),
 'Gummi':            (dict(fBase=90, fEnv=.8, fDecay=.25, reso=.55), -1, -26, 1.0, dict(aDecay=.5, aSustain=.5), 'roll'),
 'Fallender Saw':    (dict(fBase=220, fEnv=.5, fDecay=.3, pitchEnv=12, pitchDecay=.07), 0, -26, 1.6, dict(pitchEnv=12, pitchDecay=.07), 'fall'),
 'Gezupft wie Bassgitarre': (dict(wave=.35, fBase=350, fEnv=.45, fDecay=.14, aDecay=.7, aSustain=.2, pitchEnv=.8, pitchDecay=.012, detune=.02), 3, -12, 2.2, dict(level=-3, aDecay=.6, aSustain=.3), 'octaves'),
 'Weicher Reese':    (dict(model=5, farbe=.7, fBase=330, fEnv=.15, fDecay=.6, reso=.1, aDecay=2, aSustain=.95), 1, -30, 1.0, {}, 'long'),
 'Acid-Slide':       (dict(filterType=5, catchOct=1, fBase=200, fEnv=.7, fDecay=.2, reso=.6), -1, -26, 1.3, {}, 'slide'),
 'Knurren':          (dict(wave=.6, filterType=2, fBase=260, fEnv=.45, fDecay=.25, reso=.4, detune=.02), 1, -18, 2.5, {}, 'push2'),
 'Oktav-Pluck':      (dict(model=4, farbe=.12, catchOct=2, fBase=900, fEnv=.2, aDecay=.2, aSustain=.08, pitchEnv=2, pitchDecay=.025, detune=0), 0, -18, 1.0, dict(aDecay=.8, aSustain=.7), 'sparse'),
 'Öffnender Ton':    (dict(model=1, farbe=.25, fBase=650, fEnv=-.75, fDecay=.35, reso=.45, aDecay=2, aSustain=.95), 1, -30, 1.2, {}, 'long2'),
 'Dunkel und nah':   (dict(wave=.5, filterType=1, fBase=95, fEnv=.3, fDecay=.1, reso=.35), -6, -24, 1.5, dict(aDecay=.35, aSustain=.2), 'hypno'),
 'Sub mit Knock':    (dict(model=4, farbe=.3, fBase=250, fEnv=.5, fDecay=.08, aDecay=.15, aSustain=.05, detune=0), -14, -8, 1.0, dict(punch=.25, aDecay=1.0, aSustain=.9, pitchEnv=4, pitchDecay=.03), 'sparse2'),
 'Heller Stab':      (dict(wave=.2, catchOct=1, fBase=900, fEnv=.4, fDecay=.1, aDecay=.12, aSustain=.02, detune=.25), 3, -16, 1.4, dict(aDecay=.2, aSustain=.08), 'chops'),
}
# two bars each: step, length, pitch, velocity, glide. At most three pitches, short against long
G = {
 'push':    [(3,1,0,.7,0),(6,2.6,0,1,0),(11,.8,0,.55,0),(14,1.6,3,.95,0),(18,.8,0,.9,0),(19,.6,0,.5,0),(22,2.6,0,1,0),(27,.8,-2,.7,0),(30,1.6,-2,.95,0)],
 'bounce':  [(0,1.6,0,.9,0),(3,.8,0,.6,0),(6,1.8,0,1,0),(10,1.8,0,.9,0),(13,.7,3,.6,0),(14,1.8,3,1,0),(18,1.8,0,.95,0),(21,.7,0,.5,0),(22,1.8,0,1,0),(26,3.5,-2,1,0)],
 'organ':   [(2,.9,0,1,0),(5,.9,0,.7,0),(6,.9,0,.95,0),(9,.9,3,.7,0),(10,1.6,3,1,0),(13,2.5,0,.95,0),(18,.9,0,1,0),(21,.9,0,.7,0),(23,2.6,-2,1,0),(29,.9,-2,.7,0),(30,.9,0,.95,0)],
 'held':    [(0,3.5,0,1,0),(6,.9,0,.6,0),(7,4.5,0,.95,0),(14,1.6,-2,.8,0),(17,2.6,0,1,0),(22,.9,0,.6,0),(23,6.5,3,1,0)],
 'knock':   [(1,.7,0,.6,0),(2,.9,0,1,0),(6,.9,0,.9,0),(7,.6,0,.5,0),(9,.9,0,.85,0),(11,.7,12,.7,0),(14,.9,0,1,0),(18,.9,0,1,0),(21,.7,0,.6,0),(22,.9,0,.9,0),(25,.9,-2,.9,0),(27,.7,-2,.6,0),(30,1.5,0,1,0)],
 'roll':    [(1,.9,0,.65,0),(2,.9,0,1,0),(3,.9,0,.5,0),(5,.9,0,.65,0),(6,1.9,0,1,0),(9,.9,0,.65,0),(10,.9,0,.95,0),(11,.9,0,.5,0),(13,2.5,0,1,0),(17,.9,0,.65,0),(18,1.9,0,1,0),(21,.9,0,.6,0),(22,.9,3,1,0),(23,.9,3,.6,0),(25,3.6,0,1,0),(30,.9,-2,.9,0)],
 'fall':    [(3,1.6,0,1,0),(7,2.7,0,1,0),(11,.8,0,.6,0),(15,3.5,0,1,0),(21,.8,0,.6,0),(23,2.7,3,1,0),(27,.8,-2,.7,0),(29,2.6,-2,1,0)],
 'octaves': [(0,1.5,0,1,0),(2,.7,12,.7,0),(3,1.5,0,.85,0),(6,.7,0,.6,0),(7,2.5,0,1,0),(11,.7,12,.75,0),(14,1.6,-2,.95,0),(17,.7,0,.6,0),(18,1.5,0,1,0),(21,.7,12,.7,0),(23,2.5,0,1,0),(27,.7,-2,.7,0),(28,1.5,-2,.9,0),(30,1.5,-2,.7,0)],
 'long':    [(2,5.5,0,1,0),(9,.9,0,.6,0),(10,5,3,.95,1),(15,4,0,1,0),(22,.9,0,.6,0),(23,7,-2,1,0)],
 'slide':   [(0,1.5,0,1,0),(3,2,0,.8,1),(5,2.5,3,1,0),(10,.8,0,.6,0),(11,3,0,1,0),(18,1.5,0,1,0),(21,3,12,.9,1),(24,3,0,1,0),(29,.8,0,.7,0),(30,1.5,0,.95,0)],
 'push2':   [(2,.8,0,.9,0),(3,2.6,0,1,0),(7,.8,0,.6,0),(10,.8,0,.9,0),(11,3.6,-2,1,0),(18,.8,0,.9,0),(19,2.6,0,1,0),(24,.8,0,.6,0),(26,.8,1,.9,0),(27,3.6,0,1,0)],
 'sparse':  [(3,.9,0,1,0),(6,.9,0,.8,0),(10,2.5,0,1,0),(19,.9,0,1,0),(22,.9,3,.85,0),(25,.7,0,.55,0),(26,2.5,0,1,0)],
 'long2':   [(1,6.5,0,1,0),(10,.9,0,.6,0),(13,6,0,1,1),(19,4,-2,.95,0),(26,.9,0,.6,0),(27,4.5,0,1,0)],
 'hypno':   [(1,.8,0,.7,0),(2,.8,0,.95,0),(3,.8,0,.75,0),(5,.8,0,.7,0),(6,.8,0,1,0),(7,.8,0,.6,0),(9,.8,0,.7,0),(10,.8,0,.95,0),(11,.8,1,.8,0),(13,.8,0,.7,0),(14,1.6,0,1,0),(17,.8,0,.7,0),(18,.8,0,.95,0),(21,2.6,0,1,0),(25,.8,0,.7,0),(26,.8,0,.95,0),(27,.8,-2,.8,0),(29,2.6,0,1,0)],
 'sparse2': [(0,1.5,0,1,0),(6,1.5,0,.9,0),(9,.8,0,.6,0),(11,1.5,0,1,0),(17,1.5,0,1,0),(22,.8,0,.6,0),(23,1.5,-2,.95,0),(27,2.5,-2,1,0)],
 'chops':   [(2,.5,0,1,0),(3,.5,0,.7,0),(5,.5,0,.8,0),(8,2.5,0,1,0),(13,.5,3,.8,0),(14,.5,3,1,0),(18,.5,0,1,0),(19,.5,0,.7,0),(22,.5,0,.95,0),(23,.5,0,.6,0),(25,5,-2,1,0)],
}
def phrase(n):
    """Six bars: two alone, two with drums, two with a small change: one note an octave up, one left out."""
    a = G[n]; b = [list(e) for e in a]; i = max(range(len(b) // 2, len(b)), key=lambda k: (b[k][1] < 1.7) * b[k][3])
    b[i][2] = 12 if b[i][2] != 12 else 0; q = min(range(1, len(b) // 2 + 1), key=lambda k: b[k][3]); del b[q]
    return a + [(e[0] + 32, *e[1:]) for e in a] + [(e[0] + 64, *e[1:]) for e in b]
def text(name, par, notes, bars): return f'layer {name} {bars} {BPM} {SWING}\n' + ''.join(f'set {k} {v}\n' for k, v in par.items()) + ''.join('note %g %g %d %g %d\n' % tuple(e) for e in notes) + 'end\n'
def sat(x, d):
    if d <= 1: return x
    n = len(x); F = np.fft.rfft(x, axis=0); up = np.fft.irfft(np.pad(F, ((0, n * 2 - n // 2), (0, 0))), 4 * n, axis=0) * 4      # four times oversampled
    pk = np.percentile(np.abs(up), 99.5) + 1e-9; y = np.tanh(up / pk * d) * pk / np.tanh(d); return np.fft.irfft(np.fft.rfft(y, axis=0)[:n // 2 + 1] / 4, n, axis=0)
def highpass(x, f0): F = np.fft.rfft(x, axis=0); f = np.fft.rfftfreq(len(x), 1 / SR); return np.fft.irfft(F / (1 + (f0 / np.maximum(f, 1)) ** 6)[:, None], len(x), axis=0)
def duck(n, depth, length):
    t = (np.arange(n) / SR * BPM / 60) % 1; g = 1 - depth * (1 - np.clip(t / length, 0, 1) ** 1.5); m = int(.005 * SR); w = np.hanning(m); return np.convolve(np.r_[g[-m:], g, g[:m]], w / w.sum(), 'same')[m:-m, None]
def rms(x, mask): return np.sqrt(np.mean(x[mask] ** 2) + 1e-12)
def render(program, d, name, notes, bars, ducked=True):
    mid, ml, kl, dr, sb, _ = S[name]; sb = dict(sb); sl = sb.pop('level', 0); t = text('s', {**SUB, **sb}, notes, bars) + text('m', {**MID, **mid}, notes, bars) + text('k', KNOCK, notes, bars)
    subprocess.run([program, d], input=t, text=True, check=True); s, m, k = (np.fromfile(f'{d}/{x}.raw', np.float32).reshape(-1, 2).astype(float) for x in 'smk'); n = len(s)
    on = np.zeros(n, bool); step = 15 / BPM * SR
    for e in notes: on[int(e[0] * step):int((e[0] + min(e[1], 1)) * step)] = True
    m = highpass(sat(m, dr), 110); k = highpass(k, 180); ref = rms(s, on); m *= ref / rms(m, on) * 10 ** (ml / 20); k *= ref / rms(k, on) * 10 ** (kl / 20)
    s = s * 10 ** (sl / 20)
    if ducked: s, m, k = s * duck(n, .85, .45), m * duck(n, .25, .25), k
    return s + m + k
def percussion(n, pattern):
    """The same kit for all; the small percussion swings with the bass."""
    step = 15 / BPM * SR; x = h.drums(n); t = np.arange(int(.05 * SR)) / SR; rim = .06 * np.sin(2 * np.pi * 1150 * t) * np.exp(-t / .009) * np.minimum(1, t / .0005)
    for i in range(int(n / step)):
        if pattern[i % 32] == 'x': a = int((i + .5 * SWING * (i % 2)) * step); e = min(n, a + len(t)); x[a:e] += rim[:e - a, None]
    return x
if __name__ == '__main__':
    program, out = sys.argv[1:3]; names = sys.argv[3:] or random.Random(3).sample(list(S), len(S)); w = f'{out}/work'; os.makedirs(w, exist_ok=True); os.makedirs(f'{out}/audio', exist_ok=True); key = []; lst = []
    from trims import level
    for i, name in enumerate(names, 1):
        no = f'{i:02}'; b = render(program, w, name, phrase(S[name][5]), 6); d = percussion(len(b), '...x..x....x..x....x..x...x...x.'); d[:len(b) // 3] = 0
        h.write(f'{w}/b.wav', b); x = b * 10 ** ((-16.5 - level(f'{w}/b.wav')) / 20) + d; h.write(f'{w}/m.wav', x); x *= 10 ** ((-19 - h.lufs(f'{w}/m.wav')[0]) / 20); h.write(f'{out}/audio/{no}.mp3', x); l, pk = h.lufs(f'{out}/audio/{no}.mp3')
        h.write(f'{w}/phrase_{no}.wav', b); h.write(f'{w}/note_{no}.wav', render(program, w, name, [(0, 3, 0, .95, 0)], 1, False)); lst.append(f'{no};{name};{S[name][5]}'); key.append(dict(no=no, name=name, groove=S[name][5]))
        print(no, name, f'{l:.1f} LUFS peak {pk:.1f}', 'finite' if np.isfinite(x).all() else 'NOT FINITE')
    open(f'{w}/list.txt', 'w').write('\n'.join(lst)); json.dump(key, open(f'{out}/key.json', 'w'), ensure_ascii=False, indent=1)
