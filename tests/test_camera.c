#include "camera.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *read_blob(const char *root,const char *name,size_t *n){
    char path[1024];int len=snprintf(path,sizeof path,"%s/%s",root,name);assert(len>0&&(size_t)len<sizeof path);
    FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long size=ftell(f);assert(size>0);rewind(f);
    uint8_t *p=malloc((size_t)size);assert(p);assert(fread(p,1,(size_t)size,f)==(size_t)size);fclose(f);*n=(size_t)size;return p;
}
static void directions(void){
    const double pi=3.141592653589793;
    for(unsigned i=0;i<8;i++){
        double a=pi/2-i*pi/4;
        assert(original_direction(a)==i);assert(original_direction(a+4*pi)==i);assert(original_direction(a-4*pi)==i);
    }
    assert(original_direction(NAN)==0);
    CameraPath p={0};assert(camera_path(&p,NULL,0,NULL,0,0));
    assert(camera_frame(&p,0,NULL,0,NULL,0,NULL,NULL,NULL));
}
static void original_poses(const char *root){
    const char *names[]={"jdmg","jdmg0","jdmgsheets","jdmgsheets0"};uint8_t *d[4];size_t n[4];OriginalArt art;
    for(unsigned i=0;i<4;i++)d[i]=read_blob(root,names[i],&n[i]);
    assert(!original_art(&art,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3]));
    assert(art.sprites[22].sheet==3&&art.sprites[23].sheet==3);
    static uint16_t frames[16][ORIGINAL_W*ORIGINAL_H],ghost[ORIGINAL_W*ORIGINAL_H];
    /* Compare original atlas pixels, not just an approximate screenshot. */
    for(unsigned sex=0;sex<2;sex++){
        OriginalSprite a=art.sprites[20+sex],b=art.sprites[22+sex];
        OriginalImage aa=art.images[a.sheet],bb=art.images[b.sheet];
        for(unsigned y=0;y<a.h;y++)for(unsigned x=0;x<a.w;x++){
            const uint8_t *p=aa.data+4*aa.data[1024+(size_t)(aa.h-1-a.y-y)*aa.w+a.x+x];
            const uint8_t *q=bb.data+4*bb.data[1024+(size_t)(bb.h-1-b.y-y)*bb.w+b.x+x];
            assert((p[3]!=0)==(q[3]!=0));
            if(p[3])assert(p[3]==255&&q[3]==128&&!memcmp(p,q,3));
        }
    }
    for(unsigned female=0;female<2;female++)for(unsigned i=0;i<8;i++){
        unsigned id=female*8+i;original_golfer(&art,frames[id],160,120,1.5707963267948966-i*0.7853981633974483,female);
        unsigned pixels=0;for(unsigned j=0;j<ORIGINAL_W*ORIGINAL_H;j++)pixels+=frames[id][j]!=0;
        assert(pixels>100);for(unsigned j=0;j<id;j++)assert(memcmp(frames[j],frames[id],sizeof frames[id]));
        memset(ghost,0,sizeof ghost);
        original_golfer_pose(&art,ghost,160,120,1.5707963267948966-i*0.7853981633974483,female,1);
        unsigned changed=0;
        for(unsigned j=0;j<ORIGINAL_W*ORIGINAL_H;j++){
            unsigned src=frames[id][j];
            unsigned expected=(((src>>11)*128+127)/255)<<11|((((src>>5)&63)*128+127)/255)<<5|((src&31)*128+127)/255;
            assert(ghost[j]==expected);
            changed+=ghost[j]!=src;
        }
        assert(changed>100);
    }
    for(unsigned i=0;i<4;i++)free(d[i]);
    puts("16 opaque and 16 matching half-alpha original golfer poses rendered");
}
static void original_paths(const char *root){
    static CourseHole h;static uint16_t land[QW*QH],prev[QW*QH];static CourseArt art;
    unsigned paths=0,poses=0,renders=0;
    for(unsigned c=0;c<3;c++){
        char name[32];size_t dn,in,sn,si;snprintf(name,sizeof name,"c%02u",c);uint8_t *d=read_blob(root,name,&dn);
        snprintf(name,sizeof name,"c%02u0",c);uint8_t *ix=read_blob(root,name,&in);
        snprintf(name,sizeof name,"c%02usheets",c);uint8_t *s=read_blob(root,name,&sn);
        snprintf(name,sizeof name,"c%02usheets0",c);uint8_t *sx=read_blob(root,name,&si);
        assert(!course_art(&art,d,dn,ix,in,s,sn,sx,si));
        for(unsigned k=0;k<18;k++){
            CameraPath path,next;CoursePlacements objects;
            assert(!camera_path(&path,d,dn,ix,in,k));assert(!course_hole(d,dn,ix,in,k,&h));
            assert(path.poses[0].x/65536.0==h.world_x&&path.poses[0].y/65536.0==h.world_y&&path.poses[0].rotation==h.rotation);
            assert(path.count==(k==17?1:61));
            assert(!course_placements(&objects,&art,d,dn,ix,in,k));
            if(k==17)continue;
            assert(!camera_path(&next,d,dn,ix,in,k+1));CameraPose end=path.poses[60],start=next.poses[0];
            assert(hypot(((double)end.x-start.x)/65536,((double)end.y-start.y)/65536)<=1.001);
            assert((end.rotation-start.rotation)%360==0);paths++;poses+=path.count-1;
            for(unsigned step=0;step<=60;step+=30){
                assert(!camera_frame(&path,step,d,dn,ix,in,&art,&objects,land));assert(!land[0]&&!land[QW*QH-1]);
                if(step)assert(memcmp(prev,land,sizeof land));
                memcpy(prev,land,sizeof land);renders++;
            }
            assert(camera_frame(&path,61,d,dn,ix,in,&art,&objects,land));
        }
        assert(camera_path(&(CameraPath){0},d,dn,ix,11,0));assert(camera_path(&(CameraPath){0},d,1,ix,in,0));
        free(d);free(ix);free(s);free(sx);
    }
    printf("%u camera paths, %u stored transition poses, %u rendered samples\n",paths,poses,renders);
}
int main(int argc,char **argv){directions();if(argc>1){original_poses(argv[1]);original_paths(argv[1]);}puts("Camera/direction checks passed");return 0;}
