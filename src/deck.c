/* All episode screens use one 80x24 dirty-cell writer. */
#include <stdio.h>
#include "GAME.H"

static void rule(int y)
{
    text(2,y,"----------------------------------------------------------------"
             "------------",3);
}

void title_screen(void)
{
    static const char *rig[]={
        "                  |\\__",
        "     +            |___>       .",
        "               ___|_",
        "  .       /|  /   | \\       |\\",
        "         / | /____|__\\      | \\",
        "      __/__|  ____|____  ___|__\\",
        "     /     | /    |    \\ \\  |   \\",
        "    /      |/     |     \\ \\ |    \\",
        "   /_______|______|______\\_\\|_____\\",
        "           |      |         |",
        "  \\========+======+=========+==/",
        "   \\   o   o   o   o   o   o  /",
        "    \\________________________/",
        "         :               :",
        "  .  ~ ~ : ~ ~   .  ~ ~  +  ~   .",
        "       __:__          .",
        "         V       +           *"
    };
    static const char logo[4][41]={
        "_^^^ # # _^^_ _^^^ ^#^   _^^^ # # # #^^_",
        "# __ #_# #  # ^__   #    ^__  #_# # #__^",
        "#  # # # #  #    #  #       # # # # #   ",
        " ^^^ ^ ^  ^^  ^^^   ^    ^^^  ^ ^ ^ ^   "
    };
    int i,j;
    char stroke[41];
    rule(1);
    text(3,1," GHOST SHIP ",15);
    for(i=0;i<17;i++)text(2,i+4,rig[i],i<2?14:i<10?11:i<13?6:3);
    text(42,3,"E P I S O D E   I",14);
    stroke[40]=0;
    for(i=0;i<4;i++) {
        for(j=0;j<40;j++) {
            char c=logo[i][j];
            stroke[j]=(char)(c=='#'?219:c=='_'?220:c=='^'?223:' ');
        }
        text(39,5+i,stroke,i<2?15:11);
    }
    text(42,10,"A warship rides the night wind.",7);
    text(42,11,"Beneath its decks, a stolen blade",7);
    text(42,12,"calls the dead to the oars.",7);
    text(42,14,"[1]  Board the Ghost Ship",14);
    text(47,15,"Eight decks  /  Turn-based",7);
    text(42,17,"[D]  Demo / Learn to play",11);
    text(47,18,"Any key returns here",7);
    rule(22);
    text(3,22," Enter  Board     ?  Field guide     Esc  Quit ",15);
    text(58,22," Zone 018  /  Muse ",3);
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
    text(3,9,"Arrows, keypad or I J K M move. Bump to attack. 5 or . waits. R retries.",7);
    text(3,10,"Face a direction by moving or bumping a wall. Walk into [] to push it.",7);
    text(3,11,"Space throws up to 5 tiles. Bombs and kegs deal 2d6+2. You are immune.",7);
    text(3,12,"W sweeps for 1d4+3. H drinks for 2d4+4 HP. ! adds two bombs, w two sweeps.",7);
    text(3,14,"COMBAT AND GROWTH",11);
    text(3,15,"Roll d20 + bonus vs armor class. 1 misses. 20 adds a second damage die.",7);
    text(3,16,"A red digit shows remaining HP. A plus means 10 or more. Dodge red **.",7);
    text(3,17,"H Hunter   R Rider   G Guard   M Maiden   B Berserker   T Battlemaster",12);
    text(3,18,"C Captain  X Demos   The crew strikes in the four compass directions.",7);
    text(3,19,"Each level adds 4 max HP and a point. Use V to train. Max level is 5.",7);
    rule(22);
    text(3,22," Any key  Back     Q  Title     Esc  Quit ",15);
}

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

static void cell(Game *s,int x,int y)
{
    Ship *p=&s->ship;
    int t=s->tile[y][x],color=7,hp=p->hp[y][x];
    char a=' ',b=' ';
    switch(t) {
    case WATER: if((x+3*y)%5==0){a='~';color=3;}break;
    case WALL: a=b='#';color=6;break;
    case RUBBLE: a=b=':';color=7;break;
    case CHEST: a='$';b='?';color=14;break;
    case CHARM: a='f';b='+';color=11;break;
    case BRACERS: a='b';b='+';color=11;break;
    case CHAIN: a=b='&';color=14;break;
    case SEAM: a='#';b=':';color=6;break;
    case STONE: a='L';b='*';color=14;break;
    case BLADE: a='/';b='+';color=11;break;
    case PLATE: a='A';b='+';color=11;break;
    case POWDER: a='!';color=14;break;
    case WHIP: a='w';color=15;break;
    case GEM: a='+';color=10;break;
    }
    if(t>=LINK) {
        a='>';b=(char)('1'+t-LINK);
        color=ship_locked(s,t-LINK)?7:10;
    }
    if(s->barrel[y][x]){a='[';b=']';color=14;}
    if(s->flash[y][x] && t==FLOOR){a=b='*';color=14;}
    if(ship_danger(s,x,y)&&t==FLOOR){a=b='*';color=12;}
    if(s->enemy[y][x]){
        a=ship_glyph(s->enemy[y][x]);b=hp>9?'+':(char)('0'+hp);
        color=s->enemy[y][x]>=BERSERKER?13:12;
    }
    if(x==s->px&&y==s->py){
        a='@';b=s->dx>0?'>':s->dx<0?'<':s->dy<0?'^':'v';
        color=p->hero.hp?11:12;
    }
    pair(2+x*2,y+3,a,b,color);
}

void draw_ship(Game *s)
{
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    char buf[80];
    int x,y;
    sprintf(buf,"GHOST SHIP  %d / %s",s->room+1,ship_place(s));
    text(2,0,buf,11);
    sprintf(buf,"HP %2d/%d   AC %d   Lv %d   XP %d",h->hp,ship_maxhp(s),ship_ac(s),h->level,h->xp);
    text(43,0,buf,h->hp<=8?12:10);
    sprintf(buf,"Bombs %d   Whip %d   Potions %d   Aim %-2s   Turn %u",h->bombs,h->whips,h->potions,facing(s),p->turns);
    text(2,1,buf,7);
    if(s->finished)text(63,1,"Soulblade",14);
    else if(p->boss) {
        for(y=0;y<GH;y++)for(x=0;x<GW;x++)if(s->enemy[y][x]==DEMOS) {
            sprintf(buf,"Demos %d HP",p->hp[y][x]);
            text(63,1,buf,13);
        }
    } else text(63,1,h->blade?"Dancing Blade":"Cutlass",14);
    rule(2);
    for(y=0;y<GH;y++)for(x=0;x<GW;x++)cell(s,x,y);
    text(64,3,"DECK KEY",11);
    text(64,4,"@  You",11);
    text(64,5,"H3 Foe / HP",12);
    text(64,6,"[] Keg  ! Ammo",14);
    text(64,7,"$? Loot",14);
    text(64,8,"+  Potion",10);
    text(64,9,"># Hatch",10);
    text(64,10,s->room==GANGWAY?"/ Blade A Mail":s->room==SMUGGLERS?"&  Chain":"w  Whip",11);
    text(64,11,"S  Search",7);
    text(64,12,"Space  Throw",7);
    text(64,13,"W  Sweep",7);
    text(64,14,"H  Drink",7);
    text(64,15,"V  Chart",11);
    text(64,16,"R  Retry",7);
    text(64,17,"?  Help",7);
    text(64,18,"Q  Title",7);
    rule(19);
    text(2,20,ship_goal(s),s->finished?10:(!h->hp||p->warning)?12:14);
    text(2,21,*p->action?p->action:detail(s),*p->action?15:7);
    text(2,22,p->reply,7);
    if(!h->hp)text(2,23,"Your lantern goes out.  R  Retry     Q  Title     Esc  Quit",12);
    else if(!s->finished)text(2,23,h->skill?
        "Train now   F  Fencing    P  Gunnery    T  Toughness    V  Details":
        "Arrows / IJKM  Move or attack     .  Wait     Esc  Quit",h->skill?14:3);
}

void log_screen(Game *s)
{
    Ship *p=&s->ship;
    Hero *h=&p->hero;
    char buf[80];
    int i,known;
    rule(1);
    text(3,1," SHIP'S CHART ",11);
    sprintf(buf," VOYAGE %u ",p->seed);text(60,1,buf,14);
    text(4,3,"1 ---- 2 ---- ?",3);
    text(4,4,"|      |",3);
    text(4,5,"4 ---- 3",3);
    text(4,6,"|",3);
    text(4,7,"5 ---- 6",3);
    text(4,8,"|",3);
    text(4,9,"?",3);
    for(i=0;i<DECKS;i++) {
        static const int x[]={4,11,11,4,4,11,18,4},y[]={3,3,5,5,7,7,3,9};
        known=i<NEST||p->maps[i].seen||p->maps[i==NEST?CATAPULT:SMUGGLERS].open;
        if(i>=NEST && s->room==(i==NEST?CATAPULT:SMUGGLERS)) {
            int row,col;
            for(row=0;row<GH;row++)for(col=0;col<GW;col++)
                if(s->tile[row][col]==LINK+i)known=1;
        }
        sprintf(buf,"%c",known?'1'+i:'?');
        text(x[i],y[i],buf,i==s->room?14:p->maps[i].seen?10:7);
        sprintf(buf,"%c %d %s",i==s->room?'@':p->maps[i].seen?'+':' ',i+1,
            known?deck_name(i):"Uncharted");
        text(23,i+3,buf,i==s->room?14:p->maps[i].seen?10:7);
    }
    text(48,3,"QUEST",11);
    sprintf(buf,"[%c] Lodestone  [%c] Token",h->stone?'x':' ',h->token?'x':' ');
    text(48,4,buf,7);
    sprintf(buf,"[%c] Seal       [%c] Brig key",h->seal?'x':' ',h->key?'x':' ');
    text(48,5,buf,7);
    sprintf(buf,"Chains %d/2    Chests %d",h->chains,h->finds);
    text(48,6,buf,7);
    text(48,8,h->blade?"Dancing Blade":"Cutlass",11);
    text(64,8,h->plate?"Silver plate":"Leather",11);
    if(h->ring)text(48,9,"Storm ring",14);
    if(h->cloak)text(64,9,"Hunter cloak",14);
    if(h->charm)text(48,10,"Dawn charm",14);
    if(h->bracers)text(64,10,"Bracers",14);
    rule(12);
    sprintf(buf,"Level %d   XP %d   HP %d/%d   AC %d   Training points %d",
        h->level,h->xp,h->hp,ship_maxhp(s),ship_ac(s),h->skill);
    text(3,13,buf,15);
    if(ship_next(s)) {
        sprintf(buf,"Next level at %d XP. Crew grant 1 XP and bosses grant 3.",ship_next(s));
        text(3,14,buf,7);
    } else text(3,14,"Maximum level reached.",10);
    sprintf(buf,"F   Fencing    %d    +1 to hit and +1 melee damage",h->sword);text(3,16,buf,11);
    sprintf(buf,"P   Gunnery    %d    +2 blast damage and two grenades",h->powder);text(3,17,buf,14);
    sprintf(buf,"T   Toughness  %d    +1 AC and restore up to 6 HP",h->guard);text(3,18,buf,10);
    text(3,20,h->skill?"Press F, P or T to train. Each choice costs one point.":"No training points left.",7);
    rule(22);
    text(3,22," V  Back    @  You    +  Visited    ?  Secret    Q  Title    Esc  Quit ",15);
}
