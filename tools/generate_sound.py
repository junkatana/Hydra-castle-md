#!/usr/bin/env python3
"""Effects (original .wav -> 13.3 kHz PCM) and music (art/music/*.dmf -> XGM2) into build/sound_data.s.

The game's music ALWAYS comes from the .dmf files in art/music: edit them in DefleMask or Furnace and build with --sound.
An existing .dmf is never regenerated; to redo one from the MIDI, delete it.   usage: generate_sound.py"""
import hashlib, os, re, shutil, subprocess, sys, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
R = Path(__file__).resolve().parent.parent
B, O, M = R / 'build', R / 'original/data', R / 'art/music'
FURNACE = os.environ.get('FURNACE', shutil.which('furnace') or 'furnace')
SG = Path(os.environ.get('SGDK', '/opt/sgdk')).expanduser()
MUS = ['main01', 'main02', 'main03', 'main04', 'main05', 'main06', 'boss', 'lastboss', 'nazo', 'gameover', 'start', 'allclear', 'ending', 'clear']
(B / 'mus').mkdir(parents=True, exist_ok=True); M.mkdir(parents=True, exist_ok=True)


def musica(m):
    dmf, vgm, xgc, sel = M / f'{m}.dmf', B / f'mus/{m}.vgm', B / f'mus/{m}.xgc', B / f'mus/{m}.md5'
    if not dmf.exists():
        print(subprocess.run(['python3', R / 'tools/mid2dmf.py', O / f'midi/{m}.mid', dmf, *(['--loop'] if MUS.index(m) < 8 else []), m], check=True, capture_output=True, text=True).stdout.strip())
    h = hashlib.md5(dmf.read_bytes()).hexdigest()
    if xgc.exists() and sel.exists() and sel.read_text() == h: return
    xgc.unlink(missing_ok=True)
    subprocess.run([FURNACE, '-loglevel', 'error', '-loops', '0', '-vgmout', vgm, dmf], capture_output=True)
    subprocess.run(['java', '-Djava.awt.headless=true', '-jar', str(SG / 'bin/xgm2tool.jar'), vgm, xgc, '-s'], capture_output=True)
    if not xgc.exists(): raise SystemExit(f'song {m}: conversion failed')
    sel.write_text(h)


def efeito(f):
    w = wave.open(str(f)); x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels()).mean(1)
    y = resample_poly(x, 133, w.getframerate() // 100) / 256
    fim = np.nonzero(np.abs(y) > 1)[0]; y = y[:fim[-1] + 1 if len(fim) else 256]
    k = min(64, len(y)); y[-k:] *= np.linspace(1, 0, k)
    y = np.clip(np.round(y * GANHO), -127, 127).astype(np.int8)
    return y.tobytes() + bytes(-len(y) % 256)


GANHO = 1.0
with ThreadPoolExecutor(4) as ex: list(ex.map(musica, MUS))
nomes = re.findall(r'#define\s+snd(\w+)\s+(\d+)', (R / 'src/game/game.h').read_text())
arqs = sorted((O / 'wav').glob('*.wav')); por = {a.stem.lower(): a for a in arqs}
s, tab, tot = ['\t.section .rodata\n'], [], 0
for n, i in sorted(nomes, key=lambda q: int(q[1])):
    if n.lower() not in por: raise SystemExit('missing wav: ' + n)
    d = efeito(por[n.lower()]); (B / f'sfx_{n}.bin').write_bytes(d); tot += len(d)
    s.append(f'\t.balign 256\nsfx_{n}:\n\t.incbin "sfx_{n}.bin"\n'); tab.append(f'\t.long sfx_{n}, {len(d)}\n')
tm = 0
for m in MUS:
    s.append(f'\t.balign 256\nmus_{m}:\n\t.incbin "mus/{m}.xgc"\n'); tm += (B / f'mus/{m}.xgc').stat().st_size
s += ['\t.balign 4\n\t.globl som_efeitos\nsom_efeitos:\n', *tab, '\t.globl som_musicas\nsom_musicas:\n', *[f'\t.long mus_{m}\n' for m in MUS]]
(B / 'sound_data.s').write_text(''.join(s))
(B / 'sound_data.h').write_text(f'#define N_EFEITOS {len(tab)}\n#define N_MUSICAS {len(MUS)}\n')
print(f'sound: {len(tab)} effects {tot // 1024} KB, {len(MUS)} songs {tm // 1024} KB')
