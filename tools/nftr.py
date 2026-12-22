import struct
def parse(path):
    d=open(path,'rb').read()
    assert d[:4]==b'RTFN'
    n=struct.unpack('<H',d[14:16])[0]
    off=0x10; blocks={}
    for i in range(n):
        tag=d[off:off+4]; size=struct.unpack('<I',d[off+4:off+8])[0]
        blocks.setdefault(tag,[]).append((off,size)); off+=size
    fo=blocks[b'FNIF'][0][0]+8
    f=d[fo:fo+0x14]
    lineh=f[1]; deferr=struct.unpack('<H',f[2:4])[0]; dw=(f[4],f[5],f[6]); enc=f[7]
    co=blocks[b'PLGC'][0][0]+8
    cw,chh,csz,base,maxw,bpp,flags=struct.unpack('<BBHBBBB',d[co:co+8])
    gdata=d[co+8:co+8+ (blocks[b'PLGC'][0][1]-16)]
    nglyph=len(gdata)//csz
    # widths
    widths={}
    for (o,s) in blocks[b'HDWC']:
        first,last,nxt=struct.unpack('<HHI',d[o+8:o+16])
        for i in range(first,last+1):
            l,g,c=struct.unpack('<bBB',d[o+16+(i-first)*3:o+19+(i-first)*3])
            widths[i]=(l,g,c)
    cmap={}
    for (o,s) in blocks[b'PAMC']:
        first,last,typ,pad,nxt=struct.unpack('<HHHHI',d[o+8:o+20])
        body=o+20
        if typ==0:
            idx=struct.unpack('<H',d[body:body+2])[0]
            for c in range(first,last+1): cmap[c]=idx+c-first
        elif typ==1:
            for c in range(first,last+1):
                cmap[c]=struct.unpack('<H',d[body+2*(c-first):body+2*(c-first)+2])[0]
        elif typ==2:
            cnt=struct.unpack('<H',d[body:body+2])[0]
            for i in range(cnt):
                c,gi=struct.unpack('<HH',d[body+2+4*i:body+6+4*i]); cmap[c]=gi
    def glyph(gi):
        raw=gdata[gi*csz:(gi+1)*csz]
        # bitstream MSB-first, any bit depth (1,2,3,4,8); values rescaled to 0..3
        acc=int.from_bytes(raw,'big'); tot=len(raw)*8; mx=(1<<bpp)-1
        vals=[]
        for i in range(cw*chh):
            sh=tot-bpp*(i+1)
            v=(acc>>sh)&mx if sh>=0 else 0
            vals.append((v*3+mx//2)//mx)
        rows=[vals[y*cw:(y+1)*cw] for y in range(chh)]
        return rows
    return dict(lineh=lineh,cellw=cw,cellh=chh,base=base,bpp=bpp,flags=flags,cmap=cmap,widths=widths,glyph=glyph,defw=dw,deferr=deferr,enc=enc,nglyph=nglyph)
if __name__=='__main__':
    import sys
    from PIL import Image
    f=parse('Graphics/Menu/LeagueSpartanBold.nftr')
    print({k:v for k,v in f.items() if k not in('cmap','widths','glyph')}, 'chars',len(f['cmap']),min(f['cmap']),max(f['cmap']))
    txt="3Dash Level 1: Sus  100% Practice 0123456789 abcdefghijklmnopqrstuvwxyz ABCDEFGHIJKLMNOPQRSTUVWXYZ!?.,:-+"
    S=3
    im=Image.new('L',(900,60),0); x=0;y=0
    for ch in txt:
        gi=f['cmap'].get(ord(ch),f['cmap'].get(f['deferr']))
        l,g,c=f['widths'].get(gi,f['defw'])
        rows=f['glyph'](gi)
        if x+c>290: x=0;y+=f['lineh']+2
        for yy,r in enumerate(rows):
            for xx,v in enumerate(r):
                if v: im.putpixel((x+l+xx,y+yy),85*v)
        x+=c
    im.crop((0,0,300,y+25)).resize((900,(y+25)*3),Image.NEAREST).save('/tmp/font.png')
