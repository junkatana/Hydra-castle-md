#!/usr/bin/env python3
"""Test tools for Hydra Castle on the windowless emulator (uses tools/mdtest.py).

from test_harness import Jogo
j = Jogo(); j.roteiro('60 -', '4 S'); j.foto('title'); j.novo(); j.sala(0, 5, 2, 320, 320); j.v('herox') ...
MDCORE=blastem uses the BlastEm core (more faithful VDP timing).
"""
import os, subprocess, sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent))
from mdtest import Emu, KEYS
R = Path(__file__).resolve().parent.parent
NM = os.environ.get('M68K_PREFIX', str(Path.home() / '.retrostudio/toolkit/marsdev/mars/m68k-elf/bin/m68k-elf-')) + 'nm'


class Jogo:
    def __init__(s, rom=R / 'hydra-castle.bin', pasta=R / 'work/screenshots'):
        s.e = Emu(rom)
        s.p = Path(pasta); s.p.mkdir(parents=True, exist_ok=True)
        s.sim = {}
        for l in subprocess.run([NM, '-C', R / 'build/hydra.elf'], capture_output=True, text=True).stdout.splitlines():
            a = l.split(' ', 2)
            if len(a) == 3 and a[0].strip() and (a[2] not in s.sim or a[1].isupper()): s.sim[a[2]] = int(a[0], 16)     # global wins over static

    def v(s, nome, tam=4, desl=0, sinal=True):
        x = s.e.rd(s.sim[nome] + desl, tam)
        return x - (1 << 8 * tam) if sinal and x >> (8 * tam - 1) else x

    def fx(s, nome): return s.v(nome) / 65536

    def poe(s, nome, val, tam=4, desl=0):
        for i, b in enumerate((val & (1 << 8 * tam) - 1).to_bytes(tam, 'big')): s.e.wr(s.sim[nome] + desl + i, b)

    def poefx(s, nome, val): s.poe(nome, int(val * 65536))

    def anda(s, n, teclas=''):
        s.e.buttons = {KEYS[c] for c in teclas if c in KEYS}
        for _ in range(n):
            s.e.run()
            if s.e.rd(0xFF00, 2) == 0xDEAD: raise SystemExit('fatal error (exception screen)')
            if s.v('vid_erro', 2): raise SystemExit('vid_morre')

    def roteiro(s, *passos):
        for p in passos:
            n, *t = p.split()
            s.anda(int(n), t[0] if t else '')

    def novo(s):
        s.anda(60); s.anda(4, 'S'); s.anda(100)

    def sala(s, nivel, x, y, hx, hy, espera=40):
        """goes to a room (needs a ROM built with build.py TEST_ROM)"""
        s.poe('level', nivel); s.poe('screenX', x); s.poe('screenY', y); s.poefx('herox', hx); s.poefx('heroy', hy)
        s.poe('bossFlag', 0); s.poe('teste_vai', 1); s.anda(espera)

    def foto(s, nome): s.e.shot(s.p / f'{nome}.png')


def folha(arqs, saida, cols=4):
    ims = [Image.open(a).convert('RGB') for a in arqs]
    w, h = max(i.width for i in ims), max(i.height for i in ims)
    f = Image.new('RGB', (cols * w, -(-len(ims) // cols) * h))
    for k, i in enumerate(ims): f.paste(i, (k % cols * w, k // cols * h))
    f.save(saida)
