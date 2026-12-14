#!/usr/bin/env python3
"""Gera build/senos.h e build/senos14.h (senos em quartos de grau e arco tangente)."""
import math
from pathlib import Path
B = Path(__file__).resolve().parent.parent / 'build'
B.mkdir(exist_ok=True)
L = lambda g: ','.join(map(str, g))
(B / 'senos.h').write_text('// Gerado: seno em quartos de grau e arco tangente (0..1 em 256 passos), 16.16\n'
    'static const int T_SENO[1440] = {%s};\n' % L(round(65536 * math.sin(math.radians(i / 4))) for i in range(1440)) +
    'static const int T_ATAN[257] = {%s};\n' % L(round(65536 * math.degrees(math.atan(i / 256))) for i in range(257)))
(B / 'senos14.h').write_text('extern const short T_SENO14[1800] = {%s};\n' % L(round(16384 * math.sin(math.radians(i / 4))) for i in range(1800)))
