#include "game.h"
#include <assert.h>
static void physics(void){
    static CourseHole h;h.has_playfield=1;h.tee_x=10;h.tee_y=20;h.tee_min_x=8;h.tee_max_x=12;h.cup=(CoursePoint){100,100};
    h.vertex_count=2;h.vertices[0]=(CoursePoint){20,0};h.vertices[1]=(CoursePoint){20,40};h.edge_count[0]=1;h.edges[0][0]=(CourseEdge){0,1,0,0x203,0x800};
    Golf g;assert(!golf_init_hole(&g,&h));golf_wheel(&g,100);assert(g.x==12);golf_wheel(&g,-100);assert(g.x==8);
    g.mode=ROLL;g.vx=200;g.strokes=1;golf_tick(&g,.1);assert(g.vx<0&&g.x<20);
    g.mode=ROLL;g.x=96;g.y=100;g.vx=40;g.vy=0;golf_tick(&g,.1);assert(g.sunk&&g.mode==FINISHED&&g.x==100);
    golf_init_hole(&g,&h);g.mode=ROLL;g.strokes=10;g.vx=.2;golf_tick(&g,.1);assert(g.mode==FINISHED&&!g.sunk);
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=30;golf_select(&g);assert(g.fast);golf_tick(&g,.1);assert(g.roll_time>.39);
    assert(!course_wall(&(CourseEdge){.material=0x304}));
}
int main(void){physics();Golf g;golf_init(&g,0,0);golf_select(&g);assert(g.mode==AIM);golf_wheel(&g,2);assert(g.angle>0);golf_select(&g);for(int i=0;i<5;i++)golf_tick(&g,.1);assert(g.power>.49&&g.power<.51);golf_menu(&g);assert(g.mode==AIM);golf_select(&g);golf_tick(&g,.1);golf_select(&g);assert(g.mode==ROLL&&g.strokes==1);golf_menu(&g);assert(g.mode==PAUSED);golf_select(&g);for(int i=0;i<100;i++)golf_tick(&g,.1);assert(g.mode==AIM);return 0;}
