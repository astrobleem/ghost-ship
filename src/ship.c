/* Ghost Ship. Keep only changes to each deck in RAM. */
#include <stdio.h>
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
    for(y=s->py-1;y<=s->py+1;y++)for(x=s->px-1;x<=s->px+1;x++)
        if(inside(x,y)&&s->tile[y][x]==SEAM)return 1;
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
        return h->seal?"Take >4 to the hold. The brig is northwest.":
            ">2 Catapults for the captain's seal route. >4 Cargo for the brig key.";
    case CATAPULT:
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
static void remember(Game *s)
{
    Deck *d=&s->ship.maps[s->room];
    int x,y,n;
    unsigned char *a;
    memset(d,0,sizeof(*d));
    d->seen=1;
    for(y=0;y<GH;y++)for(x=0;x<GW;x++) {
        n=y*GW+x;
        if(s->tile[y][x]==FLOOR)d->cleared[n/8]|=(unsigned char)(1u<<(n%8));
        if(s->tile[y][x]>=LINK+NEST)d->open=1;
        if(s->enemy[y][x]) {
            a=d->actor[d->count++];
            a[0]=(unsigned char)x;a[1]=(unsigned char)y;
            a[2]=s->enemy[y][x];a[3]=s->ship.hp[y][x];
        }
        if(s->barrel[y][x]) {
            a=d->keg[d->kegs++];
            a[0]=(unsigned char)x;a[1]=(unsigned char)y;
        }
    }
}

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

static void restore(Game *s)
{
    Ship *p=&s->ship;
    Deck *d=&p->maps[s->room];
    int x,y,n,i;
    unsigned char *a;
    char c;
    memset(s->enemy,0,sizeof(s->enemy));
    memset(s->barrel,0,sizeof(s->barrel));
    memset(p->hp,0,sizeof(p->hp));
    memset(s->flash,0,sizeof(s->flash));
    s->blasts=s->cleared=s->monsters=p->warning=0;
    p->boss=s->room==KEEL;
    p->hero=p->checkpoint;p->rng=p->entry_rng;p->turns=p->entry_turn;
    s->px=p->entry_x;s->py=p->entry_y;
    s->dx=s->px<12?1:s->px>17?-1:0;s->dy=s->dx?0:-1;
    for(y=0;y<GH;y++)for(x=0;x<GW;x++) {
        c=plans[s->room][y][x];n=y*GW+x;
        s->tile[y][x]=(unsigned char)((d->cleared[n/8]&(1u<<(n%8)))?
            FLOOR:tile_for(c,d->open));
        if(d->seen)continue;
        if(c=='o')s->barrel[y][x]=1;
        for(i=HUNTER;i<=DEMOS;i++)if(c==foes[i].mark) {
            s->enemy[y][x]=(unsigned char)i;
            p->hp[y][x]=(unsigned char)foes[i].hp;
            s->monsters++;
        }
    }
    if(d->seen) {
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
    } else remember(s);
    p->reply[0]=0;
    sprintf(p->action,"%s. Checkpoint set. V opens your chart and character sheet.",deck_name(s->room));
}

static void enter(Game *s,int room,int from)
{
    Ship *p=&s->ship;
    int x,y;
    char mark=from<0?'@':(char)('0'+from);
    if(from>=0)remember(s);
    s->room=room;
    for(y=0;y<GH;y++)for(x=0;x<GW;x++)if(plans[room][y][x]==mark) {
        p->entry_x=x;p->entry_y=y;
    }
    if(!p->maps[room].seen)heal(s,room==KEEL?10:4);
    p->checkpoint=p->hero;p->entry_rng=p->rng;p->entry_turn=p->turns;
    restore(s);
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
    sprintf(s->ship.action,"A secret hatch slides open to the %s!",deck_name(s->tile[y][x]-LINK));
}

/* Explicit 16-bit wrap makes a recorded voyage portable to the host tests. */
static int die(Ship *p,int sides)
{
    p->rng=(p->rng*25173u+13849u)&65535u;
    return 1+(int)((p->rng>>4)%sides);
}

static int hard_at(Game *s,int x,int y)
{
    int t;
    if(!inside(x,y))return 1;
    t=s->tile[y][x];
    return t==WALL || t==WATER || t==SEAM || t==RUBBLE;
}

static int corner(Game *s,int x,int y,int dx,int dy)
{
    return dx && dy && (hard_at(s,x+dx,y)||hard_at(s,x,y+dy));
}

static void wound(Game *s,int x,int y,int damage)
{
    Ship *p=&s->ship;
    int kind=s->enemy[y][x];
    if(damage<p->hp[y][x]) {
        p->hp[y][x]-=(unsigned char)damage;
        return;
    }
    s->enemy[y][x]=p->hp[y][x]=0;
    s->cleared++;
    p->hero.xp+=kind>=BERSERKER?3:1;
    if(ship_next(s) && p->hero.xp>=ship_next(s)) {
        p->hero.level++;
        p->hero.skill++;
        heal(s,6);
    }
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
        strcpy(p->reply,"EPISODE I COMPLETE     R  Sail again     Q  Title     Esc  Quit");
    } else sprintf(p->action,"%s falls.  %d damage.",foes[kind].name,damage);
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
        sprintf(s->ship.action,"Blast hits %s for %d.  %d HP left.",
            foes[s->enemy[y][x]].name,damage,s->ship.hp[y][x]-damage);
    wound(s,x,y,damage);
}

static void melee(Game *s,int x,int y)
{
    Ship *p=&s->ship;
    const Foe *f=&foes[s->enemy[y][x]];
    int roll=die(p,20),bonus=p->hero.blade?6:4,sides=p->hero.blade?8:6,damage;
    bonus+=p->hero.sword+p->hero.ring;
    if(roll==1 || (roll!=20 && roll+bonus<f->ac)) {
        sprintf(p->action,"Miss! d20 %d + %d vs %s AC %d.  %d HP left.",
            roll,bonus,f->name,f->ac,p->hp[y][x]);
        return;
    }
    damage=die(p,sides)+(p->hero.blade?3:1)+p->hero.sword+p->hero.bracers*2;
    if(roll==20)damage+=die(p,sides);
    sprintf(p->action,"%s d20 %d + %d vs %s AC %d.  %d damage, %d HP left.",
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

static void hurt(Hero *h,int n) { h->hp=h->hp>n ? h->hp-n : 0; }

static void swing(Ship *p,int kind,int ac)
{
    const Foe *f=&foes[kind];
    int roll=die(p,20),damage;
    if(roll==1 || (roll!=20 && roll+f->bonus<ac)) {
        sprintf(p->reply,"%s misses. d20 %d + %d vs AC %d.",f->name,roll,f->bonus,ac);
        return;
    }
    damage=die(p,f->die);
    if(roll==20)damage+=die(p,f->die);
    hurt(&p->hero,damage);
    sprintf(p->reply,"%s %s for %d. d20 %d + %d vs AC %d.",
        f->name,roll==20?"crits":"hits",damage,roll,f->bonus,ac);
}

static void flame(Game *s)
{
    Ship *p=&s->ship;
    int save,damage;
    if(ship_danger(s,s->px,s->py)) {
        save=die(p,20)+3;
        damage=die(p,8)+2;
        if(save>=13)damage/=2;
        if(p->hero.charm)damage/=2;
        hurt(&p->hero,damage);
        sprintf(p->reply,"Flame strike! DEX %d vs 13. %s  You lose %d HP.",
            save,save>=13?"Saved!":"Failed.",damage);
    } else strcpy(p->reply,"The planks turn to ash where you stood.");
    p->warning=0;
}

static const int vx[]={0,-1,1,0},vy[]={-1,0,0,1};

/* Shortest walking distance, so a guard hears you through a doorway but
   not across a sealed bulkhead. Use one field for all actors this turn. */
static void distances(Game *s,unsigned char d[GH][GW])
{
    int q[GH*GW],head=0,tail=1,x,y,nx,ny,i;
    memset(d,255,GH*GW);
    d[s->py][s->px]=0;
    q[0]=s->py*GW+s->px;
    while(head<tail) {
        x=q[head]%GW;y=q[head++]/GW;
        if(d[y][x]>=6 && !s->ship.boss)continue;
        for(i=0;i<4;i++) {
            nx=x+vx[i];ny=y+vy[i];
            if(hard_at(s,nx,ny)||s->barrel[ny][nx]||d[ny][nx]!=255)continue;
            d[ny][nx]=(unsigned char)(d[y][x]+1);
            q[tail++]=ny*GW+nx;
        }
    }
}

static void enemies(Game *s)
{
    Ship *p=&s->ship;
    unsigned char d[GH][GW];
    int x,y,i,nx,ny,kind,before=p->hero.hp,attacks=0;
    if(p->boss) {
        if(p->warning){flame(s);return;}
        if(p->boss==3) {
            p->boss=1;p->warning=1;p->fx=s->px;p->fy=s->py;
            strcpy(p->reply,"Demos raises his hand. Move clear of ** before your turn ends!");
            return;
        }
        p->boss++;
    }
    distances(s,d);
    for(y=1;y<GH-1 && p->hero.hp;y++)for(x=1;x<GW-1 && p->hero.hp;x++) {
        kind=s->enemy[y][x];
        if(!kind||d[y][x]==255)continue;
        if(d[y][x]==1) {
            swing(p,kind,ship_ac(s));
            attacks++;
        } else if((p->turns&1)||kind==RIDER||kind==DEMOS) {
            for(i=0;i<4;i++) {
                nx=x+vx[i];ny=y+vy[i];
                if(d[ny][nx]>=d[y][x]||s->enemy[ny][nx]||s->tile[ny][nx]>=LINK)continue;
                s->enemy[ny][nx]=(unsigned char)kind;
                p->hp[ny][nx]=p->hp[y][x];
                s->enemy[y][x]=p->hp[y][x]=0;
                d[ny][nx]=255; /* cannot act twice */
                break;
            }
        }
    }
    if(attacks>1)sprintf(p->reply,"%d enemies attack. You lose %d HP.",attacks,before-p->hero.hp);
}

void ship_key(Game *s,int ch,int scan)
{
    Input in;
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    int spent=0,hp,x,y,level=h->level;
    input_reset(&in);
    input_key(&in,ch,scan);
    if(in.retry) {
        if(s->finished)board_ship(s,p->rng);
        else restore(s);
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
            sprintf(p->action,"You drink a draught and regain %d HP.",h->hp-hp);
            spent=1;
        }
    } else if(ch=='.'||ch=='5')spent=1;
    if(spent!=1)return;
    if(level!=h->level && !s->finished)
        sprintf(p->action,"Level %d! +4 max HP. Train F fencing, P gunnery or T toughness.",h->level);
    p->turns++;
    if(!s->finished)enemies(s);
}
