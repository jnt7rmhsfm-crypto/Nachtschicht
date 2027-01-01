# Loudness match: render <dir> 128 --trim > levels.json, then: update_trims.py levels.json ../Source/BassTrims.h
import json, sys
d = json.load(open(sys.argv[1]))
t = [max(-15.0, min(9.0, -15.0 - v[0])) for v in d.values()]
t = [min(x, -2.0 - v[2]) for x, v in zip(t, d.values())]      # peaks stay below -2 dB
# presets that existed before v5 keep their loudness, so old songs and habits stay valid
import os, re
legacy = open(os.path.join(os.path.dirname(os.path.abspath(sys.argv[2])), 'BassLegacy.h')).read().split('legacyTrims')[1]
old = {n: float(v) for n, v in re.findall(r'\{ "([^"]+)", (-?[\d.]+)f \}', legacy)}
t = [old.get(n, x) for n, x in zip(d, t)]
rows = ',\n'.join('        ' + ', '.join('%.2ff' % x for x in t[i:i + 12]) for i in range(0, len(t), 12))
open(sys.argv[2], 'w').write('''#pragma once
#include <vector>
namespace nb
{
// Loudness match per preset in dB (measured offline with tools/render.cpp, target -15 dB RMS at Cutoff 50 %%).
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t {
%s };
    return t;
}
} // namespace nb
''' % rows)
