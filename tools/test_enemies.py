#!/usr/bin/env python3
"""In every room with enemies, attacks until all that can die are dead (TEST_ROM build); summary by type."""
import sys, collections
from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from test_harness import *
from test_rooms import mapa, livre
from room_objects import lista
NOME = {0:'slime',1:'bat',2:'slug',3:'knight',9:'red slime',12:'skull',13:'fish',14:'water jumper',15:'podoboo',16:'thwomp',17:'skeleton',18:'ghoul',19:'seal',20:'jellyfish',21:'wizard',24:'bee',26:'boar',27:'fire wheel',28:'golem',29:'poison knight',30:'dog',31:'boomerang knight',32:'pumpkin'}
j = Jogo(); j.novo(); j.poe('teste_vida', 1); por = collections.defaultdict(list)
n = lambda: sum(j.v('enemies', 4, 4 * i) != 0 for i in range(40) if 4 * i < TAM)
syms = sorted(j.sim.values()); e = j.sim['enemies']; TAM = min(a for a in syms if a > e) - e
feitas = collections.Counter(); salas = {}
for L, x, y, r, o in lista():
    if o[0] < 40: salas.setdefault((L, x, y, r), []).append(o[0])
for (L, x, y, r), ts in salas.items():
    if all(feitas[t] >= 2 for t in ts): continue
    for t in set(ts): feitas[t] += 1
    hx, hy = livre(mapa(r)); j.poe('teste_forte', 0); j.sala(L, x, y, hx, hy, 20); a = n(); j.poe('teste_forte', 1)
    for _ in range(40):
        j.poe('invincible', 30); j.anda(3, '1'); j.anda(21)
        if j.v('screenX') != x or j.v('screenY') != y or n() == 0: break
    print(f'{L}/{r} {[NOME.get(t, t) for t in ts]}: {a} -> {n()}', flush=True)
