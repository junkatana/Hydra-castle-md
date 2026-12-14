#!/usr/bin/env python3
"""Builds Hydra Castle Labyrinth for the Mega Drive (SGDK 2.11, C++ for the game, C for video and sound).

usage: build.py [--art] [--sound] [NAME ...]   --art/--sound rebuild the data even if it is already in build/; NAME becomes -DNAME
"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

R = Path(__file__).resolve().parent
B, SG = R / 'build', Path(os.environ.get('SGDK', '/opt/sgdk')).expanduser()
T = os.environ.get('M68K_PREFIX', str(Path.home() / '.retrostudio/toolkit/marsdev/mars/m68k-elf/bin/m68k-elf-'))
DEFS = ['-D' + a for a in sys.argv[1:] if not a.startswith('-')]
INC = ['-I' + str(B), '-I' + str(R / 'src'), '-I' + str(SG / 'inc'), '-I' + str(SG / 'res')]
FL = ['-m68000', '-ffreestanding', '-fno-builtin', '-ffunction-sections', '-fdata-sections', '-fomit-frame-pointer', '-O2', '-fno-lto',
      '-DSGDK_GCC', *DEFS, *INC]
CPP = ['-std=gnu++17', '-fno-exceptions', '-fno-rtti', '-fno-threadsafe-statics', '-fpermissive', '-w', '-fno-diagnostics-show-caret', '-include', str(R / 'src/game/PHL.h'), '-I' + str(R / 'src/game')]


def roda(*c):
    r = subprocess.run([str(x) for x in c], capture_output=True, text=True, cwd=B if B.exists() else R)
    if r.returncode: raise SystemExit(' '.join(map(str, c[:1])) + '\n' + (r.stdout + r.stderr)[:9000])
    if r.stderr.strip() and 'warning' in r.stderr: print(r.stderr[:3000])
    return r.stdout


B.mkdir(exist_ok=True)
if not (B / 'sine14.h').exists(): roda('python3', R / 'tools/generate_tables.py')
if '--art' in sys.argv or not (B / 'art.s').exists(): print(roda('python3', R / 'tools/generate_art.py'))
if (R / 'tools/generate_sound.py').exists() and ('--sound' in sys.argv or not (B / 'sound_data.s').exists()): print(roda('python3', R / 'tools/generate_sound.py'))

roda(T + 'gcc', *FL, '-c', R / 'src/rom_header.c', '-o', B / 'rom_header.o')
roda(T + 'objcopy', '-O', 'binary', '-j', '.rodata.rom_header', B / 'rom_header.o', B / 'rom_header.bin')
(B / 'out').mkdir(exist_ok=True)
(B / 'out/rom_header.bin').write_bytes((B / 'rom_header.bin').read_bytes())
roda(T + 'gcc', '-x', 'assembler-with-cpp', '-Wa,--register-prefix-optional,--bitwise-or', *FL, '-I' + str(B / 'out'),
     '-c', SG / 'src/boot/sega.s', '-o', B / 'sega.o')

fontes = [R / 'src/main.c', R / 'src/video.c', R / 'src/sound.c', *sorted((R / 'src/game').glob('**/*.cpp')), *sorted(B.glob('*.s'))]


def compila(f):
    o = B / (f.stem + '.o')
    if f.suffix == '.s': roda(T + 'as', '-m68000', '-I' + str(B), f, '-o', o)
    else: roda(T + ('g++' if f.suffix == '.cpp' else 'gcc'), *FL, *(CPP if f.suffix == '.cpp' else ['-std=gnu11', '-Wall']), '-c', f, '-o', o)
    return o


def tenta(f):
    try: return compila(f)
    except SystemExit as e: return str(e)


with ThreadPoolExecutor(8) as ex: objs = list(ex.map(tenta, fontes))
ruins = [o for o in objs if isinstance(o, str)]
if ruins: raise SystemExit('\n'.join(ruins))
som = [o for o in objs if o.stem == 'sound' ] + [o for o in objs if o.stem.startswith('sound_')]
elf = B / 'hydra.elf'
roda(T + 'g++', '-m68000', '-fno-lto', '-fno-use-linker-plugin', '-n', '-T', SG / 'md.ld', '-nostdlib', B / 'sega.o', *som, *[o for o in objs if o not in som],
     SG / 'lib/libmd.a', SG / 'lib/libgcc.a', '-o', elf, '-Wl,--gc-sections,--build-id=none,-Map=' + str(B / 'hydra.map'))
rom = R / 'hydra-castle.bin'
roda(T + 'objcopy', '-O', 'binary', elf, rom)
d = bytearray(rom.read_bytes())
d += bytes(-len(d) % 131072)
d[0x1A4:0x1A8] = (len(d) - 1).to_bytes(4, 'big')
d[0x18E:0x190] = (sum(d[0x200::2]) * 256 + sum(d[0x201::2]) & 0xFFFF).to_bytes(2, 'big')
rom.write_bytes(d)
print(roda(T + 'size', elf), rom.stat().st_size // 1024, 'KB')
