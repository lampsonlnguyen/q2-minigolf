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
    pos+=12;
    /* Full original records have a 260-byte slot table and a 12-byte
       trailer. Minimal geometry-only fixtures can omit both. */
    if(pos<n){
        if(n-pos!=272||u32(p+pos)!=260||u32(p+pos+260)!=12)return -1;
        for(unsigned i=0;i<16;i++){
            const uint8_t *q=p+pos+4+16*i;
            out->transport[i]=(CourseTransportSlot){(int16_t)u16(q),(int16_t)u16(q+2),{u32(q+4),u32(q+8)},u32(q+12)};
        }
        for(size_t i=0;i<out->edge_count[0];i++)for(unsigned side=0;side<2;side++){
            int slot=course_trigger_index((out->edges[0][i].material>>(8*side))&255);
            if(slot>=0)out->transport_mask|=(uint16_t)(1u<<slot);
        }
    }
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
int course_physics_words(const CourseHole *h,uint32_t out[5]){
    if(!h||!out||!h->has_playfield)return -1;
    for(unsigned i=0;i<5;i++)out[i]=u32(h->header+4+4*i);
    return 0;
}
static int slope_code(int material){
    if(material<128||material>255)return 0;
    int grade=material&15;
    return grade==0||grade==8||grade==15;
}
int course_slope(int material,double *ax,double *ay){
    if(!ax||!ay)return 0;
    *ax=*ay=0;
    if(!slope_code(material))return 0;
    /* Directions are supported by the pyramid and radial terrain geometry.
       Low nibble is an inferred grade class; the acceleration scale is not
       recovered original physics. Keep all three observed classes nonzero. */
    static const double vx[]={1,.7071067811865475,0,-.7071067811865475,-1,-.7071067811865475,0,.7071067811865475};
    static const double vy[]={0,-.7071067811865475,-1,-.7071067811865475,0,.7071067811865475,1,.7071067811865475};
    unsigned dir=((unsigned)material>>4)&7;
    double acceleration=12.0+4.0*(material&15);
    *ax=vx[dir]*acceleration;*ay=vy[dir]*acceleration;
    return 1;
}
/* A directed edge's low byte is on its mathematical left. Half-open ray
 * crossings avoid double-counting vertices. At coincident nearest crossings
 * disagreeing labels are ambiguous; do not choose based on record order. */
static int surface_axis(const CourseHole *h,double x,double y,int vertical){
    const double eps=1e-6;
    double left=-INFINITY,right=INFINITY;int lm=1,rm=1;
    for(size_t i=0;i<h->edge_count[0];i++){
        CourseEdge e=h->edges[0][i];
        if(e.a>=h->vertex_count||e.b>=h->vertex_count)return -1;
        CoursePoint a=h->vertices[e.a],b=h->vertices[e.b];
        double u=vertical?a.y:a.x,v=vertical?b.y:b.x;
        double av=vertical?a.x:a.y,bv=vertical?b.x:b.y;
        if((av>y)==(bv>y))continue;
        double at=u+(y-av)*(v-u)/(bv-av);
        int lo=e.material&255,hi=e.material>>8;
        /* Swapping axes reflects orientation. */
        int before=((bv>av)!=vertical)?lo:hi,after=((bv>av)!=vertical)?hi:lo;
        if(fabs(at-x)<=eps)return -1;
        if(at<x){
            if(at>left+eps){left=at;lm=after;}
            else if(fabs(at-left)<=eps&&lm!=after)lm=-1;
        }else{
            if(at<right-eps){right=at;rm=before;}
            else if(fabs(at-right)<=eps&&rm!=before)rm=-1;
        }
    }
    return lm==rm?lm:-1;
}
int course_surface(const CourseHole *h,double x,double y){
    if(!h||!isfinite(x)||!isfinite(y)||h->edge_count[0]>MAX_EDGES||h->vertex_count>MAX_VERTICES)return -1;
    int a=surface_axis(h,x,y,0),b=surface_axis(h,y,x,1);
    if(a>=0&&b>=0)return a==b?a:-1;
    /* Only use a single-axis fallback for positive interior evidence;
       exterior resets require agreement from both axes. */
    if(a>1&&b<0)return a;
    if(b>1&&a<0)return b;
    return -1;
}
int course_trigger_index(int material){
    return material>=0x30&&material<=0x3f?material-0x30:-1;
}
double course_region_entry(const CourseHole *h,int material,double x,double y,double dx,double dy){
    const double eps=1e-8;
    if(!h||material<0||material>255||!isfinite(x)||!isfinite(y)||!isfinite(dx)||!isfinite(dy)||
       h->edge_count[0]>MAX_EDGES||h->vertex_count>MAX_VERTICES)return 2;
    double best=2;
    /* Skip scanning the region on holes without a boundary of this type. */
    int found=0;
    for(size_t i=0;i<h->edge_count[0];i++){
        CourseEdge e=h->edges[0][i];
        int lo=e.material&255,hi=e.material>>8;
        if(lo==hi||(lo!=material&&hi!=material))continue;
        if(e.a>=h->vertex_count||e.b>=h->vertex_count)return 2;
        found=1;
        CoursePoint a=h->vertices[e.a],b=h->vertices[e.b];
        double sx=b.x-a.x,sy=b.y-a.y;
        double cross=sx*dy-sy*dx;
        /* The low byte is on the positive cross-product side. */
        if(fabs(cross)<eps||(cross>0?lo:hi)!=material)continue;
        double rx=x-a.x,ry=y-a.y;
        double t=(sy*rx-sx*ry)/cross;
        double u=(rx*dy-ry*dx)/cross;
        if(t< -eps||t>1+eps||u< -eps||u>1+eps)continue;
        if(u<=eps||u>=1-eps){
            /* At a shared vertex, a mere touch is not a crossing. Check
               a point just beyond it rather than relying on edge order. */
            double len=hypot(dx,dy);
            if(len<eps)continue;
            double px=x+dx*t+dx/len*.001,py=y+dy*t+dy/len*.001;
            if(surface_axis(h,px,py,0)!=material||surface_axis(h,py,px,1)!=material)continue;
        }
        t=fmax(0,fmin(1,t));if(t<best)best=t;
    }
    if(found&&surface_axis(h,x,y,0)==material&&surface_axis(h,y,x,1)==material)return 0;
    return best;
}
int course_transport_kind(const CourseTransportSlot *s){
    if(!s||s->parameter[0]||s->parameter[1])return 0;
    if(s->flags==0x40||s->flags==0x4c)return 1;
    if((s->flags==0x4f||s->flags==0x8f)&&(s->x||s->y))return 2;
    return 0;
}
int course_transport_target(const CourseHole *h,unsigned slot,double x,double y,double *tx,double *ty){
    if(!h||!tx||!ty||slot>=16||!(h->transport_mask&(1u<<slot))||!isfinite(x)||!isfinite(y))return 0;
    const CourseTransportSlot *s=&h->transport[slot];
    int kind=course_transport_kind(s);if(!kind)return 0;
    double a=s->x+(kind==2?x:0),b=s->y+(kind==2?y:0);
    if(a<0||a>256||b<0||b>256)return 0;
    int material=surface_axis(h,a,b,0);
    if(material!=surface_axis(h,b,a,1))return 0;
    /* Never land directly in water, on a rim, in another trigger, or on
       an unclassified region. This also prevents instantaneous cycles. */
    if(material!=3&&material!=4&&!slope_code(material))return 0;
    *tx=a;*ty=b;return kind;
}
double course_transport_entry(const CourseHole *h,double x,double y,double dx,double dy,double limit,double *tx,double *ty,int *kind){
    if(!h||!tx||!ty||!kind||!isfinite(limit)||limit<0)return 2;
    double best=2;*kind=0;
    for(unsigned i=0;i<16;i++){
        if(!(h->transport_mask&(1u<<i))||!course_transport_kind(&h->transport[i]))continue;
        double t=course_region_entry(h,0x30+(int)i,x,y,dx,dy);
        if(t>1||t>=limit||t>=best)continue;
        double a,b;
        int k=course_transport_target(h,i,x+dx*t,y+dy*t,&a,&b);
        if(k){best=t;*tx=a;*ty=b;*kind=k;}
    }
    return best;
}
int course_wall(const CourseEdge *e){
    /* Provisional material interpretation: 1 outside, 2 rim, 3 green,
       4 tee. Visual alignment shows 2/3 edges at the inner rim on hole 1.
       Keep 3/4 tee-to-green transitions open. */
    unsigned a=e->material&255,b=e->material>>8;
    return (a==1&&(b==2||b==4))||(b==1&&(a==2||a==4))||
           (a==2&&(b==3||b==4||slope_code((int)b)))||(b==2&&(a==3||a==4||slope_code((int)a)));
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
