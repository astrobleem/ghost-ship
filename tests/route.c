/* Host-only Ghost Ship route finder. Each transition is a normal ship_key.
   stdout = complete raw keyboard stream. Diagnostics are sent to stderr. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GAME.H"

#define N (GW*GH)
#define INF 20000
#define LIMIT 4096
#define LEN(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define POS(x,y) ((y)*GW+(x))
#define X(k) ((k)%GW)
#define Y(k) ((k)/GW)
#define DEAD (-1000000)
static Game g,sim;
static char route[LIMIT+1];
static int visits[N],dist[N],queue[N],nkeys,debug,style;
static int dx[8]={-1,1,0,0,-1,1,-1,1},dy[8]={0,0,-1,1,-1,-1,1,1};
static const char commands[]="jkim7913 wh.s";

/* Negative codes name opponents. Nonnegative codes name tiles. Optional
   supplies may have been acquired incidentally before the scheduled stop. */
static const int plan[]={
    POWDER, PLATE, BLADE, STONE, CHEST, GEM, LINK+1,
    POWDER, -BATTLEMASTER, CHEST, SEAM, LINK+6,
    CHARM, CHEST, GEM, LINK+1,
    CHEST, LINK+2,
    POWDER, -CAPTAIN, CHEST, GEM, LINK+3,
    POWDER, -BERSERKER, CHEST, GEM, LINK+4,
    POWDER, CHAIN, CHAIN, SEAM, LINK+7,
    BRACERS, CHEST, GEM, LINK+4,
    CHEST, LINK+5,
    -DEMOS
};

static int link_tile(int t) { return t>=LINK && t<LINK+8; }
static int substr(int a,int b) { return a>b?a-b:b-a; }
static int next_to(int x,int y,int a,int b)
{
    return substr(x,a)<=1 && substr(y,b)<=1;
}
static int hard(int x,int y)
{
    int t;
    if(x<0||y<0||x>=GW||y>=GH)return 1;
    t=g.tile[y][x];
    return t==WALL||t==WATER||t==SEAM||(t==DOOR&&!g.ship.hero.key);
}
static int match(Game *s,int k,int target)
{
    return target<0 ? s->enemy[Y(k)][X(k)]==-target :
                      s->tile[Y(k)][X(k)]==target;
}
static int find_target(int target)
{
    int k,best=INF,chosen=-1,d;
    for(k=0;k<N;k++)if(match(&g,k,target)){
        d=substr(g.px,X(k))+substr(g.py,Y(k));
        if(d<best){best=d;chosen=k;}
    }
    return chosen;
}

/* Reverse distance to the nearest objective. A return landing may itself
   be a staircase. Permit leaving it but never take the wrong transition. */
static int field(int target,int permissive)
{
    int head=0,tail=0,x,y,nx,ny,k,j,i,t;
    for(k=0;k<N;k++){
        dist[k]=INF;
        if(match(&g,k,target)){
            dist[k]=0;
            queue[tail++]=k;
        }
    }
    while(head<tail){
        k=queue[head++];
        x=X(k);y=Y(k);
        for(i=0;i<8;i++){
            nx=x+dx[i];ny=y+dy[i];
            if(hard(nx,ny))continue;
            j=POS(nx,ny);
            if(dist[j]!=INF)continue;
            if(i>=4&&(hard(nx,y)||hard(x,ny)))continue;
            t=g.tile[ny][nx];
            if((nx!=g.px||ny!=g.py)&&
               (link_tile(t)||(!permissive&&(t==RUBBLE||g.barrel[ny][nx]))))
                continue;
            dist[j]=dist[k]+1;
            queue[tail++]=j;
        }
    }
    return dist[POS(g.px,g.py)];
}

static int foe_hp(Game *s)
{
    int x,y,total=0;
    for(y=0;y<GH;y++)for(x=0;x<GW;x++)total+=s->ship.hp[y][x];
    return total;
}
static int is_supply(int t)
{
    return t==POWDER||t==WHIP||t==GEM||t==CHEST;
}
static int select_key(int target,int loc,int age)
{
    int base,howmany,score,best=DEAD,choice=-1,i,key,damage,heal,cost;
    int k0,k,t,near_seam,open,changed,offset,gain,stalled;
    Hero *a=&g.ship.hero,*b=&sim.ship.hero;
    base=field(target,0);
    if(base==INF)base=field(target,1);
    k0=POS(g.px,g.py);
    if(base==INF&&target>=0)return -1;
    near_seam=target==SEAM&&next_to(g.px,g.py,X(loc),Y(loc));
    howmany=foe_hp(&g);
    offset=(style*7)%(LEN(commands)-1);
    for(i=0;i<LEN(commands)-1;i++){
        key=commands[(i+offset)%(LEN(commands)-1)];
        if(key=='s'&&!near_seam)continue;
        if(key=='h'&&(!a->potions||ship_maxhp(&g)-a->hp<4))continue;
        if(key==' '&&!a->bombs)continue;
        if(key=='w'&&!a->whips)continue;
        if(key=='.'&&age<2)continue;
        sim=g;
        ship_key(&sim,key,0);
        if(!b->hp)continue;
        if(sim.finished)return key;
        if(sim.room!=g.room){
            if(target==LINK+sim.room)return key;
            continue;
        }
        k=POS(sim.px,sim.py);
        t=g.tile[sim.py][sim.px];
        changed=(k!=k0);
        open=sim.tile[Y(loc)][X(loc)]!=g.tile[Y(loc)][X(loc)];
        if(key=='s'&&open)return key;
        if(!changed&&!open&&sim.ship.turns==g.ship.turns&&
           sim.dx==g.dx&&sim.dy==g.dy)continue;
        if(dist[k]==INF&&changed)continue;
        damage=howmany-foe_hp(&sim);
        heal=b->hp-a->hp;
        gain=base-dist[k];
        score=45*gain;
        stalled=!changed&&!damage&&!open&&heal<=0;
        if(changed){
            score-=visits[k]*14;
            if(t==target)score+=100;
            if(is_supply(t))score+=10;
            if(t==PLATE||t==BLADE||t==CHARM||t==BRACERS)score+=28;
        }else if(stalled)score-=22;
        if(!changed&&!open&&sim.ship.turns==g.ship.turns)score-=55;
        if(damage>0)score+=27+damage*7;
        if(heal<0)score+=heal*(a->hp<11?15:6);
        if(key=='h')score+=heal*6-(a->hp>12?42:0)+(a->hp<10?100:0);
        if(key=='w'||key==' '){
            cost=key=='w'?24:34;
            if(a->bombs>3||a->whips>3)cost-=12;
            if(style&1)cost+=12;
            score-=cost;
            if(!damage){
                int j,broken=0;
                for(j=0;j<N;j++)if(g.barrel[Y(j)][X(j)]>sim.barrel[Y(j)][X(j)]||
                     (g.tile[Y(j)][X(j)]==RUBBLE&&sim.tile[Y(j)][X(j)]!=RUBBLE))broken++;
                if(broken)score+=80;
                else score-=55;
            }
        }
        if(g.ship.warning&&!ship_danger(&g,sim.px,sim.py))score+=45;
        if(b->hp<=5)score-=55;
        if(stalled&&age>1&&key=='.')score+=30;
        if(score>best){best=score;choice=key;}
    }
    return choice;
}

static int voyage(unsigned seed)
{
    int i,target,loc,age,key,rounds,previous,d,here,old,init;
    board_ship(&g,seed);
    nkeys=0;
    for(i=0;i<LEN(plan)&&!g.finished;i++){
        target=plan[i];
        if(target==GEM&&g.ship.hero.potions>=2)continue;
        if(target==POWDER&&g.ship.hero.bombs>=4)continue;
        if(target==WHIP&&g.ship.hero.whips>=3)continue;
        init=g.room;
        previous=INF;age=0;
        memset(visits,0,sizeof(visits));
        if(debug)fprintf(stderr,"[%d] room %d target %d HP %d\n",
                          nkeys,g.room,target,g.ship.hero.hp);
        for(rounds=0;rounds<160;rounds++){
            if(nkeys>=LIMIT)return 0;
            if(g.finished||g.room!=init)break;
            loc=find_target(target);
            if(loc<0){
                if(link_tile(target))return 0;
                break;
            }
            here=POS(g.px,g.py);
            if(g.ship.hero.skill){
                const char *train="fpt";
                int count;
                if(!g.ship.hero.sword)train="fpt";
                else if(!g.ship.hero.powder)train="ptf";
                else if(!g.ship.hero.guard)train="tfp";
                for(count=0;count<3;count++){
                    sim=g;
                    ship_key(&sim,train[count],0);
                    if(sim.ship.hero.skill<g.ship.hero.skill){
                        route[nkeys++]=train[count];
                        ship_key(&g,train[count],0);
                        break;
                    }
                }
                if(count<3)continue;
            }
            key=select_key(target,loc,age);
            if(key<0){
                if(is_supply(target))break;
                return 0;
            }
            d=dist[here];
            if(d<previous){previous=d;age=0;}
            else age++;
            visits[here]++;
            old=foe_hp(&g);
            route[nkeys++]=(char)key;
            ship_key(&g,key,0);
            if(debug>1)fprintf(stderr,"  %d %c %d,%d hp %d  %s  %s\n",
                nkeys,key,g.px,g.py,g.ship.hero.hp,g.ship.action,g.ship.reply);
            if(!g.ship.hero.hp)return 0;
            if(g.room!=init||g.finished)break;
            if(target>=0&&!match(&g,loc,target))break;
            if(target>=0&&g.px==X(loc)&&g.py==Y(loc)&&here!=loc)break;
            if(foe_hp(&g)<old){age=0;visits[here]=0;}
        }
        if(rounds>=160&&!is_supply(target))return 0;
    }
    return g.finished && g.ship.hero.charm && g.ship.hero.bracers &&
           g.ship.hero.plate && g.ship.hero.blade;
}

int main(int argc,char **argv)
{
    unsigned seed=argc>1?(unsigned)strtoul(argv[1],NULL,10):42;
    int ok=0;
    debug=argc>2?atoi(argv[2]):0;
    for(style=0;style<4;style++)if(voyage(seed)){ok=1;break;}
    route[nkeys]=0;
    fprintf(stderr,"%s seed %u style %d room %d pos %d,%d HP %d/%d keys %d\n",
       ok?"PASS":"FAIL",seed,style,g.room,g.px,g.py,
       g.ship.hero.hp,ship_maxhp(&g),nkeys);
    if(!ok){fprintf(stderr,"Last: %s  %s\n",g.ship.action,g.ship.reply);return 1;}
    fprintf(stderr,"Lv%d XP%d sword %d guard %d powder %d finds %d charm %d bracers %d\n",
          g.ship.hero.level,g.ship.hero.xp,g.ship.hero.sword,g.ship.hero.guard,
          g.ship.hero.powder,g.ship.hero.finds,g.ship.hero.charm,g.ship.hero.bracers);
    if(fwrite(route,1,nkeys,stdout)!=(size_t)nkeys)return 2;
    return 0;
}
