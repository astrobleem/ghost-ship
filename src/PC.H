#ifndef PC_H
#define PC_H
/* The machine: screen, keyboard, clock, sound and the save file. */
enum { VIA_AUTO, VIA_BIOS, VIA_VIDEO };
extern int hosted;          /* ELKS: keep away from ports and video memory */
int pc_open(int via);       /* 0 if the display is not 80 columns */
void pc_close(void);
void wipe(void);
void flush(void);
unsigned peek_cell(int at);
int key_waiting(void);
int key_read(int *scan);
void key_drain(void);
unsigned ticks(void);       /* 18.2 a second, wraps within the hour */
void rest(void);            /* let the machine breathe between polls */
int hold(unsigned ms);      /* 1 if a key cut it short */
void play(const unsigned char *effect);
int boom(unsigned ms,int soft);
void hush(void);
enum { TUNE_TITLE=1, TUNE_DAWN, TUNE_LOST };
void tune(int n);           /* 0 stops */
void tune_tick(void);       /* call once a tick */
int save_write(const Save *v);
int save_read(Save *v);
void save_erase(void);
#endif
