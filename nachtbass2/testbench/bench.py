#!/usr/bin/env python3
"""Tech house reference test bench. Settings: config.json. Only numpy and ffmpeg are needed.

  bench.py build <folder> <bench program>    folders, test kick, MIDI for FL Studio, our own sounds, all reports
  bench.py analyse <folder>                  after recordings were put into Reference Audio/Vital: everything again with them
  bench.py page <folder> <page folder>       stems and notes for the listening page with the rating sheet
  bench.py feedback <folder> <ratings.json>  takes the ratings of the page (documents of the collection hoerfeedback) into the reports
  bench.py header <folder>                   core/Compatibility.h for the plugin
  bench.py selftest <folder>                 checks the measuring itself with recordings made wrong on purpose

Names of recordings: "<sound>__Grundbass.wav" and/or "<sound>__Akzente.wav". Numbers describe, they do not judge: every rating stays
"offen" until somebody has listened (Test Reports/hoerfeedback.json)."""
import csv, glob, json, os, shutil, struct, subprocess, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE + '/../tools')
import hoertest as h
from trims import level
C = json.load(open(HERE + '/config.json')); SR, BPM = C['sample_rate'], C['bpm']; h.BPM = BPM
DIRS = dict(audio='Reference Audio', midi='Reference MIDI', rendered='Rendered Audio', patterns='Pattern Results', sounds='Sound Results', reports='Test Reports')
PARTS = 'ABCD'; PNAME = ['Main', 'Response', 'Variation', 'Fill']; ROLES = ['Grundbass', 'Akzente']
EAR_P = ['Groove', 'Wiedererkennung', 'Kick-Kompatibilität', 'Musikalische Variation']
EAR_S = ['Attack', 'Sub-Kontrolle', 'Obertonstruktur', 'Klangentwicklung', 'Verzerrung', 'Mix-Tauglichkeit']
at = lambda tick: tick / 960 * 60 / BPM                       # ticks to seconds
db = lambda x: 20 * np.log10(np.maximum(x, 1e-9))
rms = lambda x: float(np.sqrt(np.mean(np.square(x)))) if len(x) else 0.

# ---------------------------------------------------------------- recordings
def read(path):
    if path.endswith('.raw'): return np.fromfile(path, np.float32).reshape(-1, 2).astype(float)
    b = subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', path, '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True, check=True).stdout
    return np.frombuffer(b, np.float32).reshape(-1, 2).astype(float)
def onset(m, a, b, rel=.06):
    """First moment between a and b (seconds) where the level leaves the quiet before it."""
    i, j = max(0, int(a * SR)), min(len(m), int(b * SR)); hot = np.nonzero(np.abs(m[i:j]) > rel * np.abs(m).max())[0]
    return None if len(hot) == 0 else (i + hot[0]) / SR
def align(x, seq):
    """Cuts a recording so that the first note is at 0. Reports tempo errors instead of stretching."""
    m = x.mean(1); first = onset(m, 0, len(m) / SR); last_tick = (seq['bars'] - 1) * 3840
    if first is None: return None, 'Aufnahme ist stumm'
    want = at(last_tick); quiet = int(.8 * SR); hot = np.abs(m) > .06 * np.abs(m).max(); idx = np.nonzero(hot)[0]
    gaps = np.nonzero(np.diff(idx) > quiet)[0]; found = idx[gaps[-1] + 1] / SR - first if len(gaps) else None
    if found is None or found < .5 * want: return None, 'Schlussnote fehlt, Aufnahme ist zu kurz'
    off = (found - want) * 1000
    if abs(off) > C['tempo_tolerance_ms']: return None, f'Tempo passt nicht: gemessen {BPM * want / found:.2f} statt {BPM} BPM'
    n = int(at(seq['bars'] * 3840) * SR); y = x[int(first * SR):][:n]; return np.concatenate([y, np.zeros((n - len(y), 2))]), None

# ---------------------------------------------------------------- measuring one sound
def spectrum(x):
    F = np.abs(np.fft.rfft(x * np.hanning(len(x)), 1 << 17)) ** 2; return F, np.fft.rfftfreq(1 << 17, 1 / SR)
def share(F, f, a, b): return 10 * np.log10(F[(f >= a) & (f < b)].sum() / F.sum() + 1e-9)
def centre(x): F, f = spectrum(x); k = (f > 25) & (f < 12000); return float((F[k] * f[k]).sum() / F[k].sum())
def measure(x, seq, role):
    m = x.mean(1); side = x[:, 0] - x[:, 1]; cut = lambda a, b: m[int(a * SR):int(b * SR)]; up = 12 * role; f0 = 440 * 2 ** ((seq['root'] + up - 69) / 12); R = {}
    long = cut(0, at(8 * 240)); part = cut(.06, .45); F, f = spectrum(part)
    # pitch: lowest clear partial against the written note
    floor = F.max() * 10 ** -2.5; peaks = [i for i in np.nonzero((f > 24) & (f < 2500))[0][1:-1] if F[i] > floor and F[i] >= F[i - 1] and F[i] > F[i + 1]]; low = f[peaks[0]]
    R['pitch_offset_st'] = round(float(12 * np.log2(low / f0)), 2)
    # attack
    head = np.abs(long[:int(.2 * SR)]); first = int(np.argmax(head > .03 * head.max())); R['attack_ms'] = round((int(np.argmax(head >= .7 * head.max())) - first) / SR * 1000, 1)
    b = cut(0, .02); H, hf = spectrum(np.pad(b, (0, 4096))); R['attack_click_db'] = round(share(H, hf, 1000, 16000), 1)
    # sub
    S, sf = spectrum(long[:int(.5 * SR)]); R['sub_share_db'] = round(share(S, sf, 25, 90), 1); R['low_mid_share_db'] = round(share(S, sf, 150, 400), 1); R['upper_share_db'] = round(share(S, sf, 700, 8000), 1)
    Z = np.fft.rfft(long); zf = np.fft.rfftfreq(len(long), 1 / SR); sub = np.fft.irfft(Z * (zf < 95), len(long)); w = int(2 * SR / low)
    e = db(np.array([rms(sub[i:i + w]) for i in range(int(.1 * SR), int(.8 * SR), w // 2)])); t = np.arange(len(e)); R['sub_ripple_db'] = round(float(np.std(e - np.polyval(np.polyfit(t, e, 1), t))), 2)
    lows = lambda v: np.fft.irfft(np.fft.rfft(v) * (np.fft.rfftfreq(len(v), 1 / SR) < 120), len(v)); R['low_stereo_db'] = round(float(db(rms(lows(side[:len(long)])) / (2 * rms(lows(long)) + 1e-12))), 1)
    # overtones relative to the strongest partial
    R['partials_db'] = [round(float(10 * np.log10(F[np.abs(f - low * k) < 6].max() / F.max() + 1e-9)), 0) for k in range(1, 11)]
    # change over time
    R['centre_start_hz'], R['centre_later_hz'] = round(centre(cut(0, .06))), round(centre(cut(.25, .45)))
    lev = lambda a: float(db(rms(cut(a, a + .05)))); R['level_250ms_db'] = round(lev(.25) - max(lev(.0), lev(.03)), 1)
    R['release_ms'] = release(m, at(4 * 240 * 4), at(3840 + 228), low); k = np.zeros(len(f), bool)
    for i in range(1, int(8000 / low)): k |= np.abs(f - i * low) < 9
    band = (f > 30) & (f < 8000); R['non_harmonic_db'] = round(float(10 * np.log10(F[band & ~k].sum() / F[band].sum() + 1e-9)), 1)
    v = [rms(cut(at(2 * 3840 + i * 960), at(2 * 3840 + i * 960 + 400))) for i in range(4)]; R['velocity_db'] = [round(float(db(a / v[0])), 1) for a in v]
    reg = [rms(cut(at(3 * 3840 + i * 960), at(3 * 3840 + i * 960 + 400))) for i in range(4)]; R['register_spread_db'] = round(float(db(max(reg) / min(reg))), 1)
    a, b = at(4 * 3840), at(4 * 3840 + 8 * 240); env = np.array([rms(cut(a + i * .004, a + i * .004 + .012)) for i in range(int((b - a) / .004))]); R['fast_notes_separation_db'] = round(float(db(np.percentile(env, 90) / np.percentile(env, 8))), 1)
    return R
def release(m, on, off, low):
    w = int(SR / max(low, 30)); ref = rms(m[int((off - .03) * SR):int(off * SR)])
    for i in range(0, 400, 2):
        if rms(m[int((off + i / 1000) * SR):][:w]) < ref * .0316: return i
    return 400

# ---------------------------------------------------------------- patterns
def groove_notes(seq, g, part=None):
    a = seq['grooves'][g]['bar'] * 3840 + (part or 0) * 7680; b = a + (30720 if part is None else 7680)
    return [dict(on=n[0] - a, off=n[1] - a, semi=n[2], vel=n[3], layer=n[4], ghost=bool(n[5])) for n in seq['notes'] if a <= n[0] < b]
def steps(notes, ghosts=False): return {round(n['on'] / 240) for n in notes if n['layer'] == 0 and (ghosts or not n['ghost'])}
def same(a, b): return 100 * len(a & b) / max(1, len(a | b))
def rest(notes, total=7680):
    end = best = 0; where = 0
    for n in sorted(notes, key=lambda n: n['on']):
        if n['on'] - end > best: best, where = n['on'] - end, end
        end = max(end, n['off'])
    return best, where
def pattern_facts(seq, g, p):
    N = groove_notes(seq, g, p); F = [n for n in N if n['layer'] == 0]; A = [n for n in N if n['layer'] == 1]; main = [n for n in F if not n['ghost']]; A0 = groove_notes(seq, g, 0)
    kick = at(0) + .08; onbeat = [n for n in F if at(n['on'] % 960) < .06]; held = [n for n in F if n not in onbeat and any(n['on'] < b < n['off'] - 60 for b in range(0, 7680, 960))]
    line = sorted(main, key=lambda n: n['on']); jumps = sum(abs(a['semi'] - b['semi']) >= 12 for a, b in zip(line, line[1:]))
    chroma = sorted({n['semi'] % 12 for n in N} - {0, 3, 7}); gap, where = rest(N)
    R = dict(foundation=len(main), ghosts=len(F) - len(main), accents=len(A), root_percent=round(100 * sum(n['semi'] == 0 for n in F) / len(F)), lengths_ms=[round(at(min(n['off'] - n['on'] for n in F)) * 1000), round(at(max(n['off'] - n['on'] for n in F)) * 1000)],
             longest_rest_sixteenths=round(gap / 240, 1), rest_from_step=round(where / 240, 1), octave_jumps_in_foundation=jumps, tones_outside=chroma, starts_on_kick=len(onbeat), held_over_kick=len(held), accent_octaves=sum(n['semi'] == 12 for n in A), accent_others=sum(n['semi'] != 12 for n in A),
             same_rhythm_as_A=round(same(steps(N), steps(A0))))
    key = lambda l: sorted((n['on'], n['semi'], n['layer'], n['off']) for n in l); R['only_velocity_differs_from_A'] = p > 0 and key(N) == key(A0)
    R['technical'] = 'ok' if not chroma and not jumps and not R['only_velocity_differs_from_A'] and len(main) >= 4 else 'prüfen'
    return R
def read_midi(path):
    b = open(path, 'rb').read(); i = 22; t = 0; on = {}; out = []; tempo = None
    while i < len(b):
        d = 0
        while b[i] & 128: d = d << 7 | b[i] & 127; i += 1
        d = d << 7 | b[i]; i += 1; t += d; s = b[i]; i += 1
        if s == 255:
            if b[i] == 81: tempo = 60e6 / int.from_bytes(b[i + 2:i + 5], 'big')
            if b[i] == 47: break
            i += 2 + b[i + 1]
        else:
            n, v = b[i], b[i + 1]; i += 2
            if s == 0x90 and v: on[n] = (t, v)
            else: a = on.pop(n); out.append((a[0], t, n, a[1]))
    return sorted(out), tempo

# ---------------------------------------------------------------- does a sound carry a pattern family?
ORDER = ['Native', 'Adapted', 'Experimental']
def compatibility(R, x, seq, g):
    """Foundation sound against one family. Every rule names its number, its limits and the repair. The worst rule decides."""
    N = [n for n in groove_notes(seq, g) if n['layer'] == 0]; main = [n for n in N if not n['ghost']]; rules = []; m = x.mean(1); base = at(seq['grooves'][g]['bar'] * 3840)
    def rule(name, value, unit, native, adapted, repair, low=False):
        ok = (lambda l: value >= l) if low else (lambda l: value <= l); k = 0 if ok(native) else 1 if ok(adapted) else 2
        rules.append(dict(criterion=name, value=round(float(value), 1), unit=unit, native=native, adapted=adapted, higher_is_better=low, result=ORDER[k], repair=repair if k == 1 else ''))
    shortest = min(at(n['off'] - n['on']) for n in main) * 1000; rule('Attack gegen kürzeste Hauptnote', 100 * R['attack_ms'] / shortest, '%', 25, 50, 'Attack verkürzen')
    gaps = [at(b['on'] - a['off']) * 1000 for a, b in zip(N, N[1:]) if b['on'] - a['off'] > 60]; rule('Ausklang gegen typische Pause', 100 * R['release_ms'] / np.median(gaps), '%', 75, 150, 'Release oder Notenlänge kürzen')
    off = R['pitch_offset_st']; rule('Tiefster Teilton gegen geschriebene Note', abs(off - 12 * round(off / 12)) * 100 if abs(off) < 25 else 999, 'Cent', 30, 60, 'nachstimmen'); rule('Oktavlage', abs(round(off / 12)), 'Oktaven', 0, 1, 'eine Oktave transponieren')
    rule('Sub-Anteil', R['sub_share_db'], 'dB', -4, -12, 'sauberen Sub darunterlegen', True)
    at_rms = lambda n: rms(m[int((base + at(n['on'])) * SR):int((base + at(n['on']) + .06) * SR)])
    if any(n['ghost'] for n in N):
        d = db(np.median([at_rms(n) for n in main]) / max(1e-9, np.median([at_rms(n) for n in N if n['ghost']]))); rule('Ghosts leiser als Hauptnoten (mindestens)', d, 'dB', 6, 3, 'Velocity stärker auf Lautstärke legen', True); rule('Ghosts noch hörbar (höchstens leiser)', d, 'dB', 18, 24, 'Ghost-Velocity anheben')
    if seq['grooves'][g]['family'] == 'Late Push': rule('Gehaltene Note trägt: Pegel nach 250 ms', R['level_250ms_db'], 'dB', -10, -18, 'Sustain anheben', True)
    if seq['grooves'][g]['family'] == 'One Gap':
        gap, where = rest(groove_notes(seq, g, 0)); a = base + at(where) + .05; b = base + at(where + gap); loud = max(at_rms(n) for n in main); rule('Stille in der Pause (ab 50 ms)', db(rms(m[int(a * SR):int(b * SR)]) / loud), 'dB', -24, -14, 'Release oder Effekte kürzen')
    k = max(ORDER.index(r['result']) for r in rules); return dict(fit=ORDER[k], because=[r['criterion'] for r in rules if r['result'] == ORDER[k]] if k else [], repairs=[r['repair'] for r in rules if r['repair']], rules=rules)

# ---------------------------------------------------------------- output
def even(x, goal): h.write('/tmp/bench_even.wav', x); return x * 10 ** ((goal - level('/tmp/bench_even.wav')) / 20)
def duck(n):
    t = np.minimum((np.arange(n) / SR * BPM / 60 % 1) / C['ducking']['beats'], 1); return (1 - C['ducking']['depth'] * (1 - t * t * (3 - 2 * t)))[:, None]
def save(path, x, goal=None):
    os.makedirs(os.path.dirname(path), exist_ok=True); x = even(x, goal) if goal is not None else x; h.write('/tmp/bench_out.wav', x); l, p = h.lufs('/tmp/bench_out.wav')
    if p > -.3: x = x * 10 ** ((-.3 - p) / 20); h.write('/tmp/bench_out.wav', x); l, p = h.lufs('/tmp/bench_out.wav')
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', '/tmp/bench_out.wav', '-c:a', 'pcm_s16le', path], check=True); return dict(lufs=round(l, 1), peak_dbfs=round(p, 1))
def table(head, rows): return '\n'.join(['| ' + ' | '.join(head) + ' |', '|' + '---|' * len(head)] + ['| ' + ' | '.join(str(c) for c in r) + ' |' for r in rows]) + '\n'
def put(path, text): os.makedirs(os.path.dirname(path), exist_ok=True); open(path, 'w').write(text)

def sounds_of(top, work):
    """All recordings by sound name: ours from the work folder, external ones from Reference Audio/Vital."""
    S = {}
    for path in sorted(glob.glob(work + '/S*__*.raw')) + sorted(glob.glob(f"{top}/{DIRS['audio']}/Vital/*__*.*")):
        name, role = os.path.splitext(os.path.basename(path))[0].split('__', 1)
        if role in ROLES: S.setdefault(name, dict(origin='NACHTBASS' if path.endswith('.raw') else 'extern (Vital)', files={}))['files'][role] = path
    return S
NAMES = dict(S1='Tight Punch', S2='Dirty Groove', S3='Organ / Pluck')

def analyse(top, work, quiet=False):
    D = {k: f'{top}/{v}' for k, v in DIRS.items()}; seq = json.load(open(work + '/sequence.json')); S = sounds_of(top, work); problems = []; ear_path = D['reports'] + '/hoerfeedback.json'
    ear = json.load(open(ear_path)) if os.path.exists(ear_path) else {}; n = int(at(seq['bars'] * 3840) * SR); drums = h.drums(n); results = {}
    for name, s in S.items():
        for role, path in s['files'].items():
            x, err = align(read(path), seq)
            if err: problems.append(f'{name} {role}: {err}'); continue
            r = results.setdefault(name, dict(origin=s['origin'], roles={})); r['roles'][role] = dict(measured=measure(x, seq, ROLES.index(role)))
            if role == 'Grundbass': r['fits'] = {g['family']: compatibility(r['roles'][role]['measured'], x, seq, i) for i, g in enumerate(seq['grooves'])}
            bass = x * duck(n); a0, b0 = [int(at(t * 3840) * SR) for t in (seq['grooves'][0]['bar'], seq['bars'] - 1)]; h.write('/tmp/bench_even.wav', bass[a0:b0]); gain = 10 ** ((C['bass_level_db'] - level('/tmp/bench_even.wav')) / 20)
            for i, g in enumerate(seq['grooves']):
                a, b = int(at(g['bar'] * 3840) * SR), int(at((g['bar'] + 8) * 3840) * SR); info = save(f"{D['rendered']}/{g['family']}/{name}__{role}_mit_Kick.wav", even(bass[a:b], C['bass_level_db']) + h.drums(b - a), C['final_lufs']); r['roles'][role].setdefault('renders', {})[g['family']] = info
    # patterns
    facts = {g['family']: {PARTS[p]: pattern_facts(seq, i, p) for p in range(4)} for i, g in enumerate(seq['grooves'])}
    fam = [g['family'] for g in seq['grooves']]; cross = {f'{fam[a]} / {fam[b]}': round(same(steps(groove_notes(seq, a, 0)), steps(groove_notes(seq, b, 0)))) for a in range(4) for b in range(a)}
    rating = lambda kind, key, crit: ear.get(kind, {}).get(key, {}).get(crit, 'offen'); rows = []
    for f in fam:
        for p in range(4): q = facts[f][PARTS[p]]; rows.append([f, f'{PARTS[p]} {PNAME[p]}'] + [rating('patterns', f'{f} {PARTS[p]}', c) for c in EAR_P] + [q['technical']])
    srows = [[NAMES.get(k, k), r['origin'], ' + '.join(r['roles'])] + [rating('sounds', k, c) for c in EAR_S] for k, r in results.items()]
    for path, head, body in ((D['patterns'] + '/bewertung.csv', ['Familie', 'Teil'] + EAR_P + ['Technische Korrektheit'], rows), (D['sounds'] + '/bewertung.csv', ['Sound', 'Herkunft', 'Stimmen'] + EAR_S, srows)):
        os.makedirs(os.path.dirname(path), exist_ok=True); csv.writer(open(path, 'w', newline='', encoding='utf-8-sig'), delimiter=';').writerows([head] + body)
    json.dump(dict(patterns=facts, same_rhythm_between_families=cross), open(D['patterns'] + '/messwerte.json', 'w'), indent=1, ensure_ascii=False); json.dump(results, open(D['sounds'] + '/messwerte.json', 'w'), indent=1, ensure_ascii=False)
    # report
    T = ['# Testbericht', '', f"{BPM} BPM, A-Moll, Grundton MIDI {seq['root']}, Seed {C['seed']}, Groove-Version {C['groove_version']}. Gleicher Testkick, gleiche Absenkung zum Kick, alle Renders {C['final_lufs']} LUFS (Mittel aus RMS und K-Bewertung).", '',
         'Messwerte beschreiben. Ob etwas gut klingt, steht nur in den Spalten, die jemand nach dem Hören ausgefüllt hat. „offen“ heisst: noch nicht gehört.', '', '## Aufnahmen mit Problemen', ''] + ([f'- {p}' for p in problems] or ['Keine.']) + ['', '## Bewertung der Patterns', '', table(['Familie', 'Teil'] + EAR_P + ['Technik'], rows)]
    T += ['## Messwerte der Patterns', '', table(['Familie', 'Teil', 'Hauptnoten', 'Ghosts', 'Akzente (davon Oktave)', 'Grundton', 'Längen', 'Längste Pause', 'Auf der Kick', 'Über die Kick gehalten', 'Rhythmus wie A'], [[f, p, q['foundation'], q['ghosts'], f"{q['accents']} ({q['accent_octaves']})", f"{q['root_percent']} %", f"{q['lengths_ms'][0]} bis {q['lengths_ms'][1]} ms", f"{q['longest_rest_sixteenths']} Sechzehntel", q['starts_on_kick'], q['held_over_kick'], f"{q['same_rhythm_as_A']} %"] for f in fam for p, q in facts[f].items()])]
    T += ['Gleiche Anschläge zweier Familien (Main): ' + ', '.join(f'{k} {v} %' for k, v in cross.items()) + '.', '', '## Bewertung der Sounds', '', table(['Sound', 'Herkunft', 'Stimmen'] + EAR_S, srows), '## Messwerte der Sounds', '',
          table(['Sound', 'Rolle', 'Attack', 'Klick >1 kHz', 'Sub <90 Hz', 'Sub-Schwankung', 'Bass-Stereo', '700 Hz bis 8 kHz', 'Schwerpunkt Start → später', 'Pegel nach 250 ms', 'Ausklang', 'Nicht harmonisch', 'Mulm 150 bis 400 Hz', 'Tiefster Teilton'], [[NAMES.get(k, k), role, f"{m['attack_ms']} ms", f"{m['attack_click_db']} dB", f"{m['sub_share_db']} dB", f"{m['sub_ripple_db']} dB", f"{m['low_stereo_db']} dB", f"{m['upper_share_db']} dB", f"{m['centre_start_hz']} → {m['centre_later_hz']} Hz", f"{m['level_250ms_db']} dB", f"{m['release_ms']} ms", f"{m['non_harmonic_db']} dB", f"{m['low_mid_share_db']} dB", f"{m['pitch_offset_st']:+} HT"] for k, r in results.items() for role, q in r['roles'].items() for m in [q['measured']]])]
    T += ['## Kompatibilität der Grundbass-Sounds', '', 'Native: passt unverändert. Adapted: braucht die genannte Anpassung. Experimental: eine Kernidee der Familie geht verloren. Die schlechteste Regel entscheidet, Grenzwerte und Messwerte stehen in `Sound Results/kompatibilitaet.json`. Das Ohr kann jede Einstufung ändern.', '', table(['Sound'] + fam, [[NAMES.get(k, k)] + [r['fits'][f]['fit'] + (': ' + ', '.join(r['fits'][f]['because']) if r['fits'][f]['because'] else '') for f in fam] for k, r in results.items() if 'fits' in r])]
    json.dump({k: r['fits'] for k, r in results.items() if 'fits' in r}, open(D['sounds'] + '/kompatibilitaet.json', 'w'), indent=1, ensure_ascii=False); put(D['reports'] + '/testbericht.md', '\n'.join(T))
    if not quiet: print('\n'.join(T))
    return results, problems, facts, cross

def page(top, out):
    """Stems per sound, role and family, already ducked. Each file has 0.25 s before and after the loop."""
    work = f"{top}/{DIRS['reports']}/arbeit"; seq = json.load(open(work + '/sequence.json')); n = int(at(seq['bars'] * 3840) * SR); pad = SR // 4; os.makedirs(out + '/a', exist_ok=True); sounds = []; total = 10 ** (-3.9 / 20); loud = []
    def mp3(name, x): subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '-', '-c:a', 'libmp3lame', '-b:a', '160k', '-map_metadata', '-1', f'{out}/a/{name}.mp3'], input=(x * total).astype(np.float32).tobytes(), check=True)
    lvl = lambda x: (h.write('/tmp/bench_even.wav', x), level('/tmp/bench_even.wav'))[1]; model = None
    for i, (name, s) in enumerate(sounds_of(top, work).items()):
        X = {}
        for role, path in s['files'].items():
            x, err = align(read(path), seq)
            if not err: X[role] = x * duck(n)
        if 'Grundbass' not in X: continue
        for g, q in enumerate(seq['grooves']):
            a, b = int(at(q['bar'] * 3840) * SR), int(at((q['bar'] + 8) * 3840) * SR); base = X['Grundbass'][a:b]; acc = X['Akzente'][a:b] if 'Akzente' in X else None
            if s['origin'] == 'NACHTBASS' or acc is None: gf = ga = 10 ** ((C['bass_level_db'] - lvl(base + (acc if acc is not None else 0))) / 20)
            else: gf = 10 ** ((C['bass_level_db'] - .5 - lvl(base)) / 20); ga = gf * 10 ** (-6 / 20) * rms(base) / max(rms(acc), 1e-9)      # external pair: accents 6 dB below the foundation
            mp3(f's{i}g{g}f', X['Grundbass'][a - pad:b + pad] * gf); mix = base * gf
            if acc is not None: mp3(f's{i}g{g}a', X['Akzente'][a - pad:b + pad] * ga); mix = mix + acc * ga
            h.write('/tmp/bench_out.wav', (mix + h.drums(b - a)) * total); loud.append(h.lufs('/tmp/bench_out.wav'))
        sounds.append(dict(id=f's{i}', key=name, name=NAMES.get(name, name), origin=s['origin'], accents='Akzente' in X))
    d = h.drums(b - a); mp3('kick', np.concatenate([d[-pad:], d, d[:pad]]))
    json.dump(dict(seconds=(b - a) / SR, pad=pad / SR, sounds=sounds, pattern_criteria=EAR_P, sound_criteria=EAR_S, grooves=[dict(family=q['family'], notes=[[m['on'], m['off'], m['semi'], m['vel'], m['layer']] for m in groove_notes(seq, g)]) for g, q in enumerate(seq['grooves'])]), open(out + '/seite.json', 'w'), separators=(',', ':'), ensure_ascii=False)
    print(len(sounds), 'sounds, loudness', min(l for l, _ in loud), max(l for l, _ in loud), 'peak', max(p for _, p in loud))

def feedback(top, path):
    """[{id, data}] from the page. p-<family index>-<part>, s-<sound key>."""
    seq = json.load(open(f"{top}/{DIRS['reports']}/arbeit/sequence.json")); out = dict(patterns={}, sounds={})
    for d in json.load(open(path)):
        kind, rest = d['id'].split('-', 1); v = d['data'].get('ratings', {}) | ({'Notiz': d['data']['note']} if d['data'].get('note') else {})
        if kind == 'p': g, part = rest.split('-'); out['patterns'][f"{seq['grooves'][int(g)]['family']} {part}"] = v
        else: out['sounds'][d['data'].get('key', rest)] = v
    json.dump(out, open(f"{top}/{DIRS['reports']}/hoerfeedback.json", 'w'), indent=1, ensure_ascii=False); analyse(top, f"{top}/{DIRS['reports']}/arbeit")

def header(top):
    """core/Compatibility.h: the structure for the plugin, filled with the measured result of our own sounds."""
    fits = json.load(open(f"{top}/{DIRS['sounds']}/kompatibilitaet.json")); own = [k for k in fits if k in NAMES]
    rows = ''.join('    { ' + ', '.join('{ Fit::%s, "%s" }' % (q['fit'], ', '.join(q['repairs']).replace('ä', 'ae').replace('ö', 'oe').replace('ü', 'ue')) for q in fits[k].values()) + ' },      // ' + NAMES[k] + '\n' for k in own)
    open(HERE + '/../core/Compatibility.h', 'w').write(f"""#pragma once
// Written by testbench/bench.py header. Which foundation sound carries which groove family, from measured criteria, not from listening.
// Native: unchanged. Adapted: needs the named repair. Experimental: a core idea of the family gets lost. Criteria: docs/TESTBENCH.md.
namespace nb2
{{
enum class Fit {{ Native, Adapted, Experimental }};
struct Match {{ Fit fit; const char* repair; }};
/** [sound as in patches()][family as in familyNames] */
inline constexpr Match compatibility[{len(own)}][4]
{{{{
{rows}}}}};
}} // namespace nb2
""".replace('{{\n    {', '{\n    {', 1).replace('}};\n} // name', '};\n} // name'))

def build(top, program):
    D = {k: f'{top}/{v}' for k, v in DIRS.items()}; work = f"{D['reports']}/arbeit"; [os.makedirs(d, exist_ok=True) for d in (*D.values(), D['audio'] + '/Vital', work)]
    subprocess.run([program, work, str(C['seed']), str(C['key_pc']), str(BPM)], check=True); seq = json.load(open(work + '/sequence.json'))
    for i, role in enumerate(ROLES):
        notes, tempo = read_midi(f'{work}/{role}.mid'); want = sorted((n[0], n[1], n[2] + seq['root'], n[3]) for n in seq['notes'] if n[4] == i); assert abs(tempo - BPM) < .01 and len(notes) == len(want) and all(a[0] == b[0] and a[2:] == b[2:] and a[1] <= b[1] for a, b in zip(notes, want)), role
        shutil.copy(f'{work}/{role}.mid', f"{D['midi']}/TEST_{role}.mid")
    save(D['audio'] + '/Testkick_126.wav', h.drums(int(at(4 * 3840) * SR))); shutil.copy(HERE + '/config.json', D['reports'] + '/testkonfiguration.json'); analyse(top, work)

def selftest(top):
    """Takes one of our renders, spoils it in known ways and checks that the bench notices, or is not disturbed."""
    import tempfile
    work = f"{top}/{DIRS['reports']}/arbeit"; seq = json.load(open(work + '/sequence.json')); x = read(work + '/S1__Grundbass.raw'); ok = True
    def check(good, what): nonlocal ok; ok &= bool(good); print('ok  ' if good else 'FAIL', what)
    a, e = align(x, seq); ref = measure(a, seq, 0); b, e2 = align(np.concatenate([np.zeros((6789, 2)), x * .3]), seq); got = measure(b, seq, 0)
    check(not e and not e2 and all(np.allclose(ref[k], got[k], atol=.6) for k in ref), 'später Start und leisere Aufnahme ändern keinen Messwert')
    t = np.arange(int(len(x) * 126 / 128)) * 128 / 126; slow = np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in (0, 1)], 1); _, e = align(slow, seq); check(e and '128' in e, f'falsches Tempo wird abgelehnt ({e})')
    _, e = align(x[:len(x) // 2], seq); check(e, f'halbe Aufnahme wird abgelehnt ({e})'); _, e = align(x * 0, seq); check(e, f'stumme Aufnahme wird abgelehnt ({e})')
    tt = np.arange(len(x)) / SR; f0 = 440 * 2 ** ((seq['root'] - 69) / 12)
    def synth(octave=0, attack=.002, rel=.01, vel=True, noise=0., detune=0.):
        y = np.zeros(len(x)); rng = np.random.default_rng(1)
        for on, off, semi, v, layer, _ in seq['notes']:
            if layer: continue
            i, n = int(at(on) * SR), int((at(off - on) + 5 * rel) * SR); s = np.arange(min(n, len(y) - i)) / SR; d = at(off - on); f = f0 * 2 ** ((semi + detune) / 12 + octave); env = np.minimum(1, s / attack) * np.where(s < d, 1, np.exp(-(s - d) / rel))
            y[i:i + len(s)] += env * (v / 127 if vel else .8) * (np.sin(2 * np.pi * f * s) + .3 * np.sin(4 * np.pi * f * s) + noise * rng.standard_normal(len(s)))
        return np.repeat(y[:, None] * .3, 2, 1)
    def all_of(**k): y, err = align(synth(**k), seq); assert not err, err; m = measure(y, seq, 0); return m, [compatibility(m, y, seq, g) for g in range(4)]
    m, c = all_of(); check(abs(m['pitch_offset_st']) < .1 and m['attack_ms'] < 8 and m['release_ms'] < 60 and m['non_harmonic_db'] < -25, f"bekannter Testton: {m['pitch_offset_st']} HT, Attack {m['attack_ms']} ms, Ausklang {m['release_ms']} ms"); check(abs(m['velocity_db'][3] - 20 * np.log10(40 / 127)) < .6, 'Velocity-Verlauf des Testtons stimmt')
    m, c2 = all_of(octave=1); check(round(m['pitch_offset_st']) == 12 and all(q['fit'] != 'Native' for q in c2), 'eine Oktave zu hoch: erkannt, nicht Native'); m, c3 = all_of(attack=.15); check(m['attack_ms'] > 80 and all(q['fit'] == 'Experimental' for q in c3), f"weicher Einsatz: {m['attack_ms']} ms, Experimental")
    m, c4 = all_of(rel=.25); check(c4[3]['fit'] == 'Experimental', f"langer Ausklang ({m['release_ms']} ms) schliesst die Pause: One Gap Experimental"); m, c5 = all_of(vel=False); check(c5[1]['fit'] == 'Experimental' and c5[0]['fit'] == c[0]['fit'], 'ohne Velocity: Ghost Roller Experimental, andere unverändert')
    m, _ = all_of(noise=.5); check(m['non_harmonic_db'] > -12, f"Rauschen wird gemessen ({m['non_harmonic_db']} dB)"); print('alle Prüfungen bestanden' if ok else 'FEHLER'); return ok

if __name__ == '__main__':
    what, top = sys.argv[1:3]
    if what == 'build': build(top, sys.argv[3])
    elif what == 'analyse': analyse(top, f"{top}/{DIRS['reports']}/arbeit")
    elif what == 'header': header(top)
    elif what == 'page': page(top, sys.argv[3])
    elif what == 'feedback': feedback(top, sys.argv[3])
    else: sys.exit(not selftest(top))
