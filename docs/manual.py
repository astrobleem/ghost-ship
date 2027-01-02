#!/usr/bin/env python3
"""Rebuild MANUAL.TXT and MANUAL.PDF.

MANUAL.TXT is MANUAL.md in plain ASCII with DOS line endings. MANUAL.PDF is a
6 by 9 inch booklet whose shorter text lives here. It needs reportlab, Pillow
and the DejaVu fonts.
"""
import io,os,re,textwrap
ROOT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
at=lambda *p: os.path.join(ROOT,*p)

def plain(s):
    s=re.sub(r'\[([^\]]+)\]\((http[^)]+)\)',r'\1 (\2)',s)
    s=s.replace('**','').replace('`','')
    for a,b in (('\u2014','-'),('\u2013','-'),('\u2019',"'")): s=s.replace(a,b)
    s.encode('ascii')
    return s

def text():
    out=[]
    def para(s,indent=''):
        out.extend(textwrap.wrap(plain(s),76,subsequent_indent=indent,
                                 break_long_words=False,break_on_hyphens=False))
    for line in open(at('MANUAL.md'),encoding='utf-8').read().split('\n'):
        if line.startswith(('<a','![')): continue
        if line.startswith('#'):
            t=plain(line.lstrip('# '))
            out.extend([t,('=' if line.startswith('# ') else '-')*len(t)])
        elif line.startswith('|'):
            cells=[c.strip() for c in line.strip('|').split(' | ')]
            if set(line)<=set('|- ') or cells[0] in('Key','Symbol','Switch'): continue
            head=plain(cells[0].strip('| '));body=' '.join(c.strip('| ') for c in cells[1:])
            if len(head)<15: para(head.ljust(16)+body,' '*16)
            else: out.append(head);out.extend(textwrap.wrap(plain(body),76,initial_indent=' '*16,subsequent_indent=' '*16))
        elif re.match(r'(- |\d\. )',line): para(line,'   ' if line[0].isdigit() else '  ')
        else: para(line) if line else out.append('')
    s=re.sub(r'\n{3,}','\n\n','\n'.join(out).strip('\n'))+'\n'
    with open(at('MANUAL.TXT'),'w',newline='\r\n') as f: f.write(s)

def pdf():
    from PIL import Image
    from reportlab.pdfgen import canvas
    from reportlab.lib.colors import HexColor
    from reportlab.lib.utils import ImageReader
    from reportlab.lib.styles import ParagraphStyle
    from reportlab.pdfbase import pdfmetrics
    from reportlab.pdfbase.ttfonts import TTFont
    from reportlab.platypus import Paragraph,Table,TableStyle
    fonts='/usr/share/fonts/truetype/dejavu/'
    for n in ('DejaVuSans','DejaVuSans-Bold','DejaVuSerif-Bold'):
        pdfmetrics.registerFont(TTFont(n,fonts+n+'.ttf'))
    pdfmetrics.registerFontFamily('DejaVuSans',normal='DejaVuSans',bold='DejaVuSans-Bold')
    W,H,M=432,648,30
    INK,GOLD,BAND=HexColor('#22303c'),HexColor('#8a5a1c'),HexColor('#f4efe6')
    body=ParagraphStyle('b',fontName='DejaVuSans',fontSize=8.2,leading=12,textColor=INK)
    cell=ParagraphStyle('c',parent=body,fontSize=7.8,leading=10.2)
    bold=ParagraphStyle('k',parent=cell,fontName='DejaVuSans-Bold')
    c=canvas.Canvas(at('MANUAL.PDF'),pagesize=(W,H),invariant=1)
    c.setTitle('Ghost Ship - Instruction Manual');c.setAuthor('Astrobleem')
    def picture(path,w,quality):
        im=Image.open(at(path)).convert('RGB')
        if im.width>w: im=im.resize((w,im.height*w//im.width),Image.LANCZOS)
        if not quality: return ImageReader(im),im.size
        b=io.BytesIO();im.save(b,'JPEG',quality=quality);b.seek(0)
        return ImageReader(b),im.size
    im,_=picture('art/cover.png',1024,88)
    c.drawImage(im,0,0,W,H);c.showPage()
    y=[0]
    def page(n,title,sub):
        c.setFillColor(INK);c.setFont('DejaVuSans-Bold',6.6)
        c.drawString(M,H-30,'GHOST SHIP  \u2022  INSTRUCTION MANUAL')
        c.setStrokeColor(GOLD);c.setLineWidth(.7);c.line(M,H-38,W-M,H-38);c.line(M,32,W-M,32)
        c.setFillColor(INK);c.setFont('DejaVuSerif-Bold',20);c.drawString(M,H-66,title)
        c.setFillColor(GOLD);c.setFont('DejaVuSans',7.6);c.drawString(M,H-82,sub)
        c.setFont('DejaVuSans',6.8);c.drawString(M,20,'FIELD GUIDE');c.drawRightString(W-M,20,str(n))
        y[0]=H-94
    def put(f,gap=7):
        w,h=f.wrap(W-2*M,H)
        y[0]-=h
        assert y[0]>34,'page overflows'
        f.drawOn(c,M,y[0]);y[0]-=gap
    def p(s): put(Paragraph(s,body))
    def head(s):
        y[0]-=13;c.setFillColor(GOLD);c.setFont('DejaVuSans-Bold',9.6);c.drawString(M,y[0],s.upper());y[0]-=8
    def table(rows,first=104):
        t=Table([[Paragraph(a,bold),Paragraph(b,cell)] for a,b in rows],colWidths=[first,W-2*M-first])
        t.setStyle(TableStyle([('ROWBACKGROUNDS',(0,0),(-1,-1),[BAND,HexColor('#ffffff')]),
            ('LINEBELOW',(0,-1),(-1,-1),.7,GOLD),('VALIGN',(0,0),(-1,-1),'TOP'),
            ('TOPPADDING',(0,0),(-1,-1),2.4),('BOTTOMPADDING',(0,0),(-1,-1),3),('LEFTPADDING',(0,0),(-1,-1),5)]))
        put(t,6)
    page(2,'Board the ship','A haunted warship. Eight decks. One stolen blade.')
    p('Below the decks, the Soulblade calls to the dead. Find a way into the Black Keel, defeat Demos and break the curse. There is no need to race the clock: each successful move, attack, search, drink or wait advances a turn.')
    head('Getting started')
    p('DOS: Copy GHOST.COM to a directory and run it. ELKS: Install dos2elks, copy GHOST.COM and run <b>dos2elks GHOST.COM</b>. No game installer is required.')
    p('Press D for the live demo (any key returns to the title). Press 1 or Enter to start a new voyage, C to continue one, or ? for help.')
    head('Controls')
    table([('Arrows / I J K M / keypad 8 4 6 2','Move N, W, E or S; bump a foe to attack.'),
        ('7 9 1 3 / U O N ,','Move diagonally NW, NE, SW or SE.'),
        ('Space / W','Throw a grenade / sweep with whip.'),
        ('H / S','Drink a healing draught / search cracked boards.'),
        ('. or 5','Wait one turn.'),
        ('V','Open or close chart and character sheet.'),
        ('F / P / T','Train fencing, gunnery or toughness.'),
        ('R, then R again','Retry deck, or sail again after victory.'),
        ('B / ?','Sound on or off / field guide.'),
        ('Q','Title. Press C there to return to your voyage.'),
        ('Esc','Save the voyage and quit.')])
    head('Put in to port')
    p('Esc writes GHOST.SAV in the current directory, and C on the title takes you back to the same step. The save before it is kept as GHOST.BAK, in case GHOST.SAV is damaged. Both are deleted when you win. Leave the disk writable.')
    c.showPage()
    page(3,'Read the deck','Look at the chart. Know your crew.')
    p('You are @, with an arrow showing your aim. The top line shows HP, armor class (AC), level and XP. Supplies, aim and turns are below. Objectives and combat results appear at the bottom. Each dot on the deck is one tile.')
    im,(w,h)=picture('docs/ship.png',640,0)
    dh=(W-2*M)*h/w
    y[0]-=dh;c.drawImage(im,M,y[0],W-2*M,dh);y[0]-=7
    table([('H R G M','Hunters, riders, guards and maidens.'),
        ('T C B X','Battlemaster, captain, berserker and Demos.'),
        ('[] ! w','Keg / grenades / whip charges.'),('$? +','Treasure chest / healing draught.'),
        ('/+ A+','Dancing Blade / silver plate.'),('L* &amp;&amp;','Lodestone / anchor chains.'),
        ('#: ::','Cracked boards: search or blast. Crates: whip or blast.'),
        ('&gt;1 to &gt;8','Deck hatches; green open, gray locked.'),
        ('Red tiles','Demos\u2019 flame-strike warning: move clear.')])
    p('Enemies show remaining HP next to their letter. A + means at least ten. Press V to check visited decks and quest items.')
    c.showPage()
    page(4,'Find the Soulblade','Fight, explore and survive.')
    head('Fight smart')
    p('Bump a foe to attack; moving or bumping a wall changes aim. Combat rolls a d20 against AC: 1 misses and 20 adds a second damage die. Grenades travel up to five tiles. Push kegs or detonate them in a chain; you are immune to ordinary blasts. Whip sweeps clear rubble and hit nearby foes. Drink before HP gets too low. Step outside Demos\u2019 red cross to escape his flame strike. When you are badly hurt, keys typed ahead are thrown away.')
    head('Your voyage')
    for s in ('1. Find the lodestone in the War Room on the left of the Great Gangway. It opens the Catapult Deck and Cargo Hold.',
        '2. Collect the Battlemaster\u2019s token, the captain\u2019s seal and the Berserker\u2019s brig key. Check them on the chart.',
        '3. Release both anchor chains in Smugglers\u2019 Run to open the Black Keel.',
        '4. Explore the secret Crow\u2019s Nest and Treasury for relics. Defeat Demos and claim the Soulblade.'): p(s)
    head('Training')
    p('Treasure chest contents vary with the voyage. Crew grant XP; bosses grant more. Gain levels up to five and spend training points:')
    table([('F \u2013 Fencing','+1 to hit, +1 melee damage.'),('P \u2013 Gunnery','+2 blast damage and two grenades.'),
        ('T \u2013 Toughness','+1 AC and recover up to 6 HP.')],118)
    head('If you fall')
    p('Press R to restore the current deck and supplies to your arrival. Previously visited decks retain changes during a voyage.')
    head('Switches')
    table([('GHOST /Q','Start with the sound off.'),
        ('GHOST /S 42','Sail voyage 42. The chart shows each number.'),
        ('GHOST /B','Draw through the BIOS, if the display is unusual.'),
        ('GHOST /V','Skip the CGA snow wait on cards that never snow.')],118)
    c.showPage();c.save()

text();pdf()
