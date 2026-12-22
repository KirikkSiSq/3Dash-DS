"""NSBTX (BTX0/TEX0) reader + DS texture decoders (used to cross-check the native files against the PNGs)."""
import struct
FMT={1:'A3I5',2:'4col',3:'16col',4:'256col',5:'4x4',6:'A5I3',7:'direct'}
def parse(path):
    d=open(path,'rb').read(); assert d[:4]==b'BTX0'
    nb=struct.unpack('<H',d[14:16])[0]; off=struct.unpack('<I',d[16:20])[0]
    t=off; assert d[t:t+4]==b'TEX0'
    texdata_off=struct.unpack('<I',d[t+0x14:t+0x18])[0]
    comp_off=struct.unpack('<I',d[t+0x24:t+0x28])[0]; compidx_off=struct.unpack('<I',d[t+0x28:t+0x2C])[0]
    pal_info=struct.unpack('<I',d[t+0x34:t+0x38])[0]; pal_data=struct.unpack('<I',d[t+0x38:t+0x3C])[0]
    def dic(o,entsize):
        n=d[o+1]; p=o+struct.unpack('<H',d[o+6:o+8])[0]
        es,ds=struct.unpack('<HH',d[p:p+4]); p+=4
        ents=[d[p+i*es:p+(i+1)*es] for i in range(n)]; p+=n*es
        names=[d[p+i*16:p+(i+1)*16].split(b'\0')[0].decode() for i in range(n)]
        return list(zip(names,ents))
    tinfo=t+struct.unpack('<H',d[t+0x0E:t+0x10])[0]; pinfo=t+pal_info
    texs=[]
    for n,e in dic(tinfo,8):
        o,par=struct.unpack('<HH',e[:4]); fmt=(par>>10)&7; w=8<<((par>>4)&7); h=8<<((par>>7)&7); c0=(par>>13)&1
        base=(t+comp_off) if fmt==5 else (t+texdata_off)
        texs.append(dict(name=n,fmt=fmt,w=w,h=h,c0=c0,data=base+o*8,par=par))
    pals=[]
    for n,e in dic(pinfo,4):
        o=struct.unpack('<H',e[:2])[0]; pals.append(dict(name=n,off=t+pal_data+o*8))
    return d,t,texs,pals,(t+compidx_off)
if __name__=='__main__':
    import sys
    for f in sys.argv[1:]:
        d,t,texs,pals,ci=parse(f); print(f)
        for x in texs: print('  tex',x['name'],FMT[x['fmt']],x['w'],x['h'],'c0' if x['c0'] else '',hex(x['data']))
        for p in pals: print('  pal',p['name'],hex(p['off']))
