#ifndef GOLF_GAME_H
#define GOLF_GAME_H
#include "course.h"
typedef enum { PLACE, AIM, POWER, ROLL, PAUSED, FINISHED } GolfMode;
typedef struct { GolfMode mode, previous; double angle, power, phase, x,y,vx,vy,shot_x,shot_y,roll_time; unsigned strokes, sunk, fast; const CourseHole *hole; } Golf;
void golf_init(Golf *g,double x,double y);
int golf_init_hole(Golf *g,const CourseHole *h);
void golf_wheel(Golf *g,int steps);
void golf_select(Golf *g);
void golf_menu(Golf *g);
void golf_tick(Golf *g,double dt);
#endif
