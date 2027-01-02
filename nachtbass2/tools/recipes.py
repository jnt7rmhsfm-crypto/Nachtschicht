#!/usr/bin/env python3
"""Own target notes with their own characters, written as recipes. recipes.py <output dir>
The reference one-shots only give the craft: clean fundamental, upper partials that die first, a short fall into the note,
110 to 350 ms long with a clear end. The characters are our own and must stay well away from every reference (checked with fit <raw> <raw>).
fit.cpp then looks for the engine settings."""
import os, sys
import numpy as np
SR = 48000; F0 = 65.406
saw = lambda n, slope=9, skip=(): {k: -slope * np.log2(k) for k in range(1, n + 1) if k not in skip}
odd = lambda n, slope, base=1: {k * base: -slope * np.log2(k) for k in range(1, n + 1, 2)}
# partials of C2 in dB, length, fall in semitones and its time, closing in dB per octave and second, moving peak (from Hz, to Hz, time, dB, width in octaves), beat in Hz
R = {
 'k1_chop':  (odd(13, 2.5), .13, 3, .012, 25, None, 0),                                    # hollow wood block
 'k1_dark':  (saw(20, 11), .19, 1, .01, 0, (1100, 300, .07, 20, .45), 0),                # says "wow", peak runs down
 'k1_fall':  (saw(18, 12), .32, -3, .04, 0, (230, 900, .16, 19, .45), 0),                # opens upwards, slides up into the note
 'k1_low':   ({.5: 0, 1.5: 0, 2.5: -2, 3.5: -5, 4.5: -9, 5.5: -13, 7.5: -18}, .34, 2, .03, 12, None, 0),    # hollow, an octave down, growls
 'k1_organ': ({1: 0, 2: -12, 5: 0, 7: -4, 11: -10, 15: -17}, .26, 0, .01, 22, None, 0),  # small bell on a sub
 'k2_chop':  (saw(24, 2.5, (4, 8, 12, 16, 20)), .14, 1, .008, 45, None, 0),                # muted string, plucked at a quarter
 'k2_dark':  (saw(20, 6), .24, 0, .01, 20, (700, 450, .1, 6, .6), 11),                   # rough, two voices beating
 'k2_fall':  (odd(9, 2), .30, 12, .05, 15, None, 0),                                     # hollow tone, drops a whole octave
 'k2_low':   ({.5: 0, 1: -5, 2: -11, 8: -4, 10: -6, 13: -9}, .33, 5, .02, 80, None, 0),       # pure sub with a wooden knock
 'k2_organ': ({1: 0, 3: -2, 6: -5, 9: -9, 12: -11, 18: -19}, .22, 1, .01, 15, None, 0),   # drawbars an octave and a fifth up
}
def note(parts, length, bend, bt, close, peak, beat):
    t = np.arange(int(.65 * SR)) / SR; ph = 2 * np.pi * F0 * np.cumsum(2 ** (bend * np.exp(-t / bt) / 12)) / SR; x = np.zeros(len(t))
    for k, db in parts.items():
        a = np.full(len(t), float(db)) - np.log2(max(k, 1)) * close * t
        if peak: f0, f1, pt, gain, width = peak; fc = f1 * (f0 / f1) ** np.exp(-t / pt); a += gain * np.exp(-(np.log2(k * F0 / fc) / width) ** 2)
        s = np.sin(k * ph); s = s if not beat or k < 2 else (s + .8 * np.sin(k * ph + 2 * np.pi * beat * t)) / 1.5; x += 10 ** (a / 20) * s
    env = np.minimum(1, t / .002) * 10 ** (-6 * t / length / 20) * np.where(t < length, 1, np.exp(-(t - length) / .025)); x *= env; return x / np.abs(x).max() * .9
if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for n, r in R.items(): note(*r).astype(np.float32).tofile(f'{sys.argv[1]}/{n}.raw')
