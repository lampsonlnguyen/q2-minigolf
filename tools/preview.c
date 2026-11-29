#define _POSIX_C_SOURCE 200809L
#include "q2_ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef DESKTOP
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#endif
static uint16_t bg[FRAME_W*FRAME_H],frame[FRAME_W*FRAME_H];
static uint16_t landscape[QW*QH];
static uint32_t physical[QW*QH];
static CourseHole hole;
static Golf golf;
static uint8_t *load(const char *p,size_t *n){FILE *f=fopen(p,"rb");if(!f)return NULL;if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long s=ftell(f);if(s<=0||s>64*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}uint8_t *b=malloc((size_t)s);if(!b||fread(b,1,(size_t)s,f)!=(size_t)s){free(b);fclose(f);return NULL;}fclose(f);*n=(size_t)s;return b;}
static int setup(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned n){return course_hole(d,dn,ix,in,n,&hole)||golf_init_hole(&golf,&hole)||golf_background(&hole,d,dn,ix,in,bg);}
static int ppm(const char *name,const uint16_t *pixels,unsigned width,unsigned height){FILE *f=fopen(name,"wb");if(!f)return 1;fprintf(f,"P6\n%u %u\n255\n",width,height);for(unsigned i=0;i<width*height;i++){unsigned p=pixels[i];unsigned char rgb[3]={(p>>11)*255/31,((p>>5)&63)*255/63,(p&31)*255/31};if(fwrite(rgb,1,3,f)!=3){fclose(f);return 1;}}return fclose(f)!=0;}
#ifdef DESKTOP
static unsigned long component(unsigned value,unsigned long mask){if(!mask)return 0;unsigned shift=0;while(!(mask&1)){shift++;mask>>=1;}return ((value*mask+127)/255)<<shift;}
static int desktop(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned n){
    Display *display=XOpenDisplay(NULL);if(!display){fprintf(stderr,"No X11 display available\n");return 1;}
    int screen=DefaultScreen(display);Visual *v=DefaultVisual(display,screen);if(v->class!=TrueColor){XCloseDisplay(display);return 1;}
    Window win=XCreateSimpleWindow(display,RootWindow(display,screen),0,0,FRAME_W,FRAME_H,0,0,0);XStoreName(display,win,"Q2 Mini Golf prototype");XSelectInput(display,win,KeyPressMask|StructureNotifyMask|ExposureMask);Atom close=XInternAtom(display,"WM_DELETE_WINDOW",False);XSetWMProtocols(display,win,&close,1);XMapWindow(display,win);
    GC gc=XCreateGC(display,win,0,NULL);XImage *im=XCreateImage(display,v,DefaultDepth(display,screen),ZPixmap,0,NULL,FRAME_W,FRAME_H,32,0);if(!im){XFreeGC(display,gc);XDestroyWindow(display,win);XCloseDisplay(display);return 1;}im->data=calloc((size_t)im->bytes_per_line,FRAME_H);if(!im->data){XDestroyImage(im);XFreeGC(display,gc);XDestroyWindow(display,win);XCloseDisplay(display);return 1;}
    unsigned long lut[65536];for(unsigned p=0;p<65536;p++)lut[p]=component((p>>11)*255/31,v->red_mask)|component(((p>>5)&63)*255/63,v->green_mask)|component((p&31)*255/31,v->blue_mask);
    int running=1,rc=0;const char *modes[]={"Place ball","Aim","Set power","Rolling","Paused","Finished"};struct timespec last,now;clock_gettime(CLOCK_MONOTONIC,&last);
    while(running){while(XPending(display)){XEvent e;XNextEvent(display,&e);if(e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==close)running=0;else if(e.type==DestroyNotify)running=0;else if(e.type==KeyPress){KeySym key=XLookupKeysym(&e.xkey,0);if(key==XK_q)running=0;else if(key==XK_Left||key==XK_Up)golf_wheel(&golf,-1);else if(key==XK_Right||key==XK_Down)golf_wheel(&golf,1);else if(key==XK_Escape)golf_menu(&golf);else if(key==XK_Return||key==XK_space)golf_select(&golf);else if(key==XK_n||key==XK_p||key==XK_r){if(key==XK_n)n=(n+1)%18;if(key==XK_p)n=(n+17)%18;if(setup(d,dn,ix,in,n)){rc=1;running=0;}}}}
        if(!running)break;
        clock_gettime(CLOCK_MONOTONIC,&now);double dt=(now.tv_sec-last.tv_sec)+(now.tv_nsec-last.tv_nsec)/1e9;last=now;golf_tick(&golf,dt>0.1?0.1:dt);golf_frame(&golf,bg,frame);
        for(unsigned y=0;y<FRAME_H;y++)for(unsigned x=0;x<FRAME_W;x++)XPutPixel(im,x,y,lut[frame[y*FRAME_W+x]]);
        XPutImage(display,win,gc,im,0,0,0,0,FRAME_W,FRAME_H);XSetForeground(display,gc,WhitePixel(display,screen));char title[80];snprintf(title,sizeof(title),"Hole %u | Stroke %u | %s",n+1,golf.strokes,golf.sunk?"Sunk!":modes[golf.mode]);XDrawString(display,win,gc,8,17,title,(int)strlen(title));if(golf.mode!=POWER){const char *help="Arrows: wheel  Enter: centre  Esc: menu  N/P: holes";XDrawString(display,win,gc,4,365,help,(int)strlen(help));}XFlush(display);nanosleep(&(struct timespec){0,16000000},NULL);
    }XDestroyImage(im);XFreeGC(display,gc);XDestroyWindow(display,win);XCloseDisplay(display);return rc;
}
#endif
int main(int argc,char **argv){
    if(argc!=5&&(argc!=6||strcmp(argv[4],"--q2"))){fprintf(stderr,"usage: %s DATA INDEX HOLE(1-18|all) OUTPUT.ppm|--play|--check|--q2-check [--q2 OUTPUT.ppm]\n",argv[0]);return 2;}
    size_t dn=0,in=0;uint8_t *d=load(argv[1],&dn),*ix=load(argv[2],&in);int rc=1;if(!d||!ix)goto done;
    if(!strcmp(argv[3],"all")&&(!strcmp(argv[4],"--check")||!strcmp(argv[4],"--q2-check"))){for(unsigned n=0;n<18;n++){if(setup(d,dn,ix,in,n))goto done;golf_frame(&golf,bg,frame);if(!strcmp(argv[4],"--q2-check")){Q2UI ui={.hole=n};q2_compose(&ui,&golf,frame,landscape);q2_blit(landscape,physical,QH);for(unsigned i=0;i<QW*QH;i++)if((physical[i]>>24)!=255)goto done;}double x,y;course_world(&hole,hole.cup.x,hole.cup.y,&x,&y);if(x<0||x>=COURSE_W||y<0||y>=COURSE_H)goto done;printf("Hole %u: tee %.1f,%.1f cup %d,%d rotation %d\n",n+1,hole.tee_x,hole.tee_y,hole.cup.x,hole.cup.y,hole.rotation);}rc=0;goto done;}
    char *end;long n=strtol(argv[3],&end,10);if(*end||n<1||n>18||setup(d,dn,ix,in,(unsigned)n-1))goto done;
    if(!strcmp(argv[4],"--play")){
#ifdef DESKTOP
        rc=desktop(d,dn,ix,in,(unsigned)n-1);
#else
        fprintf(stderr,"Build desktop-preview with X11 to play interactively\n");
#endif
    }else{golf_select(&golf);golf_frame(&golf,bg,frame);if(argc==6){Q2UI ui={.hole=(unsigned)n-1};q2_compose(&ui,&golf,frame,landscape);rc=ppm(argv[5],landscape,QW,QH);}else rc=ppm(argv[4],frame,FRAME_W,FRAME_H);}
 done:free(d);free(ix);return rc;
}
