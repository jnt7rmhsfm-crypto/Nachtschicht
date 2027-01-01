#!/usr/bin/env python3
"""Same loudness for every sound. Level = mean of plain RMS and K-weighted loudness, because K-weighting alone
underrates a sub bass. Usage: trims.py <render program> <SoundTrims.h>"""
import re, subprocess, sys, tempfile
TARGET = -18.0

def level(path):
    t = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', path, '-af', 'ebur128=framelog=quiet,astats=measure_perchannel=none', '-f', 'null', '-'], capture_output=True, text=True).stderr
    return (float(re.findall(r'I:\s+(-?[\d.]+) LUFS', t)[-1]) + float(re.findall(r'RMS level dB: (-?[\d.]+)', t)[-1])) / 2

if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([sys.argv[1], 'sounds', d], check=True)
        t = [round(TARGET - level(f'{d}/{i}.wav'), 2) for i in range(10)]
    open(sys.argv[2], 'w').write('#pragma once\n// Written by tools/trims.py: same loudness for every sound.\nnamespace nb2 { constexpr float soundTrims[] { ' + ', '.join(f'{x:.2f}f' for x in t) + ' }; }\n')
    print(t)
