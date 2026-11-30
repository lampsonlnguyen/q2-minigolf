#include "obstacles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static uint8_t *load(const char *root,const char *suffix,unsigned c,size_t *n){
    char path[1024];int k=snprintf(path,sizeof path,"%s/c%02u%s",root,c,suffix);if(k<0||(size_t)k>=sizeof path)return NULL;
    FILE *f=fopen(path,"rb");if(!f)return NULL;if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long len=ftell(f);
    if(len<=0||len>16*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    uint8_t *d=malloc((size_t)len);if(!d||fread(d,1,(size_t)len,f)!=(size_t)len){free(d);fclose(f);return NULL;}fclose(f);*n=(size_t)len;return d;
}
static void put32(uint8_t *p,uint32_t v){for(unsigned j=0;j<4;j++)p[j]=(uint8_t)(v>>(8*j));}
static CourseArt a,bad;
static CourseHole h;
static uint16_t frame[320*240];
static int ppm(const char *p,const uint16_t *f,unsigned w,unsigned hgt){FILE *out=fopen(p,"wb");if(!out)return -1;fprintf(out,"P6\n%u %u\n255\n",w,hgt);for(size_t j=0;j<(size_t)w*hgt;j++){unsigned v=f[j];unsigned char rgb[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};if(fwrite(rgb,1,3,out)!=3){fclose(out);return -1;}}return fclose(out);}
int main(int argc,char **argv){
    if(argc!=2&&argc!=3){fprintf(stderr,"usage: %s ASSETS [OUTPUT_PREFIX]\n",argv[0]);return 2;}
    unsigned ts=0,ta=0,tf=0,to=0,tv=0,te=0,tp=0,water_edges=0,water_holes=0,trigger_slots=0,trigger_holes=0,properties=0,absolute=0,relative=0,safe=0;
    for(unsigned c=0;c<3;c++){
        size_t n[4]={0};uint8_t *d[4];const char *suffix[]={"","0","sheets","sheets0"};for(unsigned i=0;i<4;i++){d[i]=load(argv[1],suffix[i],c,&n[i]);assert(d[i]);}
        assert(!course_art(&a,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3]));
        static const unsigned expect_s[]={392,276,228},expect_a[]={43,57,31},expect_o[]={11,16,4},expect_v[]={21,14,23};
        assert(a.sprite_count==expect_s[c]&&a.animation_count==expect_a[c]&&a.sheet_count==(c?3u:2u));
        unsigned frames=0,objects=0,slots=0,empty=0,places=0;
        for(unsigned i=0;i<a.sprite_count;i++){OriginalSprite r=a.sprites[i];empty+=!r.w;assert(!course_sprite_draw(&a,i,frame,320,240,-10,-10));assert(!course_sprite_draw(&a,i,frame,320,240,315,235));}
        for(unsigned i=0;i<a.animation_count;i++){
            for(unsigned step=0;step<a.animations[i].count;step++){unsigned id;assert(!course_animation_frame(&a,i,step,&id));assert(id==a.animations[i].frames[step]);assert(!course_sprite_draw(&a,id,frame,320,240,0,0));frames++;}
            unsigned id;assert(course_animation_frame(&a,i,a.animations[i].count,&id));
            if(argc==3){
                unsigned w=1,hh=1;for(unsigned j=0;j<a.animations[i].count;j++){OriginalSprite r=a.sprites[a.animations[i].frames[j]];if(w<r.canvas_w)w=r.canvas_w;if(hh<r.canvas_h)hh=r.canvas_h;}
                unsigned cols=a.animations[i].count<8?a.animations[i].count:8,rows=(a.animations[i].count+cols-1)/cols;w+=4;hh+=4;
                unsigned tw=w*cols,th=hh*rows;assert(tw<=4096&&th<=4096);uint16_t *sheet=calloc((size_t)tw*th,sizeof *sheet);assert(sheet);
                for(unsigned j=0;j<a.animations[i].count;j++)assert(!course_sprite_draw(&a,a.animations[i].frames[j],sheet,tw,th,(int)(j%cols*w+2),(int)(j/cols*hh+2)));
                char path[1024];int k=snprintf(path,sizeof path,"%s-%u-%02u.ppm",argv[2],c,i);assert(k>0&&(size_t)k<sizeof path&&!ppm(path,sheet,tw,th));free(sheet);
            }
        }
        for(unsigned i=0;i<18;i++){
            CourseObjects o;CoursePlacements pl;assert(!course_hole(d[0],n[0],d[1],n[1],i,&h));assert(!course_objects(&o,d[0],n[0],d[1],n[1],i,h.tail_offset));
            uint16_t mask=0;assert(!course_linked_slots(&h,&o,&mask));trigger_holes+=mask!=0;
            for(unsigned j=0;j<16;j++)if(mask&(1u<<j)){trigger_slots++;
                assert(h.transport_mask==mask);
                const CourseTransportSlot *s=&h.transport[j];
                assert(s->x==o.slots[j].x&&s->y==o.slots[j].y&&s->flags==o.slots[j].unknown[2]&&s->parameter[0]==o.slots[j].unknown[0]&&s->parameter[1]==o.slots[j].unknown[1]);
                int type=course_transport_kind(s);absolute+=type==1;relative+=type==2;
                double sx=0,sy=0,tx=0,ty=0;unsigned points=0;
                for(size_t k=0;k<h.edge_count[0];k++){CourseEdge e=h.edges[0][k];if((e.material&255)!=0x30+j&&(e.material>>8)!=0x30+j)continue;sx+=h.vertices[e.a].x+h.vertices[e.b].x;sy+=h.vertices[e.a].y+h.vertices[e.b].y;points+=2;}
                assert(points);
                safe+=course_transport_target(&h,j,sx/points,sy/points,&tx,&ty)!=0;
                CourseObjects bad_slot=o;memset(&bad_slot.slots[j],0,sizeof bad_slot.slots[j]);uint16_t ignored;assert(course_linked_slots(&h,&bad_slot,&ignored));}
            unsigned wet=0;
            for(size_t j=0;j<h.edge_count[0];j++){
                CourseEdge e=h.edges[0][j];properties+=e.property!=0;
                wet+=(e.material&255)==COURSE_WATER;wet+=(e.material>>8)==COURSE_WATER;
            }
            water_edges+=wet;water_holes+=wet!=0;
            assert(!course_placements(&pl,&a,d[0],n[0],d[1],n[1],i));places+=pl.count;
            assert(!original_background(&h,d[0],n[0],d[1],n[1],frame));assert(!course_scene(&a,&pl,&h,0,frame));
            if(argc==3&&i==0){char path[1024];snprintf(path,sizeof path,"%s-scene-%u.ppm",argv[2],c);assert(!ppm(path,frame,320,240));}
            assert(!course_scene(&a,&pl,&h,3,frame));
            unsigned cups=0;for(unsigned j=0;j<o.count;j++){CourseObject v=o.objects[j];if(v.kind==0&&v.flags==1){assert(v.x==h.cup.x&&v.y==h.cup.y);cups++;}else objects++;}assert(cups==1);
            for(unsigned j=0;j<16;j++){CourseObjectSlot v=o.slots[j];slots+=!!(v.x||v.y||v.unknown[0]||v.unknown[1]||v.unknown[2]);}assert(!o.trailer[0]&&!o.trailer[1]);
            assert(course_objects(&o,d[0],n[0],d[1],n[1],i,h.tail_offset+1));
        }
        assert(objects==expect_o[c]&&slots==expect_v[c]);assert(empty==(c==2));
        assert(course_art(&bad,d[0],n[0],d[1],n[1]-1,d[2],n[2],d[3],n[3]));
        assert(course_art(&bad,d[0],n[0],d[1],n[1],d[2],n[2]-1,d[3],n[3]));
        /* Corrupt the first frame ID, then restore; must reject invalid references. */
        uint8_t *r=d[1]+12+347*16;unsigned off=(unsigned)r[0]|(unsigned)r[1]<<8|(unsigned)r[2]<<16;uint8_t backup[4];memcpy(backup,d[0]+off+20,4);put32(d[0]+off+20,0xffffffff);assert(course_art(&bad,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3]));memcpy(d[0]+off+20,backup,4);
        printf("Course %u: %u atlases, %u sprites (%u blank), %u sequences, %u frame references, %u extra objects, %u nonzero slots\n",c+1,a.sheet_count,a.sprite_count,empty,a.animation_count,frames,objects,slots);
        assert(places==(c==0?857u:c==1?606u:472u));printf("  %u original scene placements\n",places);tp+=places;
        ts+=a.sprite_count;ta+=a.animation_count;tf+=frames;to+=objects;tv+=slots;te+=empty;
        for(unsigned i=0;i<4;i++)free(d[i]);
    }
    printf("Total: %u sprites (%u blank), %u sequences, %u frame references, %u extra objects, %u nonzero slots; 54 holes validated\n",ts,te,ta,tf,to,tv);printf("%u scene placements rendered at two sequence steps\n",tp);
    assert(water_edges==206&&water_holes==10&&trigger_slots==46&&trigger_holes==27&&properties==121);
    printf("%u water boundary labels in %u holes; %u linked object slots in %u holes; %u nonzero edge properties preserved\n",water_edges,water_holes,trigger_slots,trigger_holes,properties);
    assert(absolute==27&&relative==10&&safe>20);
    printf("%u simple absolute records; %u relative records; %u safe destinations at representative trigger centers\n",absolute,relative,safe);
    return 0;
}
