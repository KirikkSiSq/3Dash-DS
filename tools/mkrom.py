#!/usr/bin/env python3
"""Packs arm9.bin + arm7.bin + the repo tree (NitroFS, same folder structure) into a Nintendo DS ROM (.nds).
Excluded from NitroFS: Png/, Pngs/ (see .gitignore), sources, tools, build, Levels, *.c *.h *.md *.py, banner.bin..."""
import struct, sys, os
def crc16(data, init=0xFFFF):
    crc=init
    for b in data:
        crc^=b
        for _ in range(8): crc=(crc>>1)^0xA001 if crc&1 else crc>>1
    return crc
def al(n,a=512): return (n+a-1)//a*a
arm9=open('build/arm9.bin','rb').read(); arm7=open('build/arm7.bin','rb').read()
SKIP_DIRS={'Png','Pngs','.git','build','source','tools','Levels','__pycache__','.github'}
SKIP_EXT={'.c','.h','.md','.py','.s','.ld','.sh','.nds','.zip','.html','.txt_'}
SKIP_FILES={'.gitignore','Makefile','banner.bin','SongsIds.txt','LICENSE'}
def walk(path):
    d=[];f=[]
    for n in sorted(os.listdir(path), key=lambda x:x.lower()):
        p=os.path.join(path,n)
        if os.path.isdir(p):
            if n not in SKIP_DIRS: d.append(n)
        elif n not in SKIP_FILES and os.path.splitext(n)[1].lower() not in SKIP_EXT: f.append(n)
    return d,f
dirs=[('',None,0xF000)]   # (path, parent id, id)
files=[]                  # (dir id, name, fullpath) in FAT order
def scan(path,did):
    ds,fs=walk(path or '.')
    entry=[]
    for n in fs: files.append((did,n,os.path.join(path,n) if path else n))
    for n in ds:
        nid=0xF000+len(dirs); dirs.append((os.path.join(path,n) if path else n,did,nid)); scan(dirs[-1][0],nid)
# file ids must be contiguous per directory in directory order, so number after scanning each dir
tree={}
def build(path,did):
    ds,fs=walk(path or '.')
    tree[did]={'path':path,'dirs':[],'files':[]}
    for n in fs: tree[did]['files'].append(n)
    for n in ds:
        nid=0xF000+len(dirs); dirs.append((n,did,nid)); tree[did]['dirs'].append((n,nid))
        build(os.path.join(path,n) if path else n,nid)
build('',0xF000)
order=sorted(tree)               # dir ids ascending = main table order
fid=0; first={}; fileid={}; fullp=[]
for did in order:
    first[did]=fid
    for n in tree[did]['files']:
        fileid[(did,n)]=fid; fullp.append(os.path.join(tree[did]['path'],n) if tree[did]['path'] else n); fid+=1
nfiles=fid
ndirs=len(order)
subs=[]; offs=[]
main_size=8*ndirs; pos=main_size
for did in order:
    offs.append(pos); t=bytearray()
    for n in tree[did]['files']: t+=bytes([len(n)])+n.encode('ascii','replace')
    for n,nid in tree[did]['dirs']: t+=bytes([0x80|len(n)])+n.encode('ascii','replace')+struct.pack('<H',nid)
    t+=b'\0'; subs.append(bytes(t)); pos+=len(t)
fnt_data=bytearray()
parent={d:p for _,p,d in dirs}
for i,did in enumerate(order):
    fnt_data+=struct.pack('<IHH',offs[i],first[did],ndirs if did==0xF000 else parent[did])
for t in subs: fnt_data+=t
fnt_data=bytes(fnt_data)
# --- layout
HDR=0x4000
a9=HDR; a7=al(a9+len(arm9)); fnt=al(a7+len(arm7))
fat=al(fnt+len(fnt_data)); fat_len=8*nfiles
banner=al(fat+fat_len); data_off=al(banner+0x840)
fat_data=bytearray(); cur=data_off
for p in fullp:
    sz=os.path.getsize(p); fat_data+=struct.pack('<2I',cur,cur+sz); cur=al(cur+sz)
total=al(cur,0x1000)
# --- banner (the repo's own banner.bin)
ban=bytearray(open('banner.bin','rb').read()); assert len(ban)==0x840, 'banner.bin must be 2112 bytes'
struct.pack_into('<H',ban,2,crc16(ban[0x20:0x840]))
# --- header
h=bytearray(0x4000)
h[0:12]=b'3DASH DS\0\0\0\0'; h[12:16]=b'A3DE'; h[16:18]=b'01'
cap=0
while (131072<<cap)<total: cap+=1
h[0x14]=cap  # device capacity: 128KB<<cap
struct.pack_into('<8I',h,0x20,a9,0x02000000,0x02000000,len(arm9),a7,0x02380000,0x02380000,len(arm7))
struct.pack_into('<4I',h,0x40,fnt,len(fnt_data),fat,len(fat_data))
struct.pack_into('<II',h,0x60,0x00586000,0x001808F8)
struct.pack_into('<I',h,0x68,banner)
struct.pack_into('<H',h,0x6E,0x0D7E)
struct.pack_into('<II',h,0x80,total,HDR)
h[0xC0:0xC0+156]=open('tools/logo.bin','rb').read()
struct.pack_into('<H',h,0x15C,crc16(h[0xC0:0xC0+156]))
struct.pack_into('<H',h,0x15E,crc16(h[0:0x15E]))
h=h
rom=open(sys.argv[1],'wb'); rom.truncate(total)
def put(off,b): rom.seek(off); rom.write(b)
put(0,h); put(a9,arm9); put(a7,arm7); put(fnt,fnt_data); put(fat,bytes(fat_data)); put(banner,ban)
for i,p in enumerate(fullp):
    o=struct.unpack_from('<I',fat_data,8*i)[0]
    with open(p,'rb') as fh:
        rom.seek(o)
        while True:
            c=fh.read(1<<20)
            if not c: break
            rom.write(c)
rom.close()
print(f'ROM {total/1048576:.1f} MB  arm9={len(arm9)} arm7={len(arm7)}  {nfiles} files in {ndirs} dirs')
