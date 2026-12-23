#!/usr/bin/env python3
"""Generates build/assets.c: the bitmap font (from Graphics/Menu/LeagueSpartanBold.nftr) and a sine table.
All textures are NOT converted here: the game loads the native .ntft/.ntfp/.ntfi/.nsbtx files from the NitroFS at run time."""
import math, sys
sys.path.insert(0,'tools')
import nftr
out=[]; hdr=["#ifndef ASSETS_H","#define ASSETS_H"]
def arr(name, ctype, vals, per=16):
    out.append(f"const {ctype} {name}[{len(vals)}] __attribute__((aligned(4))) = {{")
    for i in range(0,len(vals),per):
        out.append(','.join(str(v) for v in vals[i:i+per])+',')
    out.append("};")
# ---------- font ----------
F=nftr.parse('Graphics/Menu/LeagueSpartanBold.nftr')
n=95; gl=[]; widths=[]
maxr=0;maxc=0
for c in range(32,127):
    gi=F['cmap'].get(c,F['cmap'].get(F['deferr'],0))
    l,g,cw=F['widths'].get(gi,F['defw'])
    rows=F['glyph'](gi)
    for y,r in enumerate(rows):
        for x,v in enumerate(r):
            if v: maxr=max(maxr,y); maxc=max(maxc,x)
    widths.append((l,g,cw))
    cell=[]
    for y in range(17):
        for x in range(16): cell.append(rows[y][x] if y<len(rows) and x<len(rows[y]) else 0)
    gl+=cell
print('font max row/col used',maxr,maxc,'lineh',F['lineh'])
assert maxr<17 and maxc<16
arr('font_px','unsigned char',gl,32)
out.append("const signed char font_w[95][2]={"+','.join('{%d,%d}'%(l,cw) for l,g,cw in widths)+"};")
hdr.append("extern const unsigned char font_px[%d]; extern const signed char font_w[95][2]; enum { FONT_LINEH=%d };"%(len(gl),F['lineh']+3))

# ---------- sine table (degrees, 4.12) ----------
arr('sin_tab','short',[int(round(math.sin(math.radians(d))*4096)) for d in range(360)],18)
hdr.append("extern const short sin_tab[360];")

# ---------- easter egg icon (8x8 PNG, only exists as a PNG in the repo) ----------
from PIL import Image
im=Image.open('Graphics/Menu/Pngs/EasterEgg.png').convert('RGBA')
egg=[]
for y in range(8):
    for x in range(8):
        r,g,b,a=im.getpixel((x,y)); egg.append(((r>>3)|((g>>3)<<5)|((b>>3)<<10)|0x8000) if a>127 else 0)
arr('egg_px','unsigned short',egg,8)
hdr.append("extern const unsigned short egg_px[64];")
hdr.append("#endif")
open('build/assets.c','w').write('\n'.join(out)+'\n')
open('build/assets.h','w').write('\n'.join(hdr)+'\n')
print('assets.c bytes',len('\n'.join(out)))
