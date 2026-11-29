#include "course.h"
#include <string.h>
#include <math.h>
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p){return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16;}
static int record(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned id,unsigned type,const uint8_t **p,size_t *n,uint32_t *wh){
    if(!d||!ix||in<12||id>=(in-12)/16)return -1;
    const uint8_t *r=ix+12+16*id;uint32_t tag=u32(r);size_t off=tag&0xffffffu;
    *n=u32(r+4);*wh=u32(r+12);
    if(tag>>24!=type||off>dn||*n>dn-off)return -1;
    *p=d+off;return 0;
}
static int edge(const uint8_t *p,size_t v,CourseEdge *e){
    *e=(CourseEdge){u16(p),u16(p+2),u32(p+4),u16(p+8),u16(p+10)};
    return e->a<v&&e->b<v&&e->flags==0x800;
}
int course_hole(const uint8_t *data,size_t dn,const uint8_t *index,size_t in,unsigned hole,CourseHole *out){
    const uint8_t *p;size_t n;uint32_t wh;
    if(!out||hole>=COURSE_HOLES||record(data,dn,index,in,329+hole,0x30,&p,&n,&wh)||wh||n<108||u32(p)!=104)return -1;
    memset(out,0,sizeof(*out));memcpy(out->header,p,104);
    size_t bytes=u32(p+104);if(bytes<8||bytes%4||bytes>n-104||(bytes-4)/4>MAX_VERTICES)return -1;
    out->vertex_count=(bytes-4)/4;
    for(size_t i=0;i<out->vertex_count;i++)out->vertices[i]=(CoursePoint){(int16_t)u16(p+108+4*i),(int16_t)u16(p+110+4*i)};
    size_t pos=104+bytes;
    for(unsigned g=0;g<2;g++){
        if(n-pos<4)return -1;
        size_t length=u32(p+pos);
        if(length<16||length>n-pos||(length-4)%12||(length-4)/12>MAX_EDGES)return -1;
        size_t end=pos+length;pos+=4;
        while(pos<end){CourseEdge e;if(!edge(p+pos,out->vertex_count,&e))return -1;out->edges[g][out->edge_count[g]++]=e;pos+=12;}
    }
    out->tail_offset=pos;
    /* Two length-prefixed object lists repeat the cup location. */
    if(n-pos<4)return -1;
    size_t length=u32(p+pos);if(length<12||length>n-pos||(length-4)%8)return -1;
    unsigned cups=0;
    for(size_t k=pos+4;k<pos+length;k+=8)if(u16(p+k+4)==0&&u16(p+k+6)==1){out->cup=(CoursePoint){(int16_t)u16(p+k),(int16_t)u16(p+k+2)};cups++;}
    pos+=length;
    if(cups!=1||n-pos<12||u32(p+pos)!=12||(int16_t)u16(p+pos+4)!=out->cup.x||(int16_t)u16(p+pos+6)!=out->cup.y||u16(p+pos+8)!=1||u16(p+pos+10)!=0)return -1;
    /* Material byte 4 consistently outlines the tee region. Bounding box
       is a conservative approximation for irregular tee polygons. */
    double xmin=32767,xmax=-32768,ymin=32767,ymax=-32768;
    for(size_t k=0;k<out->edge_count[0];k++){
        CourseEdge e=out->edges[0][k];if((e.material&255)!=4&&(e.material>>8)!=4)continue;
        CoursePoint a=out->vertices[e.a],b=out->vertices[e.b];
        xmin=fmin(xmin,fmin(a.x,b.x));xmax=fmax(xmax,fmax(a.x,b.x));ymin=fmin(ymin,fmin(a.y,b.y));ymax=fmax(ymax,fmax(a.y,b.y));
    }
    if(xmax-xmin<4||ymax-ymin<4)return -1;
    out->tee_x=(xmin+xmax)/2;out->tee_y=(ymin+ymax)/2;
    out->tee_min_x=xmin+(xmax-xmin)*0.35;out->tee_max_x=xmax-(xmax-xmin)*0.35;
    if(record(data,dn,index,in,348+hole,0x30,&p,&n,&wh)||wh||n<52)return -1;
    out->world_x=(double)(int32_t)u32(p+36)/65536;out->world_y=(double)(int32_t)u32(p+40)/65536;
    out->rotation=(int16_t)u16(p+44);if(out->rotation<-360||out->rotation>360)return -1;
    out->has_playfield=1;return 0;
}
void course_world(const CourseHole *h,double x,double y,double *wx,double *wy){
    double a=h->rotation*0.017453292519943295,c=cos(a),s=sin(a);x-=128;y-=128;
    *wx=640+h->world_x+c*x-s*y;*wy=600-h->world_y-s*x-c*y;
}
int course_wall(const CourseEdge *e){
    /* Provisional material interpretation: 1 outside, 2 rim, 3 green,
       4 tee. Visual alignment shows 2/3 edges at the inner rim on hole 1.
       Keep 3/4 tee-to-green transitions open. */
    unsigned a=e->material&255,b=e->material>>8;
    return (a==1&&(b==2||b==4))||(b==1&&(a==2||a==4))||
           (a==2&&(b==3||b==4))||(b==2&&(a==3||a==4));
}
int course_pixel(const uint8_t *data,size_t dn,const uint8_t *index,size_t in,unsigned x,unsigned y,uint16_t *out){
    if(!out||x>=COURSE_W||y>=COURSE_H)return -1;
    const uint8_t *p;size_t n;uint32_t wh;
    unsigned id=(19-y/60)*16+x/80;
    if(record(data,dn,index,in,id,0x20,&p,&n,&wh)||n!=5824||wh!=0x003c0050)return -1;
    const uint8_t *rgb=p+4*p[1024+(y%60)*80+x%80];
    *out=(uint16_t)((rgb[0]>>3)<<11|(rgb[1]>>2)<<5|(rgb[2]>>3));return 0;
}

int course_row(const uint8_t *data,size_t dn,const uint8_t *index,size_t in,unsigned y,uint16_t out[COURSE_W]){
    if(y>=COURSE_H||!out)return -1;
    unsigned tile_row=19-y/60,local=y%60;
    for(unsigned col=0;col<16;col++){
        const uint8_t *p;size_t n;uint32_t wh;
        if(record(data,dn,index,in,tile_row*16+col,0x20,&p,&n,&wh)||n!=5824||wh!=0x003c0050)return -1;
        for(unsigned x=0;x<80;x++){
            const uint8_t *rgb=p+4*p[1024+local*80+x];
            out[col*80+x]=(uint16_t)((rgb[0]>>3)<<11|(rgb[1]>>2)<<5|(rgb[2]>>3));
        }
    }return 0;
}
