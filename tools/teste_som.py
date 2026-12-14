#!/usr/bin/env python3
"""Toca no ROM (montado com TESTE) cada musica e cada efeito e compara com os originais. Grava work/som/*.wav."""
import sys; sys.path.insert(0, 'tools')
import numpy as np
from teste import *
import compara_musica as cm
MUS = ['main01', 'main02', 'main03', 'main04', 'main05', 'main06', 'boss', 'lastboss', 'nazo', 'gameover', 'start', 'allclear', 'ending', 'clear']
R2 = R / 'work/som'; R2.mkdir(exist_ok=True)
j = Jogo(); j.novo(); j.poe('teste_vida', 1); j.anda(60)
for i, m in enumerate(MUS):
    j.poe('teste_mus', i + 1); j.anda(2); j.e.audio.clear(); j.anda(60 * 40 if i < 8 else 60 * 8)
    j.e.write_wav(str(R2 / f'{m}.wav'))
    x, y = cm.le(R2 / f'{m}.wav'), cm.le(R / f'original/data/midi/{m}.ogg'); n = min(len(x), len(y))
    (C, fa), (D, fb) = cm.analisa(x[:n]), cm.analisa(y[:n]); k = min(len(C), len(D))
    print(f'{m:9} notas {(C[:k]*D[:k]).sum(1).mean():.2f} acaso {(C[:k]*np.roll(D[:k],k//3,0)).sum(1).mean():.2f} faixas {np.round(fa-fa.max()).astype(int)} orig {np.round(fb-fb.max()).astype(int)} pico {np.abs(x).max():.2f} rms {np.sqrt((x**2).mean()):.3f}', flush=True)
j.poe('teste_mus', -1); j.anda(30); pico = []
for i in range(43):
    j.poe('teste_som', i + 1); j.e.audio.clear(); j.anda(50); a = np.concatenate(j.e.audio).astype(float); pico.append(int(np.abs(a - a.mean()).max()))
print('picos dos efeitos', pico)
