/* Host-side tests. No DOS headers, timing, world data or display required. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "GAME.H"
#include "PLANS.H"

static Game game,checkpoint;
/* A fake screen. Nothing may need clipping, the last row, or a control code,
   which an ELKS terminal would obey instead of showing. */
static unsigned screen[80*24];
void spot(int at,unsigned cell)
{
    assert(at>=0 && at<80*24);
    assert((cell&255)>=32 && (cell&255)!=127 && cell<0x8000u);
    screen[at]=cell;
}
void text(int x,int y,const char *s,int color)
{
    assert(x>=0 && x+(int)strlen(s)<=80 && y>=0 && y<24);
    while(*s)spot(y*80+x++,CELL(*s++,color));
}
void fill(int x,int y,const char *s,int color,int width)
{
    int n=(int)strlen(s);
    assert(n<=width && x+width<=80);
    text(x,y,s,color);
    for(;n<width;n++)spot(y*80+x+n,CELL(' ',color));
}
static void wipe(void)
{
    int i;
    for(i=0;i<80*24;i++)screen[i]=CELL(' ',7);
    fresh=1;
}
/* The game repaints only what can change. That must match a full repaint. */
static void repaint(int room)
{
    static unsigned live[80*24];
    static int shown=-1;
    int at;
    if(shown<0)wipe();
    else memcpy(screen,live,sizeof(live));
    fresh=shown!=room;
    shown=room;
    draw_ship(&game);
    memcpy(live,screen,sizeof(live));
    wipe();
    draw_ship(&game);
    for(at=0;at<80*24;at++)if(live[at]!=screen[at]) {
        fprintf(stderr,"FAIL  stale cell at %d,%d: %04x should be %04x\n",at%80,at/80,live[at],screen[at]);
        assert(0);
    }
    fresh=0;
}

static void check(void)
{
    int x,y,live=0;
    assert(inside(game.px,game.py));
    assert(!game.enemy[game.py][game.px] && !game.barrel[game.py][game.px]);
    assert(game.ship.hero.hp>=0 && game.ship.hero.hp<=ship_maxhp(&game));
    for(y=0;y<GH;y++)for(x=0;x<GW;x++) {
        assert(!!game.enemy[y][x]==!!game.ship.hp[y][x]);
        if(game.enemy[y][x]) {
            assert(!game.barrel[y][x]);
            live++;
        }
    }
    assert(game.monsters==live+game.cleared);
    repaint(game.room);
    wipe();
    log_screen(&game);
    fresh=0;
}

static void play(const char *keys)
{
    while(*keys) {
        ship_key(&game,*keys++,0);
        check();
    }
}

/* All links must be reciprocal, with capacity for every enemy and keg. */
static void layouts(void)
{
    int i,j,y,x,actors,kegs,chests=0,links[DECKS][DECKS];
    char c;
    memset(links,0,sizeof(links));
    for(i=0;i<DECKS;i++) {
        actors=kegs=0;
        for(y=0;y<GH;y++) {
            assert(strlen(plans[i][y])==GW);
            for(x=0;x<GW;x++) {
                c=plans[i][y][x];
                if(c>='0' && c<'0'+DECKS)links[i][c-'0']++;
                if(c=='o')kegs++;
                if(c=='*')chests++;
                if(!x||!y||x==GW-1||y==GH-1)assert(c=='#'||c=='~');
                if(strchr("HRGMBTCX",c))actors++;
            }
        }
        assert(actors<=MAX_ACTORS && kegs<=MAX_ACTORS);
    }
    assert(chests==CHESTS);
    for(i=0;i<DECKS;i++)for(j=0;j<DECKS;j++) {
        assert(links[i][j]==links[j][i] && links[i][j]<=1);
        if(i==j)assert(!links[i][j]);
    }
    puts("PASS  Map sizes, enemy and keg capacity, reciprocal hatches");
}

static void voyage(void)
{
    Ship *p=&game.ship;
    Hero *h=&p->hero;
    FILE *f=fopen("tests/seed42.txt","rb");
    int ch,n=0,i,visits=0,bombs=0,searches=0,prior;
    assert(f);
    for(i=-1;i<2;i++){bell=i;wipe();title_screen(NULL);}
    wipe();guide_screen();
    board_ship(&game,42);
    check();
    while((ch=fgetc(f))!=EOF) {
        if(ch=='\r'||ch=='\n')continue;
        n++;
        prior=game.room;
        if(ch==' ')bombs++;
        if(ch=='s')searches++;
        ship_key(&game,ch,0);
        check();
        if(game.room!=prior) {
            visits++;
            assert(game.tile[game.py][game.px]==LINK+prior);
            checkpoint=game;
            play(" wr");
            assert(!memcmp(h,&checkpoint.ship.hero,sizeof(Hero)));
            assert(!memcmp(game.tile,checkpoint.tile,sizeof(game.tile)));
            assert(!memcmp(game.barrel,checkpoint.barrel,sizeof(game.barrel)));
            assert(!memcmp(game.enemy,checkpoint.enemy,sizeof(game.enemy)));
            assert(!memcmp(p->hp,checkpoint.ship.hp,sizeof(p->hp)));
            assert(p->rng==checkpoint.ship.rng && p->turns==checkpoint.ship.turns);
            assert(game.px==checkpoint.px && game.py==checkpoint.py);
            if(prior==NEST)assert(game.tile[2][13]==LINK+NEST && h->charm);
            if(prior==VAULT)assert(game.tile[9][15]==LINK+VAULT && h->bracers);
        }
    }
    fclose(f);
    for(i=0;i<DECKS;i++)assert(p->maps[i].seen);
    assert(n==417 && visits==9 && bombs==19 && searches==2);
    assert(!strncmp(p->reply,"VOYAGE COMPLETE",15));
    assert(game.finished && p->turns==404 && h->hp==40 && ship_maxhp(&game)==42);
    assert(h->level==5 && h->xp==42 && !h->skill && h->finds==8);
    assert(h->sword==2 && h->guard==1 && h->powder==1);
    assert(h->blade && h->plate && h->ring && h->cloak && h->charm && h->bracers);
    assert(h->token && h->seal && h->key && h->stone && h->chains==2);
    wipe();dawn_screen(&game);
    play("r");
    assert(!game.finished && !game.room && !h->xp && !h->blade && h->level==1);
    puts("PASS  417 commands, all decks, retries, secrets, loot, training and victory");
}

static void safeguards(void)
{
    Ship *p=&game.ship;
    Hero *h=&p->hero;
    int seed,mask=0;
    board_ship(&game,42);
    game.px=20;game.py=8;
    play("m");
    assert(!game.room && !p->turns && game.py==8);
    assert(ship_locked(&game,HELM) && ship_locked(&game,SMUGGLERS));
    assert(ship_locked(&game,KEEL));
    h->key=1;
    assert(ship_locked(&game,SMUGGLERS));
    h->seal=1;
    assert(!ship_locked(&game,SMUGGLERS));
    h->chains=1;
    assert(ship_locked(&game,KEEL));
    play("r");
    game.px=18;game.py=7;
    play("j");
    assert(game.barrel[7][16] && game.px==17);
    play("r");
    assert(game.barrel[7][17] && game.px==26);
    game.px=18;game.py=7;h->bombs=0;
    play(" ");
    assert(game.blasts==2 && h->hp==MAX_HP);
    check();

    /* Go to the brig first, bomb the Berserker, then leave and return.
       Inventory, consumed loot and enemy deaths must persist. */
    board_ship(&game,42);
    game.px=6;game.py=7;
    play("i");
    assert(h->stone);
    game.px=3;game.py=8;play("m");
    assert(game.room==CARGO);
    while(game.enemy[2][6])detonate(&game,6,2);
    assert(h->key && h->xp>=3);
    game.px=25;game.py=4;play("i");
    assert(!game.room && game.tile[6][6]==FLOOR && h->key);
    play("im");
    assert(game.room==CARGO && !game.enemy[2][6]);
    assert(ship_locked(&game,SMUGGLERS));
    game.px=25;game.py=4;play("i");
    game.px=20;game.py=8;play("m");
    assert(game.room==CATAPULT && game.tile[2][13]==SEAM);
    detonate(&game,12,2);
    assert(game.tile[2][13]==LINK+NEST);
    play("r");
    assert(game.tile[2][13]==SEAM);

    for(seed=0;seed<64;seed++) {
        board_ship(&game,seed);
        game.px=26;game.py=3;
        play("i");
        assert(h->finds==1 && game.tile[2][26]==FLOOR);
        mask|=h->cloak?1:h->ring?2:h->whips>2?4:h->potions>1?8:16;
        checkpoint=game;
        play("r");
        game.px=26;game.py=3;
        play("i");
        assert(!memcmp(h,&checkpoint.ship.hero,sizeof(Hero)));
    }
    assert(mask==31);
    board_ship(&game,42);
    game.px=20;game.py=7;h->hp=1;
    for(seed=0;seed<20 && h->hp;seed++)play(".");
    assert(!h->hp && !game.finished);
    play("hr");
    assert(h->hp==MAX_HP && !p->turns);
    puts("PASS  Locks, keg chains, secret blast, revisits, loot seeds and death");
}

/* Save, damage and resume at every step of the recorded voyage. */
static void saves(void)
{
    static Save v,again;
    static Game other;
    Ship *p=&game.ship,*q=&other.ship;
    FILE *f=fopen("tests/seed42.txt","rb");
    int ch,n=0;
    assert(f);
    board_ship(&game,42);
    while((ch=fgetc(f))!=EOF) {
        if(ch=='\r'||ch=='\n')continue;
        ship_key(&game,ch,0);
        if(game.finished)break;
        ship_save(&game,&v);
        memset(&other,0x5a,sizeof(other));
        assert(ship_load(&other,&v));
        assert(!memcmp(game.tile,other.tile,sizeof(game.tile)));
        assert(!memcmp(game.enemy,other.enemy,sizeof(game.enemy)));
        assert(!memcmp(game.barrel,other.barrel,sizeof(game.barrel)));
        assert(!memcmp(p->hp,q->hp,sizeof(p->hp)));
        assert(!memcmp(&p->hero,&q->hero,sizeof(Hero)));
        assert(!memcmp(p->maps,q->maps,sizeof(p->maps)));
        ship_save(&other,&again);
        assert(!memcmp(&v,&again,sizeof(v)));
        /* Carry on from the copy, so the whole voyage is played resumed. */
        game=other;
        n++;
        ((unsigned char *)&v.hero)[n%(sizeof(v)-8)]^=1;
        assert(!ship_load(&other,&v));
    }
    fclose(f);
    assert(n==416 && game.finished && p->turns==404 && p->hero.hp==40);
    wipe();title_screen(&again);
    puts("PASS  Save, tamper check and resume at each of 416 steps");
}

/* Structural, same-version sanity checks are separate from checksum
   damage. No out-of-range record may change the destination game. */
static void seal_fixture(Save *v)
{
    const unsigned char *p=(const unsigned char *)&v->hero,*end=(const unsigned char *)(v+1);
    unsigned sum=0x5ea;
    while(p<end)sum=(sum*33u+*p++)&65535u;
    v->sum=sum;
}
static void invalid_record(void)
{
    static Save good,bad;
    static Game other,unchanged;
    int n;
    board_ship(&game,42);
    ship_save(&game,&good);
    memset(&unchanged,0,sizeof(unchanged));
    for(n=0;n<12;n++) {
        bad=good;
        switch(n) {
        case 0:bad.hero.level=0;break;
        case 1:bad.checkpoint.hp=MAX_HP+1;break;
        case 2:bad.here.count=MAX_ACTORS+1;break;
        case 3:bad.here.actor[0][2]=0;break;
        case 4:bad.here.actor[0][3]=0;break;
        case 5:bad.maps[GANGWAY].keg[0][0]=0;break;
        case 6:bad.px=0;break;
        case 7:bad.entry_y=0;break;
        case 8:bad.dx=bad.dy=0;break;
        case 9:bad.here.actor[1][0]=bad.here.actor[0][0];bad.here.actor[1][1]=bad.here.actor[0][1];break;
        case 10:bad.warning=1;break;
        case 11:bad.hero.chains=3;break;
        }
        seal_fixture(&bad);
        other=unchanged;
        assert(!ship_load(NULL,&bad)&&!ship_load(&other,&bad));
        assert(!memcmp(&other,&unchanged,sizeof(other)));
    }
    puts("PASS  bounded structural validation before any saved state is installed");
}

/* The cues drive sound and animation. A few that are easy to break. */
static void cues(void)
{
    Ship *p=&game.ship;
    int x,y,most=0;
    char buf[40];
    board_ship(&game,42);
    assert(p->cue&CUE_HATCH);
    game.px=18;game.py=7;play("j");
    assert(!p->cue);
    play(" ");
    assert((p->cue&CUE_BOMB) && p->by==7);
    for(y=0;y<GH;y++)for(x=0;x<GW;x++)if(game.flash[y][x]>most)most=game.flash[y][x];
    assert(most==2); /* the second keg goes off after the first */
    board_ship(&game,42);
    game.px=20;game.py=8;play("m");
    assert(p->cue==CUE_LOCKED);
    play("r");
    assert(game.retries==1 && p->cue==CUE_HATCH);
    /* A boss that also grants a level must still name its prize. */
    board_ship(&game,42);
    p->hero.stone=1;p->hero.xp=4;
    game.px=20;game.py=8;play("m");
    assert(game.room==CATAPULT);
    p->hp[13][20]=1;p->hero.hp=26;
    while(!p->hero.token) {
        assert(p->hero.hp);
        game.px=19;game.py=13;
        play("k");
    }
    assert(p->hero.level==2 && strstr(p->action,"token"));
    assert((p->cue&CUE_QUEST) && (p->cue&CUE_LEVEL) && p->hx==20 && p->hy==13);
    form(buf,"%d/%u %c%s %3d|%2d",-32,65535u,'x',"yz",7,123);
    assert(!strcmp(buf,"-32/65535 xyz   7|123"));
    puts("PASS  Blast rings, cues and boss messages");
}

static void press(int key,int n)
{
    Input in;
    while(n--) {
        input_reset(&in);
        if(key)input_key(&in,key,0);
        apply_controls(&game,&in);
        step(&game);
    }
}

static void classic(void)
{
    static const int bursts[3]={5,3,9};
    int r;
    reset(&game);
    for(r=0;r<3;r++) {
        assert(!game.ship.active && game.room==r && !game.finished);
        press(' ',1);press(0,11);
        assert(game.blasts==bursts[r]);
        press(r==2?'m':'i',r==0?3:4);
        press('k',r==1?2:3);
        assert(game.keys==1);
        press(r==2?'i':'m',r==0?3:4);
        press('k',r==1?23:22);
    }
    assert(game.finished && !game.retries);
    puts("PASS  Classic, three rooms without skip or retry");
}

int main(void)
{
    layouts();
    voyage();
    safeguards();
    saves();
    invalid_record();
    cues();
    classic();
    return 0;
}
