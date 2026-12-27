"""Memory update: stores all art as 256-colour textures (a quarter of the size),
swizzled for faster drawing. Must run LAST, after every other apply_ script.
Only the build copy is changed; the headers in the repository stay as they are."""
import re
from collections import Counter
from pathlib import Path

WIDTH = {
 'nightfall_marc':128,'nightfall_ground':128,'nf_jory':64,'nf_jesse':64,
 'nf_chuck':128,'nf_cam':128,'nf_jeremy':128,'nf_cody':128,
 'nf_forest_ground':128,'nf_fortress_ground':128,
 'nf_forest_directional':512,'nf_fortress_directional':512,'nf_forest_extra_bosses':256,
 'nf_v074_structures_0':512,'nf_v074_structures_1':512,'nf_v074_decor':256,'nf_v075_gates':512,
 'nf76_ground':512,'nf76_props':512,'nf76_palace':256,'nf76_bosses':256,
 'nf77_ground':512,'nf77_props':512,'nf77_bunker':256,
 'nf78_dirs':512,'nf78_ground':512,'nf78_props':512,'nf78_bunker':256,
}

def palettise(pixels):
    """Median cut. Returns (256 RGBA words, {colour: index}). Index 0 is transparent."""
    hist=Counter(pixels)
    index={}
    items=[]
    for c,n in hist.items():
        if c>>24==0: index[c]=0
        else: items.append((c&255,(c>>8)&255,(c>>16)&255,c>>24,n,c))
    def measure(box):
        best=(0,0)
        for ch in range(4):
            vals=[i[ch] for i in box]
            spread=max(vals)-min(vals)
            if spread>best[0]: best=(spread,ch)
        score=best[0]*sum(i[4] for i in box)**0.5
        return (score,best[1],box)
    boxes=[measure(items)] if items else []
    while boxes and len(boxes)<255:
        k=max(range(len(boxes)),key=lambda j:boxes[j][0])
        score,ch,box=boxes[k]
        if score==0: break
        box.sort(key=lambda i:i[ch])
        half=sum(i[4] for i in box)/2; acc=0; cut=1
        for j,i in enumerate(box):
            acc+=i[4]
            if acc>=half: cut=j+1; break
        cut=min(max(cut,1),len(box)-1)
        boxes[k]=measure(box[:cut]); boxes.append(measure(box[cut:]))
    palette=[0]*256
    for n,(_,_,box) in enumerate(boxes,1):
        total=sum(i[4] for i in box)
        r,g,b,a=(int(sum(i[ch]*i[4] for i in box)/total+0.5) for ch in range(4))
        palette[n]=r|g<<8|b<<16|a<<24
        for i in box: index[i[5]]=n
    return palette,index

def swizzle(data,width,height):
    """PSP swizzle: the texture is stored as 16-byte by 8-row blocks."""
    out=bytearray()
    for by in range(height//8):
        for bx in range(width//16):
            for row in range(8):
                at=(by*8+row)*width+bx*16
                out+=data[at:at+16]
    return bytes(out)

main=Path('main.c'); source=main.read_text()
decl=re.compile(r'(static const unsigned int[^\n;{]*?\b(\w+)\s*)\[[^\]]*\](\s*=\s*\{)(.*?)\};',re.S)
done=set(); before=after=0
for header in re.findall(r'#include "([^"]+)"',source):
    path=Path(header); text=path.read_text()
    def convert(m):
        global before,after
        name=m.group(2)
        if not re.search(r'\b%s\b'%name,source): return m.group(0)   # unused art
        zone=re.fullmatch(r'nf8\d_(dirs|ground|props|bunker)',name)
        if zone: WIDTH[name]=256 if zone.group(1)=='bunker' else 512
        if name.startswith('nf90_'): WIDTH[name]=512
        if name not in WIDTH: raise SystemExit('v079: no width listed for '+name)
        width=WIDTH[name]
        pixels=[int(v,16) for v in re.findall(r'0x([0-9a-fA-F]+)',m.group(4))]
        height=len(pixels)//width
        if width*height!=len(pixels) or height%8: raise SystemExit('v079: bad size for '+name)
        palette,index=palettise(pixels)
        data=swizzle(bytes(index[c] for c in pixels),width,height)
        words=palette+[int.from_bytes(data[i:i+4],'little') for i in range(0,len(data),4)]
        before+=len(pixels)*4; after+=len(words)*4; done.add(name)
        body=',\n'.join(','.join('0x%08Xu'%v for v in words[i:i+12]) for i in range(0,len(words),12))
        return '%s[%d]%s\n%s\n};'%(m.group(1),len(words),m.group(3),body)
    new=decl.sub(convert,text)
    if new!=text: path.write_text(new)

old=' sceGuTexMode(GU_PSM_8888,0,0,0);sceGuTexImage(0,tw,th,tw,atlas);'
if source.count(old)!=1: raise SystemExit('v079: art_sprite anchor not found')
# Each array now holds its 256-colour palette first, then the pixel indexes.
source=source.replace(old,''' sceGuClutMode(GU_PSM_8888,0,0xff,0);sceGuClutLoad(32,atlas);
 sceGuTexMode(GU_PSM_T8,0,0,1);sceGuTexImage(0,tw,th,tw,atlas+256);''')
main.write_text(source)
print('v079: %d textures, %.1f MB -> %.1f MB'%(len(done),before/1048576,after/1048576))
