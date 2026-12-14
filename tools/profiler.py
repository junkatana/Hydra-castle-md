#!/usr/bin/env python3
"""Sampling profiler: build.py TEST_ROM PROFILE; profiler.py level x y herox heroy [frames]. Shows the most expensive functions."""
import sys, subprocess, bisect
from collections import Counter
from test_harness import Jogo, NM, R
L, x, y, hx, hy, *n = map(int, sys.argv[1:])
j = Jogo(); j.novo(); j.poe('teste_vida', 1); j.sala(L, x, y, hx, hy, 60)
t = []; pas = j.v("playTime")
for l in subprocess.run([NM, '-C', '-n', R / 'build/hydra.elf'], capture_output=True, text=True).stdout.splitlines():
    a = l.split(' ', 2)
    if len(a) == 3 and a[1] in 'tTwW': t.append((int(a[0], 16), a[2]))
ad = [a for a, _ in t]
rel = j.v("relogio", 2); pas = j.v("playTime"); c, li, ant = Counter(), [], j.v('perfil_n', 2)
for _ in range(n[0] if n else 240):
    j.anda(1); li.append(j.v('mede_linhas', 2)); ag = j.v('perfil_n', 2)
    while ant != ag:
        c[t[bisect.bisect(ad, j.v('perfil_buf', 4, ant, False)) - 1][1]] += 1
        ant = (ant + 4) & 0x7FC
s = sum(c.values()); nq = n[0] if n else 240; print("steps per frame %.2f, draws %.2f" % ((j.v("playTime") - pas) / nq, 0 if False else (j.v("relogio", 2) - rel) / nq))
print('lines: mean', sum(li) // len(li), 'max', max(li))
for k, v in c.most_common(16): print('%5.1f%%  %s' % (100 * v / s, k))
