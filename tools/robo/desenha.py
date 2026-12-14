"""desenha o mapa de um nivel em texto: desenha.py NIVEL"""
import sys
from mapa import *
ch=' #H=~!^x?'
L=int(sys.argv[1])
for y in range(8):
    ks=[y*12+x for x in range(12) if sala(L,y*12+x) is not None]
    if not ks: continue
    print('  '.join(f'{k}:{SALAS[L][k]:<3}'.ljust(16) for k in ks))
    for r in range(12): print('  '.join(''.join(ch[v] for v in sala(L,k)[r]) for k in ks))
for (l,k),o in sorted(OBJ.items()):
    if l==L: print(k,SALAS[L][k],[[int(v) for v in x[:7]] for x in o])
