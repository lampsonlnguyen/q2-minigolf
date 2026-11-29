#include "course.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static void put32(uint8_t *p,uint32_t n){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(n>>(8*i));}
static void put16(uint8_t *p,unsigned n){p[0]=n;p[1]=n>>8;}
int main(void){
    uint8_t ix[12+366*16]={0},d[232]={0};
    CourseHole *h=malloc(sizeof(*h));assert(h);
    uint8_t *r=ix+12+329*16;put32(r,0x30000000);put32(r+4,180);
    put32(d,104);put32(d+104,20);put16(d+112,10);put16(d+116,10);put16(d+118,10);put16(d+122,10);
    put32(d+124,16);put16(d+130,2);put16(d+136,0x401);put16(d+138,0x800);
    put32(d+140,16);put16(d+146,1);put16(d+152,0x201);put16(d+154,0x800);
    put32(d+156,12);put16(d+160,5);put16(d+162,5);put16(d+166,1);
    put32(d+168,12);put16(d+172,5);put16(d+174,5);put16(d+176,1);
    r=ix+12+348*16;put32(r,0x300000b4);put32(r+4,52);
    assert(!course_hole(d,sizeof(d),ix,sizeof(ix),0,h));
    assert(h->vertex_count==4&&h->edge_count[0]==1&&h->edge_count[1]==1&&h->tail_offset==156&&h->cup.x==5);
    double x,y;course_world(h,128,128,&x,&y);assert(x==640&&y==600);
    assert(course_hole(d,231,ix,sizeof(ix),0,h));assert(course_hole(d,sizeof(d),ix,12,0,h));assert(course_hole(d,sizeof(d),ix,sizeof(ix),18,h));
    d[146]=4;assert(course_hole(d,sizeof(d),ix,sizeof(ix),0,h));d[146]=1;
    put32(d+140,0xffffffff);assert(course_hole(d,sizeof(d),ix,sizeof(ix),0,h));put32(d+140,16);
    d[172]=6;assert(course_hole(d,sizeof(d),ix,sizeof(ix),0,h));
    uint8_t tile[5824]={0};tile[4]=255;tile[1024]=1;uint16_t row[COURSE_W],pixel;
    for(unsigned i=304;i<320;i++){r=ix+12+i*16;put32(r,0x20000000);put32(r+4,5824);put32(r+12,0x003c0050);}
    assert(!course_row(tile,sizeof(tile),ix,sizeof(ix),0,row));assert(row[0]==0xf800&&row[79]==0&&row[80]==0xf800);
    assert(!course_pixel(tile,sizeof(tile),ix,sizeof(ix),0,0,&pixel)&&pixel==row[0]);
    assert(course_row(tile,sizeof(tile)-1,ix,sizeof(ix),0,row));assert(course_row(tile,sizeof(tile),ix,sizeof(ix),1200,row));
    free(h);return 0;
}
