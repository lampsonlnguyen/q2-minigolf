#ifndef GOLF_GAME_H
#define GOLF_GAME_H
#include "course.h"
typedef enum { PLACE, AIM, POWER, ROLL, PAUSED, FINISHED } GolfMode;
enum { GOLF_PUTT=1, GOLF_BOUNCE=2, GOLF_CUP=4, GOLF_HAZARD=8 };
typedef struct { GolfMode mode, previous; double angle, power, phase, x,y,vx,vy,shot_x,shot_y,roll_time; unsigned strokes, sunk, fast, audio_events; const CourseHole *hole; } Golf;
void golf_init(Golf *g,double x,double y);
int golf_init_hole(Golf *g,const CourseHole *h);
void golf_wheel(Golf *g,int steps);
void golf_select(Golf *g);
void golf_menu(Golf *g);
void golf_tick(Golf *g,double dt);
/* Advance shared scene time at each physics substep; optional clock. */
void golf_tick_clock(Golf *g,double dt,double *clock);
#endif
