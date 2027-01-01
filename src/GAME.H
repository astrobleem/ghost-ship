#ifndef GAME_H
#define GAME_H
#define GW 30
#define GH 16
#define GN 4
#define ROOMS 3
#define FIRE_LIFE 6
/* Anything below 0x80 in an attribute byte. Bit 15 of a cell is ours. */
#define CELL(c,a) ((unsigned)(((a)<<8)|(unsigned char)(c)))
enum { FLOOR, WALL, RUBBLE, FOREST, WATER, DOOR, GEM, KEY,
       WHIP, STAIRS, PORTAL_A, PORTAL_B, BLADE, PLATE, POWDER, STONE,
       CHEST, CHARM, BRACERS, SEAM, CHAIN, LINK };
enum { HUNTER=1, RIDER, DRIVER, MAIDEN, BERSERKER, BATTLEMASTER, CAPTAIN, DEMOS };
enum { GANGWAY, CATAPULT, HELM, CARGO, SMUGGLERS, KEEL, NEST, VAULT, DECKS };
/* What the last key did, for sound and animation. The rules never read it. */
enum { CUE_MISS=1, CUE_HIT=2, CUE_KILL=4, CUE_HURT=8, CUE_BOMB=16, CUE_WHIP=32,
       CUE_ITEM=64, CUE_QUEST=128, CUE_HATCH=256, CUE_LOCKED=512, CUE_LEVEL=1024,
       CUE_WARN=2048, CUE_FLAME=4096, CUE_FOUND=8192, CUE_DRINK=16384 };
#define MAX_HP 26
#define MAX_ACTORS 10
#define CHESTS 18
typedef struct {
    int hp,blade,plate,potions,bombs,whips;
    int xp,level,skill,sword,powder,guard;
    int stone,token,seal,key,chains,charm,bracers;
    int ring,cloak,finds;
} Hero;
typedef struct {
    unsigned char cleared[GH*GW/8];
    unsigned char actor[MAX_ACTORS][4],keg[MAX_ACTORS][2];
    unsigned char count,kegs,seen,open;
} Deck;
typedef struct {
    Hero hero,checkpoint;
    Deck maps[DECKS];
    unsigned rng,seed,turns,entry_rng,entry_turn;
    int active,boss,warning,fx,fy,entry_x,entry_y;
    unsigned char hp[GH][GW];
    char action[80],reply[80];
    unsigned cue;
    int bx,by,hx,hy;
} Ship;
typedef struct {
    unsigned char tile[GH][GW],barrel[GH][GW],enemy[GH][GW];
    unsigned char flash[GH][GW],fire[GH][GW],fire_budget[GH][GW];
    int room,finished,px,py,dx,dy,tick,cooldown,whip_cooldown,whip_anim;
    int gems,keys,whips,start_gems,start_keys,start_whips;
    int cleared,monsters,blasts,collected,treasures,portal_latch,message,retries;
    struct { int active,x,y,dx,dy,travel,fuse; } g[GN];
    Ship ship;
} Game;
typedef struct { int dx,dy,weapon,quit,retry,skip; } Input;
/* A whole voyage in about 1.3 KB. Terrain comes back from the plans. */
typedef struct {
    char magic[4];
    unsigned sum;
    Hero hero,checkpoint;
    Deck maps[DECKS],here;
    unsigned seed,rng,turns,entry_rng,entry_turn;
    int room,px,py,dx,dy,boss,warning,fx,fy,entry_x,entry_y,cleared,retries;
} Save;
int inside(int x,int y);
void reset(Game *s);
void reset_room(Game *s,int room);
void retry_room(Game *s);
void next_room(Game *s);
const char *room_name(int room);
const char *room_tip(int room);
int move_player(Game *s,int dx,int dy);
int throw_grenade(Game *s);
int use_whip(Game *s);
void apply_input(Game *s,int dx,int dy,int weapon);
void input_reset(Input *in);
void input_key(Input *in,int ch,int scan);
int apply_controls(Game *s,const Input *in);
void step(Game *s);
void detonate(Game *s,int x,int y);
void update_fire(Game *s);
void board_ship(Game *s,unsigned seed);
void ship_blast(Game *s,int x,int y);
void ship_key(Game *s,int ch,int scan);
int ship_ac(Game *s);
int ship_maxhp(Game *s);
int ship_next(Game *s);
int ship_locked(Game *s,int target);
const char *deck_name(int n);
int ship_near(Game *s);
void log_screen(Game *s);
int ship_danger(Game *s,int x,int y);
const char *ship_place(Game *s);
const char *ship_goal(Game *s);
char ship_glyph(int enemy);
void ship_save(Game *s,Save *v);
int ship_load(Game *s,const Save *v);
char *form(char *out,const char *f,...);
/* The screen: 80x24 character cells. spot() takes one cell by offset, fill()
   pads with blanks to a width. Set fresh to redraw what never changes, or
   stale after drawing over the deck. mend() is enough for a single tile. */
extern int fresh,stale;
extern int bell;           /* 1 on, 0 off, -1 none to be had */
void mend(int n);
void spot(int at,unsigned cell);
void text(int x,int y,const char *s,int color);
void fill(int x,int y,const char *s,int color,int width);
void title_screen(const Save *v);
void guide_screen(void);
void dawn_screen(Game *s);
void draw_ship(Game *s);
void prompt(const char *s,int color);
#endif
