"""The game in the emulator and the copy of the logic on the PC running together. Par.quadro(key) sends one frame to the ROM and repeats the same steps in the copy."""
from sim import *
LIB = R / 'work/robot/pc/libgame.so'
BIT = {'U': 1, 'D': 2, 'L': 4, 'R': 8, '1': 0x10, '2': 0x20, 'A': 0x40, 'S': 0x80}
pad = lambda t: sum(BIT[c] for c in set(t))

class Copia:
    def __init__(s):
        s.l = C.CDLL(str(LIB)); s.l.pc_inicio.argtypes = [C.c_ushort]
    def i(s, n): return C.c_int.in_dll(s.l, n).value
    def poe(s, n, v): C.c_int.in_dll(s.l, n).value = v
    def u16(s, n): return C.c_ushort.in_dll(s.l, n).value
    def bytes(s, n, k): return tuple((C.c_ubyte * k).in_dll(s.l, n))

CAMPOS = ['herox', 'heroy', 'herohp', 'vsp', 'state', 'onground', 'level', 'screenX', 'screenY', 'invincible', 'roomSecret', 'bossFlag', 'heroAmmo']
class Par:
    def __init__(s, mudo=True):
        s.s = Sim(mudo); s.c = Copia(); s.teclas = []; s.t = 0; s.hist = []; s.ruim = 0; s.visto = -1; s.PU = SIM['pad_usado'] & 0xFFFF
    def rom(s): return tuple(s.s.v(c) for c in CAMPOS) + (int(s.s.w[(SIM['randbase'] & 0xFFFF) >> 1]),)
    def cop(s): return tuple(s.c.i(c) for c in CAMPOS) + (s.c.u16('pc_alea'),)
    def cru(s, t): s.s.passo(t); s.teclas.append(t)
    def comeca(s):
        for _ in range(80): s.cru('')
        sem = []
        for q in range(200):
            s.cru('S' if q < 4 else ''); sem.append(int(s.s.w[(SIM['randbase'] & 0xFFFF) >> 1]))
            if s.s.r32(SIM['playTime']) == 1 and s.s.v('herohp') > 0: break
        s.sementes = sem; s.c.l.pc_inicio(sem[-1]); s.t = 0; s.passos()
    def passos(s):
        """runs in the copy the steps the ROM has already taken"""
        T = s.s.r32(SIM['playTime']); u = int(s.s.w[s.PU >> 1]); n = T - s.t
        pula = int(s.s.w[(SIM['vid_pula'] & 0xFFFF) >> 1])
        for k in range(n):
            s.c.poe('pc_desenha', int(not pula if k == n - 1 else 0)); s.c.l.pc_passo(u); s.c.poe('pc_desenha', 1); s.hist = s.hist[-3:] + [s.cop()]
        s.t = T
    def guarda(s): return s.s.foto(), s.t, list(s.hist), s.ruim, s.visto
    def volta(s, g): s.s.revela(g[0]); s.t, h, s.ruim, s.visto = g[1:]; s.hist = list(h)
    def quadro(s, t):
        s.cru(t); s.passos()
    def confere(s):
        """each ROM field must match the last step or the one before it (the emulator frame ends in the middle of a step)"""
        if s.s.v('state') == 6 or s.t == s.visto: return []
        s.visto = s.t; r = s.rom(); h = s.hist[-3:]
        e = [(n, r[i], [x[i] for x in h]) for i, n in enumerate(CAMPOS + ['sorte']) if all(x[i] != r[i] for x in h)]
        s.ruim = s.ruim + 1 if e else 0
        return e if s.ruim > 5 else []
