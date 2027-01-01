/* Host-side tests. No DOS headers, timing, world data or display required. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "GAME.H"
#include "PLANS.H"

static Game game,checkpoint;
/* Check that none of the game screens needs clipping or the last row. */
void text(int x,int y,const char *s,int color)
{
    assert(x>=0 && x+(int)strlen(s)<=80);
    assert(y>=0 && y<24 && color>=0 && color<16);
}
void pair(int x,int y,char a,char b,int color)
{
    char buf[3];
    buf[0]=a;buf[1]=b;buf[2]=0;
    text(x,y,buf,color);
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
    draw_ship(&game);
    log_screen(&game);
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
    int i,j,y,x,actors,kegs,links[DECKS][DECKS];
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
                if(strchr("HRGMBTCX",c))actors++;
            }
        }
        assert(actors<=MAX_ACTORS && kegs<=MAX_ACTORS);
    }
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
    title_screen();
    guide_screen();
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
    classic();
    return 0;
}
