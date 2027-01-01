#!/usr/bin/env python3
"""Blind test. hoertest.py <render program> <seed text> <output dir>
Nobody picks anything: the seed text decides seeds, sounds, keys and order. Every bass gets the same level,
the same drums and the same final loudness. key.json (the solution) is written beside, not into, the sample folder."""
import hashlib, json, os, re, subprocess, sys, tempfile
import numpy as np
from trims import level

SR, BPM, BASS, FINAL = 48000, 128, -19.0, -14.0

def read(path):
    d = open(path, 'rb').read(); return np.frombuffer(d[44:], np.float32).reshape(-1, 2).astype(np.float64)

def drums(n):
    """Own synthesis: kick, clap on 2 and 4, closed and open hat. Same for every sample."""
    rng = np.random.default_rng(1); out = np.zeros(n); beat = 60 / BPM * SR
    def add(pos, x, g):
        pos = int(round(pos)) % n; idx = (pos + np.arange(len(x))) % n; out[idx] += g * x
    t = np.arange(int(.3 * SR)) / SR
    kick = np.sin(2 * np.pi * (48 * t + 110 * .028 * (1 - np.exp(-t / .028)))) * np.exp(-t / .11) * np.minimum(1, t / .0008)
    kick *= np.minimum(1, (t[-1] - t) / .02)
    def noise(sec, tau, lo):
        k = int(sec * SR); x = rng.standard_normal(k); f = np.fft.rfft(x); fr = np.fft.rfftfreq(k, 1 / SR)
        f *= 1 / (1 + (lo / np.maximum(fr, 1)) ** 6); x = np.fft.irfft(f, k); return x / np.abs(x).max() * np.exp(-np.arange(k) / SR / tau)
    hat, op, clap, sh = noise(.06, .014, 8000), noise(.16, .05, 7000), noise(.18, .045, 1300), noise(.04, .010, 9000)
    for b in range(int(round(n / beat))):
        add(b * beat, kick, .62); add((b + .5) * beat, op, .13)
        for s in (.25, .75): add((b + s) * beat, sh, .05)
        add(b * beat, hat, .05)
        if b % 2: add(b * beat, clap, .16)
    return np.stack([out, out], 1)

def write(path, x):
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '-'] + (['-c:a', 'pcm_f32le'] if path.endswith('wav') else ['-c:a', 'libmp3lame', '-b:a', '256k', '-map_metadata', '-1', '-id3v2_version', '0', '-write_xing', '1']) + [path], input=x.astype(np.float32).tobytes(), check=True)

def lufs(path):
    t = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', path, '-af', 'ebur128=framelog=quiet:peak=true', '-f', 'null', '-'], capture_output=True, text=True).stderr
    return float(re.findall(r'I:\s+(-?[\d.]+) LUFS', t)[-1]), float(re.findall(r'Peak:\s+(-?[\d.]+) dBFS', t)[-1])

if __name__ == '__main__':
    program, text, out = sys.argv[1:4]
    seed = hashlib.sha256(text.encode()).hexdigest()[:16]
    os.makedirs(out, exist_ok=True); report = []
    with tempfile.TemporaryDirectory() as d:
        key = json.loads(subprocess.run([program, 'test', seed, d], capture_output=True, text=True, check=True).stdout)
        for k in key:
            no = k['nr']; b = read(f'{d}/bass_{no}.wav'); gain = BASS - level(f'{d}/bass_{no}.wav')
            x = b * 10 ** (gain / 20) + drums(len(b)); write(f'{d}/m.wav', x)
            x *= 10 ** ((FINAL - lufs(f'{d}/m.wav')[0]) / 20); write(f'{d}/m.wav', x); final, peak = lufs(f'{d}/m.wav')
            write(f'{out}/{no}.mp3', x); os.replace(f'{d}/{no}.mid', f'{out}/{no}.mid')
            report.append((no, round(gain, 1), final, peak))
    solution = json.dumps({'seed_text': text, 'seed': seed, 'samples': key}, ensure_ascii=False, indent=1)
    open(out.rstrip('/') + '_key.json', 'w').write(solution)
    print('seed', seed, '\nsolution sha256', hashlib.sha256(solution.encode()).hexdigest())
    for r in report: print('%s bass gain %+.1f dB, %.1f LUFS, true peak %.1f dB' % r)
