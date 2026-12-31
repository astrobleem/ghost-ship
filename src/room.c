#include <dos.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GAME.H"
/* In Watcom's tiny model the COM startup reads this variable independently
   of the linker's stack directive. Keep both set to 4 KiB. */
unsigned _stacksize=4096;
static Game game;
static unsigned short old[1920];
static unsigned short frame[2000];
void text(int x,int y,const char *s,int color)
{
    while(*s&&x<80) {frame[y*80+x]=(unsigned short)
        ((color<<8)|(unsigned char)*s++);x++;}
}
void pair(int x,int y,char a,char b,int color)
{
    frame[y*80+x]=(unsigned short)((color<<8)|(unsigned char)a);
    frame[y*80+x+1]=(unsigned short)((color<<8)|(unsigned char)b);
}
enum { TITLE, SHIP, GUIDE, CHART };
static int scene;
static int demo;
static unsigned demo_step;
static unsigned long demo_clock;
/* A short demonstration runs the ordinary ship engine. Private fixed seed,
   no hidden room, persistent files or normal-game state survive the run. */
static const char demo_keys[]="jjj wsVV";
static const char *demo_notes[]={
    "You are @. Each move is one turn.",
    "J / Left moves and aims west.",
    "Enemies move when you move.",
    "Approach a foe. Bump to attack.",
    "Space throws a grenade in your aim.",
    "W sweeps nearby foes with your whip.",
    "S searches beside cracked boards (#:).",
    "V opens the quest chart and character sheet.",
    "Board with 1 or Enter to start your voyage."
};


static void render(void)
{
    int i;
    for(i=0;i<2000;i++)frame[i]=0x0720;
    if(scene==TITLE)title_screen();
    else if(scene==GUIDE)guide_screen();
    else if(scene==CHART)log_screen(&game);
    else if(scene==SHIP)draw_ship(&game);
    if(demo) {
        for(i=23*80;i<24*80;i++)frame[i]=0x0720;
        text(2,23,"DEMO:",14);
        text(8,23,demo_notes[demo_step],14);
        text(59,23,"Any key: title",11);
    }
    /* DOS BIOS text services: leave the terminal-owned blank bottom row
       untouched.  Group identical changed cells into bounded repeats. */
    for(i=0;i<1920;) {
        union REGS r; unsigned short cell; int n;
        if(old[i]==frame[i]) { ++i; continue; }
        cell=frame[i]; n=1;
        while(i+n<1920 && (i+n)%80 && old[i+n]!=frame[i+n] &&
              frame[i+n]==cell) ++n;
        r.x.ax=0x0200; r.x.bx=0; r.x.cx=0;
        r.x.dx=(unsigned short)(((i/80)<<8)|(i%80));
        int86(0x10,&r,&r);
        r.x.ax=(unsigned short)(0x0900|(cell&255));
        r.x.bx=cell>>8; r.x.cx=n; r.x.dx=0;
        int86(0x10,&r,&r);
        while(n--) { old[i]=frame[i]; ++i; }
    }
}
static unsigned long ticks(void)
{
    union REGS r;r.h.ah=0;int86(0x1a,&r,&r);
    return ((unsigned long)r.x.cx<<16)|r.x.dx;
}
int main(int argc,char **argv)
{
    union REGS r;int ch,scan,i,old_mode,back=TITLE;
    r.h.ah=15;int86(0x10,&r,&r);old_mode=r.h.al;
    r.x.ax=3;int86(0x10,&r,&r);r.h.ah=1;r.x.cx=0x2000;int86(0x10,&r,&r);
    for(i=0;i<1920;i++)old[i]=0xffff;
    if(argc>1&&!strcmp(argv[1],"/ship")) {
        scene=SHIP;
        board_ship(&game,argc>2?(unsigned)strtoul(argv[2],NULL,10):(unsigned)ticks());
    }
    render();
    for(;;) {
        /* Demo owns its own voyage only while active. Any real input
           cancels; the normal start always calls board_ship afresh. */
        if(demo) {
            unsigned long now=ticks();
            if(kbhit()) {
                ch=getch();if(ch==0||ch==224)getch();
                demo=0;scene=TITLE;render();continue;
            }
            if(now<demo_clock)demo_clock=now;
            if(now-demo_clock<36UL)continue;
            if(demo_step>=sizeof(demo_keys)-1) {
                demo=0;scene=TITLE;render();continue;
            }
            ch=demo_keys[demo_step++];
            if(ch=='V')scene=scene==CHART?SHIP:CHART;
            else ship_key(&game,ch,0);
            render();demo_clock=ticks();continue;
        }
        /* One command per turn, even when the keyboard queues repeats. */
        if(!kbhit())continue;
        ch=getch();scan=0;if(ch==0||ch==224){scan=getch();ch=0;}
        if(ch==27)break;
        if(ch=='q'||ch=='Q')scene=TITLE;
        else if(scene==CHART) {
            if(strchr("fFpPtT",ch) && ch)ship_key(&game,ch,0);
            else scene=SHIP;
        }
        else if(scene==SHIP && (ch=='v'||ch=='V'))scene=CHART;
        else if(scene==GUIDE)scene=back;
        else if(ch=='?'||ch=='/'){back=scene;scene=GUIDE;}
        else if(scene==SHIP)ship_key(&game,ch,scan);
        else if(ch=='d'||ch=='D') {
            scene=SHIP;board_ship(&game,42);demo=1;demo_step=0;
            render();demo_clock=ticks();continue;
        }
        else if(ch=='1'||ch==13||ch==10){scene=SHIP;board_ship(&game,(unsigned)ticks());}
        render();
    }
    r.x.ax=old_mode;int86(0x10,&r,&r);
    return 0;
}
