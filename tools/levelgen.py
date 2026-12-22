#!/usr/bin/env python3
"""Procedural level generator. Every level is checked by build/verify (a brute-force
bot using the game's exact physics) and repaired until it is provably beatable."""
import os, random, subprocess, sys, wave, json
H = 13
SPEED_PER_FRAME = 2844 / 16384.0
FPS = 59.8261
# internal ids -> editor object ids (see Levels/LevelFormat.h)
EMPTY,BLOCK,SPIKE,SPIKE_DN,PORT_N,PORT_F,ORB_Y,ORB_P,ORB_B,ORB_G = range(10)
EDITOR_ID = {BLOCK:1, SPIKE:3, SPIKE_DN:3, PORT_N:4, PORT_F:5, ORB_Y:8, ORB_B:9, ORB_G:10, ORB_P:11}
EDITOR_KEY = {1:'BLOCK',3:'SPIKE',4:'GRAV_BLUE',5:'GRAV_YELLOW',8:'ORB_YELLOW',9:'ORB_BLUE',10:'ORB_GREEN',11:'ORB_PINK',16:'END_LINE'}

# name, wav, difficulty face, theme colour (r,g,b 0-255), pool weights, gap range, flip zones
LEVELS = [
 dict(name="Sus",    cname="GenSus",    audio="AUDIO_SUS_CONFUSION",     wav="Audio/MainLevels/SusConfusion.wav",     diff=0, seed=11, gap=(9,13), flips=0, orbs=0.0,  pool=dict(s1=5,s2=3,b1=3,st=1)),
 dict(name="Brawl",  cname="GenBrawl",  audio="AUDIO_ELECTROBRAWL",      wav="Audio/MainLevels/Electrobrawl.wav",     diff=1, seed=22, gap=(8,12), flips=0, orbs=0.15, pool=dict(s1=3,s2=4,b1=3,bs=3,st=2,pl=2,orbrow=1)),
 dict(name="Over",   cname="GenOver",   audio="AUDIO_OVERWORLD",         wav="Audio/MainLevels/Overworld.wav",        diff=2, seed=33, gap=(7,10), flips=2, orbs=0.2,  pool=dict(s1=2,s2=3,s3=3,bs=3,st=2,pl=3,orbrow=2,pk=1)),
 dict(name="DD",     cname="GenDD",     audio="AUDIO_DELIGHTFUL_DANCE",  wav="Audio/MainLevels/DelightfulDance.wav",  diff=3, seed=44, gap=(6,9),  flips=3, orbs=0.25, pool=dict(s2=3,s3=4,bs=3,st=2,pl=3,orbrow=3,pk=2,pit=2)),
 dict(name="MTA",    cname="GenMTA",    audio="AUDIO_MTA",               wav="Audio/MainLevels/MTA.wav",              diff=4, seed=55, gap=(5,8),  flips=4, orbs=0.3,  pool=dict(s2=2,s3=4,bs=3,st=2,pl=3,orbrow=3,pk=3,pit=3)),
 dict(name="Shadow", cname="GenShadow", audio="AUDIO_THE_SHADOW_SIEGE",  wav="Audio/MainLevels/TheShadowSiege.wav",   diff=4, seed=66, gap=(5,8),  flips=5, orbs=0.3,  pool=dict(s3=4,bs=3,st=3,pl=3,orbrow=4,pk=3,pit=3)),
 dict(name="Blip",   cname="GenBlip",   audio="AUDIO_BLIP_STREAM",       wav="Audio/MainLevels/BlipStream.wav",       diff=5, seed=77, gap=(4,7),  flips=6, orbs=0.35, pool=dict(s3=4,bs=3,st=3,pl=3,orbrow=4,pk=4,pit=4)),
]

def wav_seconds(path):
    with wave.open(path) as w: return w.getnframes() / w.getframerate()

class Grid:
    def __init__(s, w): s.w=w; s.g=[[0]*H for _ in range(w)]
    def put(s,x,y,t,mirror=False):
        if mirror: y=H-1-y; t={SPIKE:SPIKE_DN,SPIKE_DN:SPIKE}.get(t,t)
        if 0<=x<s.w and 0<=y<H: s.g[x][y]=t

def pat(name, rnd):
    """returns (cells[(dx,dy,type)], width)"""
    if name=='s1': return [(0,0,SPIKE)],1
    if name=='s2': return [(0,0,SPIKE),(1,0,SPIKE)],2
    if name=='s3': return [(0,0,SPIKE),(1,0,SPIKE),(2,0,SPIKE)],3
    if name=='b1': return [(0,0,BLOCK)],1
    if name=='bs':   # block then spike(s)
        n=rnd.choice([1,1,2]); c=[(0,0,BLOCK)]+[(2+i,0,SPIKE) for i in range(n)]; return c,2+n
    if name=='st':   # staircase up
        c=[]
        for i in range(rnd.choice([2,3])):
            for k in range(i+1): c += [(i*2,k,BLOCK),(i*2+1,k,BLOCK)]
        w=len(c) and max(a for a,_,_ in c)+1
        return c,w
    if name=='pl':   # platform with a spike on top
        L=rnd.choice([5,6,7]); c=[(i,0,BLOCK) for i in range(L)]
        c.append((rnd.choice([2,3]),1,SPIKE)); return c,L
    if name=='orbrow': # long spike row crossed with a yellow orb
        n=rnd.choice([5,6,7]); c=[(i,0,SPIKE) for i in range(n)]
        c.append((n//2,2,ORB_Y)); return c,n
    if name=='pk':   # block island between spikes
        c=[(0,0,SPIKE),(1,0,SPIKE),(2,0,BLOCK),(3,0,BLOCK),(4,0,SPIKE),(5,0,SPIKE)]; return c,6
    if name=='pit':  # spike carpet with pink orb stepping stones
        n=7; c=[(i,0,SPIKE) for i in range(n)]
        c += [(2,1,BLOCK),(5,1,BLOCK)]; return c,n
    raise KeyError(name)

def build(cfg, seed_bump=0):
    secs = wav_seconds(cfg['wav'])
    frames = secs*FPS
    w = int(frames*SPEED_PER_FRAME) + 2
    rnd = random.Random(cfg['seed']*1000+seed_bump)
    G = Grid(w); x = 22
    names=list(cfg['pool']); wts=[cfg['pool'][n] for n in names]
    # schedule flip zones evenly
    zones = [int(w*(i+1)/(cfg['flips']+1)) for i in range(cfg['flips'])]
    zi = 0; regions=[]
    while x < w-24:
        if zi < len(zones) and x >= zones[zi]:
            L = rnd.randint(18,30)
            G.put(x,0,PORT_F); G.put(x,1,PORT_F); G.put(x,2,PORT_F)
            px = x+8; end = x+L
            while px < end-8:
                n = rnd.choices(names,wts)[0]
                if n in ('orbrow','pit'): n='s2'
                cells,pw = pat(n,rnd)
                for dx,dy,t in cells: G.put(px+dx,dy,t,mirror=True)
                regions.append((px,px+pw,'z'))
                px += pw + rnd.randint(*cfg['gap'])
            for k in (H-3,H-2,H-1): G.put(end,k,PORT_N)
            x = end + 8; zi += 1; continue
        n = rnd.choices(names,wts)[0]
        cells,pw = pat(n,rnd)
        for dx,dy,t in cells: G.put(x+dx,dy,t)
        regions.append((x,x+pw,'n'))
        x += pw + rnd.randint(*cfg['gap'])
    return G, regions

def tiles(G):
    """yield (editor_id, x, y, rot) for every non-empty cell"""
    for x,col in enumerate(G.g):
        for y,t in enumerate(col):
            if t: yield EDITOR_ID[t], x, y, (180 if t==SPIKE_DN else 0)

def write(G, path):
    # verifier format: u16 w, u16 endx, then w*H tile ids and w*H rotation classes (column major)
    d=bytearray(G.w*H); r=bytearray(G.w*H)
    for t,x,y,rot in tiles(G): d[x*H+y]=t; r[x*H+y]=rot//90
    with open(path,'wb') as f:
        f.write(bytes([G.w&255,G.w>>8,(G.w-6)&255,(G.w-6)>>8])); f.write(d); f.write(r)

def export_c(G, cfg, path):
    endx=G.w-6
    objs=sorted(list(tiles(G))+[(16,endx,4,90)], key=lambda o:(o[1],o[2]))
    L=['// Generated by tools/levelgen.py (same format as the 3Dash-DS Level Editor export)',
       f'// difficulty: {cfg["diff"]}','#include "LevelFormat.h"','',f'static const LevelObject {cfg["cname"]}_objects[] = {{']
    for t,x,y,rot in objs: L.append(f'    {{ {t} /* {EDITOR_KEY[t]} */, {x}, {y}, {rot} }},')
    L+= ['};','',f'const LevelData {cfg["cname"]} = {{',f'    .name = "{cfg["name"]}",',f'    .audioId = {cfg["audio"]},',
         f'    .bgColor16 = {THEMES[cfg["diff"]][0]:#06X},',f'    .groundColor16 = {THEMES[cfg["diff"]][1]:#06X},',
         f'    .endLineX = {endx},','    .bgTexture = "3Dash-DS/Graphics/SkyBox.png",','    .groundTexture = "3Dash-DS/Graphics/Ground.png",',
         f'    .objectCount = {len(objs)},',f'    .objects = {cfg["cname"]}_objects','};','']
    open(path,'w').write('\n'.join(L))

def rgb555(r,g,b): return r|(g<<5)|(b<<10)
THEMES=[(rgb555(2,6,12),rgb555(6,16,31)),(rgb555(3,10,3),rgb555(10,29,10)),(rgb555(11,11,2),rgb555(31,31,6)),
        (rgb555(11,3,3),rgb555(31,10,10)),(rgb555(11,3,11),rgb555(31,10,31)),(rgb555(8,1,1),rgb555(24,3,3))]

def verify(path):
    r = subprocess.run(['build/verify',path],capture_output=True,text=True)
    return r.stdout.strip()

def repair(G, failx):
    # remove hazards/blocks in a window around the failure (keep portals/orbs consistent)
    for x in range(max(0,failx-9), min(G.w,failx+3)):
        for y in range(H):
            if G.g[x][y] in (SPIKE,SPIKE_DN,BLOCK,ORB_Y,ORB_P,ORB_B,ORB_G): G.g[x][y]=0

def make_level(cfg, idx):
    path=f"build/level{idx}.bin"
    G,_=build(cfg)
    for attempt in range(60):
        write(G,path); res=verify(path)
        if res.startswith('OK'): return G,res,attempt
        failx=int(res.split()[1]); repair(G,failx)
    raise SystemExit(f"could not repair {cfg['name']}")

if __name__=='__main__':
    os.makedirs('build',exist_ok=True)
    for i,cfg in enumerate(LEVELS):
        G,res,att=make_level(cfg,i)
        hz=sum(1 for c in G.g for t in c if t in (SPIKE,SPIKE_DN))
        print(f"{cfg['name']:8s} w={G.w:4d} spikes={hz:4d} repairs={att} verify: {res}")
        export_c(G,cfg,f"Levels/{cfg['cname']}.c")
