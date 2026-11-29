#include "render.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
static int sx(double x){return (int)lround(x*VIEW_SIZE/256);}
static int sy(double y){return VIEW_Y+(int)lround((255-y)*VIEW_SIZE/256);}
static void pixel(uint16_t *f,int x,int y,uint16_t c){if(x>=0&&x<FRAME_W&&y>=0&&y<FRAME_H)f[y*FRAME_W+x]=c;}
static void circle(uint16_t *f,int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)pixel(f,x+i,y+j,c);}
static void line(uint16_t *f,int x,int y,int xx,int yy,uint16_t c){int dx=abs(xx-x),dy=-abs(yy-y),stepx=x<xx?1:-1,stepy=y<yy?1:-1,err=dx+dy;for(;;){pixel(f,x,y,c);if(x==xx&&y==yy)break;int e=2*err;if(e>=dy){err+=dy;x+=stepx;}if(e<=dx){err+=dx;y+=stepy;}}}
int golf_background(const CourseHole *h,const uint8_t *data,size_t dn,const uint8_t *ix,size_t in,uint16_t *f){
    if(!h||!h->has_playfield||!f)return -1;
    memset(f,0,FRAME_W*FRAME_H*sizeof(*f));
    for(unsigned y=0;y<VIEW_SIZE;y++)for(unsigned x=0;x<VIEW_SIZE;x++){
        double wx,wy;course_world(h,(double)x*256/VIEW_SIZE,255-(double)y*256/VIEW_SIZE,&wx,&wy);
        if(wx>=0&&wy>=0&&wx<COURSE_W&&wy<COURSE_H&&course_pixel(data,dn,ix,in,(unsigned)wx,(unsigned)wy,&f[(y+VIEW_Y)*FRAME_W+x]))return -1;
    }
    return 0;
}
void golf_frame(const Golf *g,const uint16_t *bg,uint16_t *f){
    memcpy(f,bg,FRAME_W*FRAME_H*sizeof(*f));
    if(g->hole){int x=sx(g->hole->cup.x),y=sy(g->hole->cup.y);circle(f,x,y,4,0);circle(f,x,y,2,0x4208);}
    if(g->mode==AIM||g->mode==POWER){int x=sx(g->x),y=sy(g->y);line(f,x,y,sx(g->x+cos(g->angle)*28),sy(g->y+sin(g->angle)*28),0xffe0);}
    if(!g->sunk){circle(f,sx(g->x)+1,sy(g->y)+1,4,0x2104);circle(f,sx(g->x),sy(g->y),3,0xffff);}
    if(g->mode==POWER){for(int y=350;y<370;y++)for(int x=10;x<310;x++)pixel(f,x,y,x-10<(int)(300*g->power)?0x07e0:0x4208);}
}
