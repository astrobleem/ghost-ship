/* No real disk. Exercise the exact save transaction using deterministic
   DOS-style short writes, failed closes, reads, deletes and renames. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "GAME.H"

int hosted;
static unsigned short *todo[80*24];
enum { SLOT_SAV, SLOT_BAK, SLOT_TMP, SLOT_COUNT };
static struct Slot {
    unsigned char bytes[sizeof(Save)+1];
    unsigned size,pos;
    int exists;
} slots[SLOT_COUNT];
static unsigned calls,fail_at;
static unsigned failures;
static int fails(void) {return ++calls==fail_at;}
static int slot(const char *name)
{
    assert(!strncmp(name,"GHOST.",6));
    return !strcmp(name+6,"SAV")?SLOT_SAV:!strcmp(name+6,"BAK")?SLOT_BAK:SLOT_TMP;
}
static int dos_open(const char *name)
{
    int i=slot(name);
    if(fails())return -5;
    if(!slots[i].exists)return -2;
    slots[i].pos=0;return i;
}
static int dos_create(const char *name)
{
    int i=slot(name);
    if(fails())return -5;
    memset(&slots[i],0,sizeof(slots[i]));slots[i].exists=1;
    return i;
}
static int dos_read(int f,void *buf,unsigned n)
{
    struct Slot *s=&slots[f];
    if(fails())return -1;
    assert(s->pos<=s->size);
    if(n>s->size-s->pos)n=s->size-s->pos;
    memcpy(buf,s->bytes+s->pos,n);s->pos+=n;
    return n;
}
static int dos_write(int f,const void *buf,unsigned n)
{
    struct Slot *s=&slots[f];
    if(fails())n/=2;
    assert(s->pos+n<=sizeof(s->bytes));
    memcpy(s->bytes+s->pos,buf,n);s->pos+=n;
    s->size=s->pos;return n;
}
static int dos_close(int f) {(void)f;return fails()?-1:0;}
static int dos_erase(const char *name)
{
    int i=slot(name);
    if(fails())return -5;
    if(!slots[i].exists)return -2;
    memset(&slots[i],0,sizeof(slots[i]));return 0;
}
static int dos_rename(const char *from,const char *to)
{
    int i=slot(from),j=slot(to);
    assert(!hosted);
    if(fails()||!slots[i].exists||slots[j].exists)return -1;
    slots[j]=slots[i];memset(&slots[i],0,sizeof(slots[i]));return 0;
}

#include "SAVE.H"

static Game g;
static Save before,after,check;

static void put(int index,const Save *v)
{
    struct Slot *s=&slots[index];
    memset(s,0,sizeof(*s));s->exists=1;s->size=sizeof(*v);
    memcpy(s->bytes,v,sizeof(*v));
}

static int same_slot(int index,const Save *v)
{
    const struct Slot *s=&slots[index];
    return s->exists&&s->size==sizeof(*v)&&!memcmp(s->bytes,v,sizeof(*v));
}

static unsigned trial(int state,unsigned fail)
{
    unsigned total;
    int success;
    memset(slots,0,sizeof(slots));
    /* Three committed starting states: ordinary primary; backup only;
       damaged primary with a verified backup. */
    if(!state)put(SLOT_SAV,&before);
    else {
        put(SLOT_BAK,&before);
        if(state==2){put(SLOT_SAV,&before);slots[SLOT_SAV].size--;}
    }
    calls=0;fail_at=fail;
    success=save_write(&after);total=calls;fail_at=0;
    assert(save_read(&check));
    if(success) {
        assert(!memcmp(&check,&after,sizeof(check)));
        assert(same_slot(SLOT_SAV,&after));
    } else {
        assert(same_slot(SLOT_SAV,&before)||same_slot(SLOT_BAK,&before));
        assert(!memcmp(&check,&before,sizeof(check))||!memcmp(&check,&after,sizeof(check)));
        failures++;
    }
    return total;
}
int main(void)
{
    int state;
    unsigned i,n;
    board_ship(&g,42);ship_save(&g,&before);
    ship_key(&g,'j',0);ship_save(&g,&after);
    assert(memcmp(&before,&after,sizeof(before)));
    for(hosted=0;hosted<=1;hosted++)for(state=0;state<=2;state++) {
        n=trial(state,0);
        for(i=1;i<=n;i++)trial(state,i);
    }
    /* A record with trailing bytes is not our exact same-version file. */
    memset(slots,0,sizeof(slots));
    put(SLOT_SAV,&after);slots[SLOT_SAV].size++;
    put(SLOT_BAK,&before);
    assert(save_read(&check)&&!memcmp(&check,&before,sizeof(check)));
    save_erase();assert(!save_read(&check));
    printf("PASS  save transaction, %u failed operations preserved an old committed voyage\n",failures);
    return 0;
}
