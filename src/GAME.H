#ifndef GAME_H
#define GAME_H
#define GW 30
#define GH 16
#define GN 4
#define ROOMS 3
#define FIRE_LIFE 6
enum { FLOOR, WALL, RUBBLE, FOREST, WATER, DOOR, GEM, KEY,
       WHIP, STAIRS, PORTAL_A, PORTAL_B, BLADE, PLATE, POWDER, STONE,
       CHEST, CHARM, BRACERS, SEAM, CHAIN, LINK };
enum { HUNTER=1, RIDER, DRIVER, MAIDEN, BERSERKER, BATTLEMASTER, CAPTAIN, DEMOS };
enum { GANGWAY, CATAPULT, HELM, CARGO, SMUGGLERS, KEEL, NEST, VAULT, DECKS };
#define MAX_HP 26
#define MAX_ACTORS 10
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
void text(int x,int y,const char *s,int color);
void pair(int x,int y,char a,char b,int color);
void title_screen(void);
void guide_screen(void);
void draw_ship(Game *s);
#endif
