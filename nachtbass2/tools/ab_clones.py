#!/usr/bin/env python3
"""Original and rebuilt one-shot back to back, then the draft 4 groove with both. ab_clones.py <dir from fit> <folder with the originals> <output dir>
Listening test for the engine only: neither the originals nor the rebuilt sounds may go into the product (rights are open)."""
import os, struct, subprocess, sys
import numpy as np
import hoertest as h, song_draft as s
from measure_sounds import tone, E
SR = h.SR; NAMES = {'sub': ('bass_one_shot_sub', 'Sub'), 'blue': ('bass_blue', 'Blue'), 'darker': ('one_shot_darker', 'Darker'), 'organ': ('oneshot_organ', 'Organ'), 'low': ('sub_being_low', 'Being Low')}
raw = lambda p: np.fromfile(p, np.float32).astype(float)
if __name__ == '__main__':
    fit, src, out = sys.argv[1:4]; os.makedirs(out, exist_ok=True); w = f'{fit}/samples'; os.makedirs(w, exist_ok=True); allparts = []
    for i, (k, (name, title)) in enumerate(NAMES.items(), 1):
        a = raw(f'{fit}/{k}.raw'); best = min('12', key=lambda v: float(open(f'{fit}/{k}_{v}.txt').readline().split()[1]) + .2 * (v == '2')); b = raw(f'{fit}/{k}_{best}.raw'); b *= np.sqrt((a ** 2).sum() / (b ** 2).sum())
        print(title, 'layers', best, open(f'{fit}/{k}_{best}.txt').readline().strip())
        for t0, t1, lab in ((0, .05, 'attack'), (.05, .2, 'body')):
            o = np.maximum(10 * np.log10(tone(a, t0, t1)[2] + 1e-9), 10 * np.log10(tone(a, t0, t1)[2].max()) - 40); q = np.maximum(10 * np.log10(tone(b, t0, t1)[2] + 1e-9), 10 * np.log10(tone(a, t0, t1)[2].max()) - 40); d = q - o
            j = np.argsort(-abs(d))[:3]; print('   ', lab, 'mean |diff|', round(abs(d).mean(), 1), 'largest', ', '.join(f'{E[x]:.0f}-{E[x+1]:.0f} Hz {d[x]:+.0f}' for x in j))
        gap = np.zeros(int(.35 * SR)); one = np.concatenate([a, gap, b, gap, a, gap, b, gap]); one = one / np.abs(one).max() * .7; allparts += [one, np.zeros(int(.5 * SR))]; h.write(f'{out}/{i}_{title.replace(" ", "_")}_Original_dann_Nachbau.mp3', np.stack([one, one], 1))
        x = b.astype('<f4').tobytes(); open(f'{w}/{name}_C.wav', 'wb').write(b'RIFF' + struct.pack('<I', 36 + len(x)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 3, 1, SR, SR * 4, 4, 32) + b'data' + struct.pack('<I', len(x)) + x)
    s.mix(s.sampler(src), f'{out}/Groove_A_Originale.mp3'); s.mix(s.sampler(w), f'{out}/Groove_A_Nachbauten.mp3')
