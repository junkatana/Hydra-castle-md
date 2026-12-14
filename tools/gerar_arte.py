#!/usr/bin/env python3
"""Converte a arte e as salas do Hydra Castle Labyrinth para o Mega Drive.

Entrada: arte/folhas/*.png (tools/extrair_folhas.py), original/data/{map,obj}, original/src/stagedata.c
Saida:   build/arte.s (incbin), build/arte.bin e build/arte.h
Paletas: PAL0 = sala, PAL1 = heroi + HUD, PAL2 = efeitos e objetos comuns, PAL3 = inimigos da sala (biblioteca).
Sem pontilhado: cor que nao cabe vai para a mais parecida, com peso maior na matiz.
"""
import glob, re, struct, sys
from collections import Counter, defaultdict
from pathlib import Path
import numpy as np
from PIL import Image

R = Path(__file__).resolve().parent.parent
O = R / 'original'
F = R / 'arte/folhas'
OUT = R / 'build'


def folha(n):
    a = np.array(Image.open(next(F.glob(f'??_{n}.png'))).convert('RGB')).astype(int)
    a = (a * 7 + 127) // 255
    return a[..., 0] * 64 + a[..., 1] * 8 + a[..., 2]


# ------------------------------------------------------------------ distancia de cor
def _lab():
    v = np.array([[(c >> 6) * 34, (c >> 3 & 7) * 34, (c & 7) * 34] for c in range(512)]) / 255.0
    v = np.where(v > .04045, ((v + .055) / 1.055) ** 2.4, v / 12.92)
    m = np.array([[.4124, .3576, .1805], [.2126, .7152, .0722], [.0193, .1192, .9505]])
    x = v @ m.T / np.array([.9505, 1, 1.089])
    f = np.where(x > .008856, np.cbrt(x), 7.787 * x + 16 / 116)
    return np.stack([116 * f[:, 1] - 16, 500 * (f[:, 0] - f[:, 1]), 200 * (f[:, 1] - f[:, 2])], -1)


LAB = _lab()
_C = np.hypot(LAB[:, 1], LAB[:, 2])
_dL = LAB[:, None, 0] - LAB[None, :, 0]
_dC = _C[:, None] - _C[None, :]
_dab = (LAB[:, None, 1] - LAB[None, :, 1]) ** 2 + (LAB[:, None, 2] - LAB[None, :, 2]) ** 2
DIST = _dL ** 2 + _dC ** 2 + 2.5 * np.maximum(0, _dab - _dC ** 2)


def reduz(hist, n, fixas=()):
    """Escolhe ate n cores (existentes) para o histograma; 'fixas' nunca saem."""
    cols = sorted(set(hist) | set(fixas))
    w = {c: hist.get(c, 0) ** .6 + .01 for c in cols}
    cur = list(cols)
    while len(cur) > n:
        best = None
        D = DIST[np.ix_(cols, cur)]
        o = np.argsort(D, 1)
        ww = np.array([w[c] for c in cols])
        d1 = D[np.arange(len(cols)), o[:, 0]]
        d2 = D[np.arange(len(cols)), o[:, 1]]
        for j, c in enumerate(cur):
            if c in fixas:
                continue
            m = o[:, 0] == j
            e = ((d2 - d1) * ww)[m].sum()
            if best is None or e < best[0]:
                best = (e, j)
        cur.pop(best[1])
    return cur


def erro(hist, pal):
    if not hist:
        return 0.0
    k = list(hist)
    return float((DIST[np.ix_(k, pal)].min(1) * np.array([hist[c] for c in k])).sum())


# ------------------------------------------------------------------ quadros de sprite
# imagem do jogo -> (id, folha, [(y0, y1, larg, alt)]) em pixels reais (metade das coordenadas do jogo)
FOLHAS = {
    'E': ('ene01', [(0, 320, 20, 20)]),
    'M': ('chr20', [(0, 320, 20, 20)]),
    'B': ('chr32', [(0, 256, 32, 32)]),
    'H': ('mychr', [(0, 140, 20, 20), (140, 180, 20, 40)]),
    'X': ('chr64', [(0, 144, 64, 48)]),
    'T': ('chr20x40', [(0, 40, 20, 40)]),
    'F': ('chr60x20', [(0, 60, 60, 20)]),
    'I': ('items', [(0, 60, 20, 20)]),
    'L': ('font8x8-01', [(0, 48, 8, 8)]),
    '1': ('boss01', [(0, 192, 48, 48)]),
    '2': ('boss02', [(0, 40, 40, 40)]),
    '3': ('boss03', [(0, 48, 64, 48)]),
    '4': ('boss04', [(0, 64, 64, 64), (64, 96, 32, 32)]),
    '5': ('boss05', [(0, 64, 64, 64), (64, 96, 32, 32)]),
    '6': ('boss06', [(0, 40, 40, 40)]),
    '7': ('boss07', [(0, 128, 64, 64)]),
    '8': ('lboss01', [(0, 32, 40, 32), (32, 64, 32, 32), (64, 192, 64, 64)]),
}
IMG = {k: folha(v[0]) for k, v in FOLHAS.items()}
# a cor de fundo dos itens e o azul claro das caixas; vira transparente
ITEM_FUNDO = IMG['I'][0, 0]
IMG['I'] = np.where(IMG['I'] == ITEM_FUNDO, 0, IMG['I'])


def g(sh, *rows):
    """('E', (linha, c0, c1), ...) -> lista de quadros"""
    return [(sh, r, c) for r, a, b in rows for c in range(a, b + 1)]


HEROI = g('H', *[(r, 0, 15) for r in range(7)]) + [('H', 7, 0), ('H', 7, 1)]
COMUM = (g('M', (1, 0, 15), (2, 0, 15), (3, 0, 2), (3, 6, 15), (4, 0, 15), (5, 0, 7), (6, 0, 15), (7, 0, 15),
           (11, 0, 7)) + g('B', (0, 0, 9), (1, 0, 8)) + g('X', *[(r, 0, 4) for r in range(3)]))
AGUA = g('M', (0, 5, 9), (0, 11, 12))
LAVA = g('M', (5, 10, 15))
PROJ = dict(bala=g('M', (12, 4, 7)), fogo=g('M', (11, 8, 15)), laser=g('M', (12, 0, 3)),
            chama=g('F', *[(r, 0, 4) for r in range(3)]), pedra=g('E', (4, 8, 15)), ar=g('M', (14, 0, 1)))


def grupos_obj(d):
    """Registro de 16 bytes -> grupos de quadros que ele pode mostrar."""
    t, v = d[0], d[3]
    E = lambda *r: ('E%s' % (r,), g('E', *r))
    if t in (0, 9):
        return [E((0, 0, 6)), E((0, 7, 13)), E((12, 0, 6))][v:v + 1] if v < 3 else []
    tab = {2: E((1, 0, 5)), 12: E((1, 12, 15)), 13: E((9, 9, 15)), 17: E((6, 4, 15)), 19: E((5, 10, 15)),
           20: E((13, 0, 6)), 21: E((12, 13, 15)), 24: E((12, 7, 12)), 26: E((9, 0, 8)),
           28: E((4, 8, 15), (7, 6, 9)), 29: E((7, 0, 5)), 30: E((1, 6, 11)), 31: E((10, 10, 15)),
           32: E((14, 0, 5), (6, 0, 3)), 11: E((10, 0, 9)), 15: E((13, 7, 11))}
    P = lambda k: ('P' + k, PROJ[k])
    M = lambda *r: ('M%s' % (r,), g('M', *r))
    r = []
    if t == 1: r = [E((7, 10, 15)) if v == 1 else E((3, 0, 5))]
    elif t == 3: r = [E((5, 6, 9)) if v == 1 else E((5, 0, 5))]
    elif t == 4: r = [E((2, 0, 3)), P('bala')]
    elif t == 5: r = [E((2, 4, 7)), P('chama')]
    elif t == 6: r = [E((2, 8, 11)), P('laser')]
    elif t == 7: r = [E((3, 6, 9)), P('pedra')]
    elif t == 10: r = [E((0, 14, 15)), P('fogo')]
    elif t == 25: r = [E((3, 10, 11)), P('ar')]
    elif t == 14: r = [E((11, 5, 13)) if v == 1 else E((11, 0, 4))]
    elif t == 16: r = [M((10, 6, 8))]
    elif t == 18: r = [E((8, 0, 7)) if v == 1 else E((4, 0, 7))]
    elif t == 27: r = [E((3, 12, 15), (2, 12, 15))]
    elif t == 22: r = [('pend', [('B', 2, 0), ('B', 2, 1), ('B', 1, 9)])]
    elif t in tab: r = [tab[t]]
    elif t == 40: r = [('b1', g('1', *[(k, 0, 5) for k in range(4)])), P('fogo')]
    elif t == 41: r = [('b3', g('3', (0, 0, 4))), P('fogo')]
    elif t == 42: r = [('b6', g('6', (0, 0, 7))), M((0, 1, 3))]
    elif t == 43: r = [('b2', g('2', (0, 0, 7)))]
    elif t == 44: r = [('b5', g('5', (0, 0, 4), (1, 0, 9)))]
    elif t == 45: r = [('b4', g('4', (0, 0, 4), (1, 0, 9))), M((12, 11, 13))]
    elif t == 46: r = [('b7', g('7', (0, 0, 4), (1, 0, 4))), ('grock', g('B', (3, 4, 9), (4, 0, 1)))]
    elif t == 47: r = [('b8', g('8', (0, 0, 7), (1, 0, 9), *[(k, 0, 4) for k in (2, 3)])), M((12, 8, 10)),
                       ('hrock', g('B', (2, 2, 9))), ('hshock', g('B', (3, 0, 3)))]
    elif t == 50: r = [M((10, 0, 0))]
    elif t == 51: r = [M((10, 1, 1))]
    elif t == 52: r = [M((10, 3, 3))]
    elif t == 53: r = [M((13, 0, 4)) if v else M((13, 5, 9))]
    elif t == 54: r = [M((10, 5, 5), (10, 10, 10))]
    elif t == 55: r = [M((10, 2, 2))]
    elif t == 56: r = [M((14, 2, 5))]
    elif t == 57: r = [M((10, 9, 9))]
    elif t == 73: r = [M((0, 13, 13))]
    elif t == 74: r = [M((8, 0, 3))]
    elif t == 75: r = [M((0, 14, 15))]
    elif t == 76: r = [M((14, 6, 8))]
    elif t == 77: r = [M((8, 4, 5))]
    elif t == 80: r = [M((15, 2, 4))]
    if t == 19: r.append(('ling', g('T', (0, 5, 15))))
    if t == 29: r.append(M((13, 10, 15)))
    if t == 31: r.append(M((9, 0, 15)))
    return r


def pix(fr):
    sh, r, c = fr
    a = IMG[sh]
    for y0, y1, w, h in FOLHAS[sh][1]:
        n = (y1 - y0) // h
        if r < n:
            return a[y0 + r * h:y0 + r * h + h, c * w:c * w + w]
        r -= n
    raise KeyError(fr)


def hist(frs):
    k = Counter()
    for f in frs:
        k.update(int(v) for v in pix(f).flat if v)
    return k


# ------------------------------------------------------------------ salas
src = re.sub(r'//.*', '', (O / 'src/stagedata.c').read_text())
nums = list(map(int, re.findall(r'-?\d+', src.split('{', 1)[1])))
STAGE = [nums[i * 96:(i + 1) * 96] for i in range(9)]
NIVEL = {r: l for l in range(9) for r in STAGE[l] if r >= 0}
TS = [folha(n) for n in ('stage01', 'stage02', 'stage02', 'stage03', 'stage04', 'stage03', 'stage02', 'stage05', 'stage08')]
SALAS = sorted(NIVEL)
OBJ = {r: (O / f'data/obj/{r:03d}.dat').read_bytes() if (O / f'data/obj/{r:03d}.dat').exists() else b'' for r in SALAS}


def mapa(r, a):
    d = (O / f'data/map/{r:03d}{a}.map').read_bytes()
    return [[d[162 + (y * 16 + x) * 2 + y * 12] for x in range(16)] for y in range(12)]


class Sala:
    def __init__(s, r):
        s.r, s.L = r, NIVEL[r]
        s.back, s.fore = mapa(r, 'a'), mapa(r, '')
        s.ob = [OBJ[r][i:i + 16] for i in range(0, len(OBJ[r]) // 16 * 16, 16)]
        s.dyn = {}                                    # (tx,ty) -> codigo novo do tile (0 = some, 3 = escada)
        for y in range(12):
            for x in range(16):
                if s.fore[y][x] in (0xB0, 0xB1, 0xB2):
                    s.dyn[x, y] = 0
        for o in s.ob:
            if o[0] == 70:
                s.dyn[o[1] // 2, o[2] // 2] = 0
        for o in s.ob:
            if o[0] == 79:
                for y in range(o[2] // 2, -1, -1):
                    if (o[1] // 2, y) in s.dyn: print('aviso: escada sobre bloco', r)
                    s.dyn[o[1] // 2, y] = 3
        s.agua = any(0x16 == v for l in s.fore for v in l)
        s.lava = any(0x12 == v for l in s.fore for v in l)
        s.nf = {(0, 0): 1, (1, 0): 4, (0, 1): 3, (1, 1): 12}[s.agua, s.lava]

    def tile(s, x, y, quadro, trocado):
        ts = TS[s.L]
        t = lambda c: ts[(c >> 4) * 20:(c >> 4) * 20 + 20, (c & 15) * 20:(c & 15) * 20 + 20]
        im = t(s.back[y][x]).copy()
        c = s.fore[y][x]
        if trocado:
            c = s.dyn[x, y]
        if c == 0x12: c = 0x12 + quadro % 3
        elif c == 0x16: c = 0x16 + quadro % 4
        if c:
            f = t(c)
            im[f != 0] = f[f != 0]
        return im

    def monta(s):
        """celulas[y][x] = lista de variantes 8x8 [estado*nf + quadro]; info = tiles dinamicos e quadros da celula"""
        cache = {}
        def T(x, y, q, d):
            k = (x, y, q, d)
            if k not in cache: cache[k] = s.tile(x, y, q, d)
            return cache[k]
        s.cel = {}
        for cy in range(30):
            for cx in range(40):
                tl = sorted({(x // 20, y // 20) for x in (cx * 8, cx * 8 + 7) for y in (cy * 8, cy * 8 + 7)}, key=lambda t: (t[1], t[0]))
                dy = [t for t in tl if t in s.dyn]
                an = any(s.fore[t[1]][t[0]] in (0x12, 0x16) for t in tl)
                nf = s.nf if an else 1
                v = []
                for m in range(1 << len(dy)):
                    for q in range(nf):
                        c = np.zeros((8, 8), int)
                        for t in tl:
                            im = T(t[0], t[1], q, t in dy and (m >> dy.index(t)) & 1)
                            x0, y0 = t[0] * 20 - cx * 8, t[1] * 20 - cy * 8
                            a, b, e, f = max(0, x0), min(8, x0 + 20), max(0, y0), min(8, y0 + 20)
                            c[e:f, a:b] = im[e - y0:f - y0, a - x0:b - x0]
                        v.append(c)
                s.cel[cx, cy] = (dy, nf, v)


salas = {r: Sala(r) for r in SALAS}
for s in salas.values():
    s.monta()

# ------------------------------------------------------------------ paletas dos sprites
RGB = lambda r, g, b: ((r * 7 + 127) // 255) * 64 + ((g * 7 + 127) // 255) * 8 + (b * 7 + 127) // 255
PRETO, BRANCO, AZUL, VERM, VERDE, ROSA = 0, RGB(255, 255, 255), RGB(0, 0, 255), RGB(255, 0, 0), RGB(128, 255, 0), RGB(255, 128, 255)
CLARO = RGB(119, 166, 219)
HUD = folha('status')
fonte = sorted(set(int(v) for v in IMG['L'].flat) - {0})
hud_c = sorted(set(int(v) for v in HUD[:48].flat) - {0})
# PAL1: preto opaco + fonte + HUD + barra + azul da caixa + heroi
fixas1 = sorted(set([BRANCO, AZUL, VERM, VERDE, ROSA] + hud_c + [c for c in fonte if c in (BRANCO, VERM, RGB(255, 255, 0))]))
hh = hist(HEROI)
P1 = reduz(hh, 14, ())
# junta as fixas aceitando a cor do heroi quando ela ja e quase igual
def poe(P, c, lim, n=14):
    if DIST[c, P].min() <= lim: return
    if len(P) < n: P.append(c); return
P1 = reduz(hh, 10)
for c in (BRANCO, VERM, VERDE, AZUL, ROSA):
    poe(P1, c, 60)
while len(P1) < 14:
    e = {c: DIST[c, P1].min() * hh.get(c, 1) for c in hh if c not in P1}
    if not e: break
    P1.append(max(e, key=e.get))
P1 = [PRETO] + P1[:14]
print('PAL1:', ['%03o' % c for c in P1])
hc = hist(COMUM + AGUA + LAVA)
resto = Counter({c: n for c, n in hc.items() if DIST[c, P1[1:]].min() > 0})


def melhor(h, pals):
    e = [erro(h, p) for p in pals]
    i = int(np.argmin(e))
    return i, e[i]


# PAL2: so com os quadros comuns que PAL1 nao atende bem
P2 = reduz(hc, 15)
for _ in range(6):
    h = Counter()
    for f in COMUM + AGUA + LAVA:
        k = hist([f])
        if erro(k, P1[1:]) > erro(k, P2) * 1.0: h += k
    P2 = reduz(h, 15)
tot = sum(hc.values())
print('PAL1', len(P1), 'erro medio heroi %.1f' % (erro(hh, P1[1:]) / sum(hh.values())))
print('PAL2', len(P2), 'erro medio comum %.1f' % (sum(melhor(hist([f]), [P1[1:], P2])[1] for f in COMUM + AGUA + LAVA) / tot))

# PAL3: uma por classe de salas
need = {}
for r, s in salas.items():
    gs = {}
    for o in s.ob:
        for nome, frs in grupos_obj(o):
            frs = [f for f in frs if pix(f).any()]
            h = hist(frs)
            i, e = melhor(h, [P1[1:], P2])
            if e / max(1, sum(h.values())) > 25: gs[nome] = (frs, h)
    s.gr = gs
    need[r] = gs
classes = []                                          # [set nomes, hist, salas]
for r in sorted(need, key=lambda r: -len(set().union(*[set(h) for _, h in need[r].values()]) if need[r] else ())):
    gs = need[r]
    best = None
    for k in classes:
        h = dict(k[0]); h.update(gs)
        u = len(set().union(*[set(x[1]) for x in h.values()]))
        add = u - len(set().union(*[set(x[1]) for x in k[0].values()]) if k[0] else ())
        if u <= 18 or add == 0:
            if best is None or add < best[0]: best = (add, k)
    if best is None:
        classes.append([dict(gs), [r]])
    else:
        best[1][0].update(gs); best[1][1].append(r)
P3 = []
for gs, rs in classes:
    h = Counter()
    for frs, x in gs.values():
        n = sum(x.values())
        for c, v in x.items(): h[c] += 1000.0 * v / n
    p = reduz(h, 15)
    P3.append(p)
    pior = max([(melhor(x, [P1[1:], P2, p])[1] / sum(x.values()), n) for n, (f, x) in gs.items()], default=(0, ''))
    print('PAL3 #%d: %d salas, %d cores -> %d, pior %.1f %s' % (len(P3) - 1, len(rs), len(h), len(p), pior[0], pior[1]))
    for r in rs: salas[r].p3 = len(P3) - 1

# ------------------------------------------------------------------ binario de saida
blob = bytearray()
rot = {}


def emite(nome, dados, al=2):
    while len(blob) % al: blob.append(0)
    rot[nome] = len(blob)
    blob.extend(dados)
    return rot[nome]


def tile4(px):
    return bytes((int(px[y][x]) << 4 | int(px[y][x + 1])) for y in range(8) for x in range(0, 8, 2))


def md(c):
    return (c & 7) << 9 | (c >> 3 & 7) << 5 | (c >> 6) << 1


def quant(a, pal, base):
    """indices (base = indice da 1a cor de pal); 0 = transparente"""
    u = {int(c): base + int(np.argmin(DIST[int(c), pal])) for c in np.unique(a) if c}
    u[0] = 0
    return np.vectorize(u.get, otypes=[int])(a)


# ---- quadros: {numero de sprites, tiles, [x, y, tam, tile]} + dados
fr_bin, fr_idx, tiles_cache = [], {}, {}
spr_tiles = bytearray()


def quadro(idx, linha):
    """a matriz de indices vira pedacos de hardware; devolve o numero do quadro"""
    key = (idx.tobytes(), idx.shape, linha)
    if key in fr_idx: return fr_idx[key]
    ys, xs = np.nonzero(idx)
    if len(ys) == 0:
        fr_idx[key] = 0
        return 0
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    sub = idx[y0:y1, x0:x1]
    h, w = (sub.shape[0] + 7) // 8 * 8, (sub.shape[1] + 7) // 8 * 8
    a = np.zeros((h, w), int); a[:sub.shape[0], :sub.shape[1]] = sub
    ped, dat = [], bytearray()
    for by in range(0, h, 32):
        for bx in range(0, w, 32):
            b = a[by:by + 32, bx:bx + 32]
            yy, xx = np.nonzero(b)
            if len(yy) == 0: continue
            ax, ay = xx.min(), yy.min()
            bw, bh = (xx.max() - ax) // 8 + 1, (yy.max() - ay) // 8 + 1
            t = np.zeros((bh * 8, bw * 8), int)
            c = b[ay:ay + bh * 8, ax:ax + bw * 8]
            t[:c.shape[0], :c.shape[1]] = c
            ped.append((x0 + bx + ax, y0 + by + ay, (bw - 1) << 2 | (bh - 1), len(dat) // 32))
            for tx in range(bw):
                for ty in range(bh): dat += tile4(t[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
    k = bytes(dat)
    if k not in tiles_cache:
        tiles_cache[k] = len(spr_tiles) // 32
        spr_tiles.extend(k)
    fr_bin.append((len(ped), len(dat) // 32, linha, tiles_cache[k], ped))
    fr_idx[key] = len(fr_bin)
    return len(fr_bin)


def converte(fr, p3, usa3, forca=None):
    a = pix(fr)
    h = Counter(int(v) for v in a.flat if v)
    ops = [P1[1:], P2] + ([P3[p3]] if usa3 and P3[p3] else [])
    i = forca if forca is not None else melhor(h, ops)[0]
    return quadro(quant(a, ops[i], 2 if i == 0 else 1), i + 1)


def linha_grupo(frs, p3):
    """todos os quadros de um grupo usam a mesma paleta (senao a cor pisca entre quadros)"""
    return melhor(hist(frs), [P1[1:], P2, P3[p3]])[0]


ORDEM = 'EMBHXTFIL12345678'
todos = []                                            # indice geral das celulas de folha
BASE = {}
for sh in ORDEM:
    regs = []
    r0 = 0
    for y0, y1, w, h in FOLHAS[sh][1]:
        n, cols = (y1 - y0) // h, IMG[sh].shape[1] // w
        regs.append((y0, y1, w, h, cols, len(todos)))
        todos += [(sh, r0 + r, c) for r in range(n) for c in range(cols)]
        r0 += n
    BASE[sh] = regs
print('celulas de folha:', len(todos))
grupo_fixo = {}
for lista in ([f for f in HEROI],):
    for f in lista: grupo_fixo[f] = 0
for blk in ([(1, 0, 15)], [(2, 0, 15)], [(3, 7, 10)], [(3, 11, 15)], [(4, 0, 7)], [(4, 8, 15)], [(5, 0, 5)], [(5, 6, 7)], [(5, 10, 15)],
            [(6, 0, 15)], [(7, 0, 15)], [(11, 0, 7)], [(0, 5, 9)], [(0, 11, 12)]):
    fs = [f for f in g('M', *blk) if pix(f).any()]
    if blk == [(1, 0, 15)]: fs = fs[:11]
    i = melhor(hist(fs), [P1[1:], P2])[0]
    for f in fs: grupo_fixo[f] = i
for blk in ([(0, 0, 9)], [(1, 0, 5)], [(1, 6, 8)]):
    fs = [f for f in g('B', *blk) if pix(f).any()]
    i = melhor(hist(fs), [P1[1:], P2])[0]
    for f in fs: grupo_fixo[f] = i
i = melhor(hist(g('X', (0, 0, 4), (1, 0, 4))), [P1[1:], P2])[0]
for f in g('X', *[(r, 0, 4) for r in range(3)]): grupo_fixo[f] = i
for f in todos:
    if f[0] == 'L': grupo_fixo[f] = 0

tabs = []
for k, (gs, rs) in enumerate(classes):
    esc = {}
    for nome, (frs, h) in gs.items():
        i = linha_grupo(frs, k)
        for f in frs: esc[f] = i
    t = []
    for f in todos:
        if not pix(f).any(): t.append(0)
        elif f in grupo_fixo: t.append(converte(f, k, False, grupo_fixo[f]))
        elif f in esc: t.append(converte(f, k, True, esc[f]))
        elif f[0] in '12345678': t.append(0)
        else:
            # mesma paleta para a linha inteira da folha que nao esta no grupo da sala
            t.append(converte(f, k, False))
    tabs.append(t)
print('quadros:', len(fr_bin), 'tiles de sprite:', len(spr_tiles) // 32, 'KB', len(spr_tiles) // 1024)

# ---- salas
tiles, tindex = [], {}


def poe_tile(q):
    """tile de cenario na biblioteca, com espelhamento; devolve (indice, flips)"""
    for f in range(4):
        z = q[:, ::-1] if f & 1 else q
        z = z[::-1] if f & 2 else z
        k = tile4(z)
        if k in tindex: return tindex[k], f
    k = tile4(q)
    tindex[k] = len(tiles)
    tiles.append(k)
    return tindex[k], 0


poe_tile(np.zeros((8, 8), int))
salas_bin = []
maxt, et, ep = 0, 0.0, 0
NPAL = {}
for r in SALAS:
    s = salas[r]
    H = Counter()
    uniq = {}
    for (cx, cy), (dy, nf, vs) in s.cel.items():
        for v in vs:
            k = v.tobytes()
            if k not in uniq: uniq[k] = Counter(int(c) for c in v.flat if c)
            H.update(uniq[k])
    P0 = reduz(H, 15)
    for _ in range(4):                                # celulas que PAL1/PAL2 servem melhor nao contam em PAL0
        h = Counter()
        for k, c in uniq.items():
            e = [erro(c, P0), erro(c, P1[1:]), erro(c, P2)]
            if e[0] <= min(e[1:]) + 1e-6 or e[0] < 40 * 64 * .2: h.update(c)
        P0 = reduz(h, 15)
    local, mapa_bin, var = {}, [], []
    res = {}

    def atr(v):
        global et, ep
        k = v.tobytes()
        if k not in res:
            c = uniq[k]
            e = [erro(c, P0), erro(c, P1[1:]), erro(c, P2)]
            i = int(np.argmin(e)) if e[0] > 1e-6 else 0
            q = quant(v, [P0, P1[1:], P2][i], 2 if i == 1 else 1)
            t, f = poe_tile(q)
            if t not in local: local[t] = len(local)
            res[k] = (i << 13 | (f & 1) << 11 | (f >> 1) << 12 | local[t], e[i])
        et += res[k][1]; ep += 64
        return res[k][0]

    local[0] = 0
    dins = sorted(s.dyn, key=lambda t: (t[1], t[0]))
    for cy in range(30):
        for cx in range(40):
            dy, nf, vs = s.cel[cx, cy]
            a = [atr(v) for v in vs]
            mapa_bin.append(a[0])
            if len(a) > 1: var.append((cy * 40 + cx, [dins.index(t) for t in dy], nf, a))
    maxt = max(maxt, len(local))
    salas_bin.append((r, s, P0, list(local), mapa_bin, var, dins))
print('biblioteca de tiles:', len(tiles), 'KB', len(tiles) * 32 // 1024, 'max por sala', maxt, 'erro medio %.1f' % (et / ep))
assert len(tiles) < 65536


def pal16(p, base=1):
    v = [0] * 16
    for i, c in enumerate(p): v[base + i] = md(c)
    return struct.pack('>16H', *v)


emite('tiles_fundo', b''.join(tiles), 4)
emite('tiles_spr', bytes(spr_tiles), 4)
emite('pal_fixas', pal16(P1) + pal16(P2))
emite('pal3', b''.join(pal16(p) for p in P3))
# quadros: cabecalho de 8 bytes {nspr, ntiles, pal, 0, u32 tile} + pedacos de 4 bytes
fo, fd = [0], bytearray(8)
for n, nt, l, t, ped in fr_bin:
    fo.append(len(fd))
    fd += struct.pack('>BBBBHH', n, nt, l, 0, t, 0)
    for x, y, tam, tl in ped: fd += struct.pack('>bbBB', x, y, tam, tl)
emite('quadros', bytes(fd), 4)
emite('quadros_off', struct.pack('>%dH' % len(fo), *[o // 2 for o in fo]))
for t in tabs: assert len(t) == len(todos)
emite('tabelas', b''.join(struct.pack('>%dH' % len(t), *t) for t in tabs))

sal_off = {}
for r, s, P0, loc, mp, var, dins in salas_bin:
    b = bytearray()
    b += pal16(P0)
    b += struct.pack('>BBBBHHH', s.L, s.p3, s.nf, len(dins), len(loc), len(var), len(s.ob))
    b += bytes(v for l in s.fore for v in l)          # 192 bytes
    dd = bytes(v for t in dins for v in t)
    b += dd
    b += struct.pack('>%dH' % len(loc), *loc)
    b += struct.pack('>1200H', *mp)
    for pos, ds, nf, a in var:
        d4 = (ds + [255] * 4)[:4]
        b += struct.pack('>HBB4B', pos, len(ds), nf, *d4) + struct.pack('>%dH' % len(a), *a)
    b += b''.join(s.ob)
    sal_off[r] = emite('sala%d' % r, bytes(b), 2)
emite('salas', struct.pack('>214I', *[sal_off.get(r, 0) for r in range(214)]), 4)
emite('stage', b''.join(struct.pack('>96h', *l) for l in STAGE))

# ---- textos, fontes, HUD, itens, titulo
for lg in ('en', 'jp'): emite('texto_' + lg, (O / f'data/{lg}.dat').read_bytes())
k = np.array(Image.open(next(F.glob('??_font8x8-kana.png'))).convert('L')) > 60
fk = bytearray()
for r in range(24):
    for c in range(20):
        for y in range(16):
            v = 0
            for x in range(10): v = v << 1 | int(k[r * 16 + y, c * 10 + x])
            fk += struct.pack('>H', v << 6)
emite('fonte_kana', bytes(fk))
I1 = lambda c: 2 + int(np.argmin(DIST[c, P1[1:]]))
# fonte 8x8: 3 cores x 64 letras (PAL1)
fb = bytearray()
for c in range(3):
    for i in range(64):
        y, x = c * 16 + i // 32 * 8, i % 32 * 8
        fb += tile4(quant(IMG['L'][y:y + 8, x:x + 8], P1[1:], 2))
emite('fonte_8', bytes(fb), 4)


def linear(a):
    h, w = a.shape
    return bytes((int(a[y][x]) << 4 | int(a[y][x + 1])) for y in range(h) for x in range(0, w, 2))


def por_tiles(a):
    return b''.join(tile4(a[y:y + 8, x:x + 8]) for y in range(0, a.shape[0], 8) for x in range(0, a.shape[1], 8))


def em_coluna(a):
    return b''.join(tile4(a[y:y + 8, x:x + 8]) for x in range(0, a.shape[1], 8) for y in range(0, a.shape[0], 8))


emite('hud_base', linear(quant(HUD[:32, :184], P1[1:], 2)), 4)           # 184x32, 4 bits, linear
emite('hud_armas', b''.join(linear(quant(HUD[32:48, x * 16:x * 16 + 16], P1[1:], 2)) for x in range(6)), 4)
# inventario: paletas proprias (a tela e so dele). PAL2/PAL3 = itens; casa 24x24 com caixa branca e fundo azul claro
cel_i = [pix(('I', r, c)) for r in range(3) for c in range(16)]
hi = [Counter(int(v) for v in a.flat if v) for a in cel_i]
A = [set(), set()]
PA = reduz(sum(hi, Counter()), 13)
PB = PA[:]
for _ in range(10):
    ha, hb = Counter(), Counter()
    for h in hi:
        if not h: continue
        if erro(h, PA + [BRANCO]) <= erro(h, PB + [BRANCO]) * (1 if _ else (hash(tuple(sorted(h))) % 3) + .1): ha += h
        else: hb += h
    if ha: PA = reduz(ha, 13)
    if hb: PB = reduz(hb, 13)
PI = [[BRANCO, CLARO] + PA, [BRANCO, CLARO] + PB]
it = bytearray(); itp = []
for a, h in zip(cel_i, hi):
    i = melhor(h, PI)[0] if h else 0
    z = np.full((24, 24), 0)
    z[1:23, 1:23] = 1
    q = quant(a, PI[i], 1)
    z[2:22, 2:22] = np.where(q > 0, q, 2)
    it += por_tiles(z); itp.append(i)
emite('inv_itens', bytes(it), 4)
emite('inv_itens_pal', bytes(itp))
emite('inv_pal', pal16(PI[0]) + pal16(PI[1]))
# icone 20x20 (linear) para a caixa de "item encontrado", em PAL1
emite('item_icone', b''.join(linear(np.where(quant(a, P1[1:], 2) > 0, quant(a, P1[1:], 2), I1(CLARO))) for a in cel_i), 4)
emite('inv_cursor', em_coluna(quant(HUD[48:72, :24], P1[1:], 2)), 4)
TT = folha('title01')
tc = sorted(set(int(v) for v in TT.flat) - {0})
emite('tit_pal', pal16(tc))
emite('tit_img', por_tiles(np.pad(quant(TT[:84, :152], tc, 1), ((0, 4), (0, 0)))), 4)
barra = quant(TT[88:104, 2:94], tc, 1)
barra = np.pad(barra, ((0, 0), (0, 4)))
emite('tit_cursor', b''.join(em_coluna(barra[:, x:x + 32]) for x in (0, 32, 64)), 4)
# escuridao: circulos de raio pequeno e grande (celulas 8x8, cor 1 de PAL1 = preto opaco)
DK = np.array(Image.open(next(F.glob('??_dark.png'))).convert('RGB')).astype(int).sum(-1) > 0
esc_t, esc_m = [], []
ei = {}
for k in range(2):
    d = DK[:, k * 160:k * 160 + 160]
    for y in range(20):
        for x in range(20):
            q = d[y * 8:y * 8 + 8, x * 8:x * 8 + 8].astype(int)
            b = tile4(q)
            if b not in ei: ei[b] = len(esc_t); esc_t.append(b)
            esc_m.append(ei[b])
emite('esc_tiles', b''.join(esc_t), 4)
emite('esc_mapa', bytes(esc_m))

(OUT / 'arte.bin').write_bytes(blob)
cor = {'C_BRANCO': BRANCO, 'C_AZUL': AZUL, 'C_VERM': VERM, 'C_VERDE': VERDE, 'C_ROSA': ROSA, 'C_CLARO': CLARO, 'C_ESCURO': None}
with open(OUT / 'arte.h', 'w') as f:
    f.write('// Gerado por tools/gerar_arte.py\n#ifndef ARTE_H\n#define ARTE_H\n')
    f.write('#ifdef __cplusplus\nextern "C" {\n#endif\nextern const unsigned char arte[];\n#ifdef __cplusplus\n}\n#endif\n')
    for n, o in rot.items():
        if not re.match(r'sala\d', n): f.write(f'#define A_{n} (arte+{o})\n')
    for n, c in cor.items(): f.write(f'#define {n} {1 if c is None else I1(c)}\n')
    f.write(f'#define N_CELULAS {len(todos)}\n#define N_QUADROS {len(fr_bin) + 1}\n#define N_ESC {len(esc_t)}\n#define MAX_TILES_SALA {maxt}\n')
    f.write('// {y0,y1,larg,alt,colunas,base} em pixels reais\n')
    for sh in ORDEM:
        f.write('#define REG_%s %s\n' % (sh, ','.join('{%d,%d,%d,%d,%d,%d}' % q for q in BASE[sh])))
    f.write('#endif\n')
(OUT / 'arte.s').write_text('\t.section .rodata\n\t.balign 256\n\t.globl arte\narte:\n\t.incbin "arte.bin"\n\t.balign 2\n')
print('arte.bin', len(blob) // 1024, 'KB')

if '--previa' in sys.argv:
    rgb = lambda c: tuple(v * 34 for v in (c >> 6, c >> 3 & 7, c & 7))
    im = Image.new('RGB', (320 * 4, 240 * 4))
    for n, r in enumerate([22, 38, 84, 110, 130, 160, 176, 193, 206, 27, 45, 60, 98, 125, 143, 181]):
        r, s, P0, loc, mp, var, dins = salas_bin[SALAS.index(r)]
        ps = [P0, P1[1:], P2]
        a = np.zeros((240, 320, 3), np.uint8)
        for i, m in enumerate(mp):
            t = np.frombuffer(tiles[loc[m & 2047]], np.uint8); t = np.stack([t >> 4, t & 15], -1).reshape(8, 8)
            if m & 0x800: t = t[:, ::-1]
            if m & 0x1000: t = t[::-1]
            p = (m >> 13) & 3; b = 2 if p == 1 else 1
            for y in range(8):
                for x in range(8):
                    if t[y, x]: a[i // 40 * 8 + y, i % 40 * 8 + x] = rgb(ps[p][t[y, x] - b])
        im.paste(Image.fromarray(a), (n % 4 * 320, n // 4 * 240))
    im.save(R / 'work/previa_salas.png')
    W = 1600; im = Image.new('RGB', (W, 1400), (60, 0, 60)); x = y = mh = 0
    for k, (gs, rs) in enumerate(classes):
        for nome, (frs, h) in gs.items():
            i = linha_grupo(frs, k); p = [P1[1:], P2, P3[k]][i]
            for f in frs[:6]:
                a = pix(f); b = np.zeros((*a.shape, 3), np.uint8); c = b.copy()
                for yy, xx in zip(*np.nonzero(a)):
                    c[yy, xx] = rgb(int(a[yy, xx])); b[yy, xx] = rgb(p[int(np.argmin(DIST[a[yy, xx], p]))])
                if x + a.shape[1] > W: x = 0; y += mh * 2 + 4; mh = 0
                im.paste(Image.fromarray(c), (x, y)); im.paste(Image.fromarray(b), (x, y + a.shape[0])); x += a.shape[1] + 2; mh = max(mh, a.shape[0])
    im.save(R / 'work/previa_inimigos.png')
    im = Image.new('RGB', (1300, 700), (60, 0, 60)); x = y = mh = 0
    for f in HEROI + COMUM + AGUA + LAVA:
        a = pix(f)
        if not a.any(): continue
        p = [P1[1:], P2][grupo_fixo.get(f, melhor(hist([f]), [P1[1:], P2])[0])]
        b = np.zeros((*a.shape, 3), np.uint8); c = b.copy()
        for yy, xx in zip(*np.nonzero(a)):
            c[yy, xx] = rgb(int(a[yy, xx])); b[yy, xx] = rgb(p[int(np.argmin(DIST[a[yy, xx], p]))])
        if x + a.shape[1] > 1300: x = 0; y += mh * 2 + 4; mh = 0
        im.paste(Image.fromarray(c), (x, y)); im.paste(Image.fromarray(b), (x, y + a.shape[0])); x += a.shape[1] + 2; mh = max(mh, a.shape[0])
    im.save(R / 'work/previa_comum.png')
