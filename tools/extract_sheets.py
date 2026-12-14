import struct,sys
from PIL import Image
d=open(sys.argv[1],'rb').read()
for i in range(29):
    o=256+i*0x10c
    off,size,b=struct.unpack('<3I',d[o:o+12]); n=d[o+12:o+12+256].split(b'\0')[0].decode()
    q=d[off:off+size]; w,h=struct.unpack('<HxxH',q[18:24]); 
    bpp=struct.unpack('<H',q[28:30])[0]; pix=struct.unpack('<I',q[10:14])[0]
    if bpp!=8: continue
    pal=[(q[54+4*k+2],q[54+4*k+1],q[54+4*k]) for k in range(256)]
    im=Image.new('P',(w,h)); im.putdata([q[pix+(h-1-y)*w+x] for y in range(h) for x in range(w)])
    im.putpalette([c for p in pal for c in p]); im.save(f"{sys.argv[2]}/{i:02d}_{n.split('.')[0]}.png")
    used={pal[k] for c,k in im.getcolors(256)}
    md={tuple(round(c*7/255) for c in u) for u in used}
    print(i,n,w,h,bpp,pix,len(used),len(md),'transp',pal[0])
