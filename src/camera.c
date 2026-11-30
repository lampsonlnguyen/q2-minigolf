#include "camera.h"
#include <string.h>
#include <math.h>
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p){return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16;}
int camera_path(CameraPath *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole){
    if(!out||!d||!ix||hole>=COURSE_HOLES||in<12||(in-12)%16||348+hole>=(in-12)/16)return -1;
    const uint8_t *r=ix+12+16*(348+hole);uint32_t tag=u32(r);size_t off=tag&0xffffffu,n=u32(r+4);
    if(tag>>24!=0x30||u32(r+12)||off>dn||n>dn-off||n<4+48*(CAMERA_STEPS+1))return -1;
    const uint8_t *p=d+off;unsigned objects=u32(p);
    if(objects>COURSE_PLACEMENT_LIMIT||n!=4+48*(CAMERA_STEPS+1+objects))return -1;
    CameraPath path={0};
    static const int32_t bounds[]={-10485760,10485760,10485760,-10485760,7864320,7864320,-7864320,-7864320};
    for(unsigned i=0;i<=CAMERA_STEPS;i++){
        const uint8_t *q=p+4+48*i;int blank=i&&hole==COURSE_HOLES-1;
        for(unsigned j=0;j<8;j++)if((int32_t)u32(q+4*j)!=(blank?0:bounds[j]))return -1;
        if(blank)continue;
        CameraPose v={(int32_t)u32(q+32),(int32_t)u32(q+36),(int16_t)u16(q+40)};
        if(v.rotation < -720||v.rotation>720||fabs(v.x/65536.0)>COURSE_W||fabs(v.y/65536.0)>COURSE_H)return -1;
        if(i&&(u16(q+42)||u32(q+44)))return -1;
        path.poses[path.count++]=v;
        if(!i){path.flags=u16(q+42);path.metadata=u32(q+44);}
    }
    *out=path;return 0;
}
int camera_frame_timed(const CameraPath *path,unsigned step,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const CourseArt *art,const CoursePlacements *objects,uint32_t tick,uint16_t *land){
    if(!path||step>=path->count||!land||!d||!ix)return -1;
    CameraPose p=path->poses[step];
    /* Keep geometry out of the transition. Camera and object transforms use only these fields. */
    static CourseHole view;view.world_x=p.x/65536.0;view.world_y=p.y/65536.0;view.rotation=p.rotation;view.has_playfield=1;
    uint16_t frame[ORIGINAL_W*ORIGINAL_H];
    if(original_background(&view,d,dn,ix,in,frame))return -1;
    if(art&&objects&&course_scene_timed(art,objects,&view,tick,frame))return -1;
    original_fit(frame,land);return 0;
}

int camera_frame(const CameraPath *path,unsigned step,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const CourseArt *art,const CoursePlacements *objects,uint16_t *land){
    return camera_frame_timed(path,step,d,dn,ix,in,art,objects,0,land);
}
