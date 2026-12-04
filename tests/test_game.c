#include "game.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static int moving_test_provider(void *ctx,unsigned index,double time,GolfBarrier *out){
    (void)ctx;
    if(index)return 0;
    double x=13-400*time;
    *out=(GolfBarrier){x,0,x,40,-400,0,0};
    return 1;
}
static void moving_barrier_physics(void){
    Golf g;golf_init(&g,10,20);g.mode=ROLL;g.vx=10;
    g.barriers=moving_test_provider;g.barrier_count=1;
    double clock=0;
    golf_tick_clock(&g,.005,&clock);
    assert(g.vx< -400&&(g.audio_events&GOLF_BOUNCE));
    assert(fabs(clock-.005)<1e-9);
    /* A moving barrier must also strike a ball with zero initial velocity. */
    golf_init(&g,10,20);g.mode=ROLL;
    g.barriers=moving_test_provider;g.barrier_count=1;
    clock=0;golf_tick_clock(&g,.005,&clock);
    assert(g.mode==ROLL&&g.vx< -400&&(g.audio_events&GOLF_BOUNCE));
    assert(g.x<10&&fabs(clock-.005)<1e-9);
    golf_init(&g,10,20);g.mode=ROLL;g.vx=10;
    clock=0;golf_tick_clock(&g,.005,&clock);
    assert(g.vx>0&&!(g.audio_events&GOLF_BOUNCE));
}
static int rotating_test_provider(void *ctx,unsigned index,double time,GolfBarrier *out){
    if(index)return 0;
    double w=*(double *)ctx,c=cos(w*time),s=sin(w*time);
    *out=(GolfBarrier){20+20*s,20-20*c,20-20*s,20+20*c,0,0,w};
    return 1;
}
static void rotating_barrier_test(void){
    double w=20,clock=0;
    Golf g;golf_init(&g,17,35);g.mode=AIM;g.strokes=1;
    g.barriers=rotating_test_provider;g.barrier_context=&w;g.barrier_count=1;
    golf_tick_clock(&g,.005,&clock);
    assert(g.mode==ROLL&&g.vx< -300&&g.strokes==1);
    assert(g.audio_events&GOLF_BOUNCE);
    assert(fabs(clock-.005)<1e-9);
    w=-20;clock=0;
    golf_init(&g,17,35);g.mode=AIM;g.strokes=1;
    g.barriers=rotating_test_provider;g.barrier_context=&w;g.barrier_count=1;
    golf_tick_clock(&g,.005,&clock);
    assert(g.mode==AIM&&g.x==17&&!g.audio_events);
    w=20;clock=0;
    golf_init(&g,23,5);g.mode=ROLL;g.strokes=1;
    g.barriers=rotating_test_provider;g.barrier_context=&w;g.barrier_count=1;
    golf_tick_clock(&g,.005,&clock);
    assert(g.mode==ROLL&&g.vx>300&&(g.audio_events&GOLF_BOUNCE));
}
static void resting_barrier_test(void){
    Golf g;double clock=0;
    golf_init(&g,10,20);g.mode=AIM;g.strokes=1;
    g.barriers=moving_test_provider;g.barrier_count=1;
    golf_tick_clock(&g,.005,&clock);
    assert(g.mode==ROLL&&g.strokes==1&&g.vx< -400);
    assert(g.audio_events&GOLF_BOUNCE);
    assert(g.shot_x==10&&g.shot_y==20);
    assert(fabs(clock-.005)<1e-9);
    golf_init(&g,10,20);g.barriers=moving_test_provider;g.barrier_count=1;
    clock=0;golf_tick_clock(&g,.005,&clock);
    assert(g.mode==PLACE&&g.x==10&&!g.audio_events);
}
static void shared_clock_test(void){
    Golf g;golf_init(&g,10,20);
    double clock=0;
    golf_tick_clock(&g,.1,&clock);assert(fabs(clock-.1)<1e-9);
    golf_menu(&g);assert(g.mode==PAUSED);
    golf_tick_clock(&g,.1,&clock);assert(fabs(clock-.1)<1e-9);
    golf_menu(&g);assert(g.mode==PLACE);
    g.mode=ROLL;g.fast=1;g.vx=100;
    golf_tick_clock(&g,.1,&clock);assert(fabs(clock-.5)<1e-9);
    g.vx=.1;g.vy=0;
    golf_tick_clock(&g,.1,&clock);
    assert(g.mode==AIM&&fabs(clock-.60375)<1e-9);
    golf_tick_clock(&g,NAN,&clock);assert(fabs(clock-.60375)<1e-9);
}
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
static void slope_physics(void){
    static CourseHole h;h.has_playfield=1;h.tee_x=20;h.tee_y=20;h.cup=(CoursePoint){200,200};
    h.vertex_count=4;h.vertices[0]=(CoursePoint){5,5};h.vertices[1]=(CoursePoint){45,5};h.vertices[2]=(CoursePoint){45,45};h.vertices[3]=(CoursePoint){5,45};h.edge_count[0]=4;
    static const double xs[]={1,1,0,-1,-1,-1,0,1},ys[]={0,-1,-1,-1,0,1,1,1};
    for(unsigned dir=0;dir<8;dir++){
        for(unsigned grade=0;grade<3;grade++){
            unsigned code=128+16*dir+(grade==0?0:grade==1?8:15);
            for(unsigned i=0;i<4;i++)h.edges[0][i]=(CourseEdge){i,(i+1)%4,0,0x100|code,0x800};
            assert(course_surface(&h,20,20)==(int)code);
            assert(course_surface(&h,0,0)==1);
            double ax,ay;assert(course_slope((int)code,&ax,&ay));
            assert(ax*xs[dir]>=0&&ay*ys[dir]>=0);
            assert(fabs(hypot(ax,ay)-(12+4*(code&15)))<1e-8);
            Golf g;assert(!golf_init_hole(&g,&h));g.mode=ROLL;g.strokes=1;golf_tick(&g,.1);
            assert(g.mode==ROLL&&g.vx*xs[dir]+g.vy*ys[dir]>0);
            assert((g.x-20)*xs[dir]+(g.y-20)*ys[dir]>0);
            assert(course_wall(&(CourseEdge){.material=(uint16_t)(0x200|code)}));
            assert(!course_wall(&(CourseEdge){.material=(uint16_t)(0x300|code)}));
        }
    }
    double ax,ay;assert(!course_slope(0x81,&ax,&ay)&&ax==0&&ay==0);
    assert(!course_slope(0x30,&ax,&ay));
    assert(!course_slope(6,&ax,&ay));
    for(unsigned i=0;i<4;i++)h.edges[0][i].material=0x18f;
    Golf g;golf_init_hole(&g,&h);g.mode=ROLL;g.vx=-2;g.strokes=1;
    golf_tick(&g,.1);assert(g.mode==ROLL&&g.vx>0);
    Golf b;golf_init_hole(&g,&h);g.mode=ROLL;g.strokes=1;b=g;b.fast=1;
    for(unsigned i=0;i<4;i++)golf_tick(&g,.1);
    golf_tick(&b,.1);assert(fabs(g.x-b.x)<1e-8&&fabs(g.vx-b.vx)<1e-8);
    /* Exact coincident boundaries with disagreeing labels must not depend on
       the record order; a conflicting horizontal/vertical result abstains. */
    assert(course_surface(NULL,20,20)==-1);
    assert(course_surface(&h,NAN,20)==-1);
}
static void water_physics(void){
    static CourseHole h;h.has_playfield=1;h.tee_x=10;h.tee_y=20;h.cup=(CoursePoint){100,100};
    /* Thin channel: left and right borders are directed into a closed
       material-6 rectangle, surrounded by green. */
    h.vertex_count=4;
    h.vertices[0]=(CoursePoint){20,10};h.vertices[1]=(CoursePoint){21,10};
    h.vertices[2]=(CoursePoint){21,30};h.vertices[3]=(CoursePoint){20,30};
    h.edge_count[0]=4;
    for(unsigned i=0;i<4;i++)h.edges[0][i]=(CourseEdge){i,(i+1)%4,0,0x306,0x800};
    assert(fabs(course_region_entry(&h,6,10,20,20,0)-.5)<1e-8);
    assert(fabs(course_region_entry(&h,6,30,20,-20,0)-.45)<1e-8);
    assert(course_region_entry(&h,6,10,5,20,0)==2);
    assert(course_region_entry(&h,6,10,10,20,0)==2);
    assert(course_region_entry(&h,6,10,20,-20,0)==2);
    Golf g;assert(!golf_init_hole(&g,&h));g.mode=ROLL;g.vx=360;g.shot_x=10;g.shot_y=20;g.strokes=1;
    golf_tick(&g,.1);assert(g.mode==AIM&&g.x==10&&g.y==20&&(g.audio_events&GOLF_HAZARD)&&g.strokes==1);
    assert(!g.vx&&!g.vy&&!g.sunk);
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=360;g.shot_x=10;g.shot_y=20;g.strokes=10;
    golf_tick(&g,.1);assert(g.mode==FINISHED&&!g.sunk&&g.x==10);
    /* A real rim before the water prevents a false splash. */
    h.vertices[4]=(CoursePoint){16,0};h.vertices[5]=(CoursePoint){16,40};h.vertex_count=6;
    h.edges[0][4]=(CourseEdge){4,5,0,0x203,0x800};h.edge_count[0]=5;
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=360;g.shot_x=10;g.shot_y=20;g.strokes=1;
    golf_tick(&g,.025);assert(g.vx<0&&(g.audio_events&GOLF_BOUNCE)&&!(g.audio_events&GOLF_HAZARD));
    /* A one-unit exterior gap must also reset a fast shot. */
    h.edge_count[0]=8;h.vertex_count=8;
    for(unsigned i=0;i<4;i++)h.edges[0][i].material=0x301;
    /* Explicit outer green boundary establishes the starting surface. */
    h.vertices[4]=(CoursePoint){0,0};h.vertices[5]=(CoursePoint){100,0};
    h.vertices[6]=(CoursePoint){100,100};h.vertices[7]=(CoursePoint){0,100};
    for(unsigned i=0;i<4;i++)h.edges[0][4+i]=(CourseEdge){4+i,4+(i+1)%4,0,0x103,0x800};
    assert(course_surface(&h,10,20)==3);
    assert(fabs(course_region_entry(&h,1,10,20,20,0)-.5)<1e-8);
    golf_init_hole(&g,&h);g.mode=ROLL;g.vx=360;g.shot_x=10;g.shot_y=20;g.strokes=1;
    golf_tick(&g,.1);assert(g.mode==AIM&&g.x==10&&(g.audio_events&GOLF_HAZARD));
    assert(course_trigger_index(0x30)==0&&course_trigger_index(0x33)==3&&course_trigger_index(0x3f)==15);
    assert(course_trigger_index(0x2f)==-1&&course_trigger_index(0x40)==-1);
}
static void transport_physics(void){
    static CourseHole h;h.has_playfield=1;h.tee_x=10;h.tee_y=20;h.cup=(CoursePoint){220,220};
    h.vertex_count=8;
    h.vertices[0]=(CoursePoint){0,0};h.vertices[1]=(CoursePoint){100,0};h.vertices[2]=(CoursePoint){100,100};h.vertices[3]=(CoursePoint){0,100};
    h.vertices[4]=(CoursePoint){20,10};h.vertices[5]=(CoursePoint){22,10};h.vertices[6]=(CoursePoint){22,30};h.vertices[7]=(CoursePoint){20,30};
    h.edge_count[0]=8;
    for(unsigned i=0;i<4;i++){h.edges[0][i]=(CourseEdge){i,(i+1)%4,0,0x103,0x800};h.edges[0][4+i]=(CourseEdge){4+i,4+(i+1)%4,0,0x330,0x800};}
    h.transport_mask=1;h.transport[0]=(CourseTransportSlot){60,40,{0,0},0x40};
    double x=0,y=0;int kind=0;
    assert(course_transport_kind(&h.transport[0])==1);
    assert(course_transport_target(&h,0,21,20,&x,&y)==1&&x==60&&y==40);
    assert(fabs(course_transport_entry(&h,10,20,20,0,1,&x,&y,&kind)-.5)<1e-8&&kind==1);
    assert(course_transport_entry(&h,10,20,20,0,.4,&x,&y,&kind)==2);
    Golf g;assert(!golf_init_hole(&g,&h));g.mode=ROLL;g.strokes=1;g.vx=360;g.shot_x=10;g.shot_y=20;
    golf_tick(&g,.1);assert(g.mode==AIM&&g.x==60&&g.y==40&&g.strokes==1&&!g.sunk&&!(g.audio_events&GOLF_HAZARD));
    h.transport[0]=(CourseTransportSlot){30,0,{0,0},0x4f};
    assert(course_transport_target(&h,0,20,20,&x,&y)==2&&x==50&&y==20);
    golf_init_hole(&g,&h);g.mode=ROLL;g.strokes=1;g.vx=360;golf_tick(&g,.1);assert(g.mode==ROLL&&g.x>50&&g.vx>0&&g.strokes==1);
    h.transport[0]=(CourseTransportSlot){21,20,{0,0},0x4c};
    assert(!course_transport_target(&h,0,20,20,&x,&y));
    h.transport[0]=(CourseTransportSlot){-20,0,{0,0},0x8f};
    assert(!course_transport_target(&h,0,20,20,&x,&y));
    h.transport[0]=(CourseTransportSlot){60,40,{0,0},0x340};
    assert(!course_transport_kind(&h.transport[0]));
    h.transport[0].flags=0x40;h.transport[0].parameter[1]=1;
    assert(!course_transport_kind(&h.transport[0]));
    assert(!course_transport_target(&h,16,20,20,&x,&y));
    assert(!course_transport_target(&h,0,NAN,20,&x,&y));
    h.transport_mask=0;assert(course_transport_entry(&h,10,20,20,0,1,&x,&y,&kind)==2);
}
static void putting_contact(void){
    Golf g;golf_init(&g,20,30);golf_select(&g);golf_select(&g);
    golf_tick(&g,.1);
    double power=g.power;
    assert(g.mode==POWER&&!g.strokes&&!g.audio_events&&g.x==20&&g.y==30);
    golf_select(&g);
    assert(g.mode==ROLL&&g.strokes==1&&g.audio_events==GOLF_PUTT);
    assert(g.x==20&&g.y==30&&fabs(g.vx-power*360)<1e-9);
    g.audio_events=0;golf_select(&g);
    assert(g.fast&&g.strokes==1&&!g.audio_events);
    golf_tick(&g,.1);assert(g.x>20&&g.strokes==1&&!g.audio_events);
    golf_init(&g,20,30);golf_select(&g);golf_select(&g);golf_tick(&g,.1);golf_menu(&g);
    assert(g.mode==AIM&&!g.strokes&&!g.audio_events);
}
static unsigned char *read_blob(const char *root,const char *name,size_t *n){
    char path[1024];int len=snprintf(path,sizeof path,"%s/%s",root,name);assert(len>0&&(size_t)len<sizeof path);
    FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long size=ftell(f);assert(size>0);rewind(f);
    unsigned char *p=malloc((size_t)size);assert(p);assert(fread(p,1,(size_t)size,f)==(size_t)size);fclose(f);*n=(size_t)size;return p;
}
/* Original resources are supplied locally, never committed. This is a
 * termination/stability smoke test, not a hole-in-one or parity test. */
static void original_shots(const char *root){
    static CourseHole h;unsigned shots=0,slope_holes=0;uint32_t codes=0;
    for(unsigned c=0;c<3;c++){
        char name[16];size_t dn,in;snprintf(name,sizeof name,"c%02u",c);unsigned char *d=read_blob(root,name,&dn);
        snprintf(name,sizeof name,"c%02u0",c);unsigned char *ix=read_blob(root,name,&in);
        for(unsigned k=0;k<18;k++){
            assert(!course_hole(d,dn,ix,in,k,&h));
            uint32_t raw[5];assert(!course_physics_words(&h,raw));
            assert(raw[0]==(c?720896u:786432u)&&raw[1]==63897&&raw[2]==(c?58982u:52428u)&&raw[3]==6553&&raw[4]==19660);
            unsigned slope=0;
            for(size_t i=0;i<h.edge_count[0];i++)for(unsigned j=0;j<2;j++){
                unsigned m=(h.edges[0][i].material>>(8*j))&255;
                if(m>=128){double ax,ay;assert(course_slope((int)m,&ax,&ay));unsigned grade=(m&15)==0?0:(m&15)==8?1:2;codes|=UINT32_C(1)<<(3*((m>>4)&7)+grade);slope=1;}
            }
            slope_holes+=slope;
            /* Exact interior samples from the original Egyptian pyramid. */
            if(c==1&&k==0){
                assert(course_surface(&h,165,120)==0x8f);
                assert(course_surface(&h,131,85)==0xaf);
                assert(course_surface(&h,97,120)==0xcf);
                assert(course_surface(&h,131,153)==0xef);
            }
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
    assert(slope_holes==50&&codes==0xffffffu);
    printf("%u original-hole shot traces terminated across 54 holes; 24 slope codes in %u holes\n",shots,slope_holes);
}
int main(int argc,char **argv){
    moving_barrier_physics();
    resting_barrier_test();
    rotating_barrier_test();
    shared_clock_test();physics();collision_and_hazards();slope_physics();water_physics();transport_physics();putting_contact();if(argc>1)original_shots(argv[1]);Golf g;golf_init(&g,0,0);golf_select(&g);assert(g.mode==AIM);golf_wheel(&g,2);assert(g.angle>0);golf_select(&g);for(int i=0;i<5;i++)golf_tick(&g,.1);assert(g.power>.49&&g.power<.51);golf_menu(&g);assert(g.mode==AIM);golf_select(&g);golf_tick(&g,.1);golf_select(&g);assert(g.mode==ROLL&&g.strokes==1);golf_menu(&g);assert(g.mode==PAUSED);golf_select(&g);for(int i=0;i<100;i++)golf_tick(&g,.1);assert(g.mode==AIM);return 0;}
