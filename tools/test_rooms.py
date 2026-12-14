# visits every room, standing in a free spot, with infinite health; measures the worst step
import sys,re; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from test_harness import *
src=re.sub(r'//.*','',open('original/src/stagedata.c').read()); n=list(map(int,re.findall(r'-?\d+',src.split('{',1)[1])))
ST=[n[i*96:i*96+96] for i in range(9)]
def mapa(r):
    d=open(f'original/data/map/{r:03d}.map','rb').read(); return [[d[162+(y*16+x)*2+y*12] for x in range(16)] for y in range(12)]
def livre(m):
    for y in range(10,0,-1):
        for x in [7,8,6,9,5,10,4,11,3,12,2,13,1,14]:
            if m[y+1][x]>>4>7 and m[y][x]>>4<8 and m[y-1][x]>>4<8 and m[y][x] not in(0x11,0x12,0x10,0x20,0x15): return x*40+20,y*40
    return 320,200
if __name__=='__main__':
    j=Jogo(); j.novo(); j.poe('teste_vida',1); res=[]; fs=[]
    niveis=[int(a) for a in sys.argv[1:]] or range(9)
    for L in niveis:
        fs=[]
        for k,r in enumerate(ST[L]):
            if r<0: continue
            hx,hy=livre(mapa(r))
            j.sala(L,k%12,k//12,hx,hy,45)
            t=[]; p0=j.v('playTime'); d0=j.v('relogio',2)
            for _ in range(60): j.anda(1); t.append(j.v('mede_linhas',2))
            j.foto(f's{r:03d}'); fs.append(j.p/f's{r:03d}.png'); res.append((j.v('relogio',2)-d0,j.v('playTime')-p0,max(t),L,r))
            if j.v('level')!=L: print('left',L,r)
        folha(fs,f'work/level{L}.png',6)
    res.sort(); print('(draws/60, steps/60, worst lines, level, room)'); print([x for x in res if x[0]<59 or x[1]<59]); print('lowest free memory',[j.v('mem_min',2,2*i) for i in range(3)])
