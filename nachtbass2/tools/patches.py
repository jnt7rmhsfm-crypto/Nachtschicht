#!/usr/bin/env python3
"""The three sounds of the prototype in one table. patches.py [trims.json] writes core/Patches.h. Trims come from prototype_trims.py."""
import json, sys
COMMON = dict(drift=.04, velFilter=.5, chorus=0, detune=0, subWarm=.3, glide=.05)
F = dict(pump=.55, pumpBite=.35, pumpLen=.42); A = dict(pump=.35, pumpBite=.25, pumpLen=.35)
S = {
 # two-operator FM: the index dies within 60 ms, so the attack is hard and the body is almost a pure sub
 'Tight Punch': (dict(model=4, filterType=0, farbe=.62, sub=.80, biss=.42, drive=.25, reso=.1, fBase=750, fEnv=.35, fDecay=.07, aDecay=.20, aSustain=.42, aRelease=.022, pitchEnv=5, pitchDecay=.013, punch=.5, bissHp=70),
                 dict(model=4, filterType=0, farbe=.85, sub=.25, biss=.55, drive=.2, reso=.15, fBase=900, fEnv=.4, fDecay=.05, aDecay=.09, aSustain=.06, aRelease=.03, pitchEnv=3, pitchDecay=.01, punch=.5, bissHp=90)),
 # saw ring-modulated with a square through the driven Korg-type filter, a little dirt behind it; the sub stays clean. Accent: hard sync
 'Dirty Groove': (dict(model=2, filterType=2, farbe=.35, sub=.85, biss=.42, drive=.6, reso=.28, fBase=260, fEnv=.5, fDecay=.14, aDecay=.55, aSustain=.62, aRelease=.03, pitchEnv=2, pitchDecay=.012, punch=.35, bissHp=120, dreck=.18),
                  dict(model=3, filterType=2, farbe=.32, sub=.25, biss=.5, drive=.5, reso=.25, fBase=500, fEnv=.45, fDecay=.09, aDecay=.14, aSustain=.12, aRelease=.03, pitchEnv=2, pitchDecay=.012, punch=.3, bissHp=100, dreck=.12)),
 # additive drawbars: round bars below, the bright set with the twelfth on top as a short pluck
 'Organ / Pluck': (dict(model=6, filterType=0, farbe=.35, sub=.70, biss=.55, drive=.15, reso=.05, fBase=700, fEnv=.35, fDecay=.09, aDecay=.45, aSustain=.5, aRelease=.045, pitchEnv=0, pitchDecay=.01, punch=.6, bissHp=60, subWarm=.5),
                   dict(model=6, filterType=0, farbe=1.0, sub=.20, biss=.6, drive=.2, reso=.05, fBase=1500, fEnv=.4, fDecay=.08, aDecay=.16, aSustain=.10, aRelease=.05, pitchEnv=1, pitchDecay=.008, punch=.6, bissHp=90)),
}
trims = json.load(open(sys.argv[1])) if len(sys.argv) > 1 else {}
def code(d, trim):
    return '[] { Params p; ' + ' '.join(f'p.{k} = {v};' if k in ('model', 'filterType') else f'p.{k} = {float(v)!r}f;' for k, v in d.items()) + f' p.trimDb = {trim:.2f}f; return p; }}()'
o = '''#pragma once
// The three sounds, each with two voices of its own: foundation and accent. Written by tools/patches.py, change the table there.
// A sound knows nothing about notes, a groove knows nothing about sounds.
#include <array>
#include "Synth.h"

namespace nb2
{
struct Patch { const char* name; Params foundation, accent; };
inline const std::array<Patch, %d>& patches()
{
    static const std::array<Patch, %d> list { {
''' % (len(S), len(S))
for n, (f, a) in S.items(): o += f'        {{ "{n}",\n            {code({**COMMON, **F, **f}, trims.get(n + "_f", 0))},\n            {code({**COMMON, **A, **a}, trims.get(n + "_a", 0))} }},\n'
open('core/Patches.h', 'w').write(o + '    } };\n    return list;\n}\n} // namespace nb2\n')
