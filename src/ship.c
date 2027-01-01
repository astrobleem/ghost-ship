/* Ghost Ship. Keep only changes to each deck in RAM. */
#include <stdarg.h>
#include <limits.h>
#include <string.h>
#include "GAME.H"
#include "PLANS.H"

typedef struct {
    char mark;
    const char *name;
    int hp,ac,bonus,die;
} Foe;
static const Foe foes[] = {
    {' ', "",              0, 0,0,0},
    {'H', "Dawn Hunter",   5,11,2,4},
    {'R', "Dawn Rider",    7,12,3,6},
    {'G', "Oar Guard",     8,12,3,6},
    {'M', "Dawn Maiden",  10,13,4,6},
    {'B', "Berserker",    19,14,5,8},
    {'T', "Battlemaster", 20,14,5,8},
    {'C', "Captain",      25,15,6,8},
    {'X', "Demos",        52,16,8,10}
};
static const int ranks[]={0,5,13,23,35,0};
/* Tiles nothing can walk or see through. */
static const unsigned char solid[LINK+DECKS]={0,1,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};

/* Just enough of sprintf: %d %u %c %s, and a one-digit width for numbers. */
char *form(char *out,const char *f,...)
{
    va_list ap;
    char digits[6];
    const char *p;
    unsigned v;
    int n,width;
    char *o=out;
    va_start(ap,f);
    for(;*f;f++) {
        if(*f!='%'){*o++=*f;continue;}
        width=0;
        if(*++f>='0'&&*f<='9')width=*f++-'0';
        if(*f=='s'){for(p=va_arg(ap,const char *);*p;)*o++=*p++;continue;}
        v=va_arg(ap,unsigned);
        if(*f=='c'){*o++=(char)v;continue;}
        if(*f=='d'&&(int)v<0){*o++='-';v=0u-v;}
        n=0;
        do digits[n++]=(char)('0'+v%10u);while((v/=10u)!=0);
        while(width-->n)*o++=' ';
        while(n)*o++=digits[--n];
    }
    va_end(ap);
    *o=0;
    return out;
}
char ship_glyph(int enemy) { return foes[enemy].mark; }
int ship_ac(Game *s)
{
    Hero *h=&s->ship.hero;
    return (h->plate?16:13)+h->guard+h->cloak;
}
int ship_maxhp(Game *s) { return MAX_HP+4*(s->ship.hero.level-1); }
int ship_next(Game *s) { return ranks[s->ship.hero.level]; }
static void heal(Game *s,int n)
{
    Hero *h=&s->ship.hero;
    h->hp+=n;
    if(h->hp>ship_maxhp(s))h->hp=ship_maxhp(s);
}

const char *deck_name(int n)
{
    static const char *names[DECKS]={"Great Gangway","Catapult Deck","The Helm",
        "Cargo Hold","Smugglers' Run","Black Keel","Crow's Nest","Treasury"};
    return names[n];
}

const char *ship_place(Game *s)
{
    if(s->room==GANGWAY && s->px<10)return s->px<=5?"Officers' Quarters":"War Room";
    if(s->room==CARGO && s->py<5 && s->px<12)return "The Brig";
    return deck_name(s->room);
}

/* Displayed numbers are one-based. Only gates on the outward trip lock. */
int ship_locked(Game *s,int target)
{
    Hero *h=&s->ship.hero;
    if(target==CATAPULT || target==CARGO)return !h->stone;
    if(target==HELM)return !h->token;
    if(target==SMUGGLERS)return !h->seal || !h->key;
    if(target==KEEL)return h->chains<2;
    return 0;
}

int ship_near(Game *s)
{
    int x,y;
    const unsigned char *t=&s->tile[s->py-1][s->px-1];
    for(y=3;y;y--,t+=GW-3)for(x=3;x;x--)if(*t++==SEAM)return 1;
    return 0;
}

const char *ship_goal(Game *s)
{
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    if(s->finished)return "Demos falls. You take the Soulblade and lower the anchor. Daylight!";
    if(!h->hp)return "Lost at sea. R restores this deck to the moment you arrived.";
    if(p->boss)return p->warning ?
        "Flame strike! Get clear of the red cross. Try a diagonal step." :
        "Slay Demos for the Soulblade. His cloak halves blast damage.";
    if(ship_near(s))return "A draft through the timber! Press S to find the passage.";
    switch(s->room) {
    case GANGWAY:
        if(!h->stone)return "Find L in the War Room on the left. It unlocks >2 and >4.";
        if(h->seal&&h->key)return "Seal and key in hand. Take >4, then >5 below the western bay.";
        if(h->seal)return "Take >4 to the hold. The brig is northwest.";
        return h->key?"Key in hand. Take >2. The captain's seal lies past the catapults.":
            ">2 Catapults for the captain's seal route. >4 Cargo for the brig key.";
    case CATAPULT:
        if(h->seal)return "Take >3, then >4 to the Cargo Hold.";
        return h->token?"Take >3 to the Helm. A draft stirs on the upper left platform.":
            "Hunt T in the southeast for the helm token. Watch for cracked boards.";
    case HELM:
        return h->seal?"Take >4 to the Cargo Hold.":"Defeat Captain C at the wheel and take his seal.";
    case CARGO:
        if(!h->key)return "The Berserker B in the northwest brig carries the key.";
        if(!h->token)return "Key found. Return via >1 and take >2 to the Catapult Deck.";
        if(!h->seal)return "Key found. Use >3 to get the captain's seal.";
        return "Key and seal ready. Take >5 below the western cargo bay.";
    case SMUGGLERS:
        if(!h->chains)return "Step on both & chains to free the keel. One lies north, one south.";
        if(h->chains==1)return "One & chain left. A hollow wall hides a fortune near the center.";
        return "Take >6 in the northeast to fight Demos. Pack potions!";
    case NEST:return h->charm?"Dawn charm secured. >2 returns to the catapults.":
        "Cross the rigging for the dawn charm (f).";
    default:return h->bracers?"Bracers secured. >5 returns to the smugglers.":
        "Break the keg line. Recover the bracers (b) from the vault.";
    }
}

/* One cleared-cell bit per map position plus live actors and movable kegs.
   The current deck record stays frozen as the retry point until departure. */
static void pack(Game *s,Deck *d)
{
    /* One short loop for each layer: an 8086 has few registers to spare. */
    const unsigned char *cell=s->tile[0],*end=cell+GH*GW,*hp=s->ship.hp[0];
    unsigned char *a,*cleared=d->cleared,bit=1;
    int n;
    memset(d,0,sizeof(*d));
    d->seen=1;
    while(cell<end) {
        if(!*cell)*cleared|=bit; /* FLOOR */
        else if(*cell>=LINK+NEST)d->open=1;
        cell++;
        bit<<=1;
        if(!bit){bit=1;cleared++;}
    }
    for(cell=s->enemy[0],n=0;n<GH*GW;n++)if(cell[n]) {
        a=d->actor[d->count++];
        a[0]=(unsigned char)(n%GW);a[1]=(unsigned char)(n/GW);
        a[2]=cell[n];a[3]=hp[n];
    }
    for(cell=s->barrel[0],n=0;n<GH*GW;n++)if(cell[n]) {
        a=d->keg[d->kegs++];
        a[0]=(unsigned char)(n%GW);a[1]=(unsigned char)(n/GW);
    }
}

static void remember(Game *s) { pack(s,&s->ship.maps[s->room]); }

static int tile_for(char c,int open)
{
    if(c>='0' && c<'0'+DECKS)
        return c>='0'+NEST && !open ? SEAM : LINK+(c-'0');
    switch(c) {
    case '#': return WALL;
    case '~': return WATER;
    case ':': return RUBBLE;
    case 'L': return STONE;
    case '+': return GEM;
    case '!': return POWDER;
    case 'w': return WHIP;
    case '/': return BLADE;
    case 'A': return PLATE;
    case '*': return CHEST;
    case 'f': return CHARM;
    case 'b': return BRACERS;
    case '&': return CHAIN;
    }
    return FLOOR;
}

/* Lay out the current deck from its plan and a record of what changed. */
static void unpack(Game *s,const Deck *d)
{
    Ship *p=&s->ship;
    int x,y,n,i;
    const unsigned char *a;
    unsigned char *tile;
    const char *plan;
    char c;
    memset(s->enemy,0,sizeof(s->enemy));
    memset(s->barrel,0,sizeof(s->barrel));
    memset(p->hp,0,sizeof(p->hp));
    memset(s->flash,0,sizeof(s->flash));
    s->blasts=s->cleared=s->monsters=0;
    tile=s->tile[0];
    for(y=0;y<GH;y++)for(x=0,plan=plans[s->room][y];x<GW;x++) {
        /* Nine tiles in ten are one of these. */
        while((c=*plan++)=='.'||c=='#'||c=='~') {
            *tile++=(unsigned char)(c=='.'?FLOOR:c=='#'?WALL:WATER);
            x++;
        }
        if(!c)break;
        n=y*GW+x;
        *tile++=(unsigned char)((d->cleared[n/8]&(1u<<(n%8)))?
            FLOOR:tile_for(c,d->open));
        if(d->seen)continue;
        if(c=='o')s->barrel[y][x]=1;
        for(i=HUNTER;i<=DEMOS;i++)if(c==foes[i].mark) {
            s->enemy[y][x]=(unsigned char)i;
            p->hp[y][x]=(unsigned char)foes[i].hp;
            s->monsters++;
        }
    }
    if(!d->seen)return;
    for(i=0;i<d->count;i++) {
        a=d->actor[i];
        s->enemy[a[1]][a[0]]=a[2];
        p->hp[a[1]][a[0]]=a[3];
    }
    s->monsters=d->count;
    for(i=0;i<d->kegs;i++) {
        a=d->keg[i];
        s->barrel[a[1]][a[0]]=1;
    }
}

static void restore(Game *s)
{
    Ship *p=&s->ship;
    Deck *d=&p->maps[s->room];
    unpack(s,d);
    p->warning=0;
    p->boss=s->room==KEEL;
    p->hero=p->checkpoint;p->rng=p->entry_rng;p->turns=p->entry_turn;
    s->px=p->entry_x;s->py=p->entry_y;
    s->dx=s->px<12?1:s->px>17?-1:0;s->dy=s->dx?0:-1;
    if(!d->seen)remember(s);
    p->reply[0]=0;
    form(p->action,"%s. Checkpoint set. V opens your chart and character sheet.",deck_name(s->room));
}

static const char magic[4]={'G','S','V','1'};
static unsigned checksum(const Save *v)
{
    const unsigned char *b=(const unsigned char *)&v->hero,*end=(const unsigned char *)(v+1);
    unsigned sum=0x5ea;
    while(b<end)sum=(sum*33u+*b++)&65535u;
    return sum;
}

void ship_save(Game *s,Save *v)
{
    Ship *p=&s->ship;
    memset(v,0,sizeof(*v));
    memcpy(v->magic,magic,sizeof(magic));
    v->hero=p->hero;v->checkpoint=p->checkpoint;
    memcpy(v->maps,p->maps,sizeof(v->maps));
    pack(s,&v->here);
    v->seed=p->seed;v->rng=p->rng;v->turns=p->turns;
    v->entry_rng=p->entry_rng;v->entry_turn=p->entry_turn;
    v->room=s->room;v->px=s->px;v->py=s->py;v->dx=s->dx;v->dy=s->dy;
    v->boss=p->boss;v->warning=p->warning;v->fx=p->fx;v->fy=p->fy;
    v->entry_x=p->entry_x;v->entry_y=p->entry_y;
    v->cleared=s->cleared;v->retries=s->retries;
    v->sum=checksum(v);
}

/* The rules assume interior coordinates, bounded live actors and a
   sane hero. Validate the complete simulated state before unpacking. */
static int interior(int x,int y)
{
    return x>0&&x<GW-1&&y>0&&y<GH-1;
}
static int bounded(int n,int max) { return n>=0&&n<=max; }
static int valid_hero(const Hero *h)
{
    if(h->level<1||h->level>5||!bounded(h->hp,MAX_HP+4*(h->level-1))||
       !bounded(h->xp,3*MAX_ACTORS*DECKS)||h->xp<ranks[h->level-1]||
       (ranks[h->level]&&h->xp>=ranks[h->level])||
       !bounded(h->skill,4)||!bounded(h->sword,4)||!bounded(h->powder,4)||
       !bounded(h->guard,4)||h->skill+h->sword+h->powder+h->guard!=h->level-1||
       !bounded(h->bombs,255)||!bounded(h->whips,255)||!bounded(h->potions,255)||
       !bounded(h->chains,2)||!bounded(h->finds,CHESTS))return 0;
    return bounded(h->blade,1)&&bounded(h->plate,1)&&bounded(h->stone,1)&&
       bounded(h->token,1)&&bounded(h->seal,1)&&bounded(h->key,1)&&
       bounded(h->charm,1)&&bounded(h->bracers,1)&&bounded(h->ring,1)&&bounded(h->cloak,1);
}
static int record_tile(const Deck *d,int room,int x,int y)
{
    int n=y*GW+x;
    char c=plans[room][y][x];
    if(c!='.'&&c!='#'&&c!='~'&&(d->cleared[n/8]&(1u<<(n%8))))return FLOOR;
    return tile_for(c,d->open);
}
static int taking_cell(const Deck *d,int x,int y)
{
    int i;
    for(i=0;i<d->count;i++)if(d->actor[i][0]==x&&d->actor[i][1]==y)return 1;
    for(i=0;i<d->kegs;i++)if(d->keg[i][0]==x&&d->keg[i][1]==y)return 1;
    return 0;
}
static int valid_deck(const Deck *d,int room)
{
    int i,j,x,y,t;
    const unsigned char *a,*b;
    if(d->count>MAX_ACTORS||d->kegs>MAX_ACTORS||d->seen>1||d->open>1)return 0;
    if(!d->seen) {
        if(d->count||d->kegs||d->open)return 0;
        for(i=0;i<sizeof(d->cleared);i++)if(d->cleared[i])return 0;
        return 1;
    }
    for(i=0;i<d->count;i++) {
        a=d->actor[i];x=a[0];y=a[1];
        if(!interior(x,y)||a[2]<HUNTER||a[2]>DEMOS||!a[3]||a[3]>foes[a[2]].hp)return 0;
        t=record_tile(d,room,x,y);
        if(solid[t]||t>=LINK)return 0;
        for(j=0;j<i;j++){b=d->actor[j];if(b[0]==x&&b[1]==y)return 0;}
    }
    for(i=0;i<d->kegs;i++) {
        a=d->keg[i];x=a[0];y=a[1];
        if(!interior(x,y)||record_tile(d,room,x,y)!=FLOOR)return 0;
        for(j=0;j<d->count;j++){b=d->actor[j];if(b[0]==x&&b[1]==y)return 0;}
        for(j=0;j<i;j++){b=d->keg[j];if(b[0]==x&&b[1]==y)return 0;}
    }
    return 1;
}
static int valid_save(const Save *v)
{
    int i,r=v->room,x=v->entry_x,y=v->entry_y;
    char ch;
    if(r<0||r>=DECKS||!interior(v->px,v->py)||!interior(x,y)||
       v->dx<-1||v->dx>1||v->dy<-1||v->dy>1||(!v->dx&&!v->dy)||
       !bounded(v->warning,1)||v->retries<0||
       !valid_hero(&v->hero)||!valid_hero(&v->checkpoint))return 0;
    if(r==KEEL?(v->boss<1||v->boss>3):v->boss!=0)return 0;
    if(v->warning&&(r!=KEEL||v->boss!=1||!interior(v->fx,v->fy)))return 0;
    if(!v->warning&&(v->fx||v->fy)&&!interior(v->fx,v->fy))return 0;
#if UINT_MAX > 65535u
    if(v->seed>65535u||v->rng>65535u||v->entry_rng>65535u)return 0;
#endif
    for(i=0;i<DECKS;i++)if(!valid_deck(&v->maps[i],i))return 0;
    if(!v->maps[r].seen||!v->here.seen||!valid_deck(&v->here,r)||
       !bounded(v->cleared,MAX_ACTORS-v->here.count))return 0;
    ch=plans[r][y][x];
    if(ch!='@'&&(ch<'0'||ch>='0'+DECKS))return 0;
    if(solid[record_tile(&v->maps[r],r,x,y)]||taking_cell(&v->maps[r],x,y)||
       solid[record_tile(&v->here,r,v->px,v->py)]||taking_cell(&v->here,v->px,v->py))return 0;
    return 1;
}

/* Refuses a damaged or foreign record and leaves the game untouched. */
int ship_load(Game *s,const Save *v)
{
    Ship *p;
    if(memcmp(v->magic,magic,sizeof(magic))||v->sum!=checksum(v)||!valid_save(v))return 0;
    if(!s)return 1;
    p=&s->ship;
    memset(s,0,sizeof(*s));
    p->active=1;
    memcpy(p->maps,v->maps,sizeof(p->maps));
    s->room=v->room;
    unpack(s,&v->here);
    p->hero=v->hero;p->checkpoint=v->checkpoint;
    p->seed=v->seed;p->rng=v->rng;p->turns=v->turns;
    p->entry_rng=v->entry_rng;p->entry_turn=v->entry_turn;
    s->px=v->px;s->py=v->py;s->dx=v->dx;s->dy=v->dy;
    p->boss=v->boss;p->warning=v->warning;p->fx=v->fx;p->fy=v->fy;
    p->entry_x=v->entry_x;p->entry_y=v->entry_y;
    s->cleared=v->cleared;s->monsters+=v->cleared;s->retries=v->retries;
    p->cue=CUE_HATCH;
    form(p->action,"Back aboard at turn %u. V opens your chart and character sheet.",p->turns);
    return 1;
}

static void enter(Game *s,int room,int from)
{
    Ship *p=&s->ship;
    int at;
    char mark=from<0?'@':(char)('0'+from);
    if(from>=0)remember(s);
    s->room=room;
    at=(int)((const char *)memchr(plans[room],mark,sizeof(plans[room]))-plans[room][0]);
    p->entry_x=at%(GW+1);p->entry_y=at/(GW+1);
    if(!p->maps[room].seen)heal(s,room==KEEL?10:4);
    p->checkpoint=p->hero;p->entry_rng=p->rng;p->entry_turn=p->turns;
    restore(s);
    p->cue|=CUE_HATCH;
}

void board_ship(Game *s,unsigned seed)
{
    Hero *h=&s->ship.hero;
    memset(s,0,sizeof(*s));
    s->ship.active=1;
    s->ship.seed=s->ship.rng=seed&65535u;
    h->level=1;h->hp=MAX_HP;h->potions=1;h->bombs=3;h->whips=2;
    enter(s,0,-1);
    strcpy(s->ship.action,"A ship drifts above the clouds. Somewhere below, the Soulblade sings.");
    strcpy(s->ship.reply,"Silver plate lies in the turret below. V opens the chart. ? for help.");
}

/* Chest contents depend on the voyage seed and position, never the order
   of visits, combat rolls or retries. Duplicate relics become supplies. */
static void loot(Game *s,int x,int y)
{
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    unsigned r=(p->seed^(s->room*719u+y*GW+x))&65535u;
    r=((r*25173u+13849u)&65535u)>>12;
    h->finds++;
    if(r<2 && !h->ring) {
        h->ring=1;strcpy(p->action,"Treasure! A storm ring grants +1 to hit.");
    } else if(r<4 && !h->cloak) {
        h->cloak=1;strcpy(p->action,"Treasure! A hunter's cloak grants +1 AC.");
    } else if(r<8) {
        h->bombs+=3;strcpy(p->action,"A powder box holds three grenades.");
    } else if(r<12) {
        h->potions+=2;strcpy(p->action,"A surgeon's chest holds two healing draughts.");
    } else {
        h->whips+=3;h->bombs++;strcpy(p->action,"A gunner's kit holds three sweeps and a grenade.");
    }
}

static void train(Game *s,int ch)
{
    Hero *h=&s->ship.hero;
    if(!h->skill){strcpy(s->ship.action,"Gain a level to train. V shows your progress.");return;}
    h->skill--;
    s->ship.cue|=CUE_LEVEL;
    if(ch=='f') {
        h->sword++;strcpy(s->ship.action,"Fencing trained. +1 to hit and +1 melee damage.");
    } else if(ch=='p') {
        h->powder++;h->bombs+=2;strcpy(s->ship.action,"Gunnery trained. +2 blast damage and two grenades.");
    } else {
        h->guard++;heal(s,6);strcpy(s->ship.action,"Toughness trained. +1 AC and recover up to 6 HP.");
    }
}

static void reveal(Game *s,int x,int y)
{
    s->tile[y][x]=(unsigned char)tile_for(plans[s->room][y][x],1);
    form(s->ship.action,"A secret hatch slides open to the %s!",deck_name(s->tile[y][x]-LINK));
    s->ship.cue|=CUE_FOUND;
}

/* Explicit 16-bit wrap makes a recorded voyage portable to the host tests. */
static int die(Ship *p,int sides)
{
    p->rng=(p->rng*25173u+13849u)&65535u;
    return 1+(int)((p->rng>>4)%sides);
}

static int hard_at(Game *s,int x,int y)
{
    return !inside(x,y)||solid[s->tile[y][x]];
}

static int corner(Game *s,int x,int y,int dx,int dy)
{
    return dx && dy && (hard_at(s,x+dx,y)||hard_at(s,x,y+dy));
}

static void wound(Game *s,int x,int y,int damage)
{
    Ship *p=&s->ship;
    int kind=s->enemy[y][x];
    p->cue|=CUE_HIT;
    if(damage<p->hp[y][x]) {
        p->hp[y][x]-=(unsigned char)damage;
        return;
    }
    p->cue|=CUE_KILL;
    s->enemy[y][x]=p->hp[y][x]=0;
    s->cleared++;
    p->hero.xp+=kind>=BERSERKER?3:1;
    if(ship_next(s) && p->hero.xp>=ship_next(s)) {
        p->hero.level++;
        p->hero.skill++;
        p->cue|=CUE_LEVEL;
        heal(s,6);
    }
    if(kind>=BERSERKER)p->cue|=CUE_QUEST;
    if(kind==BATTLEMASTER) {
        p->hero.token=1;
        strcpy(p->action,"Battlemaster slain! His bronze token admits you to the Helm.");
    } else if(kind==CAPTAIN) {
        p->hero.seal=1;
        strcpy(p->action,"You prise the wax seal from the captain's glove.");
    } else if(kind==BERSERKER) {
        p->hero.key=1;
        strcpy(p->action,"The Berserker drops the brig key. You catch it before it hits the grate.");
    } else if(kind==DEMOS) {
        s->finished=1;
        p->warning=0;
        strcpy(p->action,"The crew turns to mist. The anchor chain runs out into the clouds.");
        strcpy(p->reply,"VOYAGE COMPLETE     R  Sail again     Q  Title     Esc  Quit");
    } else form(p->action,"%s falls.  %d damage.",foes[kind].name,damage);
}

void ship_blast(Game *s,int x,int y)
{
    int damage;
    if(s->tile[y][x]==SEAM)reveal(s,x,y);
    if(!s->enemy[y][x]||s->finished)return;
    damage=die(&s->ship,6);
    damage+=die(&s->ship,6)+2+2*s->ship.hero.powder;
    if(s->enemy[y][x]==DEMOS)damage=(damage+1)/2;
    if(damage<s->ship.hp[y][x])
        form(s->ship.action,"Blast hits %s for %d.  %d HP left.",
            foes[s->enemy[y][x]].name,damage,s->ship.hp[y][x]-damage);
    wound(s,x,y,damage);
}

static void melee(Game *s,int x,int y)
{
    Ship *p=&s->ship;
    const Foe *f=&foes[s->enemy[y][x]];
    int roll=die(p,20),bonus=p->hero.blade?6:4,sides=p->hero.blade?8:6,damage;
    bonus+=p->hero.sword+p->hero.ring;
    p->hx=x;p->hy=y;
    if(roll==1 || (roll!=20 && roll+bonus<f->ac)) {
        form(p->action,"Miss! d20 %d + %d vs %s AC %d.  %d HP left.",
            roll,bonus,f->name,f->ac,p->hp[y][x]);
        p->cue|=CUE_MISS;
        return;
    }
    damage=die(p,sides)+(p->hero.blade?3:1)+p->hero.sword+p->hero.bracers*2;
    if(roll==20)damage+=die(p,sides);
    form(p->action,"%s d20 %d + %d vs %s AC %d.  %d damage, %d HP left.",
        roll==20?"Crit!":"Hit!",roll,bonus,f->name,f->ac,damage,p->hp[y][x]-damage);
    wound(s,x,y,damage);
}

/* 0 is free (including facing a wall), 1 spends a turn, 2 changes scenes. */
static int walk(Game *s,int dx,int dy)
{
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    int x=s->px+dx,y=s->py+dy,bx=x+dx,by=y+dy,t;
    s->dx=dx;s->dy=dy;
    if(!inside(x,y) || corner(s,s->px,s->py,dx,dy))return 0;
    t=s->tile[y][x];
    if(t>=LINK) {
        if(ship_locked(s,t-LINK)) {
            p->cue|=CUE_LOCKED;
            strcpy(p->action,t==LINK+HELM?"Locked. T on the Catapult Deck has the helm token.":
                t==LINK+SMUGGLERS?"Locked. Bring both the brig key and the captain's seal.":
                t==LINK+KEEL?"The two anchor chains hold this hatch shut.":
                "Sealed by a magnet. Find L in the War Room.");
            return 0;
        }
        enter(s,t-LINK,s->room);
        return 2;
    }
    if(hard_at(s,x,y)) {
        if(t==RUBBLE)strcpy(p->action,"Crates block this route. W or a grenade will break them.");
        return 0;
    }
    if(s->enemy[y][x]) {melee(s,x,y);return 1;}
    if(s->barrel[y][x]) {
        if((dx&&dy)||!inside(bx,by)||s->tile[by][bx]!=FLOOR||
           s->barrel[by][bx]||s->enemy[by][bx])return 0;
        s->barrel[y][x]=0;s->barrel[by][bx]=1;
        strcpy(p->action,"The powder keg rolls across the planks.");
    }
    if(t!=FLOOR)p->cue|=t==GEM||t==WHIP||t==POWDER||t==CHEST?CUE_ITEM:CUE_QUEST;
    switch(t) {
    case GEM: h->potions++;strcpy(p->action,"Healing draught. H restores 2d4 + 4 HP."); break;
    case WHIP: h->whips+=2;strcpy(p->action,"Two more whip sweeps. W strikes all adjacent foes."); break;
    case POWDER: h->bombs+=2;strcpy(p->action,"Black powder! You pack two grenades."); break;
    case BLADE: h->blade=1;strcpy(p->action,"Dancing Blade equipped. Base +6 to hit, 1d8 + 3 damage."); break;
    case PLATE: h->plate=1;strcpy(p->action,"Silver plate equipped. +3 AC."); break;
    case STONE: h->stone=1;strcpy(p->action,"Lodestone secured. Two hatches groan open."); break;
    case CHEST: loot(s,x,y); break;
    case CHAIN:
        h->chains++;
        strcpy(p->action,"You cast off an anchor chain. The ship rises a hundred feet.");
        break;
    case CHARM:
        h->charm=1;strcpy(p->action,"Dawn charm! The sun shields you from half of Demos' fire.");break;
    case BRACERS:
        h->bracers=1;strcpy(p->action,"Bracers of speed! +2 to melee and whip damage.");break;
    }
    s->px=x;s->py=y;
    s->tile[y][x]=FLOOR;
    return 1;
}

static int throw_bomb(Game *s)
{
    int x=s->px,y=s->py,dx=s->dx,dy=s->dy,i;
    Ship *p=&s->ship;
    if(!p->hero.bombs) {
        if(inside(x+dx,y+dy)&&s->barrel[y+dy][x+dx]&&!corner(s,x,y,dx,dy)) {
            strcpy(p->action,"You spark the keg at arm's length.");
            p->cue|=CUE_BOMB;p->bx=x+dx;p->by=y+dy;
            detonate(s,x+dx,y+dy);
            return 1;
        }
        strcpy(p->action,"No bombs. Face an adjacent keg to spark it or find ! powder.");
        return 0;
    }
    p->hero.bombs--;
    for(i=0;i<5;i++) {
        if(corner(s,x,y,dx,dy)||hard_at(s,x+dx,y+dy))break;
        x+=dx;y+=dy;
        if(s->enemy[y][x]||s->barrel[y][x])break;
    }
    strcpy(p->action,"Boom! The hull shakes.");
    p->cue|=CUE_BOMB;p->bx=x;p->by=y;
    detonate(s,x,y);
    return 1;
}

static int sweep(Game *s)
{
    int x,y,dx,dy;
    Ship *p=&s->ship;
    if(!p->hero.whips){strcpy(p->action,"No whip charges. Look for w.");return 0;}
    p->hero.whips--;
    strcpy(p->action,"Your whip cracks across the deck.");
    p->cue|=CUE_WHIP;
    for(dy=-1;dy<=1;dy++)for(dx=-1;dx<=1;dx++) {
        x=s->px+dx;y=s->py+dy;
        if(!inside(x,y)||corner(s,s->px,s->py,dx,dy))continue;
        if(s->tile[y][x]==RUBBLE)s->tile[y][x]=FLOOR;
        if(hard_at(s,x,y))continue;
        s->flash[y][x]=1;
        if(s->enemy[y][x])wound(s,x,y,die(p,4)+3+2*p->hero.bracers);
    }
    return 1;
}


static int ab(int n) { return n<0 ? -n : n; }
int ship_danger(Game *s,int x,int y)
{
    return s->ship.warning && ab(x-s->ship.fx)+ab(y-s->ship.fy)<=1;
}

static void hurt(Ship *p,int n)
{
    if(n)p->cue|=CUE_HURT;
    p->hero.hp=p->hero.hp>n?p->hero.hp-n:0;
}

static void swing(Ship *p,int kind,int ac)
{
    const Foe *f=&foes[kind];
    int roll=die(p,20),damage;
    if(roll==1 || (roll!=20 && roll+f->bonus<ac)) {
        form(p->reply,"%s misses. d20 %d + %d vs AC %d.",f->name,roll,f->bonus,ac);
        return;
    }
    damage=die(p,f->die);
    if(roll==20)damage+=die(p,f->die);
    hurt(p,damage);
    form(p->reply,"%s %s for %d. d20 %d + %d vs AC %d.",
        f->name,roll==20?"crits":"hits",damage,roll,f->bonus,ac);
}

static void flame(Game *s)
{
    Ship *p=&s->ship;
    int save,damage;
    p->cue|=CUE_FLAME;
    if(ship_danger(s,s->px,s->py)) {
        save=die(p,20)+3;
        damage=die(p,8)+2;
        if(save>=13)damage/=2;
        if(p->hero.charm)damage/=2;
        hurt(p,damage);
        form(p->reply,"Flame strike! DEX %d vs 13. %s  You lose %d HP.",
            save,save>=13?"Saved!":"Failed.",damage);
    } else strcpy(p->reply,"The planks turn to ash where you stood.");
    p->warning=0;
}

/* North, west, east, south. Every deck is ringed with wall or sky, so a
   neighbour of any cell an actor can stand on is still on the map. */
static const int around[]={-GW,-1,1,GW};

/* Shortest walking distance, so a guard hears you through a doorway but
   not across a sealed bulkhead. Use one field for all actors this turn. */
static void distances(Game *s,unsigned char *d)
{
    const unsigned char *tile=s->tile[0],*keg=s->barrel[0];
    int q[GH*GW],*head=q,*tail=q,at,to,i;
    unsigned char next,limit=s->ship.boss?254:6;
    memset(d,255,GH*GW);
    at=s->py*GW+s->px;
    d[at]=0;
    *tail++=at;
    while(head<tail) {
        at=*head++;
        if(d[at]>=limit)continue;
        next=(unsigned char)(d[at]+1);
        for(i=0;i<4;i++) {
            to=at+around[i];
            if(d[to]!=255||solid[tile[to]]||keg[to])continue;
            d[to]=next;
            *tail++=to;
        }
    }
}

static void enemies(Game *s)
{
    enum { END=(GH-1)*GW };
    Ship *p=&s->ship;
    unsigned char d[GH*GW],*foe=s->enemy[0],*hp=p->hp[0];
    const unsigned char *tile=s->tile[0];
    int at,to,i,kind,before=p->hero.hp,attacks=0;
    if(p->boss) {
        if(p->warning){flame(s);return;}
        if(p->boss==3) {
            p->boss=1;p->warning=1;p->fx=s->px;p->fy=s->py;
            p->cue|=CUE_WARN;
            strcpy(p->reply,"Demos raises his hand. Move clear of ** before your turn ends!");
            return;
        }
        p->boss++;
    }
    distances(s,d);
    foe[END]=1;             /* a watchman on the last row stops the search */
    for(at=GW;p->hero.hp;at++) {
        while(!foe[at])at++;
        if(at>=END)break;
        kind=foe[at];
        if(d[at]==255)continue;
        if(d[at]==1) {
            swing(p,kind,ship_ac(s));
            attacks++;
        } else if((p->turns&1)||kind==RIDER||kind==DEMOS) {
            for(i=0;i<4;i++) {
                to=at+around[i];
                if(d[to]>=d[at]||foe[to]||tile[to]>=LINK)continue;
                foe[to]=(unsigned char)kind;
                hp[to]=hp[at];
                foe[at]=hp[at]=0;
                d[to]=255; /* cannot act twice */
                break;
            }
        }
    }
    foe[END]=0;
    if(attacks>1)form(p->reply,"%d enemies attack. You lose %d HP.",attacks,before-p->hero.hp);
}

void ship_key(Game *s,int ch,int scan)
{
    Input in;
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    int spent=0,hp,x,y,level=h->level;
    input_reset(&in);
    input_key(&in,ch,scan);
    p->cue=0;
    if(in.retry) {
        if(s->finished)board_ship(s,p->rng);
        else {restore(s);s->retries++;p->cue=CUE_HATCH;}
        return;
    }
    if(s->finished||!h->hp)return;
    memset(s->flash,0,sizeof(s->flash));
    p->action[0]=p->reply[0]=0;
    if(ch>='A' && ch<='Z')ch+='a'-'A';
    if(ch=='f'||ch=='p'||ch=='t'){train(s,ch);return;}
    if(ch=='s') {
        if(!ship_near(s)){strcpy(p->action,"Solid timber. Search beside a cracked wall (#:).");return;}
        for(y=s->py-1;y<=s->py+1;y++)for(x=s->px-1;x<=s->px+1;x++)
            if(inside(x,y)&&s->tile[y][x]==SEAM)reveal(s,x,y);
        spent=1;
    }
    else if(in.dx||in.dy)spent=walk(s,in.dx,in.dy);
    else if(in.weapon==1)spent=throw_bomb(s);
    else if(in.weapon==2)spent=sweep(s);
    else if(ch=='h'||ch=='H') {
        if(!h->potions||h->hp==ship_maxhp(s))strcpy(p->action,"No draught needed or none left.");
        else {
            hp=h->hp;
            h->potions--;
            heal(s,die(p,4)+4);
            heal(s,die(p,4));
            form(p->action,"You drink a draught and regain %d HP.",h->hp-hp);
            p->cue|=CUE_DRINK;
            spent=1;
        }
    } else if(ch=='.'||ch=='5')spent=1;
    if(spent!=1)return;
    /* A boss's dying words name the prize. The hint row announces the level. */
    if(level!=h->level && !(p->cue&CUE_QUEST))
        form(p->action,"Level %d! +4 max HP. Train F fencing, P gunnery or T toughness.",h->level);
    p->turns++;
    if(!s->finished)enemies(s);
}
