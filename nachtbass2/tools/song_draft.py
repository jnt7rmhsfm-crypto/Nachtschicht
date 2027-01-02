#!/usr/bin/env python3
"""One longer draft (16 bars) that joins the references: clean one-shot character, chops, notes that are pulled down.
song_draft.py <preview program> <output dir> [folder with the user's own one-shots]
With the folder it also renders the same notes with those one-shots, for comparison only. They never go into the product."""
import glob, os, subprocess, sys, tempfile
import numpy as np
import hoertest as h
from trims import level
BPM, SR = 128, h.SR
STEP = 15 / BPM
# layer: engine sound, one-shot, bend in semitones and its time
LAYERS = {'chop': (8, 'bass_one_shot_sub', 2, .02), 'dark': (9, 'one_shot_darker', 1.5, .02), 'fall': (10, 'bass_blue', 5, .045),
          'pull': (11, 'bass_blue', 4, .13), 'low': (12, 'sub_being_low', 3, .03), 'organ': (13, 'oneshot_organ', 1, .02)}
def bar(n, *ev): return [(n * 16 + s, l, p, v, k) for s, l, p, v, k in ev]
GROOVE = [(2, .8, 0, .95, 'chop'), (3, .6, 0, .6, 'chop'), (5, 2.7, 0, 1, 'fall'), (10, .8, 0, .95, 'dark'), (11, .6, 0, .6, 'chop'), (13, 2.7, 0, 1, 'fall')]
ANSWER = [(2, .8, 0, .95, 'chop'), (3, .6, 0, .6, 'chop'), (5, 2.7, 3, 1, 'fall'), (9, 6, -2, 1, 'pull')]
REPLY2 = [(2, .8, 0, .95, 'chop'), (3, .6, 0, .6, 'chop'), (5, 7.5, -4, 1, 'pull'), (13, .8, -2, .9, 'dark'), (14, .6, -2, .7, 'chop'), (15, .8, -1, .9, 'dark')]
ORGAN = [(2, .8, 0, .95, 'chop'), (3, .6, 0, .6, 'chop'), (5, 2.7, 0, 1, 'fall'), (9, .9, 3, .9, 'organ'), (10.5, .9, 3, .8, 'organ'), (13, 2.7, 0, 1, 'low')]
THIN = [(2, .8, 0, .95, 'dark'), (5, 2.7, 0, 1, 'low'), (13, 2.7, 0, 1, 'fall')]
FILL = [(1, .7, 0, .9, 'dark'), (2, .6, 0, .7, 'chop'), (3, 4.5, 5, 1, 'pull'), (9, .7, 3, .95, 'dark'), (10, .6, 0, .7, 'chop'), (11, .7, 0, .95, 'dark'), (12.9, 3, -5, 1, 'pull')]
FORM = [GROOVE, ANSWER, GROOVE, REPLY2, GROOVE, ANSWER, ORGAN, REPLY2, ORGAN, ANSWER, ORGAN, REPLY2, THIN, ANSWER, ORGAN, FILL]
SCORE = [e for i, b in enumerate(FORM) for e in bar(i, *b)]
BARS = len(FORM); N = int(round(BARS * 16 * STEP * SR))

def engine(program):
    with tempfile.TemporaryDirectory() as d:
        txt = ''
        for i, (k, (snd, _, env, t)) in enumerate(LAYERS.items()):
            txt += f'part{i} {snd} {env} {t} {BPM} {BARS}\n' + ''.join(f'{s} {l} {p} {v} 0\n' for s, l, p, v, q in SCORE if q == k) + 'end\n'
        subprocess.run([program, 'score', d], input=txt, text=True, check=True)
        out = np.zeros((N, 2))
        for i, k in enumerate(LAYERS):
            x = h.read(f'{d}/part{i}.wav')[:N]; loud = np.sqrt(np.mean(x ** 2) / max(1, sum(l * v * v for _, l, _, v, q in SCORE if q == k)))
            out[:len(x)] += x / loud * {'organ': .7, 'chop': .9}.get(k, 1)
        return out

def sampler(folder):
    smp = {}
    for k, (_, name, _, _) in LAYERS.items():
        f = glob.glob(f'{folder}/*{name}*.wav')[0]
        smp[k] = np.frombuffer(subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', f, '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], capture_output=True, check=True).stdout, np.float32).astype(float)
    return play(smp, SCORE, N, {k: v[2:] for k, v in LAYERS.items()})

def play(smp, score, N, bends):
    """Plays one-shots in C. bends: extra fall into the note per layer, semitones and time."""
    smp = {k: x / np.sqrt(np.mean(x[:int(.15 * SR)] ** 2)) for k, x in smp.items()}
    out = np.zeros(N + SR)
    for s, l, p, v, k in score:
        x, (env, t) = smp[k], bends[k]; n = int(l * STEP * SR * .97); tt = np.arange(n) / SR
        pos = np.cumsum(2 ** ((p + env * np.exp(-tt / t)) / 12))
        if k == 'pull':     # hold: loop eight periods from 90 ms on, crossfaded
            per = 8 * SR / 65.406; a = .09 * SR; over = pos > a + per; w = np.where(over, a + (pos - a) % per, pos); fade = np.clip((w - a) / (.03 * SR), 0, 1)
            y = np.interp(w, np.arange(len(x)), x); z = np.interp(w + per, np.arange(len(x)), x); y = np.where(over, y * fade + z * (1 - fade), y)
        else: y = np.interp(pos, np.arange(len(x)), x, right=0)
        y *= np.minimum(1, tt / .002) * np.minimum(1, (tt[-1] - tt) / .012) * v ** 1.15 * {'organ': .7, 'chop': .9}.get(k, 1)
        a = int(round(s * STEP * SR)); out[a:a + n] += y
    out[:SR] += out[N:]; out = out[:N]
    beat = (np.arange(N) / SR / (4 * STEP)) % 1; duck = 1 - .6 * np.clip(1 - beat / .4, 0, 1) ** 1.5; m = int(.006 * SR)
    out *= np.convolve(np.r_[duck[-m:], duck, duck[:m]], np.hanning(m) / np.hanning(m).sum(), 'same')[m:-m]      # smooth start, no click
    return np.stack([out, out], 1)

def mix(x, path):
    N = len(x); BARS = int(round(N / SR / STEP / 16))
    with tempfile.TemporaryDirectory() as d:
        h.BPM = BPM; h.write(f'{d}/b.wav', x); y = x * 10 ** ((-16.5 - level(f'{d}/b.wav')) / 20) + h.drums(N)
        t = np.arange(int(.05 * SR)) / SR; rim = .07 * np.sin(2 * np.pi * 1250 * t) * np.exp(-t / .009) * np.minimum(1, t / .0005)
        for b in range(BARS):
            for s in (3, 6, 11, 14) if b % 2 == 0 else (3, 6, 10, 14): a = int((b * 16 + s + .16 * (s % 2)) * STEP * SR); y[a:a + len(t)] += rim[:, None]
        h.write(f'{d}/m.wav', y); y *= 10 ** ((-15 - h.lufs(f'{d}/m.wav')[0]) / 20); pk = np.abs(y).max(); h.write(path, y); print(os.path.basename(path), f'{N / SR:.1f} s', h.lufs(path), 'finite', np.isfinite(y).all(), f'sample peak {20 * np.log10(pk):.1f} dB')
if __name__ == '__main__':
    program, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
    a = engine(program); mix(a, f'{out}/Probe_Nachtbass_Synth.mp3'); h.write(f'{out}/bass_synth.wav', a)
    if len(sys.argv) > 3: b = sampler(sys.argv[3]); mix(b, f'{out}/Probe_deine_Sounds.mp3'); h.write(f'{out}/bass_samples.wav', b)
