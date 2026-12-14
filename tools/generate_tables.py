#!/usr/bin/env python3
"""Generates build/sine.h and build/sine14.h (sines in quarter degrees and arctangent)."""
import math
from pathlib import Path
B = Path(__file__).resolve().parent.parent / 'build'
B.mkdir(exist_ok=True)
L = lambda g: ','.join(map(str, g))
(B / 'sine.h').write_text('// Generated: sine in quarter degrees and arctangent (0..1 in 256 steps), 16.16\n'
    'static const int T_SENO[1440] = {%s};\n' % L(round(65536 * math.sin(math.radians(i / 4))) for i in range(1440)) +
    'static const int T_ATAN[257] = {%s};\n' % L(round(65536 * math.degrees(math.atan(i / 256))) for i in range(257)))
(B / 'sine14.h').write_text('extern const short T_SENO14[1800] = {%s};\n' % L(round(16384 * math.sin(math.radians(i / 4))) for i in range(1800)))
