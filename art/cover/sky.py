"""Volumetric cloud sea around the ship. sky.py render.exr out.npz [scale]"""
import sys,numpy as np
from scipy.ndimage import map_coordinates,zoom,gaussian_filter
from exr import load
import time
t0=time.time()
a,z=load(sys.argv[1],True); H,W=z.shape
sc=float(sys.argv[3]) if len(sys.argv)>3 else 1
h,w=int(H*sc),int(W*sc)
rng=np.random.default_rng(12)
# ---- a periodic block of billowy noise
N=160
def lattice(k,seed):
    g=np.random.default_rng(seed).random((k,k,k)).astype(np.float32); g=np.pad(g,2,mode='wrap')
    c=(np.arange(N)+.5)/N*k-.5+2; C=np.meshgrid(c,c,c,indexing='ij'); return map_coordinates(g,C,order=3,mode='nearest').astype(np.float32)
base=np.zeros((N,)*3,np.float32); amp=0
for i,k in enumerate((5,10,20,40,80)):
    v=lattice(k,50+i); v=(v-v.min())/(v.max()-v.min()); b=1-np.abs(2*v-1); A=.50**i; base+=A*(.55*b+.45*v); amp+=A
base/=amp; base=(base-base.mean())/base.std()
pad=np.pad(base,1,mode='wrap')
def noise3(x,y,zz,per):
    f=N/per; return map_coordinates(pad,[np.mod(x*f,N)+1,np.mod(y*f,N)+1,np.mod(zz*f,N)+1],order=1,mode='nearest',prefilter=False)
# ---- camera, as in ship.py
co=np.array([3.9,-55,-7.0]); aim=np.array([.10,-8,13.1]); F=aim-co; F/=np.linalg.norm(F); R=np.cross(F,[0,0,1]); R/=np.linalg.norm(R); Uu=np.cross(R,F)
th=18/40.5; ys=(1-(np.arange(h)+.5)/h*2)*th; xs=((np.arange(w)+.5)/w*2-1)*th*w/h
X,Y=np.meshgrid(xs,ys); D=F+X[...,None]*R+Y[...,None]*Uu      # depth along F equals the parameter
L=np.array([.25,1,.42]); L/=np.linalg.norm(L)                    # toward the moon
def top(x,y):
    """Cloud-top height: a trough in front, hills to the sides, banks behind."""
    side=np.clip((np.abs(x-.5)-7)/13,0,1.5)**1.15; front=1/(1+np.exp((y+19)/1.8))
    far=np.clip(y+4,0,None)
    return -3.2-5.9*front+5.6*side*(1-.55*front)+.150*far
def dens(x,y,zz,detail=True,lod=1.):
    t=top(x,y)
    n=noise3(x,y*.8,zz*1.25,46)
    d=(t-zz)/3.1+n*.80*np.clip(1+(y+20)/90,.8,2.2)
    if detail: d=d+.36*noise3(x+9,y,zz,13)+.15*lod*noise3(x,y+5,zz,5.6)
    return np.clip(d*1.5-.35,0,1)
steps=np.concatenate([np.linspace(8,62,150,endpoint=False),62+(np.linspace(0,1,70)**1.5)*200])
K=len(steps); col=np.zeros((h,w,3),np.float32); T=np.ones((h,w),np.float32)
KEEP=3; NS=(K+KEEP-1)//KEEP; slC=np.zeros((NS+1,h,w,3),np.float16); slT=np.ones((NS+1,h,w),np.float16)
moon=np.array([.58,.92,.94])*.88; amb=np.array([.0045,.0235,.045]); skyl=np.array([.02,.085,.11])
blade=[np.array([0,-22.6+4.3*q,9.7-16.3*q]) for q in(.1,.4,.7,1.0)]
jit=.25+.5*rng.random((h,w))
for k,s in enumerate(steps):
    ds=(steps[k+1]-s) if k+1<K else 8
    P=co+D*(s+jit*ds)[...,None]; x,y,zz=P[...,0],P[...,1],P[...,2]
    act=(zz<top(x,y)+6+np.clip(y,0,60)*.1)&(T>.01)
    if act.any():
        xa,ya,za=x[act],y[act],zz[act]; d=dens(xa,ya,za,True,np.clip(1.35-s/62,0,1)); m=d>.004
        if m.any():
            xs_,ys_,zs_,dm=xa[m],ya[m],za[m],d[m]
            od=np.zeros_like(dm)
            for q,l in((1.2,1.6),(3.4,2.8),(7.5,5.),(15,9)): od+=dens(xs_+L[0]*q,ys_+L[1]*q,zs_+L[2]*q,q<5)*l
            beer=np.exp(-od*.72)*.88+np.exp(-od*.12)*.12; powd=1-np.exp(-dm*5.)
            Dn=D[act][m]; Dn=Dn/np.linalg.norm(Dn,axis=1,keepdims=True); ct=Dn@L; g=.55; ph=.45+1.25*(1-g*g)/(1+g*g-2*g*ct)**1.5*.25
            hgt=np.clip((zs_-top(xs_,ys_)+7)/9,0,1)
            c=moon*(beer*ph*(.35+.65*powd))[:,None]+amb*(.30+.9*hgt)[:,None]+skyl*(.35*hgt**2)[:,None]
            r=np.zeros_like(dm)
            for b in blade: r+=1/(1.5+((xs_-b[0])**2+(ys_-b[1]+2)**2+(zs_-b[2])**2)/9)
            c=c+np.array([1.0,.045,.030])*(r*.36)[:,None]
            fog=np.exp(-max(s-70,0)/150); c=c*fog+np.array([.022,.080,.115])*(1-fog)
            al=1-np.exp(-dm*ds*.80)
            A=np.zeros((h,w),np.float32); A[act]=np.where(m,0,0); idx=np.argwhere(act)[m]; 
            Ti=T[idx[:,0],idx[:,1]]; col[idx[:,0],idx[:,1]]+=(Ti*al)[:,None]*c; T[idx[:,0],idx[:,1]]=Ti*(1-al)
    slC[k//KEEP+1]=col; slT[k//KEEP+1]=T
np.savez(sys.argv[2],C=slC,T=slT,s=np.append(steps[::KEEP],999.)); print('clouds',h,w,'%.0fs'%(time.time()-t0))
