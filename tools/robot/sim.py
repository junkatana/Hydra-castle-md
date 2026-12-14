"""Emulator for the robot: reads RAM quickly. The main emulator only receives buttons; copies of it are used to search for the route."""
import sys, zlib, ctypes as C
from pathlib import Path
import numpy as np
T = Path(__file__).resolve().parent.parent; R = T.parent
sys.path.insert(0, str(T))
import mdtest
from mdtest import Emu, KEYS, RSELECT, RX
from test_harness import NM
import subprocess
ROM = R / 'hydra-castle.bin'

def simbolos(elf=R / 'build/hydra.elf'):
    s = {}
    for l in subprocess.run([NM, '-C', elf], capture_output=True, text=True).stdout.splitlines():
        a = l.split(' ', 2)
        if len(a) == 3 and a[0].strip() and (a[2] not in s or a[1].isupper()): s[a[2]] = int(a[0], 16)
    return s

SIM = simbolos()
NORMAL, SLASH, HIT, LADDER, STONE, CHARGE, GETITEM, DOOR, DEATH, QUAKE = 0, 1, 2, 3, 4, 5, 6, 7, 8, 9

# type: (word of x in the struct, x centre, y centre)
XY = {0: (1, 0, 28), 9: (1, 0, 28), 1: (1, 20, 16), 2: (2, 20, 24), 3: (2, 20, 24), 5: (4, 20, 20), 12: (3, 5, 5), 13: (1, 20, 20), 14: (2, 20, 20), 15: (1, 20, 20),
      16: (1, 20, 20), 17: (1, 20, 20), 18: (2, 20, 24), 19: (2, 20, 20), 20: (1, 20, 20), 21: (1, 20, 20), 24: (1, 20, 20), 26: (2, 20, 24), 27: (1, 20, 20), 28: (1, 20, 20),
      29: (2, 20, 20), 30: (3, 20, 20), 31: (3, 20, 20), 32: (3, 20, 24), 40: (1, 0, 0), 41: (1, 0, 0), 42: (3, 40, 60), 43: (2, 0, 0), 44: (1, 0, 0), 45: (1, 0, 0), 46: (2, 0, 70)}
HP = {0: 12, 9: 12, 3: 10, 14: 4, 15: 4, 16: 10, 17: 6, 18: 1, 19: 1, 26: 1, 27: 4, 28: 4, 29: 1, 30: 1, 31: 1, 32: 1, 40: 11, 41: 9, 42: 1, 43: 1, 44: 6, 45: 6, 46: 1}

class Sim:
    def __init__(s, mudo=True):
        s.e = Emu(ROM); s.e.mudo = mudo; s.n = s.e.core.retro_serialize_size()
        s.w = np.ctypeslib.as_array(C.cast(s.e.ram, C.POINTER(C.c_uint16)), (32768,)); s.buf = C.create_string_buffer(s.n); s.q = 0
    # RAM
    def r32(s, a): a = (a & 0xFFFF) >> 1; return int(s.w[a]) << 16 | int(s.w[a + 1])
    def i32(s, a): v = s.r32(a); return v - (1 << 32) if v >> 31 else v
    def r8(s, a): v = int(s.w[(a & 0xFFFF) >> 1]); return v & 255 if a & 1 else v >> 8
    def v(s, n): return s.i32(SIM[n])
    def fx(s, n): return s.i32(SIM[n]) / 65536
    def b(s, n, i): return s.r8(SIM[n] + i)
    def bs(s, n, k): return tuple(s.r8(SIM[n] + i) for i in range(k))
    # step
    def passo(s, t, n=1):
        s.e.buttons = {KEYS[c] for c in t}
        for _ in range(n): s.e.core.retro_run()
        s.q += n
        if s.e.mudo: s.e.audio.clear()
    # exact snapshot: the emulator core's writable memory (its retro_unserialize does not restore exactly and the delays change)
    def regioes(s):
        if not hasattr(s, 'reg'):
            s.reg = []; fim = 0
            for l in open('/proc/self/maps'):
                q = l.split(); a, b = (int(x, 16) for x in q[0].split('-')); meu = len(q) > 5 and Path(q[5]).name == mdtest.CORE.name
                if 'w' in q[1] and (meu or (len(q) < 6 and a == fim)): s.reg.append((a, b - a))
                if meu or (len(q) < 6 and a == fim): fim = b
            s.base = [np.ctypeslib.as_array((C.c_uint8 * n).from_address(a)).copy() for a, n in s.reg]
        return s.reg
    def foto(s):
        """list of 4 KB pages that changed since the first snapshot"""
        r = []
        for (a, n), b in zip(s.regioes(), s.base):
            v = np.ctypeslib.as_array((C.c_uint8 * n).from_address(a)); p = np.nonzero((v.reshape(-1, 4096) != b.reshape(-1, 4096)).any(1))[0]; r.append((p, v.reshape(-1, 4096)[p].copy()))
        return r
    def revela(s, f):
        for (a, n), b, (p, d) in zip(s.reg, s.base, f):
            v = np.ctypeslib.as_array((C.c_uint8 * n).from_address(a)).reshape(-1, 4096); m = np.nonzero((v != b.reshape(-1, 4096)).any(1))[0]; v[m] = b.reshape(-1, 4096)[m]; v[p] = d
    def bruto(s): s.e.core.retro_serialize(s.buf, s.n); return s.buf.raw[:s.n]
    def salva(s): return zlib.compress(s.bruto(), 1)
    def volta(s, z):
        b = z if len(z) == s.n else zlib.decompress(z)
        assert s.e.core.retro_unserialize(b, s.n)
    # reading the game
    def heroi(s):
        return dict(L=s.v('level'), sx=s.v('screenX'), sy=s.v('screenY'), x=s.fx('herox'), y=s.fx('heroy'), hp=s.fx('herohp'), st=s.v('state'),
                    chao=s.v('onground'), vsp=s.fx('vsp'), inv=s.v('invincible'), agua=s.v('inWater') == 1, pulo=s.v('canJump'), arma=s.v('heroWeapon'), mun=s.v('heroAmmo'))
    def ponteiros(s, n, k):
        a = SIM[n]
        for i in range(k):
            p = s.r32(a + 4 * i)
            if p: yield i, p
    def objetos(s):
        for i, p in s.ponteiros('objects', 40): yield i, s.i32(p + 12), s.r32(p)
    def inimigos(s):
        """[(index, type, x, y, hp, pointer)]: x, y = point that takes damage"""
        r = []
        for i, p in s.ponteiros('enemies', 20):
            d, t = s.r32(p), s.i32(p + 12)
            if t == 47:
                cab = []
                if not s.r8(d + 45):
                    for q in range(4):
                        hi = s.i32(d + 46 + 4 * q)
                        if not 0 <= hi < 20: continue
                        hp = s.r32(SIM['enemies'] + 4 * hi)
                        if hp: c = s.r32(hp); cab.append((hi, 48, s.i32(c + 68) / 65536, s.i32(c + 96) / 65536, s.i32(c + 4), c))
                r += cab; r.append((i, 47, s.i32(d + 12) / 65536, s.i32(d + 16) / 65536 + 60, s.i32(d + 4), d)); continue
            if t in XY:
                k, cx, cy = XY[t]; x, y = s.i32(d + 4 * k) / 65536 + cx, s.i32(d + 4 * k + 4) / 65536 + cy
                if t == 43: x, y = s.i32(d + 16 + 512) / 65536, s.i32(d + 16 + 576 + 512) / 65536
                r.append((i, t, x, y, s.i32(d + 4 * HP[t]) if t in HP else 1, d))
            elif t != -1: r.append((i, t, None, None, 1, d))
        return r
    def colisao(s):
        """12 x 16 matrix of the current room"""
        a = SIM['collisionTiles']; return np.array([[s.r8(a + x * 16 + y) for x in range(16)] for y in range(12)], np.uint8)
