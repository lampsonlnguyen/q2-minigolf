#ifndef GOLF_MENU_H
#define GOLF_MENU_H
#include "original.h"
#define MENU_TEXT_COUNT 98
/* Pointers borrow the caller's original language blob. */
typedef struct { const char *s[MENU_TEXT_COUNT]; } MenuText;
typedef enum { M_PLAY,M_MAIN,M_MODES,M_COURSE,M_HOLE,M_PAUSE,M_OPTIONS,M_HELP,M_INFO,M_SCORE,M_CONFIRM_EXIT,M_CONFIRM_MENU,M_END } MenuPage;
typedef enum { M_NONE,M_DRAW,M_START,M_RESUME,M_EXIT,M_HOME } MenuAction;
typedef struct { MenuPage page, parent; unsigned choice,course,hole,practice,player,info,scroll,music,fx,round_active; int wheel; unsigned char strokes[18],pars[18]; } Menu;
int menu_text(MenuText *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in);
void menu_init(Menu *m);
void menu_pause(Menu *m);
MenuAction menu_input(Menu *m,const char *msg);
Action menu_game_input(Menu *m,Q2UI *u,Golf *g,const char *msg,unsigned par);
void menu_record(Menu *m,unsigned hole,unsigned strokes,unsigned par);
void menu_draw(const Menu *m,const MenuText *t,const OriginalArt *a,uint16_t *land);
#endif
