"""Letter the cover. lettering.py picture.png out.png TIP

TIP is how far across the picture the sword ends, from 0 to 1."""
import os,sys,numpy as np
from PIL import Image,ImageDraw,ImageFont
from scipy.ndimage import gaussian_filter,distance_transform_edt,map_coordinates
im=np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(np.float32)/255; H,W,_=im.shape; px=H/1536
SS=2
def mask(s,font,size,track=0):
    f=ImageFont.truetype(font,int(size*SS)); adv=[f.getlength(c) for c in s]
    w=int(sum(adv)+track*SS*(len(s)-1)+size*SS*.5); h=int(size*SS*1.9); m=Image.new('L',(w,h)); d=ImageDraw.Draw(m); x=size*SS*.2
    for c,a in zip(s,adv): d.text((x,size*SS*.25),c,font=f,fill=255); x+=a+track*SS
    a=np.asarray(m).astype(np.float32)/255; ys=np.where(a.max(1)>.5)[0]; xs=np.where(a.max(0)>.5)[0]; return a[ys[0]:ys[-1]+1,xs[0]:xs[-1]+1]
def place(shape,a,cx,top,w,stretch,bow=0):
    """Scale to width w, stretch upward growth, and let the ends of the word hang lower than its middle."""
    h0,w0=a.shape; s=w/w0; h=h0*s*stretch; out=np.zeros(shape,np.float32)
    y0=int(top)-2; y1=min(H,int(top+h*(1+bow))+4); x0=int(cx-w/2)-2; x1=int(cx+w/2)+3
    yy,xx=np.mgrid[y0:y1,max(x0,0):min(x1,W)].astype(np.float32)
    k=1+bow*np.abs((xx-cx)/(w/2))**1.9
    acc=0
    for oy in(-.25,.25):
        for ox in(-.25,.25): acc=acc+map_coordinates(a,[(yy+oy-top)/(h*k)*h0,(xx+ox-cx+w/2)/s],order=1,mode='constant')
    out[y0:y1,max(x0,0):min(x1,W)]=acc/4; return out,h*(1+bow)
HERE=os.path.dirname(os.path.abspath(__file__)); CD=HERE+'/CinzelDecorative-Black.ttf'
a=mask('Ghost Ship',CD,300*px,-2*px)
m,h=place((H,W),a,W/2,.030*H,.935*W,1.16,.20)
yy,xx=np.mgrid[0:H,0:W].astype(np.float32); ty=np.clip((yy-.030*H)/h,0,1)
inside=distance_transform_edt(m>.5); outd=distance_transform_edt(m<=.5)
# shadow that seats the word in the night
sh=gaussian_filter(np.clip(1-outd/(7*px),0,1),5*px); im=im*(1-.62*np.clip(sh*1.3,0,1)[...,None])
halo=gaussian_filter(m,17*px); im=im+np.array([.02,.16,.17])*halo[...,None]*.9*(1-m[...,None])
# a worn gold edge, then the body: moon-white above, sea-green below, lit from the upper right
rim=np.clip(1.5-(outd/(2.1*px)),0,1)*(1-m)
bev=np.minimum(inside/(5.2*px),1)**.8; gy,gx=np.gradient(gaussian_filter(bev,1.1*px)); nrm=(gx*.62-gy*.78)*px*-1
lit=np.clip(nrm*7.0,-1,1)
stops=np.array([[.97,.985,.955],[.90,.975,.94],[.50,.87,.80],[.12,.60,.57],[.03,.33,.36]]); at=np.array([0,.34,.56,.80,1])
body=np.stack([np.interp(ty,at,stops[:,i]) for i in range(3)],-1)
r=np.random.default_rng(2); wear=sum(gaussian_filter(r.standard_normal((H,W)).astype(np.float32),(s*px*.9,s*px*1.3))*s*px for s in(1.5,5,14)); wear/=wear.std()
body=body*(1+.020*wear[...,None])
body=np.where(lit[...,None]>0,body+(1-body)*lit[...,None]*.45,body*(1+lit[...,None]*.40))
gold=np.array([.80,.58,.26])*(.72+.55*np.clip(1-ty,0,1))[...,None]*(1+.10*wear[...,None])
im=im*(1-rim[...,None])+gold*rim[...,None]; im=im*(1-m[...,None])+body*m[...,None]
# the blade points to the gap in the motto
tip=float(sys.argv[3])*W; gap=25*px
for s,side in(('EIGHT DECKS',-1),('ONE STOLEN BLADE',1)):
    b=mask(s,HERE+'/IMFellDWPicaSC.ttf',26.5*px,4.2*px); wd=b.shape[1]/SS; t,_=place((H,W),b,tip+side*(gap+wd/2),.9605*H,wd,1)
    g=gaussian_filter(t,5*px)*2.0; im=im*(1-np.clip(g,0,.66)[...,None]); im=im*(1-t[...,None])+np.array([.90,.95,.90])*t[...,None]
Image.fromarray((np.clip(im,0,1)*255+.5).astype(np.uint8)).save(sys.argv[2])
