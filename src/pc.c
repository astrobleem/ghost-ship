/* Everything that knows it is running on a PC. 8086 code, DOS 2 calls only. */
#include <dos.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "GAME.H"
#include "PC.H"

#define SCREEN (80*24)
#define NEW 0x8000u         /* blink is never used, so its bit marks new cells */

/* ---- Firmware calls ---- */

extern unsigned bios_mode(void);
#pragma aux bios_mode = "mov ah,0fh" "int 10h" value [ax] modify [bx];
extern void bios_set_mode(unsigned char mode);
#pragma aux bios_set_mode = "xor ah,ah" "int 10h" parm [al] modify [ax];
extern void bios_cursor_shape(unsigned shape);
#pragma aux bios_cursor_shape = "mov ah,1" "int 10h" parm [cx] modify [ax];
extern unsigned bios_get_shape(void);
#pragma aux bios_get_shape = "mov ah,3" "xor bh,bh" "int 10h" value [cx] modify [ax bx dx];
extern void bios_goto(unsigned rowcol);
#pragma aux bios_goto = "mov ah,2" "xor bh,bh" "int 10h" parm [dx] modify [ax bx];
extern void bios_put(unsigned char c,unsigned char attr,unsigned n);
#pragma aux bios_put = "mov ah,9" "xor bh,bh" "int 10h" parm [al] [bl] [cx] modify [ax bx];
extern unsigned char bios_ega(void);
#pragma aux bios_ega = "mov ah,12h" "mov bl,10h" "int 10h" value [bl] modify [ax bx cx];
extern unsigned bios_ticks(void);
#pragma aux bios_ticks = "xor ah,ah" "int 1ah" value [dx] modify [ax cx];
extern unsigned bios_key_peek(void);
#pragma aux bios_key_peek = "mov ah,1" "int 16h" "mov ax,1" "jnz have" "dec ax" "have:" value [ax];
extern unsigned bios_key_read(void);
#pragma aux bios_key_read = "xor ah,ah" "int 16h" value [ax];
extern void dos_idle(void);
#pragma aux dos_idle = "mov ax,1680h" "int 2fh" modify [ax bx cx dx si di es];
extern void halt(void);
#pragma aux halt = "sti" "hlt";
extern int dos_open(const char *name);
#pragma aux dos_open = "mov ax,3d00h" "int 21h" "jnc ok" "mov ax,-1" "ok:" parm [dx] value [ax];
extern int dos_create(const char *name);
#pragma aux dos_create = "mov ah,3ch" "xor cx,cx" "int 21h" "jnc ok" "mov ax,-1" "ok:" parm [dx] value [ax] modify [cx];
extern int dos_read(int file,void *buf,unsigned n);
#pragma aux dos_read = "mov ah,3fh" "int 21h" "jnc ok" "mov ax,-1" "ok:" parm [bx] [dx] [cx] value [ax];
extern int dos_write(int file,const void *buf,unsigned n);
#pragma aux dos_write = "mov ah,40h" "int 21h" "jnc ok" "mov ax,-1" "ok:" parm [bx] [dx] [cx] value [ax];
extern int dos_close(int file);
#pragma aux dos_close = "mov ah,3eh" "int 21h" "sbb ax,ax" parm [bx] value [ax];
extern void dos_erase(const char *name);
#pragma aux dos_erase = "mov ah,41h" "int 21h" parm [dx] modify [ax];
/* DOS puts its own handlers back when the program ends. */
extern void dos_handler(unsigned char vector,const void *code);
#pragma aux dos_handler = "mov ah,25h" "int 21h" parm [al] [dx] modify [ax];
/* Timer 0, latched. It counts down by two and wraps twice a tick. */
extern unsigned pit(void);
#pragma aux pit = "pushf" "cli" "xor al,al" "out 43h,al" "in al,40h" "mov ah,al" \
    "in al,40h" "xchg al,ah" "popf" value [ax];
/* Copy listed cells to video memory and clear their mark. The list holds
   pointers into the frame; base is the frame itself. */
extern void put_all(unsigned short **list,unsigned count,unsigned short *base,unsigned segment);
#pragma aux put_all = "push bp" "mov bp,ax" "mov es,dx" "cld" \
    "each: lodsw" "mov bx,ax" "mov di,ax" "sub di,bp" \
    "mov ax,[bx]" "and ah,7fh" "mov [bx],ax" "stosw" "loop each" \
    "pop bp" parm [si] [cx] [ax] [dx] modify [bx di es];
/* The same for an IBM CGA, which snows if it is touched while it draws. One
   cell fits in each horizontal retrace, and any number in the vertical. */
extern void put_all_in_retrace(unsigned short **list,unsigned count,unsigned short *base,unsigned segment);
#pragma aux put_all_in_retrace = "push bp" "mov bp,ax" "mov es,dx" "mov dx,3dah" "cld" \
    "each: lodsw" "mov bx,ax" "mov di,ax" "sub di,bp" \
    "mov ax,[bx]" "and ah,7fh" "mov [bx],ax" "mov bx,ax" \
    "drawing: in al,dx" "test al,8" "jnz now" "test al,1" "jnz drawing" "cli" \
    "waiting: in al,dx" "test al,1" "jz waiting" \
    "now: mov ax,bx" "stosw" "sti" "loop each" \
    "pop bp" parm [si] [cx] [ax] [dx] modify [bx di es];

/* ---- Screen ---- */

int hosted;
static int mono,snow,psg,old_mode;
static enum { MEMORY, FIRMWARE, TERMINAL } route;
static unsigned short frame[SCREEN];
static unsigned short *todo[SCREEN],**next=todo;

#define SHOW(p,cell) \
    if((*(p)&~NEW)!=(cell)) { \
        if(!(*(p)&NEW))*next++=(p); \
        *(p)=(unsigned short)((cell)|NEW); \
    }

void spot(int at,unsigned cell)
{
    unsigned short *p=frame+at;
    SHOW(p,cell)
}

void text(int x,int y,const char *s,int color)
{
    unsigned short *p=frame+y*80+x;
    unsigned cell=CELL(0,color);
    while(*s) {
        cell=cell&0xFF00u|(unsigned char)*s++;
        SHOW(p,cell)
        p++;
    }
}

void fill(int x,int y,const char *s,int color,int width)
{
    unsigned short *p=frame+y*80+x,*end=p+width;
    unsigned cell=CELL(0,color);
    for(;*s;p++) {
        cell=cell&0xFF00u|(unsigned char)*s++;
        SHOW(p,cell)
    }
    cell=cell&0xFF00u|' ';
    for(;p<end;p++)SHOW(p,cell)
}

unsigned peek_cell(int at) { return frame[at]&~NEW; }

/* Start a new scene. Nothing shows until flush(), which will send it all. */
void wipe(void)
{
    unsigned short *p=frame,**q=todo;
    while(p<frame+SCREEN) {
        *q++=p;
        *p++=NEW|0x0720u;
    }
    next=q;
    fresh=1;
}

/* MDA and Hercules: reverse for dark on light, bright for bright. */
static unsigned in_mono(unsigned c)
{
    unsigned fg=(c>>8)&15,bg=(c>>12)&7;
    if(bg==7&&!fg)return 0x0700u|(c&255); /* a locked hatch; an open one glows */
    if(!fg&&bg||bg==7||bg==4||bg==2)return 0x7000u|(c&255);
    return (fg&8&&fg!=8?0x0F00u:fg?0x0700u:0)|(c&255);
}

static void to_memory(void)
{
    unsigned short **q=todo,far *green=(unsigned short far *)MK_FP(0xB000,0);
    unsigned count=next-todo,c;
    if(mono)for(;q<next;q++) {
        c=**q&=~NEW;
        green[*q-frame]=(unsigned short)in_mono(c);
    }
    else if(snow)put_all_in_retrace(todo,count,frame,0xB800);
    else put_all(todo,count,frame,0xB800);
}

static void to_firmware(void)
{
    int at,n;
    unsigned c;
    for(at=0;at<SCREEN;at+=n) {
        n=1;
        if(!(frame[at]&NEW))continue;
        c=frame[at];
        while(at+n<SCREEN&&(at+n)%80&&frame[at+n]==c)n++;
        bios_goto(((at/80)<<8)|(at%80));
        c&=~NEW;
        if(mono)c=in_mono(c);
        bios_put((unsigned char)c,(unsigned char)(c>>8),n);
        c=at;
        do frame[c]&=~NEW;while(++c<(unsigned)(at+n));
    }
}

/* An ELKS terminal. One write per batch costs far less than a firmware call
   for every cell, each of which would be turned into the same codes. */
static char out[250];
static int used;
static void send(void)
{
    bios_goto(0);           /* keeps dos2elks' own idea of the row small */
    dos_write(1,out,used);
    used=0;
}
static void say(const char *s) { while(*s)out[used++]=*s++; }
static void to_terminal(void)
{
    static const char ansi[]="04261537";
    int at,pen=-1,where=-1,i;
    unsigned c,a;
    char seq[20];
    for(at=0;at<SCREEN;at++) {
        c=frame[at];
        if(!(c&NEW))continue;
        frame[at]=(unsigned short)(c&=~NEW);
        a=c>>8;
        if(used>200){send();where=-1;}
        /* Retyping a short gap is cheaper than moving the cursor. */
        if(where>=0&&at-where<6&&at/80==where/80) {
            for(i=where;i<at&&(frame[i]&~NEW)>>8==(unsigned)pen;i++);
            if(i==at)for(;where<at;where++)out[used++]=(char)frame[where];
        }
        if(where!=at) {
            form(seq,"\033[%d;%dH",at/80+1,at%80+1);
            say(seq);
        }
        if(a!=(unsigned)pen&&!((c&255)==' '&&pen>=0&&!((a^pen)&0x70))) {
            form(seq,"\033[0;3%c;4%c",ansi[a&7],ansi[a>>4]);
            say(seq);
            say(a&8?";1m":"m");
            pen=a;
        }
        out[used++]=(char)c;
        where=(at+1)%80?at+1:-1;
    }
    if(pen>=0)say("\033[0m");
    if(used)send();
}

void flush(void)
{
    if(next==todo)return;
    if(route==MEMORY)to_memory();
    else if(route==TERMINAL)to_terminal();
    else to_firmware();
    next=todo;
}

/* ---- Keyboard and clock ---- */

int key_waiting(void) { return bios_key_peek(); }

/* The firmware, not DOS, reads keys: Ctrl-C cannot strand a hidden cursor. */
int key_read(int *scan)
{
    unsigned k=bios_key_read();
    int ch=k&255;
    *scan=0;
    if(!ch||ch==0xE0){*scan=k>>8;ch=0;}
    return ch;
}
void key_drain(void) { while(bios_key_peek())bios_key_read(); }

/* Read the counter itself. INT 1Ah would swallow DOS's midnight flag. */
unsigned ticks(void)
{
    return hosted?bios_ticks():*(unsigned far *)MK_FP(0x40,0x6C);
}

void rest(void)
{
    if(hosted)dos_idle();
    else halt();
}

int hold(unsigned ms)
{
    static unsigned over;
    unsigned last,now,gone;
    if(hosted) {
        last=ticks();
        for(ms=(ms+54)/55;ticks()-last<ms;rest())if(key_waiting())return 1;
        return 0;
    }
    last=pit();
    gone=over;
    while(ms--) {
        while(gone<2386u) {
            now=pit();
            gone+=last-now;
            last=now;
        }
        gone-=2386u;
        if(key_waiting()){over=0;return 1;}
    }
    over=gone<2386u?gone:0;
    return 0;
}

/* ---- Sound: a Tandy's own chip, or the speaker ---- */

static void chip(int v) { outp(0xC0,v); }
static void voice(int v,unsigned divisor,int soft)
{
    unsigned n=(divisor>>5)*3;
    if(n>1023)n=1023;
    chip(0x80|v<<5|(n&15));
    chip(n>>4);
    chip(0x90|v<<5|soft);
}
static void speaker(unsigned divisor)
{
    outp(0x43,0xB6);
    outp(0x42,divisor&255);
    outp(0x42,divisor>>8);
    outp(0x61,inp(0x61)|3);
}
void hush(void)
{
    if(hosted)return;
    if(psg){chip(0x9F);chip(0xBF);chip(0xDF);chip(0xFF);}
    else outp(0x61,inp(0x61)&0xFC);
}
/* Pairs of pitch (18643 Hz divided by it) and length in 4 ms steps. Pitch 1
   is a rest, and a pitch of 0 ends the effect. */
void play(const unsigned char *e)
{
    if(bell<=0)return;
    for(;*e;e+=2) {
        if(*e==1)hush();
        else if(psg)voice(0,*e<<6,3);
        else speaker(*e<<6);
        if(hold(e[1]*4))break;
    }
    hush();
}

/* A breath of noise that fades as soft goes from 0 to 15. */
int boom(unsigned ms,int soft)
{
    static unsigned r=1;
    if(bell<=0)return hold(ms);
    if(psg) {
        chip(0xE6);
        chip(0xF0|soft);
        return hold(ms);
    }
    for(;ms>3;ms-=3) {
        r=r*25173u+13849u;
        speaker(0x0C00u+(soft<<9)+(r>>3));
        if(hold(3)){hush();return 1;}
    }
    return 0;
}

/* ---- Music ---- */

/* Notes are semitones above C2. Each byte pair is a note and its beats; 0 is
   a rest, 255 the end. Chords change every three beats: root, then three
   upper notes that the second voice rocks through. */
static const unsigned char title_lead[]={
    26,2,29,1,33,3, 33,2,34,1,33,3, 31,2,28,1,24,2,28,1, 29,2,26,1,21,3,
    26,2,29,1,33,2,36,1, 38,3,36,1,34,1,33,1, 34,2,31,1,33,2,25,1, 26,6, 255};
static const unsigned char title_chords[]={1,1,1,1,2,2,1,3, 1,1,4,4,5,3,1,1, 0};
static const unsigned char dawn_lead[]={
    26,2,30,1,33,2,38,1, 42,3,38,2,33,1, 35,2,38,1,43,2,42,1, 40,2,38,1,37,2,33,1,
    38,2,33,1,30,2,33,1, 38,6, 255};
static const unsigned char dawn_chords[]={6,6,6,6,7,7,3,3,6,6,6,6,0};
static const unsigned char lost_lead[]={33,3,29,3,28,3,25,3,26,6,255};
static const unsigned char lost_chords[]={1,4,3,3,1,1,0};
static const unsigned char chords[8][4]={
    {0,0,0,0},{14,21,26,29},{12,19,24,28},{9,21,25,28},
    {10,22,26,29},{19,22,26,31},{14,21,26,30},{19,23,26,31}};
static const unsigned octave[12]={18243,17219,16252,15340,14479,13667,
    12899,12175,11492,10847,10238,9664};
static const unsigned char *lead,*chord;
static int lead_left,beat,phase,tempo,lead_soft,rock_soft;

static unsigned pitch(int n)
{
    int o=0;
    while(n>=12){n-=12;o++;}
    return octave[n]>>o;
}

void tune(int n)
{
    hush();
    lead=0;
    if(bell<=0||!n)return;
    lead=n==TUNE_TITLE?title_lead:n==TUNE_DAWN?dawn_lead:lost_lead;
    chord=n==TUNE_TITLE?title_chords:n==TUNE_DAWN?dawn_chords:lost_chords;
    tempo=n==TUNE_TITLE?5:n==TUNE_DAWN?4:6;
    lead_left=beat=phase=0;
}

void tune_tick(void)
{
    const unsigned char *c;
    if(!lead)return;
    if(!phase) {
        if(!lead_left) {
            if(*lead==255){tune(0);return;}
            lead_left=lead[1];
            lead_soft=1;
            if(!psg) { if(*lead)speaker(pitch(*lead)); }
        }
        if(psg) {
            if(lead_left==lead[1])voice(0,pitch(*lead),lead_soft);
            c=chords[*chord];
            if(*chord) {
                if(!beat)voice(2,pitch(c[0]),4);
                voice(1,pitch(c[1+beat]),rock_soft=7);
            }
        }
    } else if(psg) {
        /* Each note is struck, then dies away. */
        if(lead_soft<9)chip(0x90|(lead_soft+=phase&1));
        if(rock_soft<15)chip(0xB0|++rock_soft);
    }
    if(++phase<tempo) {
        if(!psg&&phase==tempo-1&&lead_left==1)hush();
        return;
    }
    phase=0;
    if(!--lead_left)lead+=2;
    if(++beat==3){beat=0;if(*chord)chord++;}
}

/* ---- The save file ---- */

static const char file[]="GHOST.SAV";

int save_read(Save *v)
{
    int f=dos_open(file),n;
    if(f==-1)return 0;
    n=dos_read(f,v,sizeof(*v));
    dos_close(f);
    return n==sizeof(*v)&&ship_load(0,v);
}

/* Read it back. A failed write on DOS 2 can claim to have worked. */
int save_write(const Save *v)
{
    Save *check=(Save *)todo; /* big enough, and idle between pictures */
    int f=dos_create(file),n;
    if(f==-1)return 0;
    n=dos_write(f,v,sizeof(*v));
    if(dos_close(f)||n!=sizeof(*v))return 0;
    return save_read(check)&&!memcmp(v,check,sizeof(*v));
}

void save_erase(void) { dos_erase(file); }

/* Answer a write-protected disk ourselves instead of letting DOS print
   "Abort, Retry, Ignore" across the deck. */
static unsigned char on_error[]={0xB0,3,0xCF};  /* mov al,3 (fail) / iret */
static unsigned char on_break[]={0xCF};         /* iret */

/* ---- Start and finish ---- */

int pc_open(int via)
{
    static const char host[]="DOS2ELKS";
    const char far *mcb=(const char far *)MK_FP(_psp-1,8);
    const unsigned char far *rom=(const unsigned char far *)MK_FP(0xF000,0);
    int i,tandy;
    hosted=1;
    for(i=0;i<8;i++)if(mcb[i]!=host[i])hosted=0;
    old_mode=bios_mode()&127;
    mono=old_mode==7;
    /* Keep a black-and-white 80-column mode: some screens need it. */
    bios_set_mode((unsigned char)(mono?7:old_mode==2?2:3));
    bios_cursor_shape(0x2000);
    if(hosted) {
        bell=-1;
        /* With the raw keyboard dos2elks passes text calls to the firmware.
           Otherwise it acts out the BIOS on a terminal, cursor shape and all. */
        route=bios_get_shape()==0x0607?TERMINAL:FIRMWARE;
        if(via==VIA_BIOS)route=FIRMWARE;
        if(route==TERMINAL)dos_write(1,"\033[?25l",6);
    } else {
        if((bios_mode()>>8)!=80)return 0;
        tandy=rom[0xFFFE]==0xFF&&rom[0xC000]==0x21;
        psg=tandy;
        snow=!mono&&!tandy&&rom[0xFFFE]!=0xFD&&bios_ega()==0x10;
        if(via==VIA_VIDEO)snow=0;
        route=via==VIA_BIOS?FIRMWARE:MEMORY;
        if(_osmajor<3)on_error[1]=0;    /* DOS 2 only knows how to ignore */
        dos_handler(0x23,on_break);
        dos_handler(0x24,on_error);
    }
    for(i=0;i<SCREEN;i++)frame[i]=0x0720;
    hush();
    return 1;
}

void pc_close(void)
{
    hush();
    if(route==TERMINAL)dos_write(1,"\033[?25h",6);
    bios_set_mode((unsigned char)old_mode);
}
