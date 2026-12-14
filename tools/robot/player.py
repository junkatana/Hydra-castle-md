"""Robot that plays Hydra Castle. It plans in the copy of the logic (libplanner.so) and plays for real on the ROM, with buttons only (seco=True plays only in the copy)."""
import sys, time, json, random
from pair import *
from level_map import *
TR = R / 'work/robot'
TEC = {1: 'U', 2: 'D', 4: 'L', 8: 'R', 16: '1', 32: '2', 64: 'A', 128: 'S'}
txt = lambda b: ''.join(c for k, c in TEC.items() if b & k)
class Alvo(C.Structure): _fields_ = [(n, C.c_int) for n in ('tipo', 'a', 'b', 'c', 'd', 'e', 'f', 'g')]
POS, SALA, ITEM, ARMA, CHAVE, FLAG, TILE, REVELOU, NIVEL, CHEFE, VAZIA, BOTOES, CURA, FERIU, COLHEU, COROA = range(16)
class Desvio(Exception): pass
class Morte(Exception): pass

class Jogador:
    def __init__(s, seco=False, semente=1, mudo=True):
        s.p = C.CDLL(str(LIB.parent / 'libplanner.so')); s.seco = seco; s.t0 = time.time(); s.notas = []; s.nc = {}; s.sem = semente
        s.par = Par(mudo) if not seco else None; s.c = s.par.c if s.par else Copia(); s.p.pl_h.restype = s.p.pl_luta.restype = C.c_float; s.tam = s.p.pl_tam(); s.pads = s.par.teclas if s.par else []; s.p.pl_semente(semente); s.desvios = 0
        fp = np.ctypeslib.ndpointer(np.float32, flags='C'); up = C.POINTER(C.c_ubyte)
        s.p.pl_busca.argtypes = [fp, C.c_int, C.c_int, C.POINTER(Alvo), C.c_float, C.c_float, C.c_int, C.c_int, up, C.c_int, C.POINTER(C.c_float)]
        s.p.pl_luta.argtypes = [C.c_void_p, up, C.c_int, C.c_int, C.c_int, C.c_float, C.c_float, C.c_int]; s.p.pl_h.argtypes = [fp, C.c_int, C.c_int]; s.p.pl_semente.argtypes = [C.c_ulonglong]
    def diz(s, *a):
        t = ' '.join(map(str, a)); n = s.quadros(); print(f'[{time.time() - s.t0:6.0f}s {n / 3600:5.1f}min] {t}', flush=True); s.notas.append((n, t))
    def quadros(s): return len(s.par.teclas) if s.par else len(s.pads)
    def comeca(s):
        if s.par: s.par.comeca()
        else: s.c.l.pc_inicio(9674); s.passo(0)
    # ---- reading (always from the copy, which is checked against the ROM every frame)
    def v(s, n): return s.c.i(n)
    def vida(s): return s.v('herohp') / 65536
    def k(s): return s.v('screenX') + 12 * s.v('screenY')
    def onde(s): L, k = s.v('level'), s.k(); return f"{L}/{SALAS[L][k]} ({s.v('herox') >> 16},{s.v('heroy') >> 16}) health {s.vida():.0f}"
    def itens(s): return s.c.bytes('hasItem', 28)
    def chaves(s): return s.c.bytes('hasKey', 8)
    def armas(s): return s.c.bytes('hasWeapon', 5)
    def flags(s): return s.c.bytes('flags', 60)
    def inimigos(s): b = (C.c_float * 256)(); n = s.p.pl_inimigos(b); return [tuple(round(b[i * 4 + q]) for q in range(4)) for i in range(n)]
    def estado(s): b = C.create_string_buffer(s.tam); s.p.pl_guarda(b); return b, s.par.guarda() if s.par else None
    def repoe(s, b):
        s.p.pl_volta(b[0])
        if s.par: s.par.volta(b[1])
    # ---- steps
    def passo(s, b):
        """one step with controller state b; False if the ROM used another state or took extra steps"""
        if s.seco:
            s.c.l.pc_passo(b); s.pads.append(b)
            if s.c.i('pc_fim') or s.vida() <= 0: raise Morte(s.onde())
            return 1, True
        T = s.par.t; s.par.quadro(txt(b)); n = s.par.t - T; e = s.par.confere()
        if e: s.grava(f'diferente{s.sem}-{len(s.par.teclas)}')
        if e: s.diz('DIFFERENCE between ROM and copy (log saved):', e); raise Morte('ROM/copy difference')
        if s.vida() <= 0: raise Morte(s.onde())
        return n, n == 0 or int(s.par.s.w[s.par.PU >> 1]) == b
    def manda(s, plano, ate=None):
        """plays the plan; stops at the first deviation and returns how many steps were valid and whether all of it was played"""
        i = 0; n = len(plano) if ate is None else min(ate, len(plano)); vazio = 0
        while i < n:
            k, ok = s.passo(plano[i])
            if k == 0:
                vazio += 1
                if vazio % 45 == 40 and s.par.s.v('state') == 6:      # text box: press C and release
                    for t in ('2', '2', '', ''): s.par.cru(t)
                if vazio > 900: raise RuntimeError('the game stopped advancing')
                continue
            vazio = 0
            if not ok or k > 1 and any(plano[min(i + q, len(plano) - 1)] != plano[i] for q in range(1, k)): s.desvios += 1; return i + k, False
            i += k
        return i, True
    # ---- map
    def nivel(s):
        L = s.v('level'); k = s.k(); ct = s.c.bytes('collisionTiles', 272); c = np.array(ct, np.uint8).reshape(17, 16)[:16, :12].T.copy(); ch = (L, k, s.flags(), s.itens(), ct, s.v('roomSecret'), tuple(sorted(s.vetos(L).items())))
        if ch not in s.nc:
            if len(s.nc) > 8: s.nc.clear()
            s.nc[ch] = Nivel(L, s.flags(), s.itens(), (k, c, s.v('roomSecret') == 1), s.vetos(L))
        return s.nc[ch]
    def vetos(s, L):
        """passages (room, room) the robot tried and failed, with the current items"""
        i = s.itens(); ch = (L, i[12], i[5], i[0], i[13], i[9], i[17])
        if not hasattr(s, 'vt'): s.vt = {}
        return s.vt.setdefault(ch, {})
    def falta(s, casas): N = s.nivel(); return s.p.pl_h(N.dist(casas).ravel(), N.J, N.A)
    def busca(s, alvo, casas, peso=1.5, medo=6, nos=6000, vidamin=0, nome=''):
        N = s.nivel(); F = np.ascontiguousarray(N.dist(casas)).ravel(); sai = (C.c_ubyte * 20000)(); inf = (C.c_float * 4)(); t = time.time()
        n = s.p.pl_busca(F, N.J, N.A, C.byref(Alvo(*alvo)), peso, medo, nos, int(vidamin), sai, 20000, inf); s.inf = [round(x) for x in inf] + [round(time.time() - t, 1)]
        return list(sai[:n]) if n else None
    def vale(s, alvo): return bool(s.p.pl_vale(C.byref(Alvo(*alvo))))
    def caminho(s, casas, n):
        """the next n rooms on the shortest route to the target"""
        N = s.nivel(); F = N.dist(casas).ravel(); X = s.v('screenX') * 16 + min(max(s.v('herox') >> 16, 0), 639) // 40; Y = s.v('screenY') * 12 + min(max((s.v('heroy') >> 16) + 26, 0), 479) // 40
        u = (Y * N.W + X) * N.S + (N.S - 1 if N.apoio[Y, X] else 1); sal = [(Y // 12, X // 16)]; s.entrada = []
        if not hasattr(N, 'ida'): N.ida = N.M.T.tocsr()
        for _ in range(4000):
            if F[u] <= 0 or F[u] > 1e6: break
            a, b = N.ida.indptr[u], N.ida.indptr[u + 1]
            if a == b: break
            viz = N.ida.indices[a:b]; u = int(viz[(N.ida.data[a:b] + F[viz]).argmin()]); q = u // N.S; sl = (q // N.W // 12, q % N.W // 16)
            if sl != sal[-1]: sal.append(sl); s.entrada.append(int(F[u]))
            if len(sal) > n: break
        return [y * 12 + x for y, x in sal[1:]]
    def vai(s, alvo, casas, nome='', medo=6, tent=7, quieto=False):
        for volta in range(5):
            if s.vai1(alvo, casas, nome, medo, tent, quieto): return True
            if s.v('level') != alvo[1] and alvo[0] in (SALA, POS): return False
            c = s.caminho(casas, 2)
            if not c: return False
            v = s.vetos(s.v('level')); q = (s.k(), c[0]); v[q] = v.get(q, 0) + 1
            if s.falta(casas) > 12000 or v[q] > 2: return False
            L = s.v('level'); s.diz(f'  {nome}: could not get from {SALAS[L][q[0]]} to {SALAS[L][q[1]]}; looking for another route')
        return False
    def vai1(s, alvo, casas, nome='', medo=6, tent=7, quieto=False):
        q0 = s.quadros(); t = time.time(); falha = 0; L = s.v('level'); des = 0; s.melhor = 1e9; s.repete = 0
        while not (s.vale(alvo) and (alvo[0] != SALA or not alvo[3] or s.falta(casas) <= alvo[3])):
            if s.quadros() - q0 > 9000: s.diz(f'going back and forth: {nome} from {s.onde()}'); return False
            if s.falta(casas) > 1e6 and falha >= tent: s.diz(f'no route: {nome} from {s.onde()}'); return False
            cam = s.caminho(casas, 4); sub = alvo
            if cam and falha % 3 < 2: q = 1 if falha % 3 == 1 and len(cam) > 2 else 0; sub = (SALA, L, cam[q], max(s.entrada[q] + 70 + 40 * falha, int(min(s.falta(casas), 1e8)) - 25), 0, 0, 0, 0)
            s.p.pl_fino(int(falha >= 6) + 2 * int(falha in (2, 3, 4)))
            p = s.busca(sub, casas, peso=(1.5, 3.5, 7, 2, 1.5, 3, 2)[falha % 7], medo=(medo + getattr(s, 'medo_extra', 0)) * (2 if falha < 2 else 1), nos=(1500, 3000, 8000, 12000, 25000, 25000, 12000)[min(falha, 6)], vidamin=min(25, s.vida() * .4) if falha < 4 else 0)
            s.p.pl_fino(0)
            if p is None:
                falha += 1
                if falha >= tent: s.diz(f'failed: {nome} from {s.onde()} nodes/left/cost {s.inf}'); return False
                e = s.golpe() if s.inimigos() and falha > 1 else None
                if e: s.manda(e)
                else: s.manda([0] * (11 + 13 * falha))
                continue
            _, tudo = s.manda(p)
            if tudo:
                h = s.falta(casas); pior = h > s.melhor - 15 and not s.vale(alvo); s.melhor = min(h, s.melhor); falha = min(falha + 1, 5) if pior and s.repete > 2 else 0; s.repete = s.repete + 1 if pior else 0
            else:
                des += 1
                if des > 60: s.diz('too many deviations', nome); return False
        if not quieto: s.diz(f'{nome}: ok in {s.quadros() - q0} frames ({time.time() - t:.0f}s); {s.onde()}')
        return True
    # ---- fighting
    def colhe(s):
        """picks up hearts and ammo dropped in the room, if needed"""
        for _ in range(6):
            b = (C.c_float * 120)(); n = s.p.pl_coisas(b); k = s.k(); N = s.nivel(); cs = []
            for i in range(n):
                t, x, y = int(b[i * 3]), int(b[i * 3 + 1]) // 40, int(b[i * 3 + 2]) // 40
                if (s.vida() < 118 if t else s.v('heroAmmo') < 90) and 0 <= x < 16 and 0 <= y < 12 and N.livre[k // 12 * 12 + y, k % 12 * 16 + x]: cs.append((k % 12 * 16 + x, k // 12 * 12 + y))
            if not cs or s.falta(cs) > 900: return
            p = s.busca((COLHEU, int(s.vida()) + s.v('heroAmmo') * 2 + 2, s.v('level'), k, 0, 0, 0, 0), cs, peso=2, nos=2500)
            if not p: return
            s.manda(p)
    def golpe(s, nos=3000):
        """plan to land a hit on some enemy of the room, or None"""
        i = s.inimigos(); k = s.k(); sem = int(any(q[0] != 25 for q in i)); i = [q for q in i if not sem or q[0] != 25]; n = s.p.pl_soma(sem); N = s.nivel()
        for baixo in (2, 6):
            cs = []
            for t, x, y, h in i:
                cx, cy = min(max(x, 0), 639) // 40, min(max(y, 0), 479) // 40
                cs += [(k % 12 * 16 + a, k // 12 * 12 + b) for a in range(max(cx - 1, 0), min(cx + 2, 16)) for b in range(max(cy - 1, 0), min(cy + baixo, 12)) if N.livre[k // 12 * 12 + b, k % 12 * 16 + a]]
            if cs and s.falta(cs) < 1e6: break
        if not cs or s.falta(cs) > 1e6: return None
        for fl, pe, no in ((0, 1.5, nos // 3), (0, 3, nos), (4, 3, nos), (4, 6, nos)):
            if fl and (s.v('heroAmmo') <= 0 or not any(s.armas())): break
            s.p.pl_fino(fl); p = s.busca((FERIU, n, s.v('level'), k, sem, 0, 0, 0), cs, peso=pe, medo=6, nos=no, vidamin=min(25, s.vida() * .4)); s.p.pl_fino(0)
            if p: return p
        return None
    def f2(s):
        """distance between cells of the current room, so the robot goes around walls"""
        N = s.nivel(); k = s.k(); Y, X = k // 12 * 12, k % 12 * 16; ap = N.livre[Y:Y + 12, X:X + 16]; m = np.full((192, 192), 1e9, np.float32); from collections import deque
        for a in range(192):
            y0, x0 = divmod(a, 16); d = {(y0, x0): 0}; f = deque([(y0, x0)])
            while f:
                y, x = f.popleft()
                for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                    n = (y + dy, x + dx)
                    if 0 <= n[0] < 12 and 0 <= n[1] < 16 and n not in d and ap[n]: d[n] = d[y, x] + 1; f.append(n)
            for (y, x), q in d.items(): m[a, y * 16 + x] = q * 13.3
        return m
    def luta(s, fim, nome='fight', maxq=20000, H=100, rod=1500, bloco=1, pdano=60, usa=8, pvida=None, paciencia=1500):
        F2 = s.f2() if not any(i[0] >= 40 for i in s.inimigos()) else None; pl = (C.c_ubyte * 400)(); tem = 0; q0 = s.quadros(); t = time.time(); ult = q0; menor = 1e9; qm = q0
        while not fim():
            if s.quadros() - q0 > maxq: s.diz(f'{nome}: timed out {s.inimigos()[:5]} {s.onde()}'); return False
            so = s.p.pl_soma(0)
            if so < menor: menor = so; qm = s.quadros()
            if s.quadros() - qm > paciencia: s.diz(f'{nome}: no progress {s.inimigos()[:5]} {s.onde()}'); return False
            vd = s.vida(); pv = pvida or (3 if vd > 90 else 5 if vd > 50 else 9)
            s.p.pl_luta(F2.ctypes.data if F2 is not None else None, pl, tem, H, rod, pdano, pv, bloco)
            p = list(pl[:H]); n, ok = s.manda(p, usa); r = p[n:]
            if bloco > 1 and n % bloco: r = r[bloco - n % bloco:]
            for i in range(len(r)): pl[i] = r[i]
            tem = len(r) if n < H else 0
            if s.quadros() - ult > 1800: ult = s.quadros(); s.diz(f'  {nome}: {s.inimigos()[:5]} {s.onde()}')
        s.diz(f'{nome}: ok in {s.quadros() - q0} frames ({time.time() - t:.0f}s); {s.onde()}'); return True
    def refaz(s, arq, ate=None):
        """replays the recorded inputs"""
        d = json.loads((TR / arq).read_text()); s.notas = [n for n in d['notas'] if not ate or n[0] <= ate]
        if s.par:
            for t in d['teclas'][len(s.pads):ate]: s.par.quadro(t)
        else:
            for b in d['teclas'][len(s.pads):ate]: s.c.l.pc_passo(b); s.pads.append(b)
        s.diz('resumed at', s.onde())
    def grava(s, nome): (TR / f'{nome}.json').write_text(json.dumps(dict(teclas=s.par.teclas if s.par else s.pads, notas=s.notas)))
