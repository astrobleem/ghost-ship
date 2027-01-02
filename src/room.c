/* Scenes, keys and effects. The rules are in ship.c and the PC is in pc.c. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "GAME.H"
#include "PC.H"
/* In Watcom's tiny model the COM startup reads this variable independently
   of the linker's stack directive. Keep both set to 4 KiB. */
unsigned _stacksize=4096;
static Game game;
static Save held;           /* the voyage you can go back to */
static int voyage;          /* held is good... */
static int unsaved,on_disk; /* ...but GHOST.SAV is behind it, or exists at all */
enum { TITLE, SHIP, GUIDE, CHART, DAWN };
static int scene,shown=-1,deck=-1;
static enum { NOTHING, RETRY, LEAVE, LOSE, REPLACE } asked;
static int clouds,lamp,painted;

/* A short demonstration runs the ordinary ship engine on a fixed voyage. Your
   own is packed away in held meanwhile and is not disturbed. */
static int demo;
static unsigned demo_clock;
static const struct { char key; const char *note; } demo_steps[]={
    {0,"You are @. Each move is one turn."},
    {'j',"J or Left moves and aims west."},
    {'j',"The crew moves when you move."},
    {'j',"The digit beside a foe is its HP."},
    {' ',"Space throws a grenade the way you face."},
    {'j',"Bump into a foe to attack with your blade."},
    {'j',"Green hatches are open. Gray ones are locked."},
    {'w',"W sweeps every foe beside you with your whip."},
    {' ',"A grenade sets off powder kegs in a chain."},
    {'V',"V opens the quest chart and character sheet."},
    {'V',"Board with 1 or Enter to start your voyage."}
};
#define DEMO_STEPS (sizeof(demo_steps)/sizeof(demo_steps[0]))

static void render(void)
{
    if(scene!=shown){wipe();shown=scene;deck=game.room;}
    else if(scene==SHIP&&deck!=game.room){fresh=1;deck=game.room;}
    switch(scene) {
    case TITLE:
        title_screen(voyage?&held:NULL);
        clouds=0;
        if(asked==REPLACE)fill(47,19,"Give up that voyage?  Y / N",0x4F,33);
        else if(asked==LOSE)fill(47,19,"Cannot save. Quit anyway?  Y / N",0x4F,33);
        break;
    case GUIDE: guide_screen();break;
    case CHART: log_screen(&game);break;
    case DAWN: dawn_screen(&game);break;
    case SHIP:
        draw_ship(&game);
        if(asked==RETRY)prompt("Go back to your arrival on this deck?  R again  Yes    Any other key  No",14);
        else if(asked==LEAVE)prompt("Save your voyage and leave?  Y  Yes    Any other key  Stay aboard",14);
        else if(asked==LOSE)prompt("GHOST.SAV cannot be written. Quit and lose this voyage?  Y / N",12);
        break;
    }
    fresh=0;painted=1;
    if(demo) {
        prompt(demo_steps[demo-1].note,14);
        text(66,23,"Any key: title",11);
    }
    flush();
}

/* ---- Effects ---- */

/* Every effect plays over the old picture, then render() shows the outcome.
   A waiting key cuts them all short, so a held arrow never lags. */
static const unsigned char got_item[]={30,8,24,8,18,14,0};
static const unsigned char got_prize[]={47,18,36,18,28,18,24,40,0};
static const unsigned char went_below[]={90,10,110,10,140,10,180,20,0};
static const unsigned char is_locked[]={200,14,1,8,200,20,0};
static const unsigned char missed[]={22,3,26,3,32,3,0};
static const unsigned char landed[]={90,4,140,5,70,4,0};
static const unsigned char killed[]={60,6,85,6,120,8,170,12,0};
static const unsigned char took_hit[]={130,8,190,10,240,14,0};
static const unsigned char grew[]={36,14,28,14,24,14,18,36,0};
static const unsigned char beware[]={40,18,52,18,40,18,52,18,0};
static const unsigned char drank[]={60,6,50,6,56,6,44,6,50,6,36,12,0};
static const unsigned char revealed[]={71,12,60,12,50,12,42,12,35,30,0};

static int place(int x,int y) { return (y+3)*80+2+x*2; }
static void tint(int x,int y,int color)
{
    int at=place(x,y);
    spot(at,CELL(peek_cell(at),color));
    spot(at+1,CELL(peek_cell(at+1),color));
    mend(y*GW+x);
}

static void throw_arc(Ship *p)
{
    int x=game.px,y=game.py,at;
    unsigned a,b;
    while(x!=p->bx||y!=p->by) {
        x+=game.dx;y+=game.dy;
        at=place(x,y);
        a=peek_cell(at);b=peek_cell(at+1);
        spot(at,CELL('o',15));spot(at+1,CELL('*',14));
        flush();
        if(hold(35))return;
        spot(at,a);spot(at+1,b);
    }
}

/* Rings of fire, one for each step of a keg chain. */
static void burn(void)
{
    static const unsigned heat[3]={CELL(219,15),CELL(178,14),CELL(177,12)};
    const unsigned char *f=game.flash[0];
    int n,at,t,last=0;
    for(n=0;n<GW*GH;n++)if(f[n]>last)last=f[n];
    for(t=1;t<last+3;t++) {
        for(n=0;n<GW*GH;n++)if(f[n]&&t>=f[n]&&t<f[n]+3) {
            at=place(n%GW,n/GW);
            spot(at,heat[t-f[n]]);spot(at+1,heat[t-f[n]]);
        }
        flush();
        if(boom(55,t<=last?0:(t-last)*5))break;
    }
    hush();
}

static void crack(void)
{
    static const char lash[]="\\|/- -/|\\";
    static const unsigned char snap[]={12,3,16,3,10,2,60,6,0};
    int dx,dy,at;
    for(dy=-1;dy<=1;dy++)for(dx=-1;dx<=1;dx++)
        if((dx||dy)&&game.flash[game.py+dy][game.px+dx]) {
            at=place(game.px+dx,game.py+dy);
            spot(at,CELL(lash[(dy+1)*3+dx+1],15));
            spot(at+1,CELL(dy?' ':lash[3],15));
        }
    flush();
    play(snap);
    hold(60);
}

static void effects(void)
{
    Ship *p=&game.ship;
    unsigned cue=p->cue;
    int x,y;
    /* Do not let queued keys walk a wounded sailor into the next blow. */
    if((cue&CUE_WARN)||((cue&CUE_HURT)&&p->hero.hp<=8))key_drain();
    if(key_waiting())return;
    if(cue&CUE_BOMB){throw_arc(p);burn();}
    if(cue&CUE_WHIP)crack();
    if((cue&(CUE_HIT|CUE_MISS))&&!(cue&(CUE_BOMB|CUE_WHIP))) {
        if(cue&CUE_HIT) {
            tint(p->hx,p->hy,0x4F);
            flush();
            play(cue&CUE_KILL?killed:landed);
            hold(25);
        } else play(missed);
    }
    if(cue&CUE_FLAME) {
        for(y=p->fy-1;y<=p->fy+1;y++)for(x=p->fx-1;x<=p->fx+1;x++)
            if((x==p->fx||y==p->fy)&&game.tile[y][x]!=WALL&&game.tile[y][x]!=WATER) {
                spot(place(x,y),CELL(178,0x4E));
                spot(place(x,y)+1,CELL(178,0x4E));
            }
        flush();
        boom(90,1);boom(70,6);boom(50,11);hush();
        stale=1;
    }
    if(cue&(CUE_BOMB|CUE_WHIP)) {
        memset(game.flash,0,sizeof(game.flash));
        stale=1;
    }
    render();
    if(cue&CUE_HURT) {
        tint(game.px,game.py,0x4F);
        flush();
        play(took_hit);
        hold(30);
        render();
    }
    if(game.finished||!p->hero.hp)return;
    if(cue&CUE_LOCKED)play(is_locked);
    if(cue&CUE_HATCH)play(went_below);
    if(cue&CUE_ITEM)play(got_item);
    if(cue&CUE_DRINK)play(drank);
    if(cue&CUE_FOUND)play(revealed);
    if(cue&CUE_LEVEL)play(grew);
    else if(cue&CUE_QUEST)play(got_prize);
    if(cue&CUE_WARN)play(beware);
}

/* The idle picture: clouds slide under the ship and the cabin lamps flicker. */
static void drift(void)
{
    static const int lamps[]={15*80+7,15*80+9,15*80+11};
    unsigned keep;
    int row,x;
    clouds++;
    if(!hosted)for(row=20;row<24;row++) {
        if((clouds&(row<22?15:7))!=0)continue;
        keep=peek_cell(row*80);
        for(x=0;x<79;x++)spot(row*80+x,peek_cell(row*80+x+1));
        spot(row*80+79,keep);
    }
    if(scene==TITLE&&!(clouds&7)) {
        keep=peek_cell(lamps[lamp]);
        spot(lamps[lamp],CELL(keep,(keep>>8&0x70)|14));
        lamp=(lamp+1)%3;
        keep=peek_cell(lamps[lamp]);
        spot(lamps[lamp],CELL(keep,(keep>>8&0x70)|15));
    }
    flush();
}

/* ---- Voyages ---- */

static void hold_voyage(void)
{
    if(!demo&&(scene==SHIP||scene==CHART)&&!game.finished) {
        ship_save(&game,&held);
        voyage=unsaved=1;
    }
}

static void board(unsigned seed)
{
    scene=SHIP;deck=-1;
    board_ship(&game,seed);
}

static void to_title(void)
{
    hold_voyage();
    scene=TITLE;demo=0;asked=NOTHING;
}

/* 1 when it is safe to go. */
static int leave(void)
{
    hold_voyage();
    if(voyage&&unsaved&&!save_write(&held)) {
        asked=LOSE;
        return 0;
    }
    return 1;
}

static void act(int ch,int scan)
{
    ship_key(&game,ch,scan);
    effects();
    if(game.finished) {
        if(on_disk)save_erase();
        voyage=on_disk=0;
        hold(700);
        key_drain();
        scene=DAWN;painted=0;
        tune(TUNE_DAWN);
    } else if(!game.ship.hero.hp&&(game.ship.cue&CUE_HURT)) {
        key_drain();
        tune(TUNE_LOST);
    }
}

static int same(int ch,char letter) { return ch==letter||ch==letter-32; }

/* Switches: /Q quiet, /B firmware text, /V video memory without waiting for
   retrace, /S n a numbered voyage. Reading them from the PSP ourselves keeps
   the C library's argument and heap code out of the file. */
static int via=VIA_AUTO,start;
static unsigned seed;
static void switches(void)
{
    const char far *tail=(const char far *)MK_FP(_psp,0x81);
    int c,last=' ';
    for(;(c=*tail)!=13&&c;tail++) {
        if(last=='/'||last=='-') {
            c|=32;
            if(c=='q')bell=0;
            else if(c=='b')via=VIA_BIOS;
            else if(c=='v')via=VIA_VIDEO;
            else if(c=='s')start=1;
        } else if(start&&c>='0'&&c<='9')seed=seed*10+c-'0';
        last=c;
    }
}

int main(void)
{
    int ch,scan,i,back=TITLE;
    unsigned now,last;
    bell=1;
    switches();
    if(!pc_open(via))return 1;
    voyage=on_disk=save_read(&held);
    last=ticks();
    if(start)board(seed?seed:last);
    else tune(TUNE_TITLE);
    render();
    for(;;) {
        now=ticks();
        if(now!=last) {
            last=now;
            tune_tick();
            if(scene==TITLE||scene==DAWN)drift();
        }
        if(demo) {
            if(!key_waiting()) {
                if(now-demo_clock<50u){rest();continue;}
                if(demo>=DEMO_STEPS){to_title();render();continue;}
                ch=demo_steps[demo++].key;
                painted=0;
                if(ch=='V')scene=scene==CHART?SHIP:CHART;
                else {ship_key(&game,ch,0);effects();}
                if(!painted)render();
                demo_clock=ticks();
                continue;
            }
            key_read(&scan);
            to_title();render();
            continue;
        }
        /* One command per turn, even when the keyboard queues repeats. */
        if(!key_waiting()){rest();continue;}
        ch=key_read(&scan);
        painted=0;
        tune(0);
        if(asked!=NOTHING) {
            i=asked;asked=NOTHING;
            if(i==RETRY&&same(ch,'r'))act('r',0);
            else if(i==REPLACE&&same(ch,'y')){voyage=0;board(now);effects();}
            else if(i==LOSE&&same(ch,'y'))break;
            else if(i==LEAVE&&(same(ch,'y')||ch==27)&&leave())break;
        }
        else if(ch==27) {
            if(scene==GUIDE)scene=back;
            if((scene==SHIP||scene==CHART)&&!game.finished){scene=SHIP;asked=LEAVE;}
            else if(leave())break;
        }
        else if(same(ch,'b')&&bell>=0&&scene!=GUIDE) {
            bell=!bell;
            hush();
            if(scene==SHIP)form(game.ship.action,bell?"Sound on.":"Sound off.");
            play(got_item);
        }
        else if(same(ch,'q')){if(scene==GUIDE)scene=back;to_title();}
        else if(scene==CHART) {
            if(same(ch,'f')||same(ch,'p')||same(ch,'t'))act(ch,0);
            else scene=SHIP;
        }
        else if(scene==GUIDE)scene=back;
        else if(ch=='?'||ch=='/'){if(scene!=DAWN){back=scene;scene=GUIDE;}}
        else if(scene==DAWN){if(same(ch,'r')){board(now);effects();}}
        else if(scene==SHIP) {
            if(same(ch,'v'))scene=CHART;
            else if(same(ch,'r')&&game.ship.hero.hp&&game.ship.turns!=game.ship.entry_turn)
                asked=RETRY;
            else act(ch,scan);
        }
        else if(same(ch,'c')) {
            if(voyage&&ship_load(&game,&held)){scene=SHIP;deck=-1;effects();}
        }
        else if(same(ch,'d')) {
            board(42);
            demo=1;
            render();
            demo_clock=ticks();
            continue;
        }
        else if(ch=='1'||ch==13||ch==10) {
            if(voyage)asked=REPLACE;
            else {board(now);effects();}
        }
        if(!painted)render();
    }
    pc_close();
    return 0;
}
