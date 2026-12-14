#!/usr/bin/env python3
"""Translates the original C (original/src) to C++ with fixed point (src/game/).

Replaces double with fix, sin/cos/atan2 in degrees and the void* pointers. Only generates what is missing, or everything with --force,
because src/game/ is edited by hand afterwards.
"""
import re, sys
from pathlib import Path
R = Path(__file__).resolve().parent.parent
S, D = R / 'original/src', R / 'src/game'
CAB = '// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).\n'


def fecha(s, i):
    d = 0
    while True:
        d += (s[i] == '(') - (s[i] == ')')
        i += 1
        if d == 0: return i


def trig(s):
    rad = re.compile(r'^(.*?)\s*\*\s*(?:3\.14159|PI)\s*/\s*180\s*$', re.S)
    out, i = '', 0
    while True:
        m = re.compile(r'\b(sin|cos|atan2|sqrt|floor)\(').search(s, i)
        if not m: return out + s[i:]
        out += s[i:m.start()]
        e = fecha(s, m.end() - 1)
        arg = s[m.end():e - 1]
        f = m.group(1)
        if f in ('sin', 'cos'):
            k = rad.match(arg); assert k, arg
            out += f + 'd(' + trig(k.group(1)) + ')'
        elif f == 'floor': out += 'ffloor(' + trig(arg) + ')'
        elif f == 'atan2':
            t = re.compile(r'\s*\*\s*180\)?\s*/\s*(?:3\.14159|PI)').match(s, e); assert t, s[e:e + 30]
            par = ')' if ')' in t.group(0) else ''
            out += 'atan2d(' + trig(arg) + ')' + par
            e = t.end()
        else:
            k = re.match(r'^\s*pow\((.*), 2\)\s*\+\s*pow\((.*), 2\)\s*$', arg, re.S); assert k, arg
            out += 'distf(%s, %s)' % (k.group(1), k.group(2))
        i = e


def conv(t):
    t = t.replace('\r\n', '\n')
    t = re.sub(r'#include <(math|stdio|stdlib|string)\.h>\n', '', t).replace('#include "math.h"\n', '')
    com = []
    def guarda(m): com.append(m.group(0)); return '\x01%d\x02' % (len(com) - 1)
    t = re.sub(r'/\*.*?\*/|//[^\n]*', guarda, t, flags=re.S)
    t = trig(t)
    t = re.sub(r'\bdouble\b', 'fix', t)
    t = re.sub(r'void \(\*(\w+)\)\(\);', r'void (*\1)(void*);', t)
    t = re.sub(r'->(enemyStep|enemyDraw|objectStep|objectDraw) = (\w+);', r'->\1 = (void (*)(void*))\2;', t)
    t = re.sub(r'\bvoid\* data;', 'anyp data;', t)
    t = re.sub(r'\brand\(\)', 'rnd()', t)
    t = re.sub(r'[ \t]*PHL_FreeSurface\(images\[imgBoss\]\);\n', '', t)
    t = re.sub(r'images\[imgBoss\] = PHL_LoadQDA\("l?boss(\d\d)\.bmp"\)', lambda m: 'folhaBoss(%s)' % (8 if 'lboss' in m.group(0) else int(m.group(1))), t)
    t = re.sub(r'\x01(\d+)\x02', lambda m: com[int(m.group(1))], t)
    return CAB + t + '\n'


for p in [*S.glob('*.[ch]'), *S.glob('enemies/*.[ch]')]:
    n = str(p.relative_to(S))
    if n in ('main.c', 'qda.c', 'qda.h', 'ini.c', 'ini.h', 'PHL.c', 'PHL.h', 'amigaos.h', 'stagedata.c', 'stagedata.h', 'collision.c',
             'text.c', 'options.c', 'inventory.c', 'titlescreen.c', 'game.c'): continue
    q = D / re.sub(r'\.c$', '.cpp', n)
    if q.exists() and '--force' not in sys.argv: continue
    q.parent.mkdir(parents=True, exist_ok=True)
    q.write_text(conv(p.read_text(errors='replace')))
