#!/usr/bin/env python3
"""Random buttons from random rooms, with all items (TEST_ROM build). usage: test_monkey.py [seed] [rooms]"""
import random, sys
from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from test_harness import *
from test_rooms import ST, mapa, livre
sem = int(sys.argv[1]) if len(sys.argv) > 1 else 1; n = int(sys.argv[2]) if len(sys.argv) > 2 else 40
random.seed(sem); j = Jogo(pasta=R / f'work/monkey{sem}'); j.novo(); j.poe('teste_vida', 1); fs = []; trocas = 0; parado = 0
salas = [(L, k, r) for L in range(9) for k, r in enumerate(ST[L]) if r >= 0]
for s in range(n):
    L, k, r = random.choice(salas); hx, hy = livre(mapa(r)); j.sala(L, k % 12, k // 12, hx, hy, 30)
    for v, q in (('hasWeapon', 5), ('hasItem', 28), ('hasKey', 8)):
        for i in range(q): j.poe(v, 1, 1, i)
    j.poe('heroWeapon', random.randrange(5)); j.poe('heroAmmo', 99)
    ant = j.v('screenX') + 12 * j.v('screenY')
    for _ in range(60):
        t = random.choice(['', 'L', 'R', 'L', 'R', 'U', 'D']) + random.choice(['', '1', '2', '12', 'A', '2', 'DA']) + ('S' if random.random() < .01 else '')
        j.anda(random.randrange(4, 28), t); j.anda(1, t[:1])
        a = j.v('screenX') + 12 * j.v('screenY'); trocas += a != ant; ant = a
    p = j.v('playTime'); j.anda(60); parado += j.v('playTime') == p
    if s % 4 == 0: j.foto(f'm{s}'); fs.append(j.p / f'm{s}.png')
    if j.v('mem_min', 2) == 0 or j.v('mem_min', 2, 2) == 0: print('out of memory', L, r)
folha(fs, f'work/monkey{sem}.png', 5)
print(f'seed {sem}: {n} rooms, {trocas} room changes, {parado} times in a menu/box, lowest memory', [j.v('mem_min', 2, 2 * i) for i in range(3)])
