/* All game screens are 80x24 character cells. Nothing here knows how the
   cells reach the glass: see pc.c for that, and tests/play.c for a fake. */
#include <string.h>
#include "GAME.H"
#include "ART.H"

int fresh=1,stale,bell;
enum { SKY=0x10, HULL=6, OPEN=0x2F, SHUT=0x70, YOU=0x3F, BOSS=0x5F, FIRE=0x4E };
enum { FULL=219, HALF=221, HAZE=176, TIMBER=178, DOT=250, BAR=196, PIPE=179 };

static void rule(int y)
{
    int i;
    for(i=0;i<76;i++)spot(y*80+2+i,CELL(BAR,3));
}

static void put2(int at,unsigned a,unsigned b) { spot(at,a);spot(at+1,b); }

/* A two-column list of commands: the key bright, its meaning quiet. */
static void keys(int x,int y,const char *s)
{
    char key[2];
    key[1]=0;
    text(x,y,s,7);
    key[0]=*s;text(x,y,key,15);
    if(strlen(s)>9){key[0]=s[9];text(x+9,y,key,15);}
}

/* A caption and a value, and the next free column. */
static int stat(int x,const char *name,int n,int color)
{
    char buf[8];
    text(x,1,name,7);
    x+=strlen(name)+1;
    form(buf,"%d",n);
    fill(x,1,buf,n?color:12,4);
    return x+5;
}

/* ---- Title, field guide and ending ---- */

/* Unpack the title scene from row top down, recoloured through a table. */
static void picture(int top,const unsigned char *shade)
{
    static const unsigned char glyph[8]={32,219,220,223,177,250,249,176};
    const unsigned char *p=scene;
    int at=0,n;
    unsigned c,a;
    for(;at<24*80;p+=2) {
        a=p[1];
        if(shade)a=((shade[a>>4]&7)<<4)|shade[a&15];
        c=CELL(glyph[p[0]>>5],a);
        for(n=(p[0]&31)+1;n;n--,at++)if(at>=top)spot(at,c);
    }
}

void title_screen(const Save *v)
{
    char buf[48];
    picture(0,NULL);
    text(47,8,"A warship rides the night wind.",SKY|7);
    text(47,9,"Beneath its decks,",SKY|7);
    text(47,10,"a stolen blade calls",SKY|7);
    text(47,11,"the dead to the oars.",SKY|7);
    if(v) {
        form(buf,"C   Continue: deck %d, turn %u",v->room+1,v->turns);
        text(47,13,buf,SKY|14);
    }
    text(47,14,"1   Board the Ghost Ship",SKY|(v?15:14));
    text(47,15,"D   Demo / Learn to play",SKY|11);
    text(47,16,"?   Field guide",SKY|11);
    if(bell>=0)text(47,17,bell?"B   Sound is on":"B   Sound is off",SKY|11);
    text(47,bell>=0?18:17,"Esc Quit",SKY|11);
    text(52,19,"Based on StrangeMUD / Muse",SKY|3);
}

void guide_screen(void)
{
    rule(1);
    text(3,1," GHOST SHIP   /   FIELD GUIDE ",14);
    text(3,3,"FIND THE SOULBLADE",11);
    text(3,4,"Take L from the War Room. Step on >2 to reach deck 2, >4 for deck 4.",7);
    text(3,5,"Green hatches are open. Gray ones need a quest item. V shows your chart.",7);
    text(3,6,"Search beside a cracked wall (#:) with S or blast it open. $ is loot.",7);
    text(3,8,"ONE KEY, ONE TURN",11);
    text(3,9,"Arrows, keypad or I J K M move. U O N , go diagonally. 5 or . waits.",7);
    text(3,10,"Bump a foe to attack. Bump a wall to turn. Walk into [] to push it.",7);
    text(3,11,"Space throws up to 5 tiles. Bombs and kegs deal 2d6+2. You are immune.",7);
    text(3,12,"W sweeps for 1d4+3. H drinks for 2d4+4 HP. ! adds two bombs, w two sweeps.",7);
    text(3,14,"COMBAT AND GROWTH",11);
    text(3,15,"Roll d20 + bonus vs armor class. 1 misses. 20 adds a second damage die.",7);
    text(3,16,"The digit by a foe is its HP. A plus means 10 or more. Dodge red tiles.",7);
    text(3,17,"H Hunter   R Rider   G Guard   M Maiden   B Berserker   T Battlemaster",12);
    text(3,18,"C Captain  X Demos   The crew strikes in the four compass directions.",7);
    text(3,19,"Each level adds 4 max HP and a point. Use V to train. Max level is 5.",7);
    text(3,20,"Fallen? R restores the deck as you found it. Esc saves and quits.",7);
    rule(22);
    text(3,22," Any key  Back     Q  Title     Esc  Quit ",15);
}

/* The title scene again, at sunrise, with the story of the voyage. */
void dawn_screen(Game *s)
{
    static const unsigned char sunrise[16]={1,5,2,6,4,5,6,7,8,9,10,14,12,13,14,15};
    static const char *ranks[]={"Castaway","Deckhand","Boatswain","First Mate","Captain"};
    enum { AIR=0x50 };
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    char buf[48];
    int secrets=p->maps[NEST].seen+p->maps[VAULT].seen;
    int i,rank=secrets+(h->finds>=CHESTS)+!s->retries;
    picture(8*80,sunrise);
    for(i=0;i<80;i++)spot(6*80+i,CELL(177,0x01));
    for(i=0;i<80;i++)spot(7*80+i,CELL(177,0x15));
    text(25,2,"V O Y A G E   C O M P L E T E",15);
    text(7,4,"Demos falls, and the crew turns to mist. The Soulblade is yours.",14);
    text(47,9,"The anchor runs out through",AIR|15);
    text(47,10,"gold clouds. Daylight!",AIR|15);
    form(buf,"Rank      %s",ranks[rank]);text(47,12,buf,AIR|14);
    form(buf,"Turns     %u",p->turns);text(47,13,buf,AIR|15);
    form(buf,"Level     %d",h->level);text(47,14,buf,AIR|15);
    form(buf,"Chests    %d of %d",h->finds,CHESTS);text(47,15,buf,AIR|15);
    form(buf,"Secrets   %d of 2",secrets);text(47,16,buf,AIR|15);
    form(buf,"Retries   %d",s->retries);text(47,17,buf,AIR|15);
    text(47,19,"R Sail again   Q Title   Esc Quit",AIR|14);
}

/* ---- The deck ---- */

static const char *facing(Game *s)
{
    if(s->dy<0)return s->dx<0?"NW":s->dx>0?"NE":"N";
    if(s->dy>0)return s->dx<0?"SW":s->dx>0?"SE":"S";
    return s->dx<0?"W":"E";
}

static const char *detail(Game *s)
{
    static const char *lines[DECKS]={
        "A bell sounds below. The oars beat in time.",
        "The catapults are loaded with tombstones. One bears your name.",
        "Every spoke of the wheel points toward a different sun.",
        "Something drags an iron chain across the ceiling of the brig.",
        "Wax seals on the crates bear the crest of your home port.",
        "Black iron rings in the keel. The Soulblade drinks the light.",
        "Far below the clouds, the sea gleams like hammered silver.",
        "Each gold piece is stamped with the face of a drowned sailor."
    };
    if(s->tile[s->py][s->px]>=LINK)return "You stand on the return hatch. Step off and back to revisit that deck.";
    if(s->room==GANGWAY && s->px<10)return "A brass needle spins above a map of the stars.";
    return lines[s->room];
}

/* Both halves of every plain tile, in the order of the tile names. */
static const unsigned look[LINK][2]={
#define TWO(a,b,c) {CELL(a,c),CELL(b,c)}
    TWO(DOT,' ',8),   TWO(0,0,0),       TWO(':',':',7),   TWO(DOT,' ',8),
    TWO(0,0,0),       TWO(DOT,' ',8),   TWO('+',' ',10),  TWO(DOT,' ',8),
    TWO('w',' ',15),  TWO(DOT,' ',8),   TWO(DOT,' ',8),   TWO(DOT,' ',8),
    TWO('/','+',11),  TWO('A','+',11),  TWO('!',' ',14),  TWO('L','*',14),
    TWO('$','?',14),  TWO('f','+',11),  TWO('b','+',11),  TWO('#',':',0x60),
    TWO('&','&',14)
};

/* Hull, bulkheads and sky never change, so they are drawn once a deck. */
static void scenery(Game *s,int n,int at)
{
    const unsigned char *t=s->tile[0]+n;
    int x=n%GW,y=n/GW,h;
    unsigned a,b;
    if(*t==WALL) {
        /* The outer hull is solid. Bulkheads are planked. */
        h=!x||!y||x==GW-1||y==GH-1;
        if(!h)h=t[-1]==WATER||t[1]==WATER||t[-GW]==WATER||t[GW]==WATER||
            t[-GW-1]==WATER||t[1-GW]==WATER||t[GW-1]==WATER||t[GW+1]==WATER;
        a=b=CELL(h?FULL:TIMBER,HULL);
    } else {
        a=b=CELL(' ',SKY|3);
        h=x*7+y*13+s->room*5;
        if(h%11==0)a=CELL('~',SKY|3);
        else if(h%23==5)b=CELL('~',SKY|3);
        else if(h%17==3)a=CELL(DOT,SKY|15);
    }
    put2(at,a,b);
}

static int marks;           /* blast or flame drawn, to be rubbed out next turn */
static void square(Game *s,int n,int at)
{
    const unsigned char *tile=s->tile[0],*foe=s->enemy[0]+n,*hp=s->ship.hp[0];
    const unsigned char *keg=s->barrel[0],*flash=s->flash[0];
    unsigned a,b;
    int t=tile[n],me=n==s->py*GW+s->px;
    if(me) {
        a=s->ship.hero.hp?YOU:FIRE;
        b=CELL(s->dx>0?'>':s->dx<0?'<':s->dy<0?'^':'v',a);
        a=CELL('@',a);
    } else if(*foe) {
        t=hp[n];
        a=*foe>=BERSERKER?BOSS:12;
        b=CELL(t>9?'+':'0'+t,a);
        a=CELL(ship_glyph(*foe),a);
    } else if(keg[n]) {
        a=CELL('[',14);b=CELL(']',14);
    } else if(t>=LINK) {
        a=ship_locked(s,t-LINK)?SHUT:OPEN;
        b=CELL('1'+t-LINK,a);a=CELL('>',a);
    } else {
        a=look[t][0];b=look[t][1];
        if(flash[n]&&t==FLOOR){a=b=CELL('*',14);marks=1;}
    }
    if(s->ship.warning&&ship_danger(s,n%GW,n/GW)) {
        if(a==look[FLOOR][0])a=b='*';
        a=CELL(a,FIRE);b=CELL(b,FIRE);
        marks=1;
    }
    put2(at,a,b);
}

/* The index of the next pair of cells that differ, or a number past the end.
   This runs over the whole deck four times a turn, hence the string compare. */
#ifdef __WATCOMC__
extern int change(const unsigned char *a,const unsigned char *b,unsigned pairs);
#pragma aux change = "push ds" "pop es" "cld" "repe cmpsw" "mov ax,cx" "jne found" \
    "dec ax" "found:" parm [si] [di] [cx] value [ax] modify [cx si di es];
#else
static int change(const unsigned char *a,const unsigned char *b,unsigned pairs)
{
    while(pairs--){if(a[0]!=b[0]||a[1]!=b[1])return (int)pairs;a+=2;b+=2;}
    return -1;
}
#endif

/* What the deck looked like last time, one layer after another. */
static unsigned char past[4][GH*GW];

/* The screen offset of a tile. */
static int spot_of(int n) { return (3+n/GW)*80+2+n%GW*2; }

static void differences(Game *s,unsigned char *was,const unsigned char *is)
{
    const unsigned char *tile=s->tile[0];
    int n=0,left=GH*GW/2;
    while(left>0&&(left=change(was+n,is+n,left))>=0) {
        n=GH*GW-2-left*2;
        was[n]=is[n];was[n+1]=is[n+1];
        /* A pair never straddles two rows: GW is even. */
        if(tile[n]!=WALL&&tile[n]!=WATER)square(s,n,spot_of(n));
        n++;
        if(tile[n]!=WALL&&tile[n]!=WATER)square(s,n,spot_of(n));
        n++;
    }
}

static int torn[4],tears;
void mend(int n) { if(tears<4)torn[tears++]=n;else stale=1; }

static void draw_map(Game *s)
{
    enum { BUSY=CUE_BOMB|CUE_WHIP|CUE_HATCH|CUE_QUEST|CUE_FLAME|CUE_WARN };
    static int stood;
    const unsigned char *tile=s->tile[0];
    int n,x,at=3*80+2,me=s->py*GW+s->px;
    if(!fresh&&!stale&&!marks&&!(s->ship.cue&BUSY)) {
        differences(s,past[0],tile);
        differences(s,past[1],s->barrel[0]);
        differences(s,past[2],s->enemy[0]);
        differences(s,past[3],s->ship.hp[0]);
        while(tears){n=torn[--tears];square(s,n,spot_of(n));}
        square(s,stood,spot_of(stood));
        square(s,me,spot_of(me));
        stood=me;
        return;
    }
    marks=tears=0;
    for(n=0;n<GH*GW;at+=80-2*GW)for(x=GW;x;x--,n++,at+=2) {
        if(tile[n]!=WALL&&tile[n]!=WATER)square(s,n,at);
        else if(fresh)scenery(s,n,at);
    }
    memcpy(past[0],tile,GH*GW);
    memcpy(past[1],s->barrel[0],GH*GW);
    memcpy(past[2],s->enemy[0],GH*GW);
    memcpy(past[3],s->ship.hp[0],GH*GW);
    stood=me;stale=0;
}

/* A gauge with half-cell steps, green to yellow to red. */
static void gauge(int x,int y,int n,int top,int cells,int color)
{
    int i,at=y*80+x,lit=(n*2*cells+top-1)/top;
    if(!color)color=n*4<=top?12:n*2<=top?14:10;
    for(i=0;i<cells;i++,lit-=2)
        spot(at+i,lit>1?CELL(FULL,color):lit==1?CELL(HALF,color):CELL(DOT,8));
}

static void entry(int y,const char *glyph,int color,const char *name)
{
    text(64,y,glyph,color);
    fill(67,y,name,7,13);
}

static void deck_key(int room)
{
    static const char *glyph[DECKS]={"L*","#:","C+","B+","&&","**","f+","b+"};
    static const char *name[DECKS]={"Lodestone","Loose planks","The Captain","The Berserker",
        "Anchor chain","Flame strike","Dawn charm","Bracers"};
    static const unsigned char tint[DECKS]={14,0x60,BOSS,BOSS,14,FIRE,11,11};
    text(64,3,"DECK KEY",11);
    entry(4,"@>",YOU,"You, and aim");
    entry(5,"H5",12,"Foe, and HP");
    entry(6,"[]",14,"Powder keg");
    entry(7,"$?",14,"Treasure");
    entry(8,"+",10,"Draught");
    entry(9,"! w",14,"  Ammo, whip");
    text(66,9,"w",15);
    entry(10,">2",OPEN,"Open hatch");
    entry(11,">3",SHUT,"Locked");
    entry(12,glyph[room],tint[room],name[room]);
}

static int panel,prompted;
static void fallen(void)
{
    int i,j;
    panel=1;
    for(j=8;j<13;j++)for(i=17;i<47;i++)
        spot(j*80+i,CELL(j==8||j==12?205:i==17||i==46?186:' ',12));
    spot(8*80+17,CELL(201,12));spot(8*80+46,CELL(187,12));
    spot(12*80+17,CELL(200,12));spot(12*80+46,CELL(188,12));
    text(24,8," LOST  AT  SEA ",15);
    text(21,10,"Your lantern goes out.",7);
    text(20,11,"R  Retry deck   Q  Title",14);
}

/* Who and where, and what you carry. Most turns change none of it. */
static void status(Game *s)
{
    Hero *h=&s->ship.hero;
    char buf[24];
    int x,top=ship_maxhp(s);
    form(buf,"DECK %d",s->room+1);
    text(2,0,buf,15);
    text(31,0,"HP",7);
    gauge(34,0,h->hp,top,14,0);
    form(buf,"%d/%d",h->hp,top);
    fill(49,0,buf,h->hp<=8?12:10,6);
    form(buf,"AC %d",ship_ac(s));fill(56,0,buf,7,6);
    form(buf,"Lv %d",h->level);fill(63,0,buf,7,5);
    form(buf,ship_next(s)?"XP %d/%d":"XP %d",h->xp,ship_next(s));fill(69,0,buf,7,9);
    x=stat(2,"Bombs",h->bombs,14);
    x=stat(x,"Whip",h->whips,15);
    x=stat(x,"Potions",h->potions,10);
    text(x,1,"Aim",7);
    if(!s->ship.boss||s->finished)
        fill(55,1,s->finished?" Soulblade":h->blade?" Dancing Blade":" Cutlass",11,24);
}

void draw_ship(Game *s)
{
    static Hero was;
    static const char *goal,*hint,*place;
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    const unsigned char *foe=s->enemy[0],*hp=p->hp[0];
    const char *line;
    char buf[24];
    int i,x;
    if(panel&&h->hp){panel=0;fresh=1;}
    if(fresh||s->finished||memcmp(&was,h,sizeof(was))){was=*h;status(s);}
    line=ship_place(s);
    if(fresh||line!=place)fill(10,0,place=line,11,20);
    fill(40,1,facing(s),15,3);
    form(buf,"Turn %u",p->turns);fill(44,1,buf,7,11);
    if(p->boss&&!s->finished) {
        x=0;
        for(i=0;i<GW*GH;i++)if(foe[i]==DEMOS)x=hp[i];
        fill(55,1,"DEMOS",13,6);
        gauge(61,1,x,52,14,13);
        form(buf," %d",x);fill(75,1,buf,13,4);
    }
    draw_map(s);
    if(fresh) {
        rule(2);
        deck_key(s->room);
        keys(64,14,"W Whip   H Drink");
        keys(64,15,"S Search V Chart");
        keys(64,16,"R Retry  Q Title");
        keys(64,17,bell<0?"? Help":"? Help   B Sound");
        text(64,13,"Space",15);text(70,13,"Throw",7);
        rule(19);
    }
    line=ship_goal(s);
    if(fresh||line!=goal||s->finished||!h->hp||p->cue&(CUE_WARN|CUE_FLAME))
        fill(2,20,goal=line,s->finished?10:(!h->hp||p->warning)?12:14,76);
    fill(2,21,*p->action?p->action:detail(s),*p->action?15:7,76);
    fill(2,22,p->reply,7,76);
    if(!h->hp)fallen();
    line=!h->hp?"R  Retry     Q  Title     Esc  Save and quit":h->skill?
        "Train now   F  Fencing    P  Gunnery    T  Toughness    V  Details":
        "Arrows / IJKM  Move or attack     .  Wait     Esc  Save and quit";
    if(fresh||prompted||line!=hint)fill(2,23,hint=line,h->skill&&h->hp?14:3,76);
    prompted=0;
}

/* A question on the bottom row, until the next draw_ship(). */
void prompt(const char *s,int color)
{
    fill(2,23,s,color,76);
    prompted=1;
}

/* ---- Chart and character sheet ---- */

static void have(int x,int y,int got,const char *name)
{
    spot(y*80+x,CELL(got?251:DOT,got?10:8));
    text(x+2,y,name,got?15:7);
}

static void skill(int y,char key,const char *name,int level,const char *gain,int color,int ready)
{
    char buf[2];
    int i;
    buf[0]=key;buf[1]=0;
    text(3,y,buf,ready?15:7);
    text(7,y,name,color);
    for(i=0;i<4;i++)spot(y*80+18+i,i<level?CELL(254,color):CELL(DOT,8));
    text(25,y,gain,7);
}

void log_screen(Game *s)
{
    static const unsigned char cx[]={4,11,11,4,4,11,18,4},cy[]={4,4,6,6,8,8,4,10};
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    const unsigned char *tile=s->tile[0];
    char buf[80];
    int i,x,y,c,known,prior;
    rule(1);
    text(3,1," SHIP'S CHART ",11);
    form(buf," VOYAGE %u ",p->seed);text(60,1,buf,14);
    text(4,3,"DECKS",11);
    for(i=6;i<=8;i++)for(y=4;y<=8;y+=2)spot(y*80+i,CELL(BAR,3));
    for(i=13;i<=15;i++)spot(4*80+i+0,CELL(BAR,3));
    for(y=5;y<=9;y+=2)spot(y*80+4,CELL(PIPE,3));
    spot(5*80+11,CELL(PIPE,3));
    for(i=0;i<DECKS;i++) {
        known=i<NEST||p->maps[i].seen||p->maps[i==NEST?CATAPULT:SMUGGLERS].open;
        if(i>=NEST && s->room==(i==NEST?CATAPULT:SMUGGLERS)) {
            for(x=0;x<GW*GH;x++)if(tile[x]==LINK+i)known=1;
        }
        c=i==s->room?14:p->maps[i].seen?10:7;
        x=i<7?cx[i]:4;y=cy[i];
        spot(y*80+x,CELL(known?'1'+i:'?',i==s->room?YOU:c));
        form(buf,"%d %s",i+1,known?deck_name(i):"Uncharted");
        spot((i+4)*80+23,i==s->room?CELL('@',YOU):CELL(p->maps[i].seen?251:' ',10));
        text(25,i+4,buf,c);
    }
    text(48,3,"QUEST",11);
    have(48,4,h->stone,"Lodestone");have(62,4,h->token,"Bronze token");
    have(48,5,h->seal,"Wax seal");have(62,5,h->key,"Brig key");
    have(48,6,h->chains==2,"");form(buf,"Chains %d/2",h->chains);text(50,6,buf,h->chains==2?15:7);
    have(62,6,h->finds>=CHESTS,"");form(buf,"Chests %d/%d",h->finds,CHESTS);text(64,6,buf,7);
    text(48,8,"GEAR",11);
    have(48,9,1,h->blade?"Dancing Blade":"Cutlass");
    have(62,9,1,h->plate?"Silver plate":"Leather");
    if(h->ring)have(48,10,1,"Storm ring");
    if(h->cloak)have(62,10,1,"Hunter cloak");
    if(h->charm)have(48,11,1,"Dawn charm");
    if(h->bracers)have(62,11,1,"Bracers");
    rule(13);
    form(buf,"Level %d    HP %d/%d    AC %d",h->level,h->hp,ship_maxhp(s),ship_ac(s));
    text(3,14,buf,15);
    c=ship_next(s);
    if(c) {
        prior=h->level==1?0:h->level==2?5:h->level==3?13:23;
        text(40,14,"XP",7);
        gauge(43,14,h->xp>prior?h->xp-prior:0,c-prior,12,11);
        form(buf,"%d of %d",h->xp,c);text(57,14,buf,7);
    } else {
        form(buf,"XP %d   Highest level",h->xp);text(40,14,buf,10);
    }
    skill(16,'F',"Fencing",h->sword,"+1 to hit and +1 melee damage",11,h->skill);
    skill(17,'P',"Gunnery",h->powder,"+2 blast damage and two grenades",14,h->skill);
    skill(18,'T',"Toughness",h->guard,"+1 AC and restore up to 6 HP",10,h->skill);
    if(h->skill) {
        form(buf,"%d to spend. Press F, P or T to train.",h->skill);
        fill(3,20,buf,14,60);
    } else fill(3,20,c?"Crew grant 1 XP and bosses 3. Each level brings a training point.":
        "Nothing left to learn. Demos is waiting.",7,76);
    rule(22);
    text(3,22," Any key  Back    ?  Secret deck    Q  Title    Esc  Save and quit ",15);
}
