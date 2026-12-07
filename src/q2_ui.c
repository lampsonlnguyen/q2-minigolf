#include "q2_ui.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
/* Q2-2048's convention: wheel deltas are inverted, keys act on release. */
static int number(const char *p,int *out){char *end;errno=0;long v=strtol(p,&end,10);if(errno||end==p||v< -2000||v>2000)return 0;while(isspace((unsigned char)*end))end++;if(*end)return 0;*out=(int)v;return 1;}
static void next(Q2UI *u){if(++u->hole==18){u->hole=0;u->course=(u->course+1)%3;}}
Action q2_input(Q2UI *u,Golf *g,const char *msg){
    int n;if(!msg)return ACT_NONE;
    if(!strncmp(msg,"w ",2)&&number(msg+2,&n)){
        u->wheel-=n;int steps=u->wheel/13;u->wheel%=13;if(!steps)return ACT_NONE;
        if(u->menu)u->choice=(unsigned)(((int)u->choice+steps%5+5)%5);
        else golf_wheel(g,steps);
        return ACT_REDRAW;
    }
    if(strncmp(msg,"k u ",4)||!number(msg+4,&n))return ACT_NONE;
    u->wheel=0;
    if(n==170){if(u->menu){u->menu=0;}else if(g->mode==POWER||(g->mode==AIM&&!g->strokes)){golf_menu(g);}else{u->menu=1;u->choice=0;}return ACT_REDRAW;}
    if(n!=218)return ACT_NONE;
    if(u->menu){u->menu=0;switch(u->choice){case 0:return ACT_REDRAW;case 1:return ACT_LOAD;case 2:next(u);return ACT_LOAD;case 3:u->course=(u->course+1)%3;u->hole=0;return ACT_LOAD;case 4:return ACT_EXIT;default:return ACT_NONE;}}
    if(g->mode==FINISHED){next(u);return ACT_LOAD;}
    golf_select(g);return ACT_REDRAW;
}
static const unsigned char font[36][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
static void rect(uint16_t *f,int x,int y,int w,int h,uint16_t c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0&&i<QW&&j>=0&&j<QH)f[j*QW+i]=c;}
static void text(uint16_t *f,int x,int y,const char *s,int z,uint16_t c){for(;*s;s++,x+=6*z){int k=*s>='A'&&*s<='Z'?*s-'A':*s>='0'&&*s<='9'?26+*s-'0':-1;if(k<0)continue;for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(font[k][j]&(16>>i))rect(f,x+i*z,y+j*z,z,z,c);}}
void q2_compose(const Q2UI *u,const Golf *g,const uint16_t *p,uint16_t *f){
    for(int y=0;y<QH;y++){memcpy(f+y*QW,p+(y+VIEW_Y)*FRAME_W,320*sizeof(*f));for(int x=320;x<QW;x++)f[y*QW+x]=0x18e3;}
    char b[16];text(f,325,12,"COURSE",1,0xffff);snprintf(b,sizeof b,"%u",u->course+1);text(f,335,26,b,2,0xffff);
    text(f,325,54,"HOLE",1,0xffff);snprintf(b,sizeof b,"%u",u->hole+1);text(f,325,67,b,2,0xffff);
    text(f,325,96,"STROKES",1,0xffff);snprintf(b,sizeof b,"%u",g->strokes);text(f,325,109,b,2,0xffff);
    static const char *m[]={"PLACE","AIM","POWER","ROLL","PAUSE","DONE"};text(f,325,148,g->sunk?"SUNK":m[g->mode],1,0xffe0);
    if(g->mode==POWER){rect(f,333,170,18,100,0x4208);int h=(int)(100*g->power);rect(f,333,270-h,18,h,0x07e0);}
    else if(g->mode==FINISHED){text(f,325,178,"CENTRE",1,0xffff);text(f,325,190,"NEXT",1,0xffff);}
    text(f,325,292,"RETURN",1,0xffff);text(f,325,304,"MENU",1,0xffff);
    if(u->menu){static const char *items[]={"RESUME","RESTART HOLE","NEXT HOLE","NEXT COURSE","EXIT"};rect(f,64,42,248,236,0x1082);text(f,84,58,"MINI GOLF",2,0xffff);for(unsigned i=0;i<5;i++){int y=90+34*(int)i;if(i==u->choice)rect(f,76,y-5,224,28,0x3d6b);text(f,84,y,items[i],2,0xffff);}}
}
void q2_blit(const uint16_t *f,uint32_t *p,size_t stride){for(unsigned x=0;x<QW;x++)for(unsigned y=0;y<QH;y++){unsigned c=f[y*QW+x],r=c>>11,g=(c>>5)&63,b=c&31;p[x*stride+QH-1-y]=0xff000000u|((r<<3|r>>2)<<16)|((g<<2|g>>4)<<8)|(b<<3|b>>2);}}

void q2_startup_error(uint16_t *f){
    rect(f,0,0,QW,QH,0x1082);
    text(f,25,34,"MINI GOLF",3,0xffff);
    text(f,25,92,"GAME DATA MISSING",2,0xffe0);
    text(f,25,125,"OR INVALID",2,0xffe0);
    text(f,25,172,"COPY IMPORTED IPG ASSETS",2,0xffff);
    text(f,25,200,"TO MINIGOLF ASSETS",2,0xffff);
    text(f,25,238,"SEE LAUNCH LOG ON SD CARD",2,0xffff);
    text(f,25,282,"RETURN TO EXIT",2,0xffff);
}
