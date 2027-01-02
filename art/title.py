#!/usr/bin/env python3
"""Draw the Ghost Ship title scene and write it as src/ART.H.

    python3 art/title.py            write src/ART.H
    python3 art/title.py scene.bin  also save the raw 80x24 character cells

The scene is an 80x48 picture built from half-height blocks, two pixels to a
text cell. Text mode allows sixteen colours in front but only the first eight
behind, so a cell can never hold two different bright colours. Rows 20 and 21
and rows 22 and 23 are cloud banks that repeat every 80 columns, so the game
can slide them past.
"""
import math,os,random,sys
W,H=80,48
BLACK,BLUE,GREEN,CYAN,RED,MAGENTA,BROWN,GRAY,DARK,LBLUE,LGREEN,LCYAN,LRED,PINK,YELLOW,WHITE=range(16)
GLYPHS=(32,219,220,223,177,250,249,176)
px=[[BLACK if y<14 else BLUE for _ in range(W)] for y in range(H)]
stars={}

def dot(x,y,c):
    x=int(math.floor(x+.5));y=int(math.floor(y+.5))
    if 0<=x<W and 0<=y<H: px[y][x]=c

def line(x0,y0,x1,y1,c):
    n=int(max(abs(x1-x0),abs(y1-y0),1))
    for i in range(n+1): dot(x0+(x1-x0)*i/n,y0+(y1-y0)*i/n,c)

def moon(mx,my,r):
    for y in range(H):
        for x in range(W):
            if (x-mx)**2+(y-my)**2<=r*r: px[y][x]=WHITE
    for x,y in ((5,18),(6,18),(5,19),(8,17),(9,17),(4,21),(5,21),(5,22),(7,16)): dot(x,y,GRAY)

def sail(x,top,head,foot,h,belly):
    """Narrow head, wide foot, full belly toward the bow."""
    for j in range(h):
        t=j/(h-1)
        half=(head+(foot-head)*t)/2
        b=belly*math.sin(math.pi*(.25+.6*t))
        l=int(round(x-half+b*.35));r=int(round(x+half+b))
        for i in range(l,r+1):
            k=(i-l)/max(r-l,1)
            dot(i,top+j,CYAN if k<.2 or j==h-1 else WHITE if k>.5 else LCYAN)

def ship():
    for x,t in ((12,20),(22,14),(32,17)):
        for y in range(t,33): dot(x,y,BROWN)
    for y in range(13,15):
        for x in range(23,28-(y==14)): dot(x,y,LRED)
    sail(11,21,4,8,4,2);  sail(11,26,7,9,3,2)
    sail(21,16,5,9,4,3);  sail(21,21,9,13,8,3)
    sail(32,19,4,7,4,2);  sail(32,24,7,11,6,2)
    deck=32
    for x in range(5,41):
        top=deck-4 if x<13 else deck-2 if x<16 else deck-(x-35)*.45 if x>35 else deck
        foot=38-(9-x)*.9 if x<9 else 38-(x-33)*.9 if x>33 else 38
        for y in range(int(round(top)),int(round(foot))+1): dot(x,y,BROWN)
        dot(x,round(top),YELLOW)
    for x in range(10,37): dot(x,36,BLACK)           # wale
    for x in range(16,36,3): dot(x,34,YELLOW)        # gun ports
    for x in (7,9,11): dot(x,30,YELLOW)              # cabin windows
    line(39,30,45,27,YELLOW)                         # bowsprit
    for i in range(8): line(13+i*3,38,11+i*3,40,YELLOW)
    for y in range(32,37): dot(41,y,GRAY)            # cable and anchor
    for x,y in ((40,35),(42,35),(39,38),(39,37),(40,39),(41,37),(41,38),(41,39),(42,39),(43,38),(43,37)):
        dot(x,y,GRAY)

def bank(top,amp,period,phase,body,crest):
    for x in range(W):
        a=abs(math.sin(math.pi*(x+phase)/period))**.5
        b=abs(math.sin(math.pi*(x+phase)/(period*2.5)))
        y0=int(round(top+amp*(1-(.75*a+.25*b))))
        for y in range(y0,H): px[y][x]=body
        px[y0][x]=crest

FONT={
'G':["..####..",".##..##.","##....##","##......","##......","##..####","##....##","##....##",".##..##.","..####.."],
'H':["###..###",".##..##.",".##..##.",".##..##.",".######.",".##..##.",".##..##.",".##..##.",".##..##.","###..###"],
'O':["..####..",".##..##.","##....##","##....##","##....##","##....##","##....##","##....##",".##..##.","..####.."],
'S':[".#####.","##...##","##....#","##.....",".#####.","...####",".....##","#....##","##...##",".#####."],
'T':["########","#..##..#","...##...","...##...","...##...","...##...","...##...","...##...","...##...","..####.."],
'I':["####",".##.",".##.",".##.",".##.",".##.",".##.",".##.",".##.","####"],
'P':["######.",".##..##",".##..##",".##..##",".#####.",".##....",".##....",".##....",".##....","####..."]}

def lettering(x):
    """White above, sea green below, like the box art."""
    for ch in "GHOST SHIP":
        if ch==' ': x+=3; continue
        for j,row in enumerate(FONT[ch]):
            for i,c in enumerate(row):
                if c=='#': px[2+j][x+i]=(WHITE,WHITE,LCYAN,LCYAN,CYAN)[j//2]
        x+=len(FONT[ch][0])+1

def cell(x,y):
    t,b=px[2*y][x],px[2*y+1][x]
    if t==b and t in (BLACK,BLUE):
        if y==6: return 176,0x01
        if y==7: return 177,0x10
        if (x,y) in stars: return stars[x,y][0],(t<<4)|stars[x,y][1]
    if t==b: return (219,t) if t>7 else (32,(t<<4)|7)
    if b==GRAY and t<8: return 220,(t<<4)|b
    if b<8: return 223,(b<<4)|t
    if t<8: return 220,(t<<4)|b
    return 223,((b&7)<<4)|t

moon(8,20,5.3)
ship()
bank(40,3.2,16,3,CYAN,LCYAN)
bank(44,3.2,10,8,GRAY,WHITE)
lettering(2)
random.seed(8)
for _ in range(46):
    x,y=random.randrange(W),random.randrange(0,19)
    if x<46 or y<7: stars[x,y]=(250 if random.random()<.7 else 249,random.choice((7,15,11)))

cells=[cell(x,y) for y in range(24) for x in range(W)]
runs=[]
for c in cells:
    if runs and runs[-1][1]==c and runs[-1][0]<32: runs[-1][0]+=1
    else: runs.append([1,c])
data=[]
for n,(ch,attr) in runs: data+=[GLYPHS.index(ch)<<5|(n-1),attr]
here=os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here,'..','src','ART.H'),'w',newline='\n') as f:
    f.write("/* Title scene from art/title.py. Each run is glyph<<5 | length-1, then colour. */\n")
    f.write("static const unsigned char scene[]={\n")
    for i in range(0,len(data),20): f.write("    "+",".join(map(str,data[i:i+20]))+",\n")
    f.write("    0,0\n};\n")
print(len(runs),"runs,",len(data),"bytes",file=sys.stderr)
if len(sys.argv)>1:
    with open(sys.argv[1],'wb') as f:
        for c in cells: f.write(bytes(c))
        f.write(bytes((32,7))*80)
