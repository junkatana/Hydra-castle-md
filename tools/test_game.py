#!/usr/bin/env python3
"""Functional test of the whole game (ROM built with 'build.py TEST_ROM'): save, doors, chests, bosses, death and ending.
usage: test_game.py [save doors chests bosses death ending]   screenshots in work/screenshots."""
import sys; sys.path.insert(0, str(__import__('pathlib').Path(__file__).parent))
from test_harness import *
from room_objects import lista
OB = lista(); NOMES = {40: 'dodo', 41: 'batboss', 42: 'crab', 43: 'gyra', 44: 'lolidra', 45: 'devil', 46: 'garm', 47: 'hydra'}
quais = sys.argv[1:] or ['save', 'doors', 'chests', 'bosses', 'death', 'ending']
ok = lambda n, c, extra='': print(('OK    ' if c else 'FAIL  ') + n, extra, flush=True)


def vai(j, q, esp=40, dx=20):
    L, x, y, r, o = q; j.sala(L, x, y, o[1] * 20 + dx, o[2] * 20, esp)
pos = lambda j: [j.v(k) for k in ('level', 'screenX', 'screenY')] + [round(j.fx('herox')), round(j.fx('heroy'))]


if 'save' in quais:
    j = Jogo(); j.novo(); j.poe('teste_vida', 1)
    q = [q for q in OB if q[4][0] == 74 and q[0] == 0][2]; vai(j, q)
    j.poe('hasItem', 1, 1, 5); j.poe('hasKey', 1, 1, 2); j.poe('flags', 1, 1, 17)
    a = pos(j); j.anda(3, 'U'); j.anda(20); j.foto('save1'); j.anda(90)
    j.e.core.retro_reset(); j.anda(60); j.foto('save2'); j.anda(4, 'S'); j.anda(100); b = pos(j); j.foto('save3')
    ok('save, reset and LOAD GAME', a == b and j.v('hasItem', 1, 5) == 1 and j.v('hasKey', 1, 2) == 1 and j.v('flags', 1, 17) == 1, f'{a} {b}')
    # autosave when changing rooms, then RESUME
    vai(j, [q for q in OB if q[4][0] == 74 and q[0] == 0][3]); a = pos(j)
    j.e.core.retro_reset(); j.anda(60); j.foto('save4'); j.anda(4, 'S'); j.anda(100); b = pos(j)
    ok('autosave and RESUME', a[:3] == b[:3], f'{a} {b}')

if 'doors' in quais:
    j = Jogo(); j.novo(); j.poe('teste_vida', 1); fs = []
    for q in [q for q in OB if q[4][0] == 75 and not q[4][7]]:
        vai(j, q); o = q[4]
        for k in range(8): j.poe('hasKey', 1, 1, k)
        if o[3] == 8: vai(j, q)
        for k in range(8): j.poe('hasKey', 1, 1, k)
        for _ in range(3):
            j.anda(3, 'U'); j.anda(37)
            if _ == 1 and o[3] and len(fs) < 8: pass
        for _ in range(300):
            j.anda(1)
            if j.v('level') == o[3] and j.v('screenX') + 12 * j.v('screenY') == o[4]: break
        if o[3]: j.anda(60); j.foto(f'porta{o[3]}'); fs.append(j.p / f'porta{o[3]}.png'); j.anda(160)
        else: j.anda(40)
        p = pos(j); j.anda(30)
        ok(f'door level {q[0]} -> {o[3]}', p[0] == o[3] and p[1] + 12 * p[2] == o[4], f'{p}')
    folha(fs, 'work/doors.png', 4)

if 'chests' in quais:
    j = Jogo(); j.novo(); j.poe('teste_vida', 1); fs = []; n = 0
    for q in [q for q in OB if q[4][0] == 73]:
        o = q[4]; it = o[3]; vai(j, q, 12)
        var, d = ('hasWeapon', it) if it <= 4 else ('hasItem', it - 5) if it <= 32 else ('hasKey', it - 33)
        j.poe(var, 0, 1, d); vai(j, q, 12); j.poe('roomSecret', 1)
        for t in range(12):
            j.poefx('herox', o[1] * 20 + 20); j.poefx('heroy', o[2] * 20); j.anda(6); j.anda(2, 'U'); j.anda(2)
            if j.v(var, 1, d): break
        j.anda(40); j.foto(f'bau{it}'); fs.append(j.p / f'bau{it}.png'); tem = j.v(var, 1, d)
        j.anda(4, '1'); j.anda(60); x = j.v('playTime'); j.anda(20); n += bool(tem) and j.v('playTime') > x
        if not tem or j.v('playTime') <= x: ok(f'bau item {it} room {q[3]}', False, f'{pos(j)} tem {tem}')
    ok('chests opened', n == len(fs), f'{n}/{len(fs)}'); folha(fs, 'work/chests.png', 6)
    j.anda(4, 'S'); j.anda(30); j.foto('inv1'); j.anda(4, 'R'); j.anda(20); j.foto('inv2'); j.anda(4, 'D'); j.anda(20); j.foto('inv3'); j.anda(4, 'S'); j.anda(30)
    j.foto('inv4'); folha([j.p / f'inv{k}.png' for k in (1, 2, 3, 4)], 'work/inv.png', 2)

if 'bosses' in quais:
    fs = []; j = Jogo(); j.novo(); j.poe('teste_vida', 1)
    for q in [q for q in OB if 40 <= q[4][0] <= 47]:
        L, x, y, r, o = q; nm = NOMES[o[0]]
        hx = 320 if o[0] != 47 else 80
        if r in (94, 197, 207): hx = 200
        if r in (201, 211): hx = 440
        j.poe('teste_forte', 0); j.sala(L, x, y, hx, 300 if o[0] != 47 else 318, 150); j.foto(f'chefe{r}a'); fs.append(j.p / f'chefe{r}a.png')
        bf = j.v('bossFlag'); j.poe('teste_forte', 1); t = 0
        while not j.v('bossDefeatedFlag') and not (48 <= o[3] < 60 and j.v('flags', 1, o[3])) and t < 9000 and j.v('level') == L: j.poe('invincible', 30); j.anda(3, '1'); j.anda(21); t += 24
        j.foto(f'chefe{r}b'); fs.append(j.p / f'chefe{r}b.png'); j.anda(200)
        ok(f'boss {nm} room {r}', j.v('bossDefeatedFlag') or 48 <= o[3] < 60 and j.v('flags', 1, o[3]), f'bossFlag {bf}, {t} frames, {pos(j)}')
        if o[0] == 47: break
    folha(fs, 'work/bosses.png', 6)

if 'ending' in quais:
    j = Jogo(); j.novo(); j.poe('teste_vida', 1)
    j.sala(8, 5, 6, 80, 318, 150); j.poe('teste_forte', 1); t = 0
    while not j.v('bossDefeatedFlag') and t < 400: j.poe('invincible', 30); j.anda(3, '1'); j.anda(21); t += 1
    j.poe('teste_forte', 0); j.anda(300); j.foto('fim_a'); fs = [j.p / 'fim_a.png']
    j.poefx('herox', 320); j.anda(10); j.anda(14, '2')
    for k in range(64):
        j.anda(60); j.foto(f'fim{k}')
        if k < 20 or k % 3 == 0: fs.append(j.p / f'fim{k}.png')
    folha(fs, 'work/ending.png', 6)

if 'death' in quais:
    j = Jogo(); j.novo(); j.sala(1, 9, 4, 300, 300, 60); j.poe('teste_vida', 0); j.poefx('herohp', 1); t = 0
    while j.fx('herohp') > 0 and t < 3000: j.anda(10); t += 10
    ok('hero dies', j.fx('herohp') <= 0, f'{t} frames'); j.anda(250); j.foto('death1'); j.anda(4, 'S'); j.anda(90); j.foto('death2')
    folha([j.p / 'death1.png', j.p / 'death2.png'], 'work/death.png', 2)
