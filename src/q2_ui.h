#ifndef Q2_GOLF_UI_H
#define Q2_GOLF_UI_H
#include "render.h"
#define QW 375
#define QH 320
typedef enum { ACT_NONE, ACT_REDRAW, ACT_LOAD, ACT_EXIT, ACT_SAVE_HOME, ACT_SAVE_EXIT } Action;
typedef struct { unsigned course,hole,choice; int wheel; int menu; unsigned female; } Q2UI;
Action q2_input(Q2UI *ui,Golf *g,const char *msg);
void q2_compose(const Q2UI *ui,const Golf *g,const uint16_t *portrait,uint16_t *landscape);
void q2_blit(const uint16_t *landscape,uint32_t *physical,size_t stride);
void q2_startup_error(uint16_t *landscape);
#endif
