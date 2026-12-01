#ifndef GOLF_MENU_H
#define GOLF_MENU_H
#include "original.h"
#include "session.h"
#define MENU_TEXT_COUNT 98
typedef struct { const char *s[MENU_TEXT_COUNT]; } MenuText;
typedef enum {
    M_PLAY,M_MAIN,M_MODES,M_COURSE,M_HOLE,M_PAUSE,M_VOLUME,M_OPTIONS,M_HELP,M_INFO,M_SCORE,
    M_CONFIRM_EXIT,M_RETURN,M_END,M_STATS,M_TURN,M_CONFIRM_NEW,M_CONFIRM_RESET,
    M_CONFIRM_SAVE,M_CONFIRM_ABANDON,M_RESULT,M_NOTICE
} MenuPage;
typedef enum { M_NONE,M_DRAW,M_START,M_RESUME,M_EXIT,M_HOME,M_CONTINUE,M_SAVE_HOME,M_SAVE_EXIT } MenuAction;
typedef struct {
    MenuPage page,parent;
    unsigned choice,course,hole,mode,info,scroll,round_active,dirty,notice,save_exit,volume,current_par,dim_supported,dimmed,native_supported,native_music;
    int wheel;
    Profile profile;
} Menu;
int menu_text(MenuText *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in);
void menu_init(Menu *m);
void menu_save_result(Menu *m,int ok,int exit_requested);
Action menu_game_input(Menu *m,Q2UI *u,Golf *g,const char *msg,unsigned par);
MenuAction menu_input(Menu *m,const char *msg);
void menu_draw(const Menu *m,const MenuText *t,const OriginalArt *a,uint16_t *land);
#endif
