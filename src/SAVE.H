/* Internal file transaction, shared by the DOS adapter and the host
   failure tests. All filenames are ordinary 8.3 in the working folder. */
static const char file[]="GHOST.SAV",backup[]="GHOST.BAK",temp[]="GHOST.TMP";
enum { RECORD_IO=-1, RECORD_MISSING, RECORD_INVALID, RECORD_VALID };

static int read_record(const char *name,Save *v)
{
    int f=dos_open(name),n,tail=0;
    unsigned char extra;
    if(f<0)return f==-2||f==-3?RECORD_MISSING:RECORD_IO;
    n=dos_read(f,v,sizeof(*v));
    if(n==sizeof(*v))tail=dos_read(f,&extra,1);
    if(dos_close(f)||n<0||tail<0)return RECORD_IO;
    return n==sizeof(*v)&&!tail&&ship_load(0,v)?RECORD_VALID:RECORD_INVALID;
}

static int write_record(const char *name,const Save *v,Save *check)
{
    int f=dos_create(name),n;
    if(f<0)return 0;
    n=dos_write(f,v,sizeof(*v));
    if(dos_close(f)||n!=sizeof(*v))return 0;
    return read_record(name,check)==RECORD_VALID&&!memcmp(v,check,sizeof(*v));
}

static int erase_record(const char *name)
{
    int rc=dos_erase(name);
    return !rc||rc==-2||rc==-3;
}

int save_read(Save *v)
{
    return read_record(file,v)==RECORD_VALID||read_record(backup,v)==RECORD_VALID;
}

/* Keep the old save readable until the new complete record has been
   written and checked. A failed final operation leaves GHOST.BAK
   available to Continue; no extra player intervention is required.
   The DOS2ELKS adapter may not offer rename: on that path, copy and
   verify the old record before overwriting the primary. */
int save_write(const Save *v)
{
    Save *check=(Save *)todo; /* two records fit the idle screen-cell list */
    Save *old=check+1;
    int status;
    if(!write_record(temp,v,check))return 0;
    status=read_record(file,old);
    if(status==RECORD_IO)return 0;
    if(hosted) {
        if(status==RECORD_VALID&&!write_record(backup,old,check))return 0;
        if(!write_record(file,v,check))return 0;
        erase_record(temp);
        return 1;
    }
    if(status==RECORD_VALID) {
        if(!erase_record(backup)||dos_rename(file,backup))return 0;
    } else if(status==RECORD_INVALID&&!erase_record(file))return 0;
    if(dos_rename(temp,file))return 0;
    return read_record(file,check)==RECORD_VALID&&!memcmp(v,check,sizeof(*v));
}

void save_erase(void)
{
    erase_record(file);erase_record(backup);erase_record(temp);
}
