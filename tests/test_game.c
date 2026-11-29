#include "game.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void physics(void){
    static CourseHole h;h.has_playfield=1;h.tee_x=10;h.tee_y=20;h.tee_min_x=8;h.tee_max_x=12;h.cup=(CoursePoint){100,100};
    h.vertex_count=2;h.vertices[0]=(CoursePoint){20,0};h.vertices[1]=(CoursePoint){20,40};h.edge_count[0]=1;h.edges[0][0]=(CourseEdge){0,1,0,0x203,0x800};
    Golf g;assert(!golf_init_hole(&g,&h));golf_wheel(&g,100);assert(g.x==12);golf_wheel(&g,-100);assert(g.x==8);
    g.mode=ROLL;g.vx=200;g.strokes=1;golf_tick(&g,.1);assert(g.vx<0&&g.x<20);assert(g.audio_events&GOLF_BOUNCE);
    g.mode=ROLL;g.x=96;g.y=100;g.vx=40;g.vy=0;golf_tick(&g,.1);assert(g.sunk&&g.mode==FINISHED&&g.x==100);assert(g.audio_events&GOLF_CUP);
    golf_init_hole(&g,&h);g.mode=ROLL;g.strokes=10;g.vx=.2;golf_tick(&g,.1);assert(g.mode==FINISHED&&!g.sunk);
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=30;golf_select(&g);assert(g.fast);golf_tick(&g,.1);assert(g.roll_time>.39);
    assert(!course_wall(&(CourseEdge){.material=0x304}));
}
static void collision_and_hazards(void){
    static CourseHole h;h.has_playfield=1;h.tee_x=10;h.tee_y=20;h.cup=(CoursePoint){100,100};
    h.vertex_count=2;h.vertices[0]=(CoursePoint){20,0};h.vertices[1]=(CoursePoint){20,40};h.edge_count[0]=1;h.edges[0][0]=(CourseEdge){0,1,0,0x203,0x800};
    Golf g;assert(!golf_init_hole(&g,&h));g.mode=ROLL;g.vx=360;g.strokes=1;golf_tick(&g,.025);assert(g.vx<0&&g.x<18);
    h.vertices[0]=(CoursePoint){20,20};h.vertices[1]=(CoursePoint){20,30};
    golf_init_hole(&g,&h);g.mode=ROLL;g.y=18.5;g.vx=360;g.strokes=1;golf_tick(&g,.04);assert(g.vy<0);
    /* Closed material-3 region surrounded by material 1, with open edges. */
    h.vertex_count=4;h.vertices[0]=(CoursePoint){5,5};h.vertices[1]=(CoursePoint){25,5};h.vertices[2]=(CoursePoint){25,35};h.vertices[3]=(CoursePoint){5,35};h.edge_count[0]=4;
    for(unsigned i=0;i<4;i++)h.edges[0][i]=(CourseEdge){i,(i+1)%4,0,0x103,0x800};
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=360;g.shot_x=g.x;g.shot_y=g.y;g.strokes=1;golf_tick(&g,.1);assert(g.mode==AIM&&g.x==10&&g.y==20&&g.strokes==1);
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=360;g.shot_x=g.x;g.shot_y=g.y;g.strokes=10;golf_tick(&g,.1);assert(g.mode==FINISHED&&!g.sunk&&g.x==10);
    /* Unknown material is not automatically a hazard. */
    for(unsigned i=0;i<4;i++)h.edges[0][i].material=0x803;
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=360;g.strokes=1;golf_tick(&g,.05);assert(g.mode==ROLL&&g.x>25);
    Golf a,b;golf_init(&a,10,10);a.mode=ROLL;a.vx=100;b=a;b.fast=1;
    for(unsigned i=0;i<4;i++)golf_tick(&a,.1);
    golf_tick(&b,.1);assert(fabs(a.x-b.x)<1e-8&&fabs(a.vx-b.vx)<1e-8);
}
static unsigned char *read_blob(const char *root,const char *name,size_t *n){
    char path[1024];int len=snprintf(path,sizeof path,"%s/%s",root,name);assert(len>0&&(size_t)len<sizeof path);
    FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long size=ftell(f);assert(size>0);rewind(f);
    unsigned char *p=malloc((size_t)size);assert(p);assert(fread(p,1,(size_t)size,f)==(size_t)size);fclose(f);*n=(size_t)size;return p;
}
/* Original resources are supplied locally, never committed. This is a
 * termination/stability smoke test, not a hole-in-one or parity test. */
static void original_shots(const char *root){
    static CourseHole h;unsigned shots=0;
    for(unsigned c=0;c<3;c++){
        char name[16];size_t dn,in;snprintf(name,sizeof name,"c%02u",c);unsigned char *d=read_blob(root,name,&dn);
        snprintf(name,sizeof name,"c%02u0",c);unsigned char *ix=read_blob(root,name,&in);
        for(unsigned k=0;k<18;k++){
            assert(!course_hole(d,dn,ix,in,k,&h));
            for(unsigned a=0;a<8;a++){
                Golf g;assert(!golf_init_hole(&g,&h));golf_select(&g);golf_wheel(&g,(int)a*15);golf_select(&g);g.power=a%2?.95:.45;golf_select(&g);golf_select(&g);
                for(unsigned step=0;step<60&&g.mode==ROLL;step++){
                    golf_tick(&g,.1);assert(isfinite(g.x)&&isfinite(g.y)&&isfinite(g.vx)&&isfinite(g.vy));
                }
                assert(g.mode==AIM||g.mode==FINISHED);assert(g.strokes==1);assert(!g.vx&&!g.vy);shots++;
            }
        }
        free(d);free(ix);
    }
    printf("%u original-hole shot traces terminated across 54 holes\n",shots);
}
int main(int argc,char **argv){physics();collision_and_hazards();if(argc>1)original_shots(argv[1]);Golf g;golf_init(&g,0,0);golf_select(&g);assert(g.mode==AIM);golf_wheel(&g,2);assert(g.angle>0);golf_select(&g);for(int i=0;i<5;i++)golf_tick(&g,.1);assert(g.power>.49&&g.power<.51);golf_menu(&g);assert(g.mode==AIM);golf_select(&g);golf_tick(&g,.1);golf_select(&g);assert(g.mode==ROLL&&g.strokes==1);golf_menu(&g);assert(g.mode==PAUSED);golf_select(&g);for(int i=0;i<100;i++)golf_tick(&g,.1);assert(g.mode==AIM);return 0;}
