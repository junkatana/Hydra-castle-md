#!/usr/bin/env python3
"""Em cada sala com inimigos, golpeia ate todos os que podem morrer morrerem (ROM com TESTE); resume por tipo."""
import sys, collections
from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from teste import *
from teste_salas import mapa, livre
from objetos import lista
NOME = {0:'slime',1:'morcego',2:'lesma',3:'cavaleiro',9:'slime verm.',12:'caveira',13:'peixe',14:'pula-agua',15:'podoboo',16:'thwomp',17:'esqueleto',18:'ghoul',19:'foca',20:'agua-viva',21:'mago',24:'abelha',26:'javali',27:'roda',28:'golem',29:'cav. veneno',30:'cao',31:'cav. bumer.',32:'abobora'}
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
