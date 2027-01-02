"""Put sky, moon, clouds, ship and glow together. comp.py render.exr clouds.npz out.png"""
import sys,numpy as np
from scipy.ndimage import gaussian_filter,zoom,map_coordinates
from PIL import Image
from exr import load
a,z=load(sys.argv[1],True); H,W=z.shape; q=np.load(sys.argv[2]); C,T,S=q['C'].astype(np.float32),q['T'].astype(np.float32),q['s']
K,h,w=T.shape
for k in range(K):
    T[k]=gaussian_filter(T[k],.9)
    for c_ in range(3): C[k,...,c_]=gaussian_filter(C[k,...,c_],.9)
yy,xx=np.mgrid[0:H,0:W].astype(np.float32); u=xx/W; v=yy/H; px=H/1536
def up(im): return np.stack([map_coordinates(im[...,i],[(yy+.5)*h/H-.5,(xx+.5)*w/W-.5],order=1,mode='nearest') for i in range(im.shape[2])],-1)
def fbm(sx,sy,seed,oct=6,warp=0):
    r=np.random.default_rng(seed); o=np.zeros((H,W),np.float32); A=0
    for i in range(oct):
        k=2**i; g=r.random((int(sy*k)+4,int(sx*k)+4)).astype(np.float32); o+=map_coordinates(g,[v*sy*k+1,u*sx*k+1],order=3,mode='reflect')*.5**i; A+=.5**i
    return o/A
# ---- night
g=np.clip(v/.78,0,1)[...,None]
sky=np.array([.0016,.0030,.0105])*(1-g)**1.2+np.array([.006,.034,.056])*g**1.7
n=fbm(3,4,4); sky=sky*(.72+.7*n[...,None])
r=np.random.default_rng(5); st=np.zeros((H,W),np.float32)
for _ in range(520):
    x,y=r.integers(2,W-2),int(r.random()**1.25*H*.62); st[y,x]+=r.random()**9*16+.16
st=gaussian_filter(st,.62*px)*2.3*px**2+gaussian_filter(st,2.4*px)*1.0*px**2
# ---- moon
mx,my,mr=.462*W,.345*H,.318*W
dx,dy=(xx-mx)/mr,(yy-my)/mr; d=np.sqrt(dx*dx+dy*dy); disc=np.clip((1-d)*mr/1.5,0,1)
mare=np.clip((fbm(7,10,21,7)-.47)*4.2,0,1); fine=fbm(26,39,22,5)
alb=(1.04-.52*mare)*(.86+.28*fine)
for i in range(70):
    a0=r.random()*6.283; ra=np.sqrt(r.random())*.95; cr=.010+.055*r.random()**3.2; cx,cy=ra*np.cos(a0),ra*np.sin(a0)
    e=np.sqrt(((dx-cx)/np.sqrt(max(1-ra*ra*.8,.2)))**2*.9+(dy-cy)**2)/cr
    alb+= .055*np.exp(-((e-1)/.22)**2)-.065*np.exp(-(e/.8)**4)
limb=np.sqrt(np.clip(1-d*d,0,1))**.28
moon=np.array([.74,.90,.88])*(alb*limb)[...,None]*1.22
halo=np.exp(-np.clip(d-1,0,9)*2.5)*.34+np.exp(-np.clip(d-1,0,9)*9)*.30
cirrus=np.clip((fbm(2.2,13,31,6)-.50)*3.6,0,1)*np.clip(1.25-np.abs(v-.36)*2.2,0,1)
bg=sky+st[...,None]*np.array([.75,.9,1])*(1-disc[...,None])
bg=bg*(1-disc[...,None])+moon*disc[...,None]+np.array([.09,.30,.37])*halo[...,None]*.50*(1-disc[...,None])
ci=(cirrus*.45)[...,None]; bg=bg*(1-ci)+ci*(np.array([.010,.036,.052])+np.array([.17,.33,.35])*(halo*(1-disc)+disc*.55)[...,None])
# ---- clouds behind, ship, clouds in front, by depth
sh=a[...,:3].copy(); al=np.clip(a[...,3:],0,1)
zz=np.where(al[...,0]>.02,np.where(z>1e8,np.nan,z),np.nan)
# edge pixels without a depth borrow the nearest one
from scipy.ndimage import distance_transform_edt
bad=np.isnan(zz); idx=distance_transform_edt(bad,return_distances=False,return_indices=True); zf=zz[idx[0],idx[1]]
fi=np.clip(np.interp(zf,S,np.arange(K)),0,K-1.001); i0=fi.astype(int); f=(fi-i0)[...,None]
sy=(yy+.5)*h/H-.5; sx=(xx+.5)*w/W-.5
def sample(V,k): return map_coordinates(V,[k,sy,sx],order=1,mode='nearest')
Cf=np.stack([sample(C[...,c],fi) for c in range(3)],-1); Tf=sample(T,fi)[...,None]
Ce=up(C[-1]); Te=up(T[-1][...,None])
aer=1-np.exp(-np.clip(zf-34,0,60)/95)[...,None]
shp=sh*(1-aer)+np.array([.016,.070,.090])*aer*al
behind=Ce+Te*bg
im=(Cf+Tf*(shp+(1-al)*0))+(1-al)*0
im=np.where(al>.001,(Cf*al+Tf*shp)+behind*(1-al),behind)
# ---- light that leaks: bloom from the blade, eyes, lamps, spark and moon
def bloom(src,ss): return sum(k*gaussian_filter(src,(s*px,s*px,0)) for s,k in ss)
hot=np.clip(sh*al*Tf-.55,0,None); red=hot*(hot[...,0:1]>hot[...,2:3]*1.25)
im=im+bloom(red,((2.2,.16),(9,.13),(34,.22),(130,.34)))
im=im+bloom(np.clip(behind-.52,0,None)*(1-al),((14,.16),(60,.22)))
# the spark: a hot point, a few streaks and falling embers
sx_,sy_=float(sys.argv[4])*W,float(sys.argv[5])*H; r=np.random.default_rng(3); sp=np.zeros((H,W),np.float32)
def streak(x,y,an,l0,l1,wd,pw):
    n=int((l1-l0)*3)+2
    for i in range(n):
        q_=i/(n-1); l=l0+(l1-l0)*q_; X=x+np.cos(an)*l; Y=y+np.sin(an)*l+ (l/(34*px))**2*3.5*px; yi,xi=int(Y),int(X)
        if 1<yi<H-2 and 1<xi<W-2: sp[yi,xi]+=pw*(1-q_)**.8
for i in range(46):
    an=r.random()*6.283; l=(6+34*r.random()**2.2)*px; streak(sx_,sy_,an,l*.25,l,1,(.35+.9*r.random())*px)
for i in range(26):
    X=sx_+r.normal(0,26)*px; Y=sy_+(r.random()**1.4*95-12)*px; yi,xi=int(Y),int(X)
    if 1<yi<H-2 and 1<xi<W-2: sp[yi,xi]+=(1.2+3*r.random())*px**2
core=np.exp(-((xx-sx_)**2+(yy-sy_)**2)/(2*(4.2*px)**2))
sp=gaussian_filter(sp,.8*px)*1.5
fl=np.maximum(sp,0)[...,None]*np.array([1.9,1.05,.40])+core[...,None]*np.array([3.2,2.3,1.2])
rad=np.sqrt((xx-sx_)**2+(yy-sy_)**2)/px
im=im+fl+np.array([1.0,.44,.13])*(.52*np.exp(-rad/15)+.20*np.exp(-rad/48))[...,None]
vg=1-.40*np.clip(((u-.5)/.72)**2+((v-.52)/.78)**2-.28,0,1)**1.2
deep=np.clip((v-.80)/.20,0,1)**1.3; im=im*(1-deep[...,None]*np.array([.62,.55,.48])*(1-np.clip(red.max(-1)*3,0,1))[...,None])
im=np.clip(im*vg[...,None],0,None)
np.save(sys.argv[3].replace('.png','.npy'),im.astype(np.float16))
grain=np.random.default_rng(9).standard_normal((H,W)).astype(np.float32); grain=gaussian_filter(grain,.7*px); grain/=grain.std()
def tone(x):
    """Filmic curve, half per channel (so heat drifts red to gold) and half on the peak (so colour holds)."""
    f=lambda v: (v*(2.51*v+.03))/(v*(2.43*v+.59)+.14)
    x=np.maximum(x,0)*.80; l=x.max(-1,keepdims=True); hue=x/np.maximum(l,1e-6)*f(l); y=.45*f(x)+.55*hue
    return np.clip(y,0,1)**(1/2.2)
out=tone(im); out=np.clip(out+grain[...,None]*.010*(1.15-out),0,1)
Image.fromarray((out*255+.5).astype(np.uint8)).save(sys.argv[3])
