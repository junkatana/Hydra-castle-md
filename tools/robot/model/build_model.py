"""Compiles the game logic (src/game) for the PC: work/robot/pc/libgame.so"""
import shutil, subprocess, re
from pathlib import Path
M = Path(__file__).resolve().parent; R = M.parent.parent.parent; B = R / 'work/robot/pc'
def montar():
    if B.exists(): shutil.rmtree(B)
    shutil.copytree(R / 'src/game', B / 'game'); shutil.copy(R / 'src/video.h', B); f = (R / 'src/fix.h').read_text()
    f = re.sub(r'static inline unsigned mulu_w.*?static inline s16_ mods_w[^\n]*\n', '''static inline unsigned mulu_w(u16_ a, u16_ b) { return (unsigned)a * b; }
static inline int muls_w(s16_ a, s16_ b) { return (int)a * b; }
static inline u16_ divu_w(unsigned a, u16_ b) { unsigned q = b ? a / b : 0; return q > 0xFFFF || !b ? (u16_)a : (u16_)q; }
static inline s16_ mods_w(int a, s16_ b) { int q = a / b; return q > 32767 || q < -32768 ? (s16_)(a >> 16) : (s16_)(a % b); }
''', f, flags=re.S); assert 'asm' not in f; (B / 'fix.h').write_text(f)
    g = B / 'game/game.cpp'; g.write_text(g.read_text() + (M / 'pc.inc').read_text()); shutil.copy(M / 'pc.cpp', B / 'game')
    h = B / 'game/enemies/hydra.cpp'; t = h.read_text(); v = 'if (vid_pula && h->bodyposY[6] != 0) return;'; assert v in t
    h.write_text(t.replace(v, 'extern int pc_desenha; if (!pc_desenha && h->bodyposY[6] != 0) return;'))      # the neck only moves on drawn frames
    bd = R / 'build'
    # the seal reads its position after freeing the memory (a bug from the original): on the ROM the effect takes its place and the item falls 12 px aside and 6 up
    h = B / 'game/enemies/seal.cpp'; t = h.read_text(); v = '\t\t\t\t\t\tenemyDestroy(s->id);\n\t\t\t\t\t\tcreateEffect(2, s->x - 12, s->y - 6);\n\t\t\t\t\t\tspawnCollectable(s->x + 20, s->y);'
    if v in t: h.write_text(t.replace(v, '\t\t\t\t\t\tint ex = s->x - 12, ey = s->y - 6;\n\t\t\t\t\t\tenemyDestroy(s->id);\n\t\t\t\t\t\tcreateEffect(2, ex, ey);\n\t\t\t\t\t\tspawnCollectable(ex + 20, ey);'))
    h = B / 'game/object.cpp'; t = h.read_text(); v = '\t\t\tgameEnding();'; assert t.count(v) == 1
    h.write_text(t.replace(v, '\t\t\tpc_coroa = 1;').replace('void crownStep(Crown* c)\n{', 'extern "C" int pc_coroa;\nvoid crownStep(Crown* c)\n{'))      # the crown ends the game
    (B / 'art.s').write_text(f'.section .rodata\n.globl arte\narte: .incbin "{bd}/art.bin"\n.section .note.GNU-stack,"",@progbits\n')
    fl = ['-O2', '-fPIC', '-std=gnu++17', '-fno-exceptions', '-fno-rtti', '-fpermissive', '-w', '-fwrapv', '-fno-strict-aliasing', '-fno-builtin', '-fno-threadsafe-statics', '-include', str(B / 'game/PHL.h'), f'-I{B}/game', f'-I{B}', f'-I{bd}']
    from concurrent.futures import ThreadPoolExecutor
    def c(p):
        o = B / (p.stem + '.o'); r = subprocess.run(['g++', *fl, '-c', str(p), '-o', str(o)], capture_output=True, text=True)
        if r.returncode: raise SystemExit(r.stderr[:5000])
        return str(o)
    with ThreadPoolExecutor(4) as ex: os_ = list(ex.map(c, sorted((B / 'game').glob('**/*.cpp'))))
    subprocess.run(['gcc', '-c', str(B / 'art.s'), '-o', str(B / 'art.o')], check=True)
    subprocess.run(['g++', '-shared', '-Wl,-Bsymbolic', '-Wl,-z,norelro', '-o', str(B / 'libgame.so'), *os_, str(B / 'art.o')], check=True)
    r = subprocess.run(['g++', *[f for i, f in enumerate(fl) if f not in ('-fno-builtin', '-include') and fl[i - 1] != '-include'], '-O3', '-shared', '-o', str(B / 'libplanner.so'), str(M / 'planner.cpp'), f'-L{B}', '-lgame', f'-Wl,-rpath,{B}'], capture_output=True, text=True)
    if r.returncode: raise SystemExit(r.stderr[:5000])
    return B / 'libplanner.so'
if __name__ == '__main__': print(montar())
