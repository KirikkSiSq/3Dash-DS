#!/usr/bin/env python3
"""Checks the native DS textures (.ntft/.ntfp/.ntfi) against the PNGs: decodes them with the SAME C decoder the game uses."""
import subprocess, numpy as np
from PIL import Image
subprocess.run(['gcc','-O1','-w','-o','/tmp/textest','tools/textest.c','source/texdec.c'],check=True)
T=[('Graphics/GamePlay/Block',6,32,32,0,'Graphics/GamePlay/Pngs/Block.png'),('Graphics/GamePlay/BlockFill',6,32,32,0,'Graphics/GamePlay/Pngs/Blockfill.png'),
('Graphics/GamePlay/BlueGravPortal',5,32,32,0,'Graphics/GamePlay/Pngs/blueGrav.png'),('Graphics/GamePlay/YellowGravPortal',5,32,32,0,'Graphics/GamePlay/Pngs/YellowGrav.png'),
('Graphics/GamePlay/PracticeCheckPnt',3,16,16,1,'Graphics/GamePlay/Pngs/PracticeCheckPoint.png'),('Graphics/Menu/Arrow',6,16,16,0,'Graphics/Menu/Pngs/Arrow.png'),
('Graphics/Menu/Logo',1,256,192,0,'Graphics/Menu/Pngs/Logo.png'),('Graphics/Shared/Ground',5,256,192,0,'Graphics/Shared/Png/Ground.png'),
('Graphics/Shared/SkyBox',2,256,192,0,'Graphics/Shared/Png/SkyBox.png'),('Graphics/Shared/SkyBox2',5,256,192,0,'Graphics/Shared/Png/SkyBox2.png')]
for b,f,w,h,c0,png in T:
    subprocess.run(['/tmp/textest',b,str(f),str(w),str(h),str(c0),'/tmp/o.rgba'],check=True)
    a=np.frombuffer(open('/tmp/o.rgba','rb').read(),np.uint8).reshape(h,w,4).astype(int); r=np.array(Image.open(png).convert('RGBA')).astype(int)
    m=(a[...,3]>0)&(r[...,3]>0); d=np.abs(a[...,:3]-r[...,:3]).max(axis=2)[m]
    print(f'{b.split("/")[-1]:20s} max colour diff {d.max():3d}  (<=36 = only RGB555 rounding)')
