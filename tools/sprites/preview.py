# Usage: tools/.venv/bin/python tools/sprites/preview.py out.png
# Validate 12x12 sprite maps fit in radius-12 circle (2px cells, cell center within 11.5) and render a preview PNG.
import zlib, struct, json, sys, re
import os
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../browser/sprites.js')).read()
body = src[src.index('const SPRITES'):]
sprites = {}
for m in re.finditer(r"(\w+): \[(.*?)\]", body, re.S):
    sprites[m.group(1)] = re.findall(r"'([^']*)'", m.group(2))
pal = {'K':(0,0,0),'T':(42,157,75),'D':(28,105,50),'S':(241,194,125),'G':(140,150,160),'L':(215,221,226),
       'B':(122,74,33),'Y':(230,184,0),'W':(255,255,255),'H':(59,42,26),'C':(31,111,224),'O':(243,156,18),'R':(231,76,60)}
ok=True
for name, rows in sprites.items():
    assert len(rows)==12, (name,len(rows))
    for r,row in enumerate(rows):
        assert len(row)==12,(name,r,row,len(row))
        for c,ch in enumerate(row):
            if ch=='.': continue
            if ch not in pal: print('bad char',name,r,c,ch); ok=False
            dx=2*c+1-12; dy=2*r+1-12
            if dx*dx+dy*dy>11.5**2: print(f'OUT {name} r{r} c{c} {ch}'); ok=False
print('valid' if ok else 'INVALID')
Z=10; pad=4; cell=24+pad*2
Wd=cell*len(sprites)*Z//2; Ht=cell*Z//2
S=Z//2
img=[[(255,255,255)]*(cell*len(sprites)*S) for _ in range(cell*S)]
for i,(name,rows) in enumerate(sprites.items()):
    ox=i*cell+pad; oy=pad
    for py in range(24):
        for px in range(24):
            # circle outline
            d=((px+.5-12)**2+(py+.5-12)**2)**.5
            ch=rows[py//2][px//2]
            col=pal.get(ch) if ch!='.' else ((255,200,200) if abs(d-12)<0.5 else None)
            if col:
                for yy in range(S):
                    for xx in range(S): img[(oy+py)*S+yy][(ox+px)*S+xx]=col
w=len(img[0]);h=len(img)
raw=b''.join(b'\x00'+bytes(sum(row,())) for row in img)
def chunk(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b'')
open(sys.argv[1],'wb').write(png)
