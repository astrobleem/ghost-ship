"""Model and render the Ghost Ship, bow on, as a layered EXR with depth.

    python3 ship.py WIDTH HEIGHT SAMPLES /full/path/out.exr

Needs Blender as a Python module (pip install bpy). One unit is about a metre
and the bow points along -Y, at the camera. render.sh runs the whole job."""
import bpy,bmesh,os,sys,math,random
import numpy as np
from mathutils import Vector,noise
W,H,SPP,OUT=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
random.seed(3)
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
def link(o): S.collection.objects.link(o); return o

# ---------- mesh helpers ----------
def mesh(name,v,f,mat,uv=None,smooth=True):
    m=bpy.data.meshes.new(name); m.from_pydata([tuple(p) for p in v],[],f); 
    if uv is not None:
        l=m.uv_layers.new(name='UVMap')
        for poly in m.polygons:
            for li in poly.loop_indices: l.data[li].uv=uv[m.loops[li].vertex_index]
    for p in m.polygons: p.use_smooth=smooth
    m.materials.append(mat); m.update()
    return link(bpy.data.objects.new(name,m))
def grid(name,P,mat,uv=None,smooth=True,close=False):
    n,k=len(P),len(P[0]); v=[p for r in P for p in r]; f=[]
    for i in range(n-1):
        for j in range(k-1 if not close else k):
            a,b=i*k+j,i*k+(j+1)%k; f.append((a,b,b+k,a+k))
    u=None
    if uv: u=[q for r in uv for q in r]
    return mesh(name,v,f,mat,u,smooth)
def tube(name,pts,r,mat,n=8,closed=False,caps=True):
    pts=[Vector(p) for p in pts]; m=len(pts); rs=r if hasattr(r,'__len__') else [r]*m
    rows=[]; up=Vector((0,0,1)); prev=None
    for i,p in enumerate(pts):
        a=pts[(i-1)%m] if closed or i>0 else p; b=pts[(i+1)%m] if closed or i<m-1 else p
        t=(b-a).normalized()
        if prev is None:
            s=t.cross(up)
            if s.length<1e-3: s=t.cross(Vector((1,0,0)))
        else: s=prev-t*prev.dot(t)
        s.normalize(); prev=s; q=t.cross(s)
        rows.append([p+(s*math.cos(2*math.pi*j/n)+q*math.sin(2*math.pi*j/n))*rs[i] for j in range(n)])
    if closed: rows.append(rows[0])
    L=[0]
    for i in range(1,len(rows)): L.append(L[-1]+(rows[i][0]-rows[i-1][0]).length)
    uv=[[(L[i]*.1,j/n) for j in range(n)] for i in range(len(rows))]
    o=grid(name,rows,mat,uv,True,True)
    if caps and not closed:
        bm=bmesh.new(); bm.from_mesh(o.data); bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary]); bm.to_mesh(o.data); bm.free()
    return o
def box(name,c,sz,mat,rot=(0,0,0)):
    v=[(x*sz[0]/2,y*sz[1]/2,z*sz[2]/2) for x in(-1,1) for y in(-1,1) for z in(-1,1)]
    f=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]
    o=mesh(name,v,f,mat,[(p[1]*.2,p[2]*.2) for p in v],False); o.location=c; o.rotation_euler=rot
    b=o.modifiers.new('b','BEVEL'); b.width=min(sz)*.12; b.segments=2
    return o

# ---------- materials ----------
def mat(name): 
    m=bpy.data.materials.new(name); m.use_nodes=True; return m,m.node_tree.nodes,m.node_tree.links
def wood(name,dark,light,planks=(3.2,34),rough=.55,spec=.35):
    m,n,l=mat(name); b=n['Principled BSDF']
    uv=n.new('ShaderNodeTexCoord'); br=n.new('ShaderNodeTexBrick'); mp=n.new('ShaderNodeMapping')
    mp.inputs['Scale'].default_value=(planks[0],planks[1],1); l.new(uv.outputs['UV'],mp.inputs[0]); l.new(mp.outputs[0],br.inputs[0])
    br.inputs['Color1'].default_value=(*dark,1); br.inputs['Color2'].default_value=(*light,1); br.inputs['Mortar'].default_value=(0.002,0.002,0.003,1)
    br.inputs['Scale'].default_value=1; br.inputs['Mortar Size'].default_value=.055; br.inputs['Mortar Smooth'].default_value=.3; br.inputs['Brick Width'].default_value=1; br.inputs['Row Height'].default_value=1
    ns=n.new('ShaderNodeTexNoise'); m2=n.new('ShaderNodeMapping'); m2.inputs['Scale'].default_value=(6,150,1); l.new(uv.outputs['UV'],m2.inputs[0]); l.new(m2.outputs[0],ns.inputs['Vector']); ns.inputs['Detail'].default_value=8
    mx=n.new('ShaderNodeMixRGB'); mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=.8; l.new(br.outputs['Color'],mx.inputs[1]); l.new(ns.outputs[0],mx.inputs[2])
    g=n.new('ShaderNodeGamma'); g.inputs[1].default_value=.8; l.new(mx.outputs[0],g.inputs[0]); l.new(g.outputs[0],b.inputs['Base Color'])
    bp=n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=.55; bp.inputs['Distance'].default_value=.12
    ad=n.new('ShaderNodeMath'); ad.operation='MULTIPLY_ADD'; iv=n.new('ShaderNodeMath'); iv.operation='SUBTRACT'; iv.inputs[0].default_value=1; l.new(br.outputs['Fac'],iv.inputs[1])
    ad.inputs[1].default_value=.35; l.new(ns.outputs[0],ad.inputs[0]); l.new(iv.outputs[0],ad.inputs[2]); l.new(ad.outputs[0],bp.inputs['Height']); l.new(bp.outputs[0],b.inputs['Normal'])
    b.inputs['Roughness'].default_value=rough; b.inputs['Specular IOR Level'].default_value=spec
    return m
def plain(name,c,rough=.5,metal=0,em=None,es=0):
    m,n,l=mat(name); b=n['Principled BSDF']; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    if em: b.inputs['Emission Color'].default_value=(*em,1); b.inputs['Emission Strength'].default_value=es
    return m
HULL=wood('hull',(.011,.014,.019),(.042,.043,.050),(3.2,34),.42,.5)
TRIM=plain('gold',(.50,.33,.11),.38,.85)
def sparmat():
    m,n,l=mat('spar'); b=n['Principled BSDF']; uv=n.new('ShaderNodeTexCoord'); mp=n.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(2,26,1); ns=n.new('ShaderNodeTexNoise'); ns.inputs['Detail'].default_value=7
    l.new(uv.outputs['UV'],mp.inputs[0]); l.new(mp.outputs[0],ns.inputs['Vector']); rp=n.new('ShaderNodeValToRGB'); rp.color_ramp.elements[0].color=(.018,.014,.012,1); rp.color_ramp.elements[1].color=(.13,.092,.062,1); rp.color_ramp.elements[0].position=.32; rp.color_ramp.elements[1].position=.72
    l.new(ns.outputs[0],rp.inputs[0]); l.new(rp.outputs[0],b.inputs['Base Color']); bp=n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=.4; l.new(ns.outputs[0],bp.inputs['Height']); l.new(bp.outputs[0],b.inputs['Normal']); b.inputs['Roughness'].default_value=.58; return m
SPAR=sparmat()
def ramp(name,stops,axis=0):
    """Emission that follows one UV axis. stops: (position, colour, strength)"""
    m,n,l=mat(name); b=n['Principled BSDF']; b.inputs['Base Color'].default_value=(.01,.006,.006,1); b.inputs['Roughness'].default_value=.25; b.inputs['Metallic'].default_value=.6
    uv=n.new('ShaderNodeTexCoord'); sp=n.new('ShaderNodeSeparateXYZ'); l.new(uv.outputs['UV'],sp.inputs[0]); rp=n.new('ShaderNodeValToRGB'); e=rp.color_ramp.elements
    while len(e)<len(stops): e.new(.5)
    for x,(p,c,k) in zip(e,stops): x.position=p; x.color=tuple(v*k for v in c)+(1,)
    l.new(sp.outputs[axis],rp.inputs[0]); l.new(rp.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=1; return m
ROPE=plain('rope',(.05,.045,.04),.9)
IRON=plain('iron',(.085,.095,.115),.42,.9)
GLOW=plain('window',(0,0,0),.5,0,(1,.50,.14),3.2)
EYE=ramp('eye',[(0,(1,.50,.14),5),(.45,(1,.16,.03),3.4),(.85,(.8,.03,.01),1.6),(1,(.3,.01,.0),.6)])
BLADE=ramp('blade',[(0,(1,.075,.035),2.3),(.10,(1,.014,.010),1.3),(.26,(.55,.005,.006),.42),(.62,(.20,.003,.005),.20),(.90,(.6,.006,.007),.5),(1,(1,.02,.01),1.2)],1)
CORE=plain('core',(0,0,0),.3,0,(1,.17,.05),3.6)
def sailmat():
    m,n,l=mat('sail'); out=n['Material Output']; n.remove(n['Principled BSDF'])
    at=n.new('ShaderNodeAttribute'); at.attribute_name='col'
    uv=n.new('ShaderNodeTexCoord')
    w=n.new('ShaderNodeTexWave'); w.inputs['Scale'].default_value=2.6; w.inputs['Distortion'].default_value=.4; w.bands_direction='X'; l.new(uv.outputs['UV'],w.inputs['Vector'])
    ns=n.new('ShaderNodeTexNoise'); ns.inputs['Scale'].default_value=5; ns.inputs['Detail'].default_value=9; l.new(uv.outputs['UV'],ns.inputs['Vector'])
    r=n.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].color=(.035,.19,.20,1); r.color_ramp.elements[1].color=(.36,.72,.64,1); r.color_ramp.elements[0].position=.3; r.color_ramp.elements[1].position=.68; l.new(ns.outputs[0],r.inputs[0])
    d=n.new('ShaderNodeBsdfDiffuse'); t=n.new('ShaderNodeBsdfTranslucent'); mx=n.new('ShaderNodeMixShader'); mx.inputs[0].default_value=.62
    l.new(r.outputs[0],d.inputs[0]); l.new(r.outputs[0],t.inputs[0]); l.new(d.outputs[0],mx.inputs[1]); l.new(t.outputs[0],mx.inputs[2])
    e=n.new('ShaderNodeEmission'); e.inputs[0].default_value=(.06,.60,.50,1); e.inputs[1].default_value=.035; ad=n.new('ShaderNodeAddShader'); l.new(mx.outputs[0],ad.inputs[0]); l.new(e.outputs[0],ad.inputs[1])
    bp=n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=.35; l.new(w.outputs[1],bp.inputs['Height']); l.new(bp.outputs[0],d.inputs['Normal']); l.new(bp.outputs[0],t.inputs['Normal'])
    l.new(ad.outputs[0],out.inputs[0]); return m
SAIL=sailmat()

# ---------- hull ----------
L=34.0
def sheer(t): return 7.6+3.2*max(0,1-t/.30)**1.6+5.2*max(0,(t-.45)/.55)**1.5
def keel(t): return -3.4+2.6*max(0,(t-.8)/.2)**2
def beam(t):
    b=6.3*math.sin(min(1,(t/.30))*math.pi/2)**.56 if t<.30 else 6.3-1.5*((t-.3)/.7)**2
    return max(b,.22)
def hp(t,u):
    """u from 0 at the keel to 1 at the rail."""
    full=min(1,t/.24)            # 0 at the sharp bow, 1 amidships
    ex=.95-.60*full              # V at the bow, round amidships
    w=u**ex
    flare=1+.20*(1-full)*(u-.5)  # bow flares out above
    tumble=1-.16*full*max(0,(u-.55)/.45)**1.5
    x=beam(t)*w*flare*tumble
    z=keel(t)+(sheer(t)-keel(t))*u
    y=-L/2+t*L - 4.2*(1-t)**7*(u**1.5) + 3.6*(1-t)**9*(1-u)**2
    return Vector((x,y,z))
T=[(i/90)**1.5 for i in range(91)]; U=[j/44 for j in range(45)]
for s in(1,-1):
    P=[[Vector((s*hp(t,u).x,hp(t,u).y,hp(t,u).z)) for u in U] for t in T]
    grid('hull%d'%s,P,HULL,[[(t,u) for u in U] for t in T])
# wales and gilded rails follow the sheer
for u,r,m in((.50,.17,HULL),(.60,.13,TRIM),(.74,.15,HULL),(.90,.11,TRIM),(1.0,.20,TRIM)):
    for s in(1,-1):
        tube('wale',[Vector((s*(hp(t,u).x+.03),hp(t,u).y,hp(t,u).z)) for t in T],r,m,8)
# deck
grid('deck',[[Vector((s*hp(t,.90).x,hp(t,.90).y,hp(t,.90).z)) for s in(-1,1)] for t in T],SPAR)
# stem post
stem=[hp(0,u)+Vector((0,-.10,0)) for u in U]
tube('stem',stem,[.34*min(1,.25+i/10) for i in range(len(stem))],HULL,10)   # covers the seam; fine at the foot, where the cloud is thin

# ---------- forecastle: the brow above the eyes ----------
ty=.115
def onrail(t,dz=0,s=1): p=hp(t,1); return Vector((s*p.x,p.y,p.z+dz))
for s in(1,-1):
    for k in range(13):
        t=.004+.17*(k/12)**1.15; p=onrail(t,0,s); q=onrail(t,1.15,s)
        tube('bal',[p,p.lerp(q,.35),p.lerp(q,.7),q],[.07,.12,.07,.08],TRIM,6)
    tube('rail',[onrail(.002+.21*i/24,1.2,s) for i in range(25)],.13,TRIM,8)
bt=.20; bw=hp(bt,1).x; by=hp(bt,1).y; bz=hp(bt,.9).z
box('fcastle',(0,by+1.5,bz+2.0),(bw*1.72,3.0,4.0),HULL)
for x in(-3.1,-1.9,-.7,.7,1.9,3.1):
    box('win',(x,by-.03,bz+2.35),(.62,.08,1.15),GLOW)
    for dx in(-.36,0,.36): box('m',(x+dx,by-.09,bz+2.35),(.06 if dx==0 else .11,.1,1.35),TRIM)
    for dz in(-.64,0,.64): box('m',(x,by-.09,bz+2.35+dz),(.82,.1,.06 if dz==0 else .12),TRIM)
box('brow',(0,by+1.3,bz+4.15),(bw*1.9,3.7,.32),TRIM)
for k in range(15):
    x=-bw*.92+k*bw*1.84/14; tube('b',[(x,by-.4,bz+4.3),(x,by-.4,bz+4.8),(x,by-.4,bz+5.3)],[.07,.12,.07],TRIM,6)
tube('b',[(-bw*.95,by-.4,bz+5.35),(bw*.95,by-.4,bz+5.35)],.12,TRIM,8)
# stern castle looms behind
st=.84; sz=hp(st,.9).z
box('stern',(0,hp(st,1).y+1,sz+2.6),(8.6,8,6.2),HULL)
box('stern2',(0,hp(st,1).y+2.4,sz+6.9),(7.4,5,3.2),HULL)
for x in(-3.2,-1.6,0,1.6,3.2): box('win',(x,hp(st,1).y-3.05,sz+4.1),(.8,.08,1.2),GLOW)

# ---------- beakhead: cross-guard of the sword ----------
tip=Vector((0,-L/2-7.0,11.9)); 
for s in(1,-1):
    for a,(tt,uu,drop,r) in enumerate(((.030,.93,0,.17),(.022,.76,-1.5,.15),(.016,.60,-2.9,.12))):
        p0=hp(tt,uu); p0=Vector((s*p0.x,p0.y,p0.z)); p3=tip+Vector((s*.28,.25+a*.45,drop*.72-.25))
        p1=p0+Vector((s*1.9,-2.2,-1.3)); p2=p3+Vector((s*1.3,2.6,-1.5))
        C=[p0*(1-q)**3+p1*3*q*(1-q)**2+p2*3*q*q*(1-q)+p3*q**3 for q in[i/24 for i in range(25)]]
        tube('headrail',C,[r*(1.25-.55*i/24) for i in range(25)],TRIM,8)
# ---------- the Soulblade down the cutwater ----------
def blade():
    top=Vector((0,-L/2-5.55,9.7)); bot=Vector((0,-L/2-1.5,-5.0))
    d=(bot-top); n=28; L_=[];R_=[];F=[];C=[]
    fwd=Vector((0,-1,0)); fwd=(fwd-d.normalized()*fwd.dot(d.normalized())).normalized()
    P=[]
    for i in range(n+1):
        q=i/n; w=.50*(1-.25*q) if q<.86 else .50*.785*(1-((q-.86)/.14)**1.35)
        c=top+d*q; P.append([c+Vector((-w,0,0)),c+fwd*.20,c+Vector((w,0,0))])
    grid('blade',P,BLADE,[[(i/n,0),(i/n,1),(i/n,0)] for i in range(n+1)],False)
    tube('fuller',[top+d*(.02+.88*i/40)+fwd*.20 for i in range(41)],[.088*(1-(i/40)**2.2)+.004 for i in range(41)],CORE,8)
    g=top-d.normalized()*.15
    for s in(1,-1):
        tube('guard',[g+Vector((s*x,-.1,-.55*(x/2.5)**2*(1 if x<2 else .9))) for x in[2.55*i/12 for i in range(13)]],[.33-.13*i/12 for i in range(12)]+[.34],TRIM,10)
    h=-d.normalized()
    tube('grip',[g+h*(.2+2.0*i/16) for i in range(17)],[.20+.045*(i%2) for i in range(17)],IRON,10)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.42,location=g+h*2.55); o=bpy.context.object; o.data.materials.append(TRIM)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.24,location=g+h*2.55+Vector((0,-.3,0))); o=bpy.context.object; o.data.materials.append(EYE)
    for q,en in((.16,210),(.36,620),(.58,1000),(.82,1000)):
        p=top+d*q+fwd*1.3; la=bpy.data.lights.new('r','POINT'); la.energy=en; la.color=(1,.07,.03); la.shadow_soft_size=.5; o=link(bpy.data.objects.new('r',la)); o.location=p
blade()

# ---------- bowsprit, masts, yards ----------
bs0=Vector((0,-L/2+2,10.6)); bs1=Vector((0,-L/2-10.5,13.6))
tube('bowsprit',[bs0.lerp(bs1,i/12) for i in range(13)],[.46-.26*i/12 for i in range(13)],SPAR,12)
bpy.ops.mesh.primitive_uv_sphere_add(radius=.29,location=bs1); bpy.context.object.data.materials.append(TRIM)
tube('cap',[bs1+(bs0-bs1).normalized()*.15,bs1+(bs0-bs1).normalized()*1.1],.31,IRON,14)
masts=[(-10.3,33.5,.50),(1.0,40,.58),(11.5,31,.42)]
def yard(y,z,half,r,rot=0,mat_=SPAR):
    c,s=math.cos(rot),math.sin(rot)
    tube('yard',[(x*c,y+x*s,z) for x in[half*(i/8-1) for i in range(17)]],[r*(.45+.55*(1-abs(i/8-1))**.6) for i in range(17)],mat_,8)
QS=(520,440) if W>900 else (130,110)
def sail(y,z0,z1,w0,w1,belly,seed,tatter=1.0,rot=0):
    """from yard z1 (half-width w1) down to z0 (half-width w0)"""
    nu,nv=QS; v=[];uv=[];idx={};f=[]
    c,s=math.cos(rot),math.sin(rot)
    keep=np.zeros((nv+1,nu+1),bool)
    for j in range(nv+1):
        q=j/nv
        for i in range(nu+1):
            a=i/nu*2-1; w=w1+(w0-w1)*q
            arch=.10*(z1-z0)*(1-a*a)*q**3
            b=belly*math.cos(a*math.pi/2*.92)**.8*math.sin(math.pi*min(1,.12+q*.80))
            b+=.16*math.sin(a*9+seed)*q*(1-.5*q)+.10*noise.noise(Vector((a*3,q*4,seed)))*3*q
            x=a*w*(1-.05*math.sin(math.pi*q)); z=z1+(z0-z1)*q+arch
            v.append((x*c-(-b)*s*0+0,y-b+x*s,z)); uv.append((i/nu,1-q))
            n1=noise.fractal(Vector((a*2.6+seed*7,q*3.2,seed)),1.0,2.1,6)
            n2=noise.noise(Vector((a*11+seed,q*2.2,seed*3)))
            edge=max(abs(a)**7*.55,q**5*1.05)
            keep[j,i]=(n1*.9+n2*.22*q+edge*tatter*.95)<.60
    for j in range(nv):
        for i in range(nu):
            if keep[j,i] and keep[j+1,i] and keep[j,i+1] and keep[j+1,i+1]:
                a=j*(nu+1)+i; f.append((a,a+1,a+nu+2,a+nu+1))
    mesh('sail',v,f,SAIL,uv)
for k,(y,top,r) in enumerate(masts):
    base=7
    tube('mast',[(0,y,base+(top-base)*i/14) for i in range(15)],[r*(1-.62*i/14) for i in range(15)],SPAR,12)
    plan={0:[(13.2,20.6,7.2,7.9,2.9),(21.3,27.4,5.9,7.0,2.3),(28.0,32.0,4.0,5.2,1.5)],
          1:[(14.5,23.2,8.6,9.5,3.0),(24.0,31.6,7.3,8.6,2.5),(32.3,37.6,4.8,6.3,1.7)],
          2:[(17.5,23.4,5.2,6.4,1.6),(24.0,29.2,3.9,5.2,1.3)]}[k]
    for j,(z0,z1,w0,w1,be) in enumerate(plan):
        rot=(.10,-.07,.12)[k]
        for sd in(1,-1):
            ye=Vector((sd*(w1+.6)*math.cos(rot),y-.55+sd*(w1+.6)*math.sin(rot),z1+.2))
            tube('lift',[ye,(0,y,min(top,z1+4.2))],.030,ROPE,4,caps=False)
            tube('lift',[ye*.55+Vector((0,y-.55,z1+.2))*.45,(0,y,min(top,z1+4.2))],.024,ROPE,4,caps=False)
            tube('sheet',[(sd*w0*.97*math.cos(rot),y-.6+sd*w0*math.sin(rot),z0+.3),(sd*(w0+.5),y-.2,z0-.55) if j else (sd*5.2,y+5,11.5)],.032,ROPE,4,caps=False)
            tube('brace',[ye,(sd*.5,y+9,z1-2.5)],.026,ROPE,4,caps=False)
        yard(y-.55,z1+.15,w1+.7,.24-.04*j,rot); sail(y-.6,z0,z1,w0,w1,be,k*3+j+1.3,1.0,rot)
    tz=plan[0][1]+.55
    tube('top',[(1.35*math.cos(a),y+1.1*math.sin(a),tz) for a in[2*math.pi*i/20 for i in range(20)]],.16,TRIM,6,True)
    # pennant
    fl=[]
    for i in range(30):
        q=i/29; wv=.35*math.sin(q*9+k)*q; h=.62*(1-q)+.05
        fl.append([Vector((q*3.5,y-q*1.6+wv,top+.1+wv*.3-.5*q*q-h)),Vector((q*3.5,y-q*1.6+wv*1.1,top+.1+wv*.3-.5*q*q+h*.6))])
    grid('pennant',fl,plain('red%d'%k,(.55,.03,.04),.8,0,(1,.03,.03),.10))
    # shrouds with ratlines
    tt=max(0,min(1,(y+L/2)/L))
    for s in(1,-1):
        feet=[]; head=Vector((s*.45,y,tz-.2))
        for q in range(6):
            t=tt-.02+.022*q; p=hp(t,1); feet.append(Vector((s*(p.x+.25),p.y,p.z+.15)))
        for p in feet: tube('shroud',[p,head],.045,ROPE,5,caps=False)
        for h in range(1,17):
            q=h/18; tube('ratline',[p.lerp(head,q) for p in feet],.026,ROPE,4,caps=False)
for a,b in(((0,masts[0][0],masts[0][1]-1),bs1),((0,masts[0][0],21),bs0.lerp(bs1,.55)),((0,masts[1][0],38),(0,masts[0][0],27.8)),((0,masts[1][0],32),(0,masts[0][0],21.3))):
    tube('stay',[a,b],.055,ROPE,5,caps=False)
# lanterns
for x,y,z in((-bw*.95,by-.5,bz+6.1),(bw*.95,by-.5,bz+6.1)):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.36,location=(x,y,z)); o=bpy.context.object; o.scale=(1,1,1.35); o.data.materials.append(GLOW)
    tube('l',[(x,y,z-.9),(x,y,z-.45)],[.12,.2],TRIM,8); tube('l',[(x,y,z+.45),(x,y,z+.9)],[.3,.05],TRIM,8)
    la=bpy.data.lights.new('w','POINT'); la.energy=120; la.color=(1,.6,.25); o=link(bpy.data.objects.new('w',la)); o.location=(x,y-.7,z)

# ---------- oars ----------
N=9
for s in(1,-1):
    for k in range(N):
        t=.155+.60*k/(N-1); p=hp(t,.43); p=Vector((s*p.x,p.y,p.z))
        sw=math.radians(-12+3*math.sin(k*1.1)); dn=math.radians(7-60*(1-k/(N-1))**1.05+1.6*math.sin(k*1.7+s))
        d=Vector((s*math.cos(dn)*math.cos(sw),math.sin(sw)*math.cos(dn),math.sin(dn)))
        ln=11.6
        tube('oar',[p-d*.6,p+d*ln*.5,p+d*ln*.80],[.15,.13,.11],SPAR,8)
        side=d.cross(Vector((0,1,0))).normalized(); q0=p+d*ln*.78; q1=p+d*ln*1.02
        P=[]
        for i in range(11):
            q=i/10; w=.13+.34*math.sin(min(1,q*1.25)*math.pi/2); w*= (1-.35*max(0,(q-.85)/.15)**2)
            c=q0.lerp(q1,q); P.append([c-side*w,c+Vector((0,-.07,0)),c+side*w])
        grid('oarblade',P,SPAR)
        # port with a lid
        nrm=Vector((s,-.15,0)).normalized()
        box('port',p+nrm*.02,(.25,.95,.8),IRON,(0,0,-.15*s))

# ---------- the eyes, and the chains that run from them ----------
def torus(c,n,R,r,m):
    n=Vector(n).normalized(); a=n.cross(Vector((0,0,1))).normalized(); b=n.cross(a)
    tube('ring',[c+a*R*math.cos(2*math.pi*i/32)+b*R*math.sin(2*math.pi*i/32) for i in range(32)],r,m,10,True)
eyes=[]
for s in(1,-1):
    t=.047;u=.72; p=hp(t,u); dt=(hp(t+.01,u)-p); du=(hp(t,u+.02)-p); n=dt.cross(du).normalized()
    if n.x<0: n=-n
    n=Vector((s*n.x,n.y,n.z)); p=Vector((s*p.x,p.y,p.z))
    if n.y>0: n.y=-n.y
    for R,r,m in((1.0,.24,IRON),(1.38,.13,TRIM)): torus(p+n*.16,n,R,r,m)
    a=n.cross(Vector((0,0,1))).normalized(); b=n.cross(a)
    v=[p+n*.10]+[p+n*.10+(a*math.cos(2*math.pi*i/28)+b*math.sin(2*math.pi*i/28))*.9 for i in range(28)]
    mesh('eye',v,[(0,i+1,(i+1)%28+1) for i in range(28)],EYE,[(0,0)]+[(1,0)]*28)
    la=bpy.data.lights.new('e','POINT'); la.energy=520; la.color=(1,.16,.06); la.shadow_soft_size=.4; o=link(bpy.data.objects.new('e',la)); o.location=p+n*1.2
    eyes.append((p+n*.25,n))
def chain(pts,size,mname=IRON):
    """Lay alternate links along a smooth path."""
    P=[Vector(p) for p in pts]; 
    def cr(t):
        i=min(int(t),len(P)-2); f=t-i; g=lambda k:P[max(0,min(len(P)-1,k))]; a,b,c,d=g(i-1),g(i),g(i+1),g(i+2)
        return .5*((2*b)+(c-a)*f+(2*a-5*b+4*c-d)*f*f+(3*b-a-3*c+d)*f**3)
    D=[cr(i*(len(P)-1)/1500) for i in range(1501)]; acc=[0]
    for i in range(1,1501): acc.append(acc[-1]+(D[i]-D[i-1]).length)
    def at(s):
        i=int(np.searchsorted(acc,s)); i=max(1,min(1500,i)); f=(s-acc[i-1])/max(acc[i]-acc[i-1],1e-9); return D[i-1].lerp(D[i],f)
    s=0;k=0;out=[]
    while s<acc[-1]-size*2:
        c=at(s+size); t=(at(s+size*1.6)-at(s+size*.4)).normalized()
        a=t.cross(Vector((.25,1,.1))).normalized(); b=t.cross(a)
        ang=(0 if k%2 else math.pi/2)+.25*math.sin(k*.9); w=a*math.cos(ang)+b*math.sin(ang)
        hl,hw=size*.62,size*.56; ring=[]
        for i in range(28):
            q=2*math.pi*i/28; x=math.cos(q); y=math.sin(q)
            ring.append(c+t*(hl*(1 if x>0 else -1)*(abs(x)>1e-6)+hw*x)*1.0*(1) + w*hw*y)
        tube('link',ring,size*.215,mname,10,True)
        # stud across the middle
        tube('stud',[c-w*hw*.9,c+w*hw*.9],size*.14,mname,8)
        out.append((c,t,w)); s+=size*1.52; k+=1
    return out
CH={}
e0,n0=eyes[1]; e1,n1=eyes[0]
CH['left']=chain([e0-n0*.3,e0+n0*1.1+Vector((0,0,-.9)),e0+Vector((-2.3,-2.8,-6.5)),e0+Vector((-4.6,-6.2,-13)),e0+Vector((-6.6,-9.5,-20)),e0+Vector((-8.2,-12,-27))],.54)
CH['right']=chain([e1-n1*.3,e1+n1*1.1+Vector((0,0,-.9)),e1+Vector((2.6,-1.8,-6.5)),e1+Vector((5.9,-3.4,-13)),e1+Vector((9.8,-4.6,-20)),e1+Vector((13.8,-5.4,-27))],.54)
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'climber.py')).read())

# ---------- light and camera ----------
def sun(d,e,c,a=.02):
    la=bpy.data.lights.new('s','SUN'); la.energy=e; la.color=c; la.angle=a; o=link(bpy.data.objects.new('s',la)); o.rotation_euler=Vector(d).to_track_quat('-Z','Y').to_euler()
sun((-.25,-1,-.42),8.5,(.72,.90,1.0),.03)         # moon behind, a little to the right
sun((.9,-.55,-.25),1.1,(.35,.75,.85),.3)          # cloud light raking the port side
def area(loc,to,size,e,c):
    la=bpy.data.lights.new('a','AREA'); la.energy=e; la.size=size; la.color=c; o=link(bpy.data.objects.new('a',la)); o.location=loc; o.rotation_euler=(Vector(to)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
area((-26,-46,14),(0,-8,10),22,5600,(.22,.62,.80))
area((-30,-20,2),(0,-12,2),12,5200,(.16,.62,.66))
area((30,-14,4),(0,-12,2),12,3600,(.20,.60,.80))
area((6,-30,-26),(0,-8,2),20,1500,(.20,.55,.60))
w=bpy.data.worlds.new('w'); S.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.018,.035,.065,1); w.node_tree.nodes['Background'].inputs[1].default_value=1
cam=bpy.data.cameras.new('c'); co=link(bpy.data.objects.new('c',cam)); S.camera=co
co.location=(3.9,-55,-7.0); aim=Vector((.10,-8,13.75)); co.rotation_euler=(aim-co.location).to_track_quat('-Z','Y').to_euler()
cam.lens=40.5; cam.sensor_fit='VERTICAL'; cam.sensor_height=36; cam.clip_end=500
S.render.engine='CYCLES'; S.cycles.device='CPU'; S.cycles.samples=SPP; S.cycles.use_denoising=True; S.cycles.max_bounces=5; S.cycles.transparent_max_bounces=8
S.render.film_transparent=True; bpy.context.view_layer.use_pass_z=True; S.render.resolution_x=W; S.render.resolution_y=H
S.view_settings.view_transform='Standard'; S.render.image_settings.media_type='MULTI_LAYER_IMAGE'; S.render.image_settings.file_format='OPEN_EXR_MULTILAYER'; S.render.image_settings.color_depth='16'
S.render.filepath=OUT
from bpy_extras.object_utils import world_to_camera_view as w2c
bpy.context.view_layer.update()
for k,v in CH.items():
    print(k,[tuple(round(q,3) for q in w2c(S,co,c)) for c,_,_ in v[::6]])
bpy.context.view_layer.update()
MARK.append(('tip',Vector((0,-L/2-1.5,-5.0))))
for n,p in MARK: print('mark',n,tuple(round(q,4) for q in w2c(S,co,p)))
for p,_ in eyes: print('eye',tuple(round(q,3) for q in w2c(S,co,p)))
if os.environ.get('CROP'):
    x0,y0,x1,y1=map(float,os.environ['CROP'].split(',')); S.render.use_border=True; S.render.use_crop_to_border=True
    S.render.border_min_x=x0; S.render.border_max_x=x1; S.render.border_min_y=1-y1; S.render.border_max_y=1-y0
bpy.ops.render.render(write_still=True)
