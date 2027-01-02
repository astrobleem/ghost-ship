"""Read a Blender EXR. exr.py in.exr out.png gives a quick look at one."""
import sys,numpy as np,OpenEXR
from PIL import Image
def load(p,depth=False):
    f=OpenEXR.File(p); out={}
    for part in f.parts:
        for k,c in part.channels.items(): out[k]=c.pixels
    a=z=None
    for k,c in out.items():
        if 'Combined' in k:
            if c.ndim==3: a=c
        if 'Depth' in k or k.endswith('.Z'): z=c if c.ndim==2 else c[...,0]
    if a is None:
        g=lambda ch:[c for k,c in out.items() if k.endswith('Combined.'+ch)][0]
        a=np.dstack([g(ch) for ch in 'RGBA'])
    a=a.astype(np.float32)
    return (a,z.astype(np.float32)) if depth else a
if __name__=='__main__':
    a=load(sys.argv[1]); bg=np.array([.02,.035,.07]); rgb=a[...,:3]+bg*(1-a[...,3:])
    rgb=rgb/(1+rgb*.35); rgb=np.clip(rgb,0,1)**(1/2.2); Image.fromarray((rgb*255).astype(np.uint8)).save(sys.argv[2])
