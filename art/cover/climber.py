# The hero, seen from behind, going up the left chain. ship.py runs this. Arms
# and legs are solved from fixed bone lengths, so a pose that a body cannot
# hold cannot be drawn.
def climber(links,k,sc,mir=1):
    SKIN=plain('skin',(.30,.20,.17),.6); SHIRT=plain('shirt',(.80,.77,.70),.8); VEST=plain('vest',(.20,.060,.032),.7)
    PANT=plain('pant',(.075,.06,.055),.8); BOOT=plain('boot',(.035,.022,.016),.5); RED=plain('bandana',(.42,.02,.02),.7); GOLDC=plain('sash',(.62,.34,.05),.7)
    at=lambda q: links[int(q)][0].lerp(links[int(q)+1][0],q-int(q))
    camv=Vector((3.9,-55,-7)); A=at(k); up=(links[k-1][0]-links[k+4][0]).normalized(); up=(up*.8+Vector((0,0,.2))).normalized(); toward=(camv-A); toward=(toward-up*toward.dot(up)).normalized(); right=up.cross(toward); right=-right if right.x<0 else right
    V=lambda x,y,z: right*x*sc+toward*y*sc+up*z*sc   # x screen right, y toward us, z up the chain
    grip=at(k)+toward*.13*sc
    shR=grip+V(.03,.15,-.49)                # shoulder of the gripping arm hangs below the hand
    ch=shR+V(-.19,.02,-.01); shL=ch+V(-.19,0,-.035)
    waist=ch+V(.01,-.02,-.33); pel=waist+V(.02,.01,-.17)
    hipR=pel+V(.10,0,-.02); hipL=pel+V(-.10,0,-.02)
    footR=at(k+3.55)+V(.10,.17,.0); footL=at(k+5.0)+V(-.05,.17,.02)
    hand=shL+V(-.47,.16,.20)
    def ik(a,b,l1,l2,pole):
        """Two fixed bone lengths; the joint can only go where they allow."""
        d=b-a; D=min(d.length,(l1+l2)*.995); d.normalize(); b=a+d*D
        x=(l1*l1-l2*l2+D*D)/(2*D); h=math.sqrt(max(l1*l1-x*x,0)); p=pole-d*pole.dot(d); p.normalize()
        return a+d*x+p*h,b
    elR,hR=ik(shR,grip,.30*sc,.27*sc,V(1,.15,-.15)); elL,hL=ik(shL,hand,.30*sc,.27*sc,V(-.2,-.1,-1))
    knR,fR=ik(hipR,footR,.43*sc,.43*sc,V(1,-.45,.5)); knL,fL=ik(hipL,footL,.43*sc,.43*sc,V(-1,-.5,.15))
    def limb(p,q,r0,r1,m,bulge=1.12):
        n=10; tube('limb',[p.lerp(q,i/n) for i in range(n+1)],[sc*(r0+(r1-r0)*i/n)*(1+(bulge-1)*math.sin(math.pi*i/n)) for i in range(n+1)],m,14)
    def ball(c,r,m,s=(1,1,1)):
        bpy.ops.mesh.primitive_uv_sphere_add(radius=r*sc,location=c,segments=24,ring_count=16); o=bpy.context.object; o.scale=s; o.data.materials.append(m); bpy.ops.object.shade_smooth(); return o
    # torso: shoulders, ribs, waist, hips as a loft of ellipses
    spine=[(pel+V(0,0,-.07),.165,.12),(pel,.172,.125),(waist,.140,.105),(waist+(ch-waist)*.5,.168,.118),(ch+V(0,0,-.06),.188,.120),(ch+V(.005,0,.015),.182,.108),(ch+V(.01,0,.055),.140,.092),(ch+V(.012,0,.09),.090,.075),(ch+V(.015,0,.125),.062,.06)]
    rows=[]
    for i in range(37):
        q=i/36*(len(spine)-1); a=int(min(q,len(spine)-2)); f=q-a; f=f*f*(3-2*f); c=spine[a][0].lerp(spine[a+1][0],f); rx=spine[a][1]+(spine[a+1][1]-spine[a][1])*f; ry=spine[a][2]+(spine[a+1][2]-spine[a][2])*f
        rows.append([c+right*rx*sc*math.cos(2*math.pi*j/28)+toward*ry*sc*math.sin(2*math.pi*j/28) for j in range(28)])
    grid('torso',rows,VEST,None,True,True)
    for sh,el,h in((shR,elR,hR),(shL,elL,hL)):
        ball(sh,.082,SHIRT); limb(sh,el,.078,.060,SHIRT); ball(el,.060,SHIRT); limb(el,el.lerp(h,.45),.064,.058,SHIRT); limb(el.lerp(h,.4),h,.045,.033,SKIN); ball(h,.052,SKIN,(1,1,1.1))
    for hp_,kn,ft in((hipR,knR,fR),(hipL,knL,fL)):
        ball(hp_,.108,PANT); limb(hp_,kn,.108,.074,PANT); ball(kn,.076,PANT); limb(kn,ft,.078,.058,BOOT,1.05); limb(kn.lerp(ft,.10),kn.lerp(ft,.24),.098,.094,BOOT,1)
        limb(ft+V(0,.03,-.01),ft+V(.015,-.15,-.035),.062,.045,BOOT,1.1)
    # skirts of the vest, lifted by the wind
    rows=[]
    for i in range(18):
        f=i/17; c_=waist+V(.05*f*f,0,-.02-.30*f); ro=[]
        for j in range(57):
            a=math.pi*(-.18+1.36*j/56); rx=.150+.085*f+.022*f*math.sin(a*9+1)+.05*f*f*max(0,math.cos(a)); ro.append(c_+right*rx*sc*math.cos(a)+toward*(.118+.055*f+.018*f*math.sin(a*7))*sc*math.sin(a)+V(0,0,.035*f*math.sin(a*5+.6)))
        rows.append(ro)
    grid('skirt',rows,VEST)
    # sash and the red bandana, streaming with the ship's pennants
    tube('sash',[waist+right*.152*sc*math.cos(a)+toward*.117*sc*math.sin(a)+V(0,0,-.02*math.cos(a)) for a in[2*math.pi*i/28 for i in range(28)]],.034*sc,GOLDC,8,True)
    head=ch+V(.02,-.03,.245); ball(head,.098,SKIN,(.92,1,1.16)); limb(ch+V(.015,0,.08),head,.055,.052,SKIN,1)
    ball(head+V(0,.012,.032),.105,RED,(.95,1,.98))
    def ribbon(o,l,w,m,sag,ph):
        P=[]
        for i in range(26):
            q=i/25; wv=.05*math.sin(q*8+ph)*q; c=o+V(l*q,.05+wv,-sag*q*q+wv*1.1); P.append([c+V(0,0,-w*(1-.5*q)),c+V(0,.01,w*(1-.5*q))])
        grid('ribbon',P,m)
    kn=head+V(.055,.085,.0); ball(kn,.026,RED); ribbon(kn,.20,.028,RED,.15,0); ribbon(kn,.15,.024,RED,.20,1.6)
    HAIR=plain('hair',(.80,.84,.86),.6)
    ball(head+V(.004,.040,-.050),.092,HAIR,(1,.95,.95))
    for i,(dx,dz,l,sg,ph) in enumerate(((-.05,-.05,.10,.12,.3),(-.02,-.06,.12,.13,1.1),(.01,-.055,.12,.12,2.0),(.03,-.05,.11,.11,3.0),(-.07,-.045,.09,.10,4.0))): ribbon(head+V(dx,.075,dz),l,.034,HAIR,sg,ph)
    # the sash ends hang short: left long and loose, they look like a third arm
    for dx,l,w,ph in((-.02,.20,.034,.7),(.035,.25,.030,2.4)):
        P=[]
        for i in range(14):
            q=i/13; c_=waist+V(dx+.05*q,.135+.06*q,-.02-l*q)+right*.012*sc*math.sin(q*6+ph)*q; P.append([c_-right*w*sc,c_+toward*.012*sc,c_+right*w*sc])
        grid('ribbon',P,GOLDC)
    # cutlass across the back of the hip
    c0=waist+V(.12,.14,-.02); tube('scab',[c0+V(.02*i+.0012*i*i,.02,-.055*i) for i in range(11)],[.021*sc*(1-.045*i) for i in range(11)],BOOT,8); limb(c0,c0+V(-.045,.01,.13),.017,.02,GOLDC,1)
    # the grenade
    b=hL+V(-.085,.02,.045); ball(b,.098,IRON); neck=b+V(-.02,0,.098); limb(b+V(-.016,0,.08),neck+V(-.004,0,.012),.032,.032,IRON,1)
    tip_=neck+V(-.045,0,.085); tube('fuse',[neck,neck+V(-.005,0,.045),tip_],.010*sc,SHIRT,6)
    SP=plain('spark',(0,0,0),.5,0,(1,.62,.22),60); ball(tip_,.022,SP)
    la=bpy.data.lights.new('spark','POINT'); la.energy=150; la.color=(1,.56,.22); la.shadow_soft_size=.06; o=link(bpy.data.objects.new('sp',la)); o.location=tip_+V(.03,.16,.03)
    for n,p in(('spark',tip_),('bomb',b),('head',head),('grip',hR),('shoulderR',shR),('elbowR',elR),('elbowL',elL),('foot',fL)): MARK.append((n,p))
MARK=[]
climber(CH['left'],9,2.25)
