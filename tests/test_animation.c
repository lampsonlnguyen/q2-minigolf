#include "camera.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void placement_test(void){
    CourseHole h={0};CoursePlacement p={0};
    double x,y;
    p.x=10*65536;p.y=20*65536;
    assert(!course_placement_point(&p,&h,3,4,&x,&y));
    assert(fabs(x-141)<1e-8&&fabs(y-152)<1e-8);
    p.rotation=90;
    assert(!course_placement_point(&p,&h,3,4,&x,&y));
    assert(fabs(x-134)<1e-8&&fabs(y-151)<1e-8);
    h.rotation=90;
    assert(!course_placement_point(&p,&h,3,4,&x,&y));
    assert(fabs(x-151)<1e-8&&fabs(y-122)<1e-8);
    assert(course_placement_point(&p,&h,NAN,0,&x,&y));
}
static void barrier_scene_test(void){
    static CourseArt a;static CoursePlacements p;static CourseHole h;
    a.animation_count=1;
    a.animations[0]=(CourseAnimation){.metadata={2,3,0,-1},.count=2,.frames={0,1}};
    p.count=1;p.items[0].rotation=90;
    CourseSolid solids[]={{0,0,0,0,10,0},{0,1,0,0,0,10},{1,0,0,0,10,0}};
    CourseBarrierScene scene={&a,&p,&h,solids,3};
    GolfBarrier b;
    assert(course_barrier_provider(&scene,0,0,&b)==1);
    assert(fabs(b.ax-128)<1e-8&&fabs(b.ay-128)<1e-8);
    assert(fabs(b.bx-128)<1e-8&&fabs(b.by-138)<1e-8);
    assert(!course_barrier_provider(&scene,1,0,&b));
    assert(!course_barrier_provider(&scene,0,.06,&b));
    assert(course_barrier_provider(&scene,1,.06,&b)==1);
    assert(fabs(b.bx-118)<1e-8&&fabs(b.by-128)<1e-8);
    assert(!course_barrier_provider(&scene,2,0,&b));
    assert(!course_barrier_provider(&scene,0,NAN,&b));
    assert(!course_barrier_provider(&scene,0,-1,&b));
    assert(course_barrier_provider(&scene,0,.11,&b)==1);
}
static void clock_test(void){
    CourseAnimation a={.metadata={2,4,0,-1},.count=4,.frames={0,1,2,1}};
    assert(course_timed_step(&a,0)==0);
    assert(course_timed_step(&a,3)==0);
    assert(course_timed_step(&a,4)==1);
    assert(course_timed_step(&a,8)==2);
    assert(course_timed_step(&a,12)==3);
    assert(course_timed_step(&a,16)==0);
    assert(course_timed_step(&a,UINT32_MAX)==3);
    a.metadata[0]=1;assert(course_timed_step(&a,12)==0);
    a.metadata[0]=0;assert(course_timed_step(&a,12)==0);
    a.metadata[0]=2;a.metadata[1]=0;assert(course_timed_step(&a,12)==0);
    a.count=0;assert(course_timed_step(&a,12)==0);
    CourseArt art={0};CoursePlacements p={0};p.count=1;art.animation_count=1;
    art.animations[0]=(CourseAnimation){.metadata={2,3,0,-1},.count=4,.frames={1,1,2,1}};
    assert(!course_scene_changed(&art,&p,0,3));
    assert(course_scene_changed(&art,&p,0,6));
    assert(!course_scene_changed(&art,&p,0,12));
    p.items[0].animation=1;assert(course_scene_changed(&art,&p,0,3));
}
static uint8_t *load(const char *root,unsigned c,const char *suffix,size_t *n){
    char path[1024];int k=snprintf(path,sizeof path,"%s/c%02u%s",root,c,suffix);
    assert(k>0&&(size_t)k<sizeof path);FILE *f=fopen(path,"rb");assert(f);
    assert(!fseek(f,0,SEEK_END));long bytes=ftell(f);assert(bytes>0);rewind(f);
    uint8_t *d=malloc((size_t)bytes);assert(d&&fread(d,1,(size_t)bytes,f)==(size_t)bytes);fclose(f);*n=(size_t)bytes;return d;
}
static int equal(const CoursePlacement *a,const CoursePlacement *b){
    return a->x==b->x&&a->y==b->y&&a->rotation==b->rotation&&a->animation==b->animation&&a->flags==b->flags&&!memcmp(a->corners,b->corners,sizeof a->corners);
}
static void original(const char *root){
    static CourseArt a;static CourseHole h;
    static CoursePlacements world,local;
    static uint16_t base[ORIGINAL_W*ORIGINAL_H],f[ORIGINAL_W*ORIGINAL_H],last[ORIGINAL_W*ORIGINAL_H],land[QW*QH];
    static const unsigned counts[]={166,127,113};
    unsigned objects=0,placements=0,changes=0,renders=0,camera_renders=0;
    for(unsigned c=0;c<3;c++){
        size_t n[4];uint8_t *d[4];const char *suffix[]={"","0","sheets","sheets0"};
        for(unsigned i=0;i<4;i++)d[i]=load(root,c,suffix[i],&n[i]);
        assert(!course_art(&a,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3]));
        assert(!course_world_scene(&world,&a,d[0],n[0],d[1],n[1]));assert(world.count==counts[c]);objects+=world.count;
        for(unsigned i=0;i<world.count;i++)for(unsigned j=0;j<i;j++)assert(!equal(&world.items[i],&world.items[j]));
        for(unsigned k=0;k<18;k++){
            assert(!course_hole(d[0],n[0],d[1],n[1],k,&h));
            assert(!course_placements(&local,&a,d[0],n[0],d[1],n[1],k));placements+=local.count;
            /* Every original view appears in the world order, ignoring exact duplicates. */
            unsigned next=0;unsigned char seen[COURSE_SCENE_LIMIT]={0};
            for(unsigned j=0;j<local.count;j++){
                unsigned i=0;while(i<world.count&&!equal(&world.items[i],&local.items[j]))i++;
                assert(i<world.count);if(seen[i])continue;seen[i]=1;assert(i>=next);next=i+1;
            }
            assert(!original_background(&h,d[0],n[0],d[1],n[1],base));
            for(uint32_t tick=0;tick<=60;tick+=3){
                memcpy(f,base,sizeof f);assert(!course_scene_timed(&a,&local,&h,tick,f));
                if(!tick){memcpy(last,base,sizeof last);assert(!course_scene(&a,&local,&h,0,last));assert(!memcmp(f,last,sizeof f));}
                else {int changed=memcmp(f,last,sizeof f)!=0;changes+=(unsigned)changed;if(!course_scene_changed(&a,&local,tick-3,tick))assert(!changed);}
                memcpy(last,f,sizeof last);renders++;
            }
            CameraPath path;assert(!camera_path(&path,d[0],n[0],d[1],n[1],k));
            if(path.count>1)for(unsigned step=0;step<=60;step+=10){
                assert(!camera_frame_timed(&path,step,d[0],n[0],d[1],n[1],&a,&world,step*2,land));camera_renders++;
            }
        }
        for(unsigned i=0;i<4;i++)free(d[i]);
    }
    assert(objects==406&&placements==1935&&renders==1134&&camera_renders==357&&changes>0);
    printf("%u distinct objects; %u ordered placements; %u animated frames (%u visibly changed); %u full-world camera frames\n",objects,placements,renders,changes,camera_renders);
}
static void sprite_orientation_test(void){
    /* Canvas row 0 is the top of the artwork: a red-over-blue sprite placed
       without rotation must stay red-over-blue on screen. */
    static CourseArt a;static CoursePlacements p;static CourseHole h;static uint16_t frame[ORIGINAL_W*ORIGINAL_H];
    static uint8_t sheet[1024+4];
    sheet[4]=255;sheet[7]=255;sheet[10]=255;sheet[11]=255;
    sheet[1024+3]=1;sheet[1024+2]=1;sheet[1024+1]=2;sheet[1024]=2;
    a.sheets[0]=(OriginalImage){sheet,1,4};a.sheet_count=1;a.sprite_count=1;a.animation_count=1;
    a.sprites[0]=(OriginalSprite){0,0,0,1,4,0,0,1,4,1};
    a.animations[0]=(CourseAnimation){.metadata={0,0,0,-1},.count=1,.frames={0}};
    p.count=1;p.items[0].corners[0]=-2*65536;p.items[0].corners[1]=2*65536;
    p.items[0].corners[4]=4*65536;p.items[0].corners[6]=-4*65536;
    assert(!course_scene(&a,&p,&h,0,frame));
    assert(frame[117*ORIGINAL_W+160]==0xf800);
    assert(frame[123*ORIGINAL_W+160]==0x001f);
}
static void windmill_test(void){
    static CourseArt a;static CoursePlacements p;static CourseHole h;CourseWindmills w;
    /* Only the four-frame 95x92 sail sequence is recognized. */
    a.animation_count=2;a.sprite_count=4;
    for(unsigned i=0;i<4;i++)a.sprites[i]=(OriginalSprite){.w=1,.h=1,.canvas_w=95,.canvas_h=92};
    a.animations[0]=(CourseAnimation){.metadata={2,5,0,-1},.count=4,.frames={0,1,2,3}};
    a.animations[1]=(CourseAnimation){.metadata={2,3,0,-1},.count=4,.frames={0,1,2,3}};
    p.count=3;p.items[0].animation=1;p.items[1].animation=0;
    p.items[2].animation=0;p.items[2].x=4000*65536;
    assert(!course_windmills(&w,&a,&p,&h));
    assert(w.count==1&&fabs(w.items[0].x-128)<1e-9&&fabs(w.items[0].y-128)<1e-9);
    /* Four perpendicular sails advance 22.5 degrees per five 60 Hz ticks. */
    GolfBarrier b[4];
    for(unsigned i=0;i<4;i++)assert(course_windmill_provider(&w,i,0.25,&b[i])==1);
    assert(!course_windmill_provider(&w,4,0.25,&b[0]));
    double a0=atan2(b[0].by-b[0].ay,b[0].bx-b[0].ax),a1=atan2(b[1].by-b[1].ay,b[1].bx-b[1].ax);
    assert(fabs(remainder(a1-a0-1.5707963267948966,6.283185307179586))<1e-9);
    double step=course_windmill_angle(5.0/60)-course_windmill_angle(0);
    assert(fabs(step-22.5*0.017453292519943295)<1e-9);
    assert(fabs(hypot(b[0].bx-128,b[0].by-128)-COURSE_WINDMILL_OUTER)<1e-9);
    /* A ball rolled across the sweep is struck or deflected, never passing
       through untouched at every phase. */
    unsigned deflected=0;
    for(unsigned k=0;k<24;k++){
        Golf g;golf_init(&g,128+20,200);g.mode=ROLL;g.strokes=1;g.vy=-150;
        g.barriers=course_windmill_provider;g.barrier_context=&w;g.barrier_count=4;
        double clock=k/96.0;
        for(unsigned i=0;i<40&&g.mode==ROLL;i++)golf_tick_clock(&g,0.01,&clock);
        if(g.audio_events&GOLF_BOUNCE)deflected++;
    }
    assert(deflected>0&&deflected<24);
}
int main(int argc,char **argv){
    windmill_test();sprite_orientation_test();placement_test();barrier_scene_test();clock_test();if(argc>1)original(argv[1]);puts("Animation clock and scene checks passed");return 0;}
