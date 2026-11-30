#include "original.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int record(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned i,unsigned type,const uint8_t **p,size_t *n,uint32_t *wh){
    if(!d||!ix||in<12||i>=(in-12)/16)return -1;
    const uint8_t *r=ix+12+16*i;uint32_t t=le(r);size_t off=t&0xffffffu;*n=le(r+4);*wh=le(r+12);
    if(t>>24!=type||off>dn||*n>dn-off)return -1;
    *p=d+off;return 0;
}
int original_image(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned i,OriginalImage *out){
    const uint8_t *p;size_t n;uint32_t wh;
    if(!out||record(d,dn,ix,in,i,0x20,&p,&n,&wh))return -1;
    unsigned w=wh&65535,h=wh>>16;
    if(!w||!h||n<1024||n-1024!=(size_t)w*h)return -1;
    *out=(OriginalImage){p,w,h};return 0;
}
int original_art(OriginalArt *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const uint8_t *sheet,size_t sn,const uint8_t *si,size_t sin){
    if(!out)return -1;
    memset(out,0,sizeof *out);
    if(original_image(d,dn,ix,in,0,&out->font)||out->font.w!=1980||out->font.h!=47)return -1;
    for(unsigned i=0;i<4;i++)if(original_image(sheet,sn,si,sin,i,&out->images[i]))return -1;
    for(unsigned i=2;i<32;i++){
        const uint8_t *p;size_t n;uint32_t wh;
        if(record(d,dn,ix,in,i,0x30,&p,&n,&wh))return -1;
        if(n!=36){if(i==3||i==4||i==11||i==12)continue;return -1;}
        OriginalSprite s={le(p),le(p+4),le(p+8),le(p+12),le(p+16),le(p+20),le(p+24),le(p+28),le(p+32),1};
        /* The two ghost golfer descriptors carry sheet=0 in this IPG,
           but their exact rectangles are in the 220x84 half-alpha atlas.
           Restrict the correction to the observed Mini Golf 1.0 layout. */
        if((i==22||i==23)&&s.sheet==0&&s.x==24&&s.y==(i-22)*42&&s.w==196&&s.h==42&&
           s.dx==2&&s.dy==1&&s.canvas_w==200&&s.canvas_h==45&&
           out->images[3].w==220&&out->images[3].h==84)s.sheet=3;
        if(s.sheet>=4)return -1;
        OriginalImage im=out->images[s.sheet];
        if(!s.w||!s.h||s.x>im.w||s.y>im.h||s.w>im.w-s.x||s.h>im.h-s.y||s.dx>s.canvas_w||s.dy>s.canvas_h||s.w>s.canvas_w-s.dx||s.h>s.canvas_h-s.dy)return -1;
        out->sprites[i]=s;
    }
    return 0;
}
static uint16_t rgb(const uint8_t *p){return (uint16_t)((p[0]>>3)<<11|(p[1]>>2)<<5|(p[2]>>3));}
static void put(uint16_t *f,int x,int y,uint16_t c){if(x>=0&&x<ORIGINAL_W&&y>=0&&y<ORIGINAL_H)f[y*ORIGINAL_W+x]=c;}
static uint16_t blend(uint16_t dst,uint16_t src,unsigned alpha){
    unsigned inv=255-alpha;
    unsigned r=((src>>11)*alpha+(dst>>11)*inv+127)/255;
    unsigned g=(((src>>5)&63)*alpha+((dst>>5)&63)*inv+127)/255;
    unsigned b=((src&31)*alpha+(dst&31)*inv+127)/255;
    return (uint16_t)(r<<11|g<<5|b);
}
static void crop(const OriginalImage *im,uint16_t *f,unsigned sx,unsigned sy,unsigned w,unsigned h,int x,int y,unsigned dw,unsigned dh){
    if(!im||!im->data||!w||!h||!dw||!dh||sx>im->w||sy>im->h||w>im->w-sx||h>im->h-sy)return;
    for(unsigned j=0;j<dh;j++)for(unsigned i=0;i<dw;i++){
        unsigned px=sx+i*w/dw,py=sy+j*h/dh;
        const uint8_t *p=im->data+4*im->data[1024+(size_t)(im->h-1-py)*im->w+px];
        int xx=x+(int)i,yy=y+(int)j;
        if(!p[3]||xx<0||xx>=ORIGINAL_W||yy<0||yy>=ORIGINAL_H)continue;
        uint16_t *dst=&f[yy*ORIGINAL_W+xx];
        *dst=p[3]==255?rgb(p):blend(*dst,rgb(p),p[3]);
    }
}
void original_sprite(const OriginalArt *a,unsigned id,uint16_t *f,int x,int y){
    if(!a||!f||id>=34||!a->sprites[id].valid)return;
    OriginalSprite s=a->sprites[id];crop(&a->images[s.sheet],f,s.x,s.y,s.w,s.h,x+(int)s.dx,y+(int)s.dy,s.w,s.h);
}
int original_background(const CourseHole *h,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,uint16_t *bg){
    if(!h||!h->has_playfield||!bg)return -1;
    /* The manual's hole 1 shows tee below cup. Keep the verified map decoder,
       but use y-up local coordinates increasing down the original viewport. */
    double angle=h->rotation*0.017453292519943295,c=cos(angle),s=sin(angle);
    for(int y=0;y<ORIGINAL_H;y++)for(int x=0;x<ORIGINAL_W;x++){
        double lx=x-160,ly=y-120;
        double wx=640+h->world_x+c*lx-s*ly,wy=600-h->world_y-s*lx-c*ly;uint16_t p=0;
        if(wx>=0&&wy>=0&&wx<COURSE_W&&wy<COURSE_H&&course_pixel(d,dn,ix,in,(unsigned)wx,(unsigned)wy,&p))return -1;
        bg[y*ORIGINAL_W+x]=p;
    }
    return 0;
}
void original_fit(const uint16_t *f,uint16_t *land){
    enum { H=281,Y=(QH-H)/2 };memset(land,0,QW*QH*sizeof *land);
    for(unsigned y=0;y<H;y++)for(unsigned x=0;x<QW;x++)land[(y+Y)*QW+x]=f[(y*ORIGINAL_H/H)*ORIGINAL_W+x*ORIGINAL_W/QW];
}
static uint16_t fade(uint16_t c){unsigned r=c>>11,g=(c>>5)&63,b=c&31;return (uint16_t)(((r+31)/2)<<11|((g+63)/2)<<5|((b+31)/2));}
/* The atlas holds eight 25-pixel logical cells, in front/right/back/left order.
   Angle-to-pose mapping and foot anchor are inferred from the art, not original code. */
unsigned original_direction(double angle){
    if(!isfinite(angle))return 0;
    double step=remainder(1.5707963267948966-angle,6.283185307179586)*1.2732395447351628;
    return (unsigned)((lround(step)+8)%8);
}
void original_golfer_pose(const OriginalArt *a,uint16_t *f,int x,int y,double angle,unsigned female,unsigned ghost){
    if(!a||!f)return;
    OriginalSprite s=a->sprites[(ghost?22:20)+(female?0:1)];
    if(!s.valid||s.sheet>=4||s.w!=196||s.h!=42)return;
    unsigned cell=original_direction(angle),left=cell*25;
    /* The trimmed strip starts two pixels into its 200px canvas. */
    unsigned begin=left>2?left:2,end=left+25<198?left+25:198;
    crop(&a->images[s.sheet],f,s.x+begin-2,s.y,end-begin,s.h,
         x-12+(int)(begin-left),y-40,end-begin,s.h);
}
void original_golfer(const OriginalArt *a,uint16_t *f,int x,int y,double angle,unsigned female){
    original_golfer_pose(a,f,x,y,angle,female,0);
}
static void ball(const OriginalArt *a,uint16_t *f,int x,int y){
    /* Atlas has three 24px ball images; use the first as a scaled placeholder
       until the original game's small-ball animation mapping is decoded. */
    crop(&a->images[0],f,0,395,24,24,x-3,y-3,7,7);
}
int original_font(OriginalArt *a,const uint8_t *text,size_t n){
    if(!a||!text||n<182)return -1;
    for(unsigned i=0;i<182;i++)if(!text[i]||text[i]>(i<91?22:14))return -1;
    memcpy(a->widths,text,182);return 0;
}
void original_text(const OriginalArt *a,uint16_t *f,int x,int y,const char *s,int large){
    unsigned cell=large?22:14, height=large?28:18, sy=large?0:29, base=large?0:91;
    for(;*s;s++){
        unsigned c=(unsigned char)*s;if(c<32||c>90)c=32;
        unsigned w=a->widths[base+c-32];if(!w)w=cell;
        if(c!=32)crop(&a->font,f,(c-33)*cell,sy,w,height,x,y,w,height);
        x+=(int)w+1;
    }
}
void original_frame(const OriginalArt *a,const Q2UI *u,const Golf *g,unsigned par,const uint16_t *bg,uint16_t *land){
    uint16_t f[ORIGINAL_W*ORIGINAL_H];memcpy(f,bg,sizeof f);
    int x=(int)lround(g->x)+32,y=(int)lround(g->y)-8;
    if(g->mode==PLACE||g->mode==AIM||g->mode==POWER){
        /* Manual shows a circular clear area over a faded map. Radius and fade
           are visual approximations, not recovered original constants. */
        int r=g->mode==PLACE?30:g->mode==POWER?60:47;
        /* The illustrated power screen clears the area around the bottom
           meter, rather than the ball. Radius is estimated from the manual. */
        int cx=g->mode==POWER?160:x,cy=g->mode==POWER?240:y;
        for(int j=0;j<ORIGINAL_H;j++)for(int i=0;i<ORIGINAL_W;i++)if((i-cx)*(i-cx)+(j-cy)*(j-cy)>r*r)f[j*ORIGINAL_W+i]=fade(f[j*ORIGINAL_W+i]);
    }
    if(g->mode==AIM||g->mode==POWER){
        for(int k=9;k<=42;k+=5)put(f,x+(int)lround(cos(g->angle)*k),y+(int)lround(sin(g->angle)*k),0xffff);
        /* The manual's upward shot shows the golfer left of the ball,
           facing toward it, not facing along the ball trajectory. */
        original_golfer_pose(a,f,x+(int)lround(12*sin(g->angle)),y-(int)lround(12*cos(g->angle)),
            g->angle+1.5707963267948966,u->female,g->mode==POWER);
    }
    if(!g->sunk)ball(a,f,x,y);
    if(g->mode==POWER){
        OriginalSprite s=a->sprites[18];
        /* Original ramp and separate club-shaped cursor, positioned at
           the bottom center as shown in the illustrated manual. */
        int mx=(ORIGINAL_W-105)/2,my=ORIGINAL_H-20;
        crop(&a->images[s.sheet],f,s.x,s.y+20,s.w,20,mx,my,s.w,20);
        unsigned w=(unsigned)fmax(0,fmin(105,105*g->power));if(w)crop(&a->images[s.sheet],f,s.x,s.y,w,20,mx,my,w,20);
        original_sprite(a,19,f,mx+(int)fmin(w,104)-4,ORIGINAL_H-30);
    }
    char b[16];original_text(a,f,4,174,"PAR",0);snprintf(b,sizeof b,"%u",par);original_text(a,f,9,189,b,0);
    snprintf(b,sizeof b,"%u",g->strokes);original_text(a,f,9,212,b,1);
    if(u->menu){
        /* Navigation remains a development menu; original glyphs, not original layout. */
        for(int j=28;j<212;j++)for(int i=52;i<268;i++)put(f,i,j,0x18e3);
        original_text(a,f,65,35,"PAUSE MENU",1);
        static const char *items[]={"RESUME","RESTART HOLE","NEXT HOLE","NEXT COURSE","EXIT"};
        for(unsigned i=0;i<5;i++){int yy=72+26*(int)i;if(u->choice==i)original_sprite(a,14,f,61,yy);original_text(a,f,81,yy,items[i],0);}
    }
    original_fit(f,land);
}
void original_title(const OriginalArt *a,unsigned course,uint16_t *land){uint16_t f[ORIGINAL_W*ORIGINAL_H]={0};original_sprite(a,7+course%3,f,0,0);original_sprite(a,6,f,42,25);original_fit(f,land);}
unsigned original_par(const uint8_t *p,size_t n,unsigned hole){
    if(!p||hole>=18)return 0;
    size_t start=0;for(unsigned i=0;i<=hole;i++){if(start>=n)return 0;size_t end=start;while(end<n&&p[end])end++;if(i==hole){if(end<start+3||p[end-1]!=')')return 0;size_t k=end-2;unsigned v=0,m=1;while(k>start&&p[k]>='0'&&p[k]<='9'&&m<100){v+=(p[k]-'0')*m;m*=10;k--;}return p[k]=='('?v:0;}start=end+1;}return 0;
}
