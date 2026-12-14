"""Game map as a platforming graph: distance (in frames) from any cell to a target, with jumps, ladders and falls."""
import re, sys
from pathlib import Path
import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import dijkstra
T = Path(__file__).resolve().parent.parent; sys.path.insert(0, str(T))
from room_objects import lista, O
n = list(map(int, re.findall(r'-?\d+', re.sub(r'//.*', '', (O / 'src/stagedata.c').read_text()).split('{', 1)[1])))
SALAS = [n[i * 96:i * 96 + 96] for i in range(9)]
OBJ = {}
for L, x, y, r, o in lista(): OBJ.setdefault((L, y * 12 + x), []).append(o)
AR, SOLIDO, ESCADA, TOPO, AGUA, LAVA, ESPINHO, QUEBRA, SEGREDO = range(9)

def bruto(r):
    d = (O / f'data/map/{r:03d}.map').read_bytes(); return np.array([[d[162 + (y * 16 + x) * 2 + y * 12] for x in range(16)] for y in range(12)])

def tipo(v, L):
    y, x = v >> 4, v & 15
    if y == 11 and x == 8: return TOPO
    if y == 1 and x == 1: return LAVA
    if y == 11 and x <= 2: return SEGREDO if x == 2 else QUEBRA
    if y > 7: return SOLIDO
    if y == 0 and x in (3, 5): return ESCADA
    if y == 1 and x == 5: return AGUA
    if x == 0 and y in (1, 2): return ESPINHO
    if L == 4 and y == 3 and x <= 2: return ESPINHO
    return AR

def sala(L, k):
    r = SALAS[L][k]
    if r < 0: return None
    m = np.array([[tipo(int(v), L) for v in l] for l in bruto(r)], np.uint8)
    for o in OBJ.get((L, k), []):
        if o[0] == 70: m[o[2] // 2, o[1] // 2] = SEGREDO
    return m

class Nivel:
    """96 x 192 grid of a level; tem = items that change the route"""
    def __init__(s, L, flags=(), itens=(0,) * 28, atual=None, veto=None):
        s.veto = veto or {}
        """atual = (k, collision matrix read from RAM) of the room the hero is in"""
        s.L = L; s.g = np.full((96, 192), SOLIDO, np.uint8); s.sup = np.zeros((96, 192), bool); s.custo = np.zeros((96, 192)); s.sobe = np.zeros((96, 192), bool); F = lambda i: bool(flags) and flags[i] == 1
        for k in range(96):
            m = sala(L, k)
            if m is None: continue
            Y, X = k // 12 * 12, k % 12 * 16
            secreto = atual is not None and atual[0] == k and atual[2]
            for o in OBJ.get((L, k), []):
                t, ox, oy = o[0], o[1] // 2, o[2] // 2
                if t in (50, 51, 55, 57) and oy < 12:
                    if t == 50:
                        if o[6] and not secreto: continue
                        for yy in range(min(o[2], o[4]) // 2, max(o[2], o[4]) // 2 + 1):
                            for xx in range(min(o[1], o[3]) // 2, max(o[1], o[3]) // 2 + 1):
                                if yy > 0: s.sup[Y + yy - 1, X + xx] = True
                    elif not (t == 51 and o[3] and not secreto) and oy > 0: s.sup[Y + oy - 1, X + ox] = True
                elif t == 25 and itens[27]:           # an air jet becomes a lift with the stone
                    yy = min(oy, 11)
                    while yy >= 0 and m[yy, ox] != SOLIDO: s.sobe[Y + yy, X + ox] = True; s.sup[Y + yy, X + ox] = True; yy -= 1
                elif t == 11 and not itens[7]: s.custo[Y + oy, X + ox] += 120
                elif t == 6 and not itens[9]:         # medusa ray: the whole line has a cost
                    xx = ox
                    while 0 <= xx < 16 and m[oy, xx] != SOLIDO: s.custo[Y + oy, X + xx] += 25; xx += -1 if o[3] == 1 else 1
                elif t == 52 and not F(o[3]) and not secreto: m[oy, ox] = SOLIDO
                elif t == 53 and not itens[20 if o[3] == 0 else 19]: m[oy, ox] = SOLIDO
                elif t == 54:
                    if not itens[22 if o[3] == 0 else 21]: m[oy, ox] = SOLIDO
                    else: s.custo[Y + oy, X + ox] += 120
                elif t == 79 and (F(o[3]) or secreto): m[:oy + 1, ox] = ESCADA
                elif t == 56 and not F(o[3]): m[oy, ox:ox + 3] = SOLIDO
                elif t == 76 and o[3] == 24 and F(23): s.sup[Y + 5:Y + 9, X + 8] = True
            if atual is not None and atual[0] == k:
                c = atual[1]
                for y in range(12):
                    for x in range(16):
                        if c[y, x] == 1 and m[y, x] in (QUEBRA, SEGREDO): continue
                        m[y, x] = c[y, x]
            s.g[Y:Y + 12, X:X + 16] = m
        s.itens = itens; s.J = 4 if itens[12] else 2; s.A = 8 if itens[12] else 5; s.monta()
    def monta(s):
        g = s.g; H, W = g.shape; J, A = s.J, s.A; pick = s.itens[0]; sapato = s.itens[13]
        livre = (g != SOLIDO) & ((g != QUEBRA) & (g != SEGREDO) | bool(pick)) & (g != LAVA)
        c = s.custo + np.where((g == QUEBRA) | (g == SEGREDO), 35 if s.itens[1] else 95, 0) + np.where(g == ESPINHO, 150, 0) + np.where(g == AGUA, 10 if s.itens[5] else 25, 0) + (0 if s.itens[6] else np.where(g == AGUA, 12, 0))
        base = np.zeros_like(livre); chao = (g == SOLIDO) | (g == TOPO) | (g == QUEBRA) | (g == SEGREDO) | ((g == LAVA) & bool(sapato)); base[:-1] = chao[1:]
        esc = (g == ESCADA) | (g == TOPO); s.apoio = apoio = (base | esc | s.sup) & livre; s.livre = livre; s.esc = esc
        ID = np.arange(H * W).reshape(H, W); S = (J + 1) * (A + 1); de, pa, cu = [], [], []
        cheio = J * (A + 1) + A
        def liga(m, dy, dx, f, custo, so=None):
            """m = origin mask; f(k, a) -> (k, a) or None in the air"""
            ys, xs = np.nonzero(m); ny, nx = ys + dy, xs + dx; ok = (ny >= 0) & (ny < H) & (nx >= 0) & (nx < W); ys, xs, ny, nx = ys[ok], xs[ok], ny[ok], nx[ok]
            ok = livre[ny, nx]; ys, xs, ny, nx = ys[ok], xs[ok], ny[ok], nx[ok]; ap = apoio[ny, nx]; w = custo + c[ny, nx]
            if s.veto:
                r0 = ys // 12 * 12 + xs // 16; r1 = ny // 12 * 12 + nx // 16; mu = r0 != r1
                if mu.any():
                    w = np.array(w, float)
                    for (p, q), n in s.veto.items(): w[(r0 == p) & (r1 == q)] += 1500 * n
            for k in range(J + 1):
                for a in range(A + 1):
                    r = f(k, a)
                    if r is None: continue
                    de.append(ID[ys, xs] * S + k * (A + 1) + a); pa.append(ID[ny, nx] * S + np.where(ap, cheio, r[0] * (A + 1) + r[1])); cu.append(w)
        for dx in (-1, 1): liga(livre, 0, dx, lambda k, a: (k, a - 1) if a else None, 13)
        linha = np.arange(H)[:, None] % 12 == 0
        liga(livre & ~linha, -1, 0, lambda k, a: (k - 1, a) if k else None, 9)
        liga(esc, -1, 0, lambda k, a: (k, a), 20 if s.itens[4] else 34)
        if s.sobe.any(): liga(s.sobe & livre, -1, 0, lambda k, a: (k, a), 15)
        liga(livre, 1, 0, lambda k, a: (0, min(A, max(a, 1))), 6)
        s.M = csr_matrix((np.concatenate(cu), (np.concatenate(pa), np.concatenate(de))), shape=(H * W * S, H * W * S)); s.S = S; s.W = W; s.cache = {}
    def dist(s, alvos):
        """alvos = [(X, Y)] in global cells. Returns a [96,192,J+1,A+1] matrix of frames to the target"""
        alvos = tuple(sorted(alvos))
        if alvos not in s.cache:
            idx = [(y * s.W + x) * s.S + q for x, y in alvos for q in range(s.S)]
            s.cache[alvos] = dijkstra(s.M, indices=idx, min_only=True).reshape(96, s.W, s.J + 1, s.A + 1).astype(np.float32)
        return s.cache[alvos]
