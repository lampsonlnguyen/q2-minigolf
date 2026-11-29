#include "menu.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
int menu_text(MenuText *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in){
    if(!out||!d||!ix||in!=4+16*MENU_TEXT_COUNT||le(ix)!=in-4)return -1;
    MenuText tmp={0};
    for(unsigned i=0;i<MENU_TEXT_COUNT;i++){
        const uint8_t *r=ix+4+16*i;uint32_t tag=le(r);size_t off=tag&0xffffffu,n=le(r+4);
        if(off>dn||!n||n>dn-off)return -1;
        if(i<4){if(tag>>24!=0x30||n!=91)return -1;continue;}
        if(tag>>24||d[off+n-1]||memchr(d+off,0,n-1))return -1;
        tmp.s[i]=(const char *)(d+off);
    }*out=tmp;return 0;
}
static const unsigned main_ids[]={21,22,89,10,9,11,13},mode_ids[]={18,19,20},pause_ids[]={26,89,10,27,11,76,69},option_ids[]={15,16,77,90,43,47},help_ids[]={39,8,41},confirm_ids[]={81,80};
static const unsigned *rows(MenuPage p,unsigned *n){
    switch(p){case M_MAIN:*n=7;return main_ids;case M_MODES:*n=3;return mode_ids;case M_PAUSE:*n=7;return pause_ids;case M_OPTIONS:*n=6;return option_ids;case M_HELP:*n=3;return help_ids;case M_CONFIRM_EXIT:case M_CONFIRM_MENU:*n=2;return confirm_ids;case M_COURSE:*n=3;return NULL;case M_HOLE:*n=18;return NULL;default:*n=0;return NULL;}
}
static void page(Menu *m,MenuPage p){m->page=p;m->choice=m->scroll=0;m->wheel=0;}
void menu_init(Menu *m){memset(m,0,sizeof *m);page(m,M_MAIN);m->player=2;m->music=m->fx=1;}
void menu_pause(Menu *m){page(m,M_PAUSE);}
void menu_record(Menu *m,unsigned hole,unsigned strokes,unsigned par){if(hole<18&&strokes<=10&&par<=99){m->strokes[hole]=(unsigned char)strokes;m->pars[hole]=(unsigned char)par;}}
static MenuAction back(Menu *m){
    switch(m->page){case M_MAIN:page(m,M_CONFIRM_EXIT);break;case M_CONFIRM_EXIT:case M_MODES:page(m,M_MAIN);break;case M_COURSE:page(m,M_MODES);break;case M_HOLE:page(m,M_COURSE);break;case M_PAUSE:page(m,M_PLAY);return M_RESUME;case M_CONFIRM_MENU:case M_SCORE:page(m,M_PAUSE);break;case M_OPTIONS:case M_HELP:page(m,m->parent);break;case M_INFO:page(m,M_HELP);break;case M_END:page(m,M_MAIN);return M_HOME;default:return M_NONE;}return M_DRAW;
}
static MenuAction start(Menu *m){m->round_active=1;memset(m->strokes,0,sizeof m->strokes);memset(m->pars,0,sizeof m->pars);page(m,M_PLAY);return M_START;}
static MenuAction select_row(Menu *m){
    unsigned c=m->choice;
    switch(m->page){
    case M_MAIN:if(c==1)page(m,M_MODES);else if(c==3||c==5){m->parent=M_MAIN;page(m,c==3?M_OPTIONS:M_HELP);}else if(c==6)page(m,M_CONFIRM_EXIT);break;
    case M_MODES:if(c!=1){m->practice=c==2;page(m,M_COURSE);}break;
    case M_COURSE:m->course=c;m->hole=0;if(m->practice)page(m,M_HOLE);else return start(m);break;
    case M_HOLE:m->hole=c;return start(m);
    case M_PAUSE:if(!c){page(m,M_PLAY);return M_RESUME;}if(c==2||c==4){m->parent=M_PAUSE;page(m,c==2?M_OPTIONS:M_HELP);}else if(c==3)page(m,M_SCORE);else if(c==5)page(m,M_CONFIRM_MENU);break;
    case M_OPTIONS:if(c==0)m->music=!m->music;else if(c==1)m->fx=!m->fx;else if(c==4&&m->parent==M_MAIN)m->player=(m->player+1)%3;break;
    case M_HELP:m->info=c;page(m,M_INFO);break;
    case M_INFO:page(m,M_HELP);break;
    case M_SCORE:page(m,M_PAUSE);break;
    case M_END:page(m,M_MAIN);return M_HOME;
    case M_CONFIRM_EXIT:if(c)return M_EXIT;page(m,M_MAIN);break;
    case M_CONFIRM_MENU:if(c){page(m,M_MAIN);return M_HOME;}page(m,M_PAUSE);break;
    default:return M_NONE;
    }return M_DRAW;
}
static int number(const char *s,int *out){char *end;errno=0;long n=strtol(s,&end,10);if(errno||end==s||n< -2000||n>2000)return 0;while(isspace((unsigned char)*end))end++;if(*end)return 0;*out=(int)n;return 1;}
MenuAction menu_input(Menu *m,const char *msg){
    int n;if(!m||!msg||m->page==M_PLAY)return M_NONE;
    if(!strncmp(msg,"w ",2)&&number(msg+2,&n)){
        m->wheel-=n;int step=m->wheel/13;m->wheel%=13;if(!step)return M_NONE;
        unsigned count;rows(m->page,&count);
        if(count)m->choice=(unsigned)(((int)m->choice+step%(int)count+(int)count)%(int)count);
        else if(m->page==M_INFO){static const int limits[]={31,13,9};int max=limits[m->info],s=(int)m->scroll+step;m->scroll=(unsigned)(s<0?0:s>max?max:s);}
        return M_DRAW;
    }
    if(strncmp(msg,"k u ",4)||!number(msg+4,&n))return M_NONE;
    m->wheel=0;if(n==170)return back(m);if(n==218)return select_row(m);return M_NONE;
}
/* Platform-independent dispatch: the old development menu is not reachable
 * from the card runtime. Retain q2_input for actual shot controls. */
Action menu_game_input(Menu *m,Q2UI *u,Golf *g,const char *msg,unsigned par){
    if(m->page!=M_PLAY){
        MenuAction a=menu_input(m,msg);
        if(a==M_START){u->course=m->course;u->hole=m->hole;u->female=m->player==0?(unsigned)(rand()%2):m->player==1;u->menu=0;u->wheel=0;return ACT_LOAD;}
        if(a==M_EXIT)return ACT_EXIT;
        if(a==M_HOME)m->round_active=0;
        if(a==M_RESUME||a==M_HOME){u->menu=0;u->wheel=0;}
        return a==M_NONE?ACT_NONE:ACT_REDRAW;
    }
    int key;
    if(msg&&!strncmp(msg,"k u ",4)&&number(msg+4,&key)){
        if(key==170&&g->mode!=POWER&&!(g->mode==AIM&&!g->strokes)){
            menu_record(m,u->hole,g->strokes,par);menu_pause(m);u->wheel=0;return ACT_REDRAW;
        }
        if(key==218&&g->mode==FINISHED){
            menu_record(m,u->hole,g->strokes,par);
            if(m->practice)return ACT_LOAD;
            if(u->hole==17){page(m,M_END);return ACT_REDRAW;}
            m->hole=u->hole+1;
        }
    }
    return q2_input(u,g,msg);
}
static void box(uint16_t *f,int x,int y,int w,int h,uint16_t c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0&&i<320&&j>=0&&j<240)f[j*320+i]=c;}
static void line(const OriginalArt *a,uint16_t *f,int x,int y,const char *s){original_text(a,f,x,y,s,0);}
static unsigned line_length(const OriginalArt *a,const char *s,unsigned limit){
    unsigned n=0,w=0,last=0;
    while(s[n]&&s[n]!='\n'&&n<63){unsigned c=(unsigned char)s[n];if(c<32||c>90)c=32;unsigned cw=a->widths[91+c-32]+1;if(w+cw>limit)break;if(s[n]==' ')last=n;w+=cw;n++;}
    return s[n]&&s[n]!='\n'&&last?last:n;
}
static void wrapped(const OriginalArt *a,uint16_t *f,const char *s,unsigned skip,int y,unsigned max_lines){
    char b[64];unsigned count=0,shown=0;while(*s&&shown<max_lines){unsigned n=line_length(a,s,272);
        memcpy(b,s,n);b[n]=0;if(count++>=skip){line(a,f,24,y+21*(int)shown,b);shown++;}s+=n;if(*s==' '||*s=='\n')s++;else if(!n)s++;}
}
static int unavailable(const Menu *m,unsigned i){switch(m->page){case M_MAIN:return i==0||i==2||i==4;case M_MODES:return i==1;case M_PAUSE:return i==1||i==6;case M_OPTIONS:return i>1&&(i!=4||m->parent!=M_MAIN);default:return 0;}}
void menu_draw(const Menu *m,const MenuText *t,const OriginalArt *a,uint16_t *land){
    uint16_t f[ORIGINAL_W*ORIGINAL_H]={0};char b[48];unsigned count;const unsigned *ids=rows(m->page,&count);
    original_sprite(a,7+m->course%3,f,0,0);
    if(m->page==M_MAIN){original_sprite(a,6,f,42,3);box(f,25,55,270,177,0x18e3);}else box(f,15,15,290,210,0x18e3);
    unsigned title=0;switch(m->page){case M_MODES:title=17;break;case M_COURSE:title=24;break;case M_HOLE:title=52;break;case M_PAUSE:title=25;break;case M_OPTIONS:title=72;break;case M_HELP:title=11;break;case M_INFO:title=help_ids[m->info];break;case M_SCORE:case M_END:title=27;break;case M_CONFIRM_EXIT:title=13;break;case M_CONFIRM_MENU:title=76;break;default:break;}
    if(title)original_text(a,f,24,19,t->s[title],1);
    if(m->page==M_INFO){static const unsigned info[]={40,14,42};wrapped(a,f,t->s[info[m->info]],m->scroll,45,8);}
    else if(m->page==M_SCORE||m->page==M_END){unsigned total=0;for(unsigned i=0;i<18;i++){int x=25+146*(int)(i/9),y=60+16*(int)(i%9);if(m->strokes[i])snprintf(b,sizeof b,"%02u   %u   %u",i+1,m->pars[i],m->strokes[i]);else snprintf(b,sizeof b,"%02u   -   -",i+1);line(a,f,x,y,b);total+=m->strokes[i];}line(a,f,25,42,"HOLE PAR");line(a,f,171,42,"HOLE PAR");line(a,f,108,42,"ST");line(a,f,254,42,"ST");snprintf(b,sizeof b,"%s %u",t->s[33],total);line(a,f,25,207,b);}
    else if(m->page==M_COURSE){unsigned c=m->choice;original_sprite(a,7+c,f,0,0);box(f,16,156,288,70,0x18e3);original_sprite(a,13,f,21,177);original_sprite(a,14,f,287,177);const char *name=t->s[4+c];for(int y=160;*name&&y<=200;y+=19){unsigned n=0;while(name[n]&&name[n]!='\n'&&n<sizeof b-1)n++;memcpy(b,name,n);b[n]=0;line(a,f,42,y,b);name+=n;if(*name=='\n')name++;}}
    else if(m->page==M_HOLE){for(unsigned i=0;i<18;i++){int x=29+91*(int)(i%3),y=57+25*(int)(i/3);if(i==m->choice)box(f,x-3,y-2,78,22,0x4368);snprintf(b,sizeof b,"%s %u",t->s[28],i+1);line(a,f,x,y,b);}}
    else if(ids){int y=m->page==M_MAIN?58:53;if(m->page==M_CONFIRM_EXIT||m->page==M_CONFIRM_MENU){wrapped(a,f,t->s[m->page==M_CONFIRM_EXIT?60:62],0,53,2);y=100;}for(unsigned i=0;i<count;i++,y+=21){if(i==m->choice){box(f,27,y-1,264,22,0x4368);original_sprite(a,14,f,29,y);}const char *s=t->s[ids[i]];if(m->page==M_OPTIONS&&i<2){snprintf(b,sizeof b,"%s%s",s,t->s[(i?m->fx:m->music)?78:79]);s=b;}else if(m->page==M_OPTIONS&&i==4){snprintf(b,sizeof b,"%s%s",s,t->s[44+m->player]);s=b;}line(a,f,47,y,s);if(unavailable(m,i))line(a,f,267,y,"-");}if(m->page==M_MAIN||m->page==M_PAUSE||m->page==M_MODES||m->page==M_OPTIONS)line(a,f,47,209,"- NOT AVAILABLE");}
    original_fit(f,land);
}
