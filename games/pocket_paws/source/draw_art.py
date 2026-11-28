from pathlib import Path
import struct, zlib, random
root=Path(__file__).resolve().parents[1]
def picture(w,h,c=0):
    return [[c]*w for _ in range(h)]
def rect(p,x,y,w,h,c):
    for j in range(max(y,0),min(y+h,len(p))):
        for i in range(max(x,0), min(x+w,len(p[0]))): p[j][i]=c
def oval(p,x,y,w,h,c):
    for j in range(max(y,0),min(y+h,len(p))):
        for i in range(max(x,0),min(x+w,len(p[0]))):
            if ((i+.5-x-w/2)/(w/2))**2+((j+.5-y-h/2)/(h/2))**2 <= 1: p[j][i]=c
def poly(p, points, c):
    for y in range(len(p)):
        for x in range(len(p[0])):
            hits=0
            for (a,b),(d,e) in zip(points,points[1:]+points[:1]):
                if (b>y+.5)!=(e>y+.5) and x+.5<(d-a)*(y+.5-b)/(e-b)+a: hits+=1
            if hits%2:p[y][x]=c
def png(path,p,palette):
    def chunk(key,data):
        return struct.pack('>I',len(data))+key+data+struct.pack('>I',zlib.crc32(key+data))
    rgb=lambda x: bytes.fromhex(x)
    data=b''.join(b'\0'+b''.join(rgb(palette[x]) for x in row) for row in p)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',len(p[0]),len(p),8,2,0,0,0))+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b''))
def fighter(kind,pose):
    p=picture(32,32)
    bob=int(pose in (1,4))
    if kind=='bun':
        oval(p,2,19,10,9,3); oval(p,3,20,7,7,1)
        oval(p,8,0+bob,7,16,3); oval(p,10,2+bob,3,10,2)
        oval(p,15,0+bob,7,15,3); oval(p,17,2+bob,3,9,2)
    else:
        poly(p,[(0,21),(4,16),(11,18),(16,24),(12,29),(4,28)],3)
        poly(p,[(1,21),(5,17),(11,19),(13,25),(7,27),(4,26)],2)
        poly(p,[(1,21),(5,17),(7,22),(5,26)],1)
        poly(p,[(7,14+bob),(7,2+bob),(17,9+bob),(23,3+bob),(25,15+bob)],3)
        poly(p,[(9,6+bob),(14,10+bob),(9,12+bob)],2)
        poly(p,[(21,9+bob),(23,6+bob),(23,13+bob)],2)
    oval(p,9,16,16,15,3); oval(p,10,17,14,12,2); oval(p,15,19,9,9,1)
    oval(p,9+(pose==1)*3,26-(pose==4)*2,8,6,3)
    oval(p,18-(pose==1)*4,27,9+(pose==3)*5,5,3)
    oval(p,10+(pose==1)*3,27-(pose==4)*2,6,3,2)
    oval(p,19-(pose==1)*4,28,7+(pose==3)*5,3,2)
    oval(p,6,8+bob,22,16,3); oval(p,7,9+bob,20,14,1 if kind=='bun' else 2)
    if kind=='fox': oval(p,13,15+bob,15,8,1)
    rect(p,15,13+bob,2,4,3); rect(p,22,13+bob,2,4,3)
    rect(p,15,13+bob,1,1,1 if kind=='fox' else 2)
    rect(p,22,13+bob,1,1,1 if kind=='fox' else 2)
    rect(p,24,17+bob,2,1,3); rect(p,23,19+bob,2,1,3)
    if kind=='bun': rect(p,10,17+bob,3,2,2); rect(p,18,18+bob,2,1,2)
    arm=(23,20,9,7) if pose==2 else (21,18,8,9) if pose==5 else (21,22,7,7)
    oval(p,*arm,3); oval(p,arm[0]+1,arm[1]+1,arm[2]-2,arm[3]-2,1 if kind=='bun' else 2)
    return p
def tile(p,x,y):
    out=[]
    for j in range(y,y+8):
        row=p[j][x:x+8]
        out.extend(sum(((c>>b)&1)<<(7-i) for i,c in enumerate(row)) for b in (0,1))
    return bytes(out)
random.seed(16)
arena=picture(160,144)
attrs=picture(20,18)
for y in range(18):
    for x in range(20):
        attrs[y][x]=0 if y<3 else 1 if y<8 else 2 if y<13 else 3 if y<16 else 4
for y in range(24,104):
    rect(arena,0,y,160,1,0 if y<49 or y>=64 else 1)
oval(arena,105,30,22,22,2)
for x,y in [(10,33),(34,27),(63,46),(78,32),(94,51),(143,34),(153,46),(49,38)]:
    rect(arena,x-1,y,3,1,2); rect(arena,x,y-1,1,3,2)
poly(arena,[(0,72),(16,53),(28,61),(43,53),(62,68),(77,55),(95,66),(115,55),(139,64),(159,50),(160,106),(0,106)],1)
for x,y,h in [(4,61,44),(18,82,25),(34,73,35),(54,88,21),(84,83,25),(106,79,27),(130,72,35),(151,65,43)]:
    for offset in (0,6,13):
        poly(arena,[(x,y+offset),(x-8-offset//4,y+13+offset),(x+8+offset//4,y+13+offset)],2)
    rect(arena,x-1,y+22,3,max(1,h-22),3)
rect(arena,0,98,160,6,2)
for x in range(7,160,24):
    rect(arena,x,94,2,10,3)
    rect(arena,x-1,94,4,2,1)
rect(arena,0,96,160,1,3); rect(arena,0,100,160,1,3)
rect(arena,0,104,160,1,1); rect(arena,0,105,160,2,2); rect(arena,0,107,160,21,0)
for _ in range(108):
    x=random.randrange(160); y=random.randrange(108,128)
    rect(arena,x,y,random.randrange(1,4),1,1 if y<124 else 2)
rect(arena,0,128,160,16,0); rect(arena,0,128,160,1,1)
palettes=[
['24213D','9A7EAE','FFB77D','FFF0DE'],
['674974','985F80','FFD991','FFF1CE'],
['A17C9B','796384','544667','352C4B'],
['CF926E','F9BD89','A97164','694855'],
['2D263F','63516F','CDB8DA','FFF0DF'],
['25223A','5CA990','9CE2A6','FFF0DC'],
['25223A','A34F71','FF9A87','FFF0DC'],
]
spr=[['000000','FFF1E1','EA95B5','423050'],['000000','FFF1DA','E88457','453049']]
bgtiles=[]; bgmap=[]
for y in range(0,144,8):
    for x in range(0,160,8):
        t=tile(arena,x,y)
        if t not in bgtiles:bgtiles.append(t)
        bgmap.append(bgtiles.index(t))
def colors(p):
    return [int(c[0:2],16)//8+32*(int(c[2:4],16)//8)+1024*(int(c[4:6],16)//8) for palette in p for c in palette]
def arr(name,values,kind='uint8_t',dim=''):
    values=list(values)
    lines=[', '.join(str(v) for v in values[i:i+20]) for i in range(0,len(values),20)]
    return f'static const {kind} {name}[{dim}] = {{\n    '+',\n    '.join(lines)+'\n};\n'
fighters=[fighter(k,s) for k in ('bun','fox') for s in range(6)]
stiles=[]; poses=[]
for p in fighters:
    for y in range(0,32,8):
        for x in range(0,32,8):
            t=tile(p,x,y)
            if t not in stiles: stiles.append(t)
            poses.append(stiles.index(t))
assert len(bgtiles)<150 and len(stiles)<255
src=root/'source'; src.mkdir(exist_ok=True)
(root/'plugins/pocket-paws/engine/src/art.h').write_text('#define ARENA_TILES '+str(len(bgtiles))+'\n#define FIGHTER_TILES '+str(len(stiles))+'\n'+arr('arenaTiles',b''.join(bgtiles))+arr('arenaMap',bgmap)+arr('arenaAttrs',sum(attrs,[]))+arr('arenaPalette',colors(palettes),'uint16_t')+arr('fighterTiles',b''.join(stiles))+arr('poses',poses)+arr('fighterPalette',colors(spr),'uint16_t'))
allcolors=list(dict.fromkeys(sum(palettes,[])))
def lookup(x,y,v):return allcolors.index(palettes[attrs[y//8][x//8]][v])
png(root/'assets/backgrounds/workshop.png',[[lookup(x,y,v) for x,v in enumerate(row)] for y,row in enumerate(arena)],allcolors)
for i,name in enumerate(('rabbit','fox')):
    frames=fighters[i*6:i*6+6]
    png(src/(name+'.png'),[sum((f[y] for f in frames),[]) for y in range(32)],['65ff00']+spr[i][1:])
print(len(bgtiles),len(stiles))
