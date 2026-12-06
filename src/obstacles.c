#include "obstacles.h"
#include <string.h>
#include <limits.h>
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p){return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16;}
static int record(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned id,const uint8_t **p,size_t *n){
    if(!d||!ix||in<12||(in-12)%16||id>=(in-12)/16)return -1;
    const uint8_t *r=ix+12+16*id;uint32_t t=u32(r);size_t off=t&0xffffffu;*n=u32(r+4);
    if(t>>24!=0x30||u32(r+12)||off>dn||*n>dn-off)return -1;
    *p=d+off;return 0;
}
int course_art(CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const uint8_t *s,size_t sn,const uint8_t *si,size_t sin){
    if(!a)return -1;
    memset(a,0,sizeof *a);
    if(in<12+366*16||(in-12)%16||sin<12||(sin-12)%16)return -1;
    size_t sheets=(sin-12)/16,sprites=(in-12)/16-366;
    if(!sheets||sheets>3||!sprites||sprites>COURSE_SPRITE_LIMIT)return -1;
    for(unsigned i=0;i<sheets;i++)if(original_image(s,sn,si,sin,i,&a->sheets[i]))return -1;
    for(unsigned i=0;i<sprites;i++){
        const uint8_t *p;size_t n;if(record(d,dn,ix,in,366+i,&p,&n)||n!=36)return -1;
        OriginalSprite r={u32(p),u32(p+4),u32(p+8),u32(p+12),u32(p+16),u32(p+20),u32(p+24),u32(p+28),u32(p+32),1};
        if(r.sheet>=sheets||!r.canvas_w||!r.canvas_h||((r.w==0)!=(r.h==0)))return -1;
        OriginalImage im=a->sheets[r.sheet];
        if(r.x>im.w||r.y>im.h||r.w>im.w-r.x||r.h>im.h-r.y||r.dx>r.canvas_w||r.dy>r.canvas_h||r.w>r.canvas_w-r.dx||r.h>r.canvas_h-r.dy)return -1;
        a->sprites[i]=r;
    }
    const uint8_t *p;size_t n;if(record(d,dn,ix,in,347,&p,&n)||!n||n%148||n/148>COURSE_ANIM_LIMIT)return -1;
    for(unsigned i=0;i<n/148;i++){
        const uint8_t *q=p+148*i;CourseAnimation *v=&a->animations[i];
        for(unsigned j=0;j<4;j++)v->metadata[j]=(int32_t)u32(q+4*j);
        v->count=u32(q+16);if(!v->count||v->count>COURSE_ANIM_FRAMES)return -1;
        for(unsigned j=0;j<COURSE_ANIM_FRAMES;j++){
            uint32_t id=u32(q+20+4*j);
            if(j<v->count){if(id>=sprites)return -1;v->frames[j]=(uint16_t)id;}
            else if(id!=UINT32_MAX)return -1;
        }
    }
    a->sheet_count=(unsigned)sheets;a->sprite_count=(unsigned)sprites;a->animation_count=(unsigned)(n/148);return 0;
}
int course_objects(CourseObjects *o,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole,size_t pos){
    const uint8_t *p;size_t n;if(!o||hole>=COURSE_HOLES||record(d,dn,ix,in,329+hole,&p,&n)||pos>n||n-pos<4)return -1;
    memset(o,0,sizeof *o);size_t len=u32(p+pos);
    if(len<12||len>n-pos||(len-4)%8||(len-4)/8>COURSE_OBJECT_LIMIT)return -1;
    o->count=(unsigned)((len-4)/8);
    for(unsigned i=0;i<o->count;i++){const uint8_t *q=p+pos+4+8*i;o->objects[i]=(CourseObject){(int16_t)u16(q),(int16_t)u16(q+2),u16(q+4),u16(q+6)};}
    pos+=len;if(n-pos!=12+260+12||u32(p+pos)!=12||u32(p+pos+12)!=260||u32(p+pos+272)!=12)return -1;
    pos+=16;
    for(unsigned i=0;i<16;i++){const uint8_t *q=p+pos+16*i;CourseObjectSlot *v=&o->slots[i];v->x=(int16_t)u16(q);v->y=(int16_t)u16(q+2);for(unsigned j=0;j<3;j++)v->unknown[j]=u32(q+4+4*j);}
    o->trailer[0]=u32(p+pos+260);o->trailer[1]=u32(p+pos+264);return 0;
}
int course_linked_slots(const CourseHole *h,const CourseObjects *o,uint16_t *mask){
    if(!h||!o||!mask||h->edge_count[0]>MAX_EDGES)return -1;
    uint16_t bits=0;
    for(size_t i=0;i<h->edge_count[0];i++){
        for(unsigned side=0;side<2;side++){
            int slot=course_trigger_index((h->edges[0][i].material>>(8*side))&255);
            if(slot<0)continue;
            const CourseObjectSlot *s=&o->slots[slot];
            if(!s->x&&!s->y&&!s->unknown[0]&&!s->unknown[1]&&!s->unknown[2])return -1;
            bits|=(uint16_t)(1u<<slot);
        }
    }
    *mask=bits;return 0;
}
int course_animation_frame(const CourseArt *a,unsigned animation,unsigned step,unsigned *sprite){
    if(!a||!sprite||animation>=a->animation_count||step>=a->animations[animation].count)return -1;
    *sprite=a->animations[animation].frames[step];return 0;
}
int course_sprite_draw(const CourseArt *a,unsigned id,uint16_t *frame,unsigned width,unsigned height,int x,int y){
    if(!a||!frame||!width||!height||width>INT_MAX||height>INT_MAX||height>SIZE_MAX/width/sizeof *frame||id>=a->sprite_count)return -1;
    OriginalSprite r=a->sprites[id];OriginalImage im=a->sheets[r.sheet];
    for(unsigned j=0;j<r.h;j++)for(unsigned i=0;i<r.w;i++){
        int64_t dx=(int64_t)x+r.dx+i,dy=(int64_t)y+r.dy+j;
        if(dx<0||dy<0||dx>=width||dy>=height)continue;
        const uint8_t *p=im.data+4*im.data[1024+(size_t)(im.h-1-r.y-j)*im.w+r.x+i];
        if(p[3])frame[(size_t)dy*width+(size_t)dx]=(uint16_t)((p[0]>>3)<<11|(p[1]>>2)<<5|(p[2]>>3));
    }
    return 0;
}
#include <math.h>
int course_placements(CoursePlacements *out,const CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole){
    const uint8_t *p;size_t n;if(!out||!a||hole>=COURSE_HOLES||record(d,dn,ix,in,348+hole,&p,&n)||n<4)return -1;
    memset(out,0,sizeof *out);unsigned count=u32(p);
    /* Camera record + 60 transition records, then count placement records. */
    if(count>COURSE_PLACEMENT_LIMIT||n!=4+48*(61+count))return -1;
    for(unsigned j=0;j<count;j++){
        const uint8_t *q=p+4+48*(61+j);CoursePlacement *v=&out->items[j];
        for(unsigned i=0;i<8;i++)v->corners[i]=(int32_t)u32(q+4*i);
        v->x=(int32_t)u32(q+32);v->y=(int32_t)u32(q+36);v->rotation=(int16_t)u16(q+40);v->animation=u16(q+42);v->flags=u32(q+44);
        const int32_t *b=v->corners;
        if(b[0]!=b[3]||b[1]!=b[2]||b[4]!=b[5]||b[6]!=b[7]||b[0]>=b[1]||b[4]<=b[6]||v->animation>=a->animation_count)return -1;
    }out->count=count;return 0;
}
static int same_placement(const CoursePlacement *a,const CoursePlacement *b){
    return a->x==b->x&&a->y==b->y&&a->rotation==b->rotation&&a->animation==b->animation&&
        a->flags==b->flags&&!memcmp(a->corners,b->corners,sizeof a->corners);
}
int course_world_scene(CoursePlacements *out,const CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in){
    if(!out||!a)return -1;
    /* At most 256 distinct objects. Bitset edges preserve source ordering
       without imposing a guessed spatial sort. Stack usage is bounded. */
    CoursePlacements nodes={0},local;
    uint32_t edges[COURSE_SCENE_LIMIT][COURSE_SCENE_LIMIT/32]={0};
    unsigned short indegree[COURSE_SCENE_LIMIT]={0};
    for(unsigned hole=0;hole<COURSE_HOLES;hole++){
        if(course_placements(&local,a,d,dn,ix,in,hole))return -1;
        unsigned char seen[COURSE_SCENE_LIMIT]={0};unsigned prev=COURSE_SCENE_LIMIT;
        for(unsigned j=0;j<local.count;j++){
            unsigned i=0;while(i<nodes.count&&!same_placement(&nodes.items[i],&local.items[j]))i++;
            if(i==nodes.count){if(i>=COURSE_SCENE_LIMIT)return -1;nodes.items[nodes.count++]=local.items[j];}
            if(seen[i])continue;
            seen[i]=1;
            if(prev<COURSE_SCENE_LIMIT){
                uint32_t mask=UINT32_C(1)<<(i%32);
                if(!(edges[prev][i/32]&mask)){edges[prev][i/32]|=mask;indegree[i]++;}
            }
            prev=i;
        }
    }
    out->count=0;
    for(unsigned j=0;j<nodes.count;j++){
        /* First appearance breaks ties where the IPG supplies no order. */
        unsigned i=0;while(i<nodes.count&&indegree[i])i++;
        if(i==nodes.count){out->count=0;return -1;}
        out->items[out->count++]=nodes.items[i];indegree[i]=USHRT_MAX;
        for(unsigned k=0;k<nodes.count;k++)if(edges[i][k/32]&(UINT32_C(1)<<(k%32)))indegree[k]--;
    }
    return 0;
}
unsigned course_timed_step(const CourseAnimation *a,uint32_t tick){
    if(!a||a->count<2||a->count>COURSE_ANIM_FRAMES||a->metadata[0]!=2||a->metadata[1]<=0)return 0;
    return (tick/(uint32_t)a->metadata[1])%a->count;
}
int course_scene_changed(const CourseArt *a,const CoursePlacements *p,uint32_t old_tick,uint32_t tick){
    if(!a||!p||p->count>COURSE_SCENE_LIMIT)return 1;
    for(unsigned j=0;j<p->count;j++){
        unsigned id=p->items[j].animation;
        if(id>=a->animation_count)return 1;
        const CourseAnimation *anim=&a->animations[id];
        if(anim->frames[course_timed_step(anim,old_tick)]!=anim->frames[course_timed_step(anim,tick)])return 1;
    }
    return 0;
}
static int draw_scene(const CourseArt *a,const CoursePlacements *p,const CourseHole *h,uint32_t step,int timed,uint16_t *frame){
    if(!a||!p||!h||!frame||p->count>COURSE_SCENE_LIMIT)return -1;
    const double rad=0.017453292519943295, hc=cos(h->rotation*rad),hs=sin(h->rotation*rad);
    for(unsigned j=0;j<p->count;j++){
        const CoursePlacement *v=&p->items[j];if(v->animation>=a->animation_count)return -1;
        const CourseAnimation *anim=&a->animations[v->animation];if(!anim->count)return -1;
        unsigned index=timed?course_timed_step(anim,step):step%anim->count;
        unsigned id;if(course_animation_frame(a,v->animation,index,&id)||id>=a->sprite_count)return -1;
        OriginalSprite r=a->sprites[id];if(!r.w||!r.h)continue;OriginalImage im=a->sheets[r.sheet];
        /* Convert original world center to the original_background viewport. */
        double wx=v->x/65536.0-h->world_x,wy=v->y/65536.0-h->world_y;
        double cx=160+hc*wx+hs*wy,cy=120-hs*wx+hc*wy;
        double angle=(v->rotation-h->rotation)*rad,c=cos(angle),s=sin(angle);
        double left=v->corners[0]/65536.0,right=v->corners[1]/65536.0,top=v->corners[4]/65536.0,bottom=v->corners[6]/65536.0;
        double radius=hypot(fmax(fabs(left),fabs(right)),fmax(fabs(top),fabs(bottom)));
        int x0=(int)fmax(0,floor(cx-radius)),x1=(int)fmin(ORIGINAL_W-1,ceil(cx+radius)),y0=(int)fmax(0,floor(cy-radius)),y1=(int)fmin(ORIGINAL_H-1,ceil(cy+radius));
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
            double lx=c*(x-cx)+s*(y-cy),ly=-s*(x-cx)+c*(y-cy);
            if(lx<left||lx>right||ly<bottom||ly>top)continue;
            unsigned sx=(unsigned)((lx-left)/(right-left)*(r.canvas_w-1));
            unsigned sy=(unsigned)((ly-bottom)/(top-bottom)*(r.canvas_h-1));
            if(sx<r.dx||sy<r.dy||sx-r.dx>=r.w||sy-r.dy>=r.h)continue;
            const uint8_t *pal=im.data+4*im.data[1024+(size_t)(im.h-1-r.y-(sy-r.dy))*im.w+r.x+sx-r.dx];
            if(pal[3])frame[y*ORIGINAL_W+x]=(uint16_t)((pal[0]>>3)<<11|(pal[1]>>2)<<5|(pal[2]>>3));
        }
    }
    return 0;
}

int course_scene(const CourseArt *a,const CoursePlacements *p,const CourseHole *h,unsigned step,uint16_t *frame){
    return draw_scene(a,p,h,step,0,frame);
}
int course_scene_timed(const CourseArt *a,const CoursePlacements *p,const CourseHole *h,uint32_t tick,uint16_t *frame){
    return draw_scene(a,p,h,tick,1,frame);
}

int course_placement_point(const CoursePlacement *p,const CourseHole *h,double x,double y,double *gx,double *gy){
    if(!p||!h||!gx||!gy||!isfinite(x)||!isfinite(y))return -1;
    const double rad=0.017453292519943295;
    double hc=cos(h->rotation*rad),hs=sin(h->rotation*rad);
    double wx=p->x/65536.0-h->world_x,wy=p->y/65536.0-h->world_y;
    double angle=(p->rotation-h->rotation)*rad,c=cos(angle),s=sin(angle);
    *gx=128+hc*wx+hs*wy+c*x-s*y;
    *gy=128-hs*wx+hc*wy+s*x+c*y;
    return isfinite(*gx)&&isfinite(*gy)?0:-1;
}

int course_barrier_provider(void *context,unsigned index,double time,GolfBarrier *out){
    const CourseBarrierScene *s=context;
    if(!s||!out||!s->art||!s->placements||!s->hole||!s->solids||
       index>=s->count||!isfinite(time)||time<0)return 0;
    const CourseSolid *v=&s->solids[index];
    if(v->placement>=s->placements->count||v->placement>=COURSE_SCENE_LIMIT)return 0;
    const CoursePlacement *p=&s->placements->items[v->placement];
    if(p->animation>=s->art->animation_count||p->animation>=COURSE_ANIM_LIMIT)return 0;
    const CourseAnimation *a=&s->art->animations[p->animation];
    double ticks=time*COURSE_ANIMATION_HZ;
    if(!isfinite(ticks))return 0;
    uint32_t tick=(uint32_t)fmod(ticks,4294967296.0);
    if(!a->count||v->frame>=a->count||course_timed_step(a,tick)!=v->frame)return 0;
    GolfBarrier b={0};
    if(course_placement_point(p,s->hole,v->ax,v->ay,&b.ax,&b.ay)||
       course_placement_point(p,s->hole,v->bx,v->by,&b.bx,&b.by))return 0;
    if(hypot(b.bx-b.ax,b.by-b.ay)<1e-6)return 0;
    *out=b;return 1;
}

double course_windmill_angle(double time){
    /* Frame k (five 60 Hz ticks each) shows sails near 14+22.5k degrees. */
    const double rad=0.017453292519943295;
    return (14.0+22.5*(time*COURSE_ANIMATION_HZ/5.0-0.5))*rad;
}
static int windmill_animation(const CourseArt *a,unsigned id){
    if(!a||id>=a->animation_count||id>=COURSE_ANIM_LIMIT)return 0;
    const CourseAnimation *n=&a->animations[id];
    if(n->count!=4||n->metadata[0]!=2||n->metadata[1]!=5)return 0;
    for(unsigned f=0;f<4;f++){
        if(n->frames[f]>=a->sprite_count)return 0;
        OriginalSprite r=a->sprites[n->frames[f]];
        if(r.canvas_w!=95||r.canvas_h!=92)return 0;
    }
    return 1;
}
int course_windmills(CourseWindmills *out,const CourseArt *a,const CoursePlacements *p,const CourseHole *h){
    if(!out||!a||!p||!h||p->count>COURSE_SCENE_LIMIT)return -1;
    memset(out,0,sizeof *out);
    const double rad=0.017453292519943295;
    for(unsigned i=0;i<p->count&&out->count<COURSE_WINDMILL_LIMIT;i++){
        const CoursePlacement *v=&p->items[i];
        if(!windmill_animation(a,v->animation))continue;
        double x,y;
        if(course_placement_point(v,h,0,0,&x,&y))continue;
        /* Sails that cannot reach the 256-unit playfield never collide. */
        double reach=COURSE_WINDMILL_OUTER+4;
        if(x< -reach||y< -reach||x>256+reach||y>256+reach)continue;
        out->items[out->count++]=(CourseWindmill){x,y,(v->rotation-h->rotation)*rad};
    }
    return 0;
}
int course_windmill_provider(void *context,unsigned index,double time,GolfBarrier *out){
    const CourseWindmills *w=context;
    if(!w||!out||!isfinite(time)||time<0||index/COURSE_WINDMILL_BLADES>=w->count||w->count>COURSE_WINDMILL_LIMIT)return 0;
    const CourseWindmill *m=&w->items[index/COURSE_WINDMILL_BLADES];
    double a=course_windmill_angle(time)+m->phase+(index%COURSE_WINDMILL_BLADES)*1.5707963267948966;
    double c=cos(a),s=sin(a);
    GolfBarrier b={m->x+c*COURSE_WINDMILL_INNER,m->y+s*COURSE_WINDMILL_INNER,
        m->x+c*COURSE_WINDMILL_OUTER,m->y+s*COURSE_WINDMILL_OUTER,0,0,0};
    /* Rigid rotation about the hub: report the segment midpoint velocity. */
    double omega=22.5*0.017453292519943295*COURSE_ANIMATION_HZ/5.0;
    double mx=(b.ax+b.bx)/2-m->x,my=(b.ay+b.by)/2-m->y;
    b.vx=-omega*my;b.vy=omega*mx;b.omega=omega;
    *out=b;return 1;
}
