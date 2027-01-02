#!/usr/bin/env python3
"""Same loudness for every voice, measured only while it sounds. prototype_trims.py <render dir made with trims 0> <trims.json>"""
import json, sys, tempfile
import numpy as np
import hoertest as h
FOUNDATION, ACCENT = -18.0, -22.0
def active(path):
    x = np.fromfile(path, np.float32).reshape(-1, 2).astype(float); b = x[:len(x) // 960 * 960].reshape(-1, 960, 2); r = np.sqrt((b ** 2).mean((1, 2))); x = b[r > r.max() * .1].reshape(-1, 2)
    with tempfile.NamedTemporaryFile(suffix='.wav') as f: h.write(f.name, x); l = h.lufs(f.name)[0]
    return (l + 10 * np.log10((x ** 2).mean())) / 2
if __name__ == '__main__':
    t = {}
    for i, s in enumerate(('Tight Punch', 'Dirty Groove', 'Organ / Pluck'), 1):
        for part, goal in (('f', FOUNDATION), ('a', ACCENT)): v = [active(f'{sys.argv[1]}/seed1_G{g}_S{i}_{part}.raw') for g in range(1, 5)]; t[f'{s}_{part}'] = round(goal - float(np.mean(v)), 2); print(s, part, 'plain', round(float(np.mean(v)), 1), 'spread over grooves', round(max(v) - min(v), 1), 'trim', t[f'{s}_{part}'])
    json.dump(t, open(sys.argv[2], 'w'))
