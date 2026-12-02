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
static const unsigned main_ids[]={21,22,89,10,9,11,13},mode_ids[]={18,19,20},pause_ids[]={26,89,10,27,11,76,69},option_ids[]={15,16,77,90,43,47},help_ids[]={39,8,41},confirm_ids[]={81,80},return_ids[]={93,94,26};
static const unsigned *rows(MenuPage p,unsigned *n){
    switch(p){case M_MAIN:*n=7;return main_ids;case M_MODES:*n=3;return mode_ids;case M_PAUSE:*n=7;return pause_ids;case M_OPTIONS:*n=6;return option_ids;case M_HELP:*n=3;return help_ids;
    case M_CONFIRM_EXIT:case M_CONFIRM_NEW:case M_CONFIRM_RESET:case M_CONFIRM_SAVE:case M_CONFIRM_ABANDON:*n=2;return confirm_ids;
    case M_RETURN:*n=3;return return_ids;case M_COURSE:*n=3;return NULL;case M_HOLE:*n=18;return NULL;default:*n=0;return NULL;}
}
static void page(Menu *m,MenuPage p){m->page=p;m->choice=m->scroll=0;m->wheel=0;}
/* Returning from a child page should highlight the entry that opened it. */
static void focus(Menu *m,MenuPage p,unsigned choice){page(m,p);m->choice=choice;}
static void parent_focus(Menu *m,unsigned main_choice,unsigned pause_choice){focus(m,m->parent,m->parent==M_PAUSE?pause_choice:main_choice);}
void menu_init(Menu *m){memset(m,0,sizeof *m);profile_init(&m->profile);m->volume=100;page(m,M_MAIN);}
static void notice(Menu *m,unsigned id,MenuPage dest){m->notice=id;m->parent=dest;page(m,M_NOTICE);}
void menu_save_result(Menu *m,int ok,int exit_requested){
    if(ok){m->dirty=0;m->round_active=0;if(!exit_requested)notice(m,71,M_MAIN);}
    else notice(m,0,M_PAUSE);
}
static MenuAction back(Menu *m){
    switch(m->page){case M_MAIN:page(m,M_CONFIRM_EXIT);break;case M_CONFIRM_EXIT:focus(m,M_MAIN,6);break;case M_CONFIRM_NEW:case M_MODES:focus(m,M_MAIN,1);break;case M_STATS:focus(m,M_MAIN,4);break;
    case M_COURSE:focus(m,M_MODES,m->mode);break;case M_HOLE:focus(m,M_COURSE,m->course);break;
    case M_PAUSE:case M_TURN:page(m,M_PLAY);return M_RESUME;
    case M_VOLUME:parent_focus(m,2,1);break;
    case M_RETURN:focus(m,M_PAUSE,5);break;case M_SCORE:focus(m,M_PAUSE,3);break;
    case M_CONFIRM_SAVE:focus(m,m->save_exit?M_PAUSE:M_RETURN,m->save_exit?6:0);break;case M_CONFIRM_ABANDON:focus(m,M_RETURN,1);break;
    case M_CONFIRM_RESET:focus(m,M_OPTIONS,5);break;case M_OPTIONS:parent_focus(m,3,2);break;case M_HELP:parent_focus(m,5,4);break;case M_INFO:focus(m,M_HELP,m->info);break;
    case M_END:case M_RESULT:page(m,M_MAIN);m->round_active=0;return M_HOME;
    case M_NOTICE:page(m,m->parent);break;default:return M_NONE;}return M_DRAW;
}
static unsigned sex(unsigned p){return p==0?(unsigned)(rand()%2):p==1;}
static MenuAction start(Menu *m){
    Profile *p=&m->profile;unsigned a=sex(p->player),b=sex(p->player);
    if(round_start(p,m->mode,m->course,m->hole,a,b))return M_DRAW;
    m->round_active=m->dirty=1;m->notice=0;page(m,m->mode==ROUND_PASS?M_TURN:M_PLAY);return M_START;
}
static MenuAction select_row(Menu *m){
    unsigned c=m->choice;Profile *p=&m->profile;
    switch(m->page){
    case M_MAIN:
        if(c==0&&p->round.valid){m->round_active=1;m->course=p->round.course;m->hole=p->round.hole;m->mode=p->round.mode;page(m,M_PLAY);return M_CONTINUE;}
        if(c==1)page(m,p->round.valid?M_CONFIRM_NEW:M_MODES);
        else if(c==2){m->parent=M_MAIN;page(m,M_VOLUME);}
        else if(c==3||c==5){m->parent=M_MAIN;page(m,c==3?M_OPTIONS:M_HELP);}
        else if(c==4)page(m,M_STATS);else if(c==6)page(m,M_CONFIRM_EXIT);
        break;
    case M_MODES:m->mode=c;page(m,M_COURSE);break;
    case M_COURSE:if(c>=p->unlocked)break;m->course=c;m->hole=0;if(m->mode==ROUND_PRACTICE)page(m,M_HOLE);else return start(m);break;
    case M_HOLE:m->hole=c;return start(m);
    case M_TURN:page(m,M_PLAY);return M_RESUME;
    case M_PAUSE:
        if(!c){page(m,M_PLAY);return M_RESUME;}
        if(c==1){m->parent=M_PAUSE;page(m,M_VOLUME);}
        else if(c==2||c==4){m->parent=M_PAUSE;page(m,c==2?M_OPTIONS:M_HELP);}
        else if(c==3)page(m,M_SCORE);else if(c==5)page(m,M_RETURN);else if(c==6){m->save_exit=1;page(m,M_CONFIRM_SAVE);}
        break;
    case M_RETURN:if(c==0){m->save_exit=0;page(m,M_CONFIRM_SAVE);}else if(c==1)page(m,M_CONFIRM_ABANDON);else{page(m,M_PLAY);return M_RESUME;}break;
    case M_OPTIONS:
        if(c==0){if(m->native_music){m->native_music=0;p->music=1;}else if(!p->music&&m->native_supported)m->native_music=1;else p->music=!p->music;m->dirty=1;}else if(c==1&&!m->native_music){p->fx=!p->fx;m->dirty=1;}
        else if(c==2){p->status_display=!p->status_display;m->dirty=1;}
        else if(c==3&&m->dim_supported)m->dimmed=!m->dimmed;
        else if(c==4&&m->parent==M_MAIN){p->player=(p->player+1)%3;m->dirty=1;}
        else if(c==5&&m->parent==M_MAIN)page(m,M_CONFIRM_RESET);
        break;
    case M_HELP:m->info=c;page(m,M_INFO);break;
    case M_INFO:focus(m,M_HELP,m->info);break;case M_SCORE:focus(m,M_PAUSE,3);break;case M_STATS:focus(m,M_MAIN,4);break;
    case M_END:page(m,M_RESULT);break;case M_RESULT:page(m,M_MAIN);m->round_active=0;return M_HOME;
    case M_CONFIRM_EXIT:if(c)return M_EXIT;focus(m,M_MAIN,6);break;
    case M_CONFIRM_NEW:if(c)page(m,M_MODES);else focus(m,M_MAIN,1);break;
    case M_CONFIRM_RESET:
        if(c){unsigned music=p->music,fx=p->fx,player=p->player,status=p->status_display;profile_init(p);p->music=music;p->fx=fx;p->player=player;p->status_display=status;m->dirty=1;m->course=m->hole=0;notice(m,49,M_MAIN);}else focus(m,M_OPTIONS,5);break;
    case M_CONFIRM_SAVE:if(c)return m->save_exit?M_SAVE_EXIT:M_SAVE_HOME;focus(m,m->save_exit?M_PAUSE:M_RETURN,m->save_exit?6:0);break;
    case M_CONFIRM_ABANDON:if(c){p->round=(GolfRound){0};m->round_active=0;m->dirty=1;page(m,M_MAIN);return M_HOME;}focus(m,M_RETURN,1);break;
    case M_VOLUME:parent_focus(m,2,1);break;
    case M_NOTICE:page(m,m->parent);break;
    default:return M_NONE;
    }
    return M_DRAW;
}
static int number(const char *s,int *out){char *end;errno=0;long n=strtol(s,&end,10);if(errno||end==s||n< -2000||n>2000)return 0;while(isspace((unsigned char)*end))end++;if(*end)return 0;*out=(int)n;return 1;}
MenuAction menu_input(Menu *m,const char *msg){
    int n;if(!m||!msg||m->page==M_PLAY)return M_NONE;
    if(!strncmp(msg,"w ",2)&&number(msg+2,&n)){
        m->wheel-=n;int step=m->wheel/13;m->wheel%=13;if(!step)return M_NONE;
        unsigned count;rows(m->page,&count);
        if(count)m->choice=(unsigned)(((int)m->choice+step%(int)count+(int)count)%(int)count);
        else if(m->page==M_INFO){static const int limits[]={31,13,9};int max=limits[m->info],s=(int)m->scroll+step;m->scroll=(unsigned)(s<0?0:s>max?max:s);}
        else if(m->page==M_VOLUME){int v=(int)m->volume+step*2;if(v<0)v=0;if(v>100)v=100;if((unsigned)v==m->volume)return M_NONE;m->volume=(unsigned)v;}
        return M_DRAW;
    }
    if(strncmp(msg,"k u ",4)||!number(msg+4,&n))return M_NONE;
    m->wheel=0;if(n==170)return back(m);if(n==218)return select_row(m);return M_NONE;
}
static void load_ui(Menu *m,Q2UI *u){GolfRound *r=&m->profile.round;m->course=u->course=r->course;m->hole=u->hole=r->hole;u->female=r->sex[r->turn];u->menu=0;u->wheel=0;}
Action menu_game_input(Menu *m,Q2UI *u,Golf *g,const char *msg,unsigned par){
    GolfRound *r=&m->profile.round;
    if(m->page!=M_PLAY){
        MenuAction a=menu_input(m,msg);
        if(a==M_START||a==M_CONTINUE){load_ui(m,u);return ACT_LOAD;}
        if(a==M_EXIT)return ACT_EXIT;
        if(a==M_SAVE_HOME||a==M_SAVE_EXIT){if(round_capture(r,g)){menu_save_result(m,0,0);return ACT_REDRAW;}return a==M_SAVE_EXIT?ACT_SAVE_EXIT:ACT_SAVE_HOME;}
        if(a==M_RESUME||a==M_HOME){u->menu=0;u->wheel=0;}
        return a==M_NONE?ACT_NONE:ACT_REDRAW;
    }
    int key;
    if(msg&&!strncmp(msg,"k u ",4)&&number(msg+4,&key)){
        if(key==170&&g->mode!=POWER&&!(g->mode==AIM&&!g->strokes)){
            m->current_par=par;(void)round_capture(r,g);page(m,M_PAUSE);u->wheel=0;return ACT_REDRAW;
        }
        if(key==218&&g->mode==FINISHED){
            unsigned old_unlock=m->profile.unlocked;
            RoundResult result=round_finish(&m->profile,g->strokes,par,g->sunk);
            if(result==ROUND_INVALID)return ACT_NONE;
            m->dirty=1;
            if(result==ROUND_DONE){
                if(r->mode==ROUND_PASS){unsigned a=round_total(r,0),b=round_total(r,1);m->notice=a<b?56:b<a?57:58;}
                else m->notice=m->profile.unlocked>old_unlock?55:(r->course+1==m->profile.unlocked&&m->profile.unlocked<3?53:67);
                page(m,M_END);return ACT_REDRAW;
            }
            load_ui(m,u);if(r->mode==ROUND_PASS)page(m,M_TURN);return ACT_LOAD;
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
static int unavailable(const Menu *m,unsigned i){switch(m->page){case M_MAIN:return i==0&&!m->profile.round.valid;case M_OPTIONS:return (i==1&&m->native_music)||(i==3&&!m->dim_supported)||(i>=4&&m->parent!=M_MAIN);default:return 0;}}
static unsigned confirm_text(const Menu *m){switch(m->page){case M_CONFIRM_EXIT:return 60;case M_CONFIRM_NEW:return 70;case M_CONFIRM_RESET:return 48;case M_CONFIRM_SAVE:return m->save_exit?61:93;case M_CONFIRM_ABANDON:return 96;default:return 0;}}
static void score_draw(const Menu *m,const MenuText *t,const OriginalArt *a,uint16_t *f){
    const GolfRound *r=&m->profile.round;char b[40];int pass=r->mode==ROUND_PASS;
    box(f,160,43,1,159,0x4208);box(f,24,59,272,1,0x4208);
    for(unsigned side=0;side<2;side++){int x=24+144*(int)side;line(a,f,x,43,"H");line(a,f,x+30,43,"PAR");line(a,f,x+74,43,pass?"P1":"ST");if(pass)line(a,f,x+108,43,"P2");
        for(unsigned j=0;j<9;j++){unsigned i=side*9+j;char c[8]="-",d[8]="-",p[8]="-";if(r->pars[i])snprintf(p,sizeof p,"%u",r->pars[i]);else if(r->valid&&r->hole==i&&m->current_par<=99&&m->current_par)snprintf(p,sizeof p,"%u",m->current_par);
            for(unsigned k=0;k<(pass?2u:1u);k++){unsigned n=r->scores[k][i];if(r->valid&&r->has_shot&&r->hole==i&&r->turn==k)n=r->shot.strokes;if(n&&n<=10)snprintf(k?d:c,8,"%u",n);}
            int y=62+16*(int)j;if(m->page==M_SCORE&&r->valid&&r->hole==i)box(f,x-3,y-1,132,16,0x4368);snprintf(b,sizeof b,"%02u",i+1);line(a,f,x,y,b);line(a,f,x+30,y,p);line(a,f,x+74,y,c);if(pass)line(a,f,x+108,y,d);
        }}
    unsigned total1=round_total(r,0),total2=round_total(r,1);if(r->valid&&r->has_shot){if(r->turn)total2+=r->shot.strokes;else total1+=r->shot.strokes;}
    box(f,24,205,272,1,0x4208);
    if(pass)snprintf(b,sizeof b,"%s %u / %u",t->s[33],total1,total2);else snprintf(b,sizeof b,"%s %u",t->s[33],total1);line(a,f,24,209,b);
}
void menu_draw(const Menu *m,const MenuText *t,const OriginalArt *a,uint16_t *land){
    const Profile *p=&m->profile;uint16_t f[ORIGINAL_W*ORIGINAL_H]={0};char b[64];unsigned count;const unsigned *ids=rows(m->page,&count);
    original_sprite(a,7+m->course%3,f,0,0);
    if(m->page==M_MAIN){original_sprite(a,6,f,42,3);box(f,25,55,270,177,0x18e3);}else box(f,15,15,290,210,0x18e3);
    unsigned title=0;switch(m->page){case M_MODES:title=17;break;case M_COURSE:title=24;break;case M_HOLE:title=52;break;case M_PAUSE:title=25;break;case M_VOLUME:title=89;break;case M_OPTIONS:title=72;break;case M_HELP:title=11;break;case M_INFO:title=help_ids[m->info];break;case M_SCORE:case M_END:title=27;break;case M_STATS:title=9;break;case M_RETURN:title=76;break;case M_CONFIRM_EXIT:title=13;break;case M_CONFIRM_NEW:title=22;break;case M_CONFIRM_RESET:title=47;break;case M_CONFIRM_SAVE:title=69;break;case M_CONFIRM_ABANDON:title=94;break;default:break;}
    if(title)original_text(a,f,24,19,t->s[title],1);
    if(m->page==M_INFO){static const unsigned info[]={40,14,42};wrapped(a,f,t->s[info[m->info]],m->scroll,45,8);}
    else if(m->page==M_SCORE||m->page==M_END)score_draw(m,t,a,f);
    else if(m->page==M_STATS){snprintf(b,sizeof b,"%s%u",t->s[34],p->holes);line(a,f,24,55,b);snprintf(b,sizeof b,"%s%u",t->s[35]+1,p->aces);line(a,f,24,77,b);line(a,f,24,103,t->s[36]+1);for(unsigned i=0;i<3;i++){if(p->best[i])snprintf(b,sizeof b,"%s%u: %u",t->s[24],i+1,p->best[i]);else snprintf(b,sizeof b,"%s%u: -",t->s[24],i+1);line(a,f,24,124+21*(int)i,b);}if(!p->best[0]&&!p->best[1]&&!p->best[2])line(a,f,24,189,t->s[37]);}
    else if(m->page==M_TURN)wrapped(a,f,t->s[50+p->round.turn],0,92,3);
    else if(m->page==M_RESULT){wrapped(a,f,t->s[m->notice?m->notice:67],0,45,6);if(m->notice==55&&p->unlocked>1)wrapped(a,f,t->s[3+p->unlocked],0,165,3);}
    else if(m->page==M_NOTICE)wrapped(a,f,m->notice==MENU_TEXT_COUNT?"SAVE DATA INVALID":m->notice?t->s[m->notice]:"SAVE FAILED",0,75,4);
    else if(m->page==M_VOLUME){snprintf(b,sizeof b,"%u",m->volume);original_text(a,f,145,75,b,1);line(a,f,125,108,"PERCENT");box(f,42,132,236,14,0x4208);unsigned fill=(236*m->volume+50)/100;if(fill)box(f,42,132,(int)fill,14,0x07e0);line(a,f,54,165,"TURN WHEEL TO ADJUST");line(a,f,83,187,"CENTRE TO RETURN");}
    else if(m->page==M_COURSE){unsigned c=m->choice;original_sprite(a,7+(c<p->unlocked?c:m->course%p->unlocked),f,0,0);box(f,16,156,288,70,0x18e3);original_sprite(a,13,f,21,177);original_sprite(a,14,f,287,177);snprintf(b,sizeof b,"%u / 3",c+1);line(a,f,132,207,b);if(c>=p->unlocked)line(a,f,42,177,t->s[73]);else{const char *name=t->s[4+c];for(int y=160;*name&&y<=200;y+=19){unsigned n=0;while(name[n]&&name[n]!='\n'&&n<sizeof b-1)n++;memcpy(b,name,n);b[n]=0;line(a,f,42,y,b);name+=n;if(*name=='\n')name++;}}}
    else if(m->page==M_HOLE){for(unsigned i=0;i<18;i++){int x=29+91*(int)(i%3),y=57+25*(int)(i/3);if(i==m->choice)box(f,x-3,y-2,78,22,0x4368);snprintf(b,sizeof b,"%s %u",t->s[28],i+1);line(a,f,x,y,b);}}
    else if(ids){int y=m->page==M_MAIN?58:53;int row_step=(m->page==M_MAIN||m->page==M_PAUSE)?20:21;unsigned cid=confirm_text(m);if(cid){wrapped(a,f,t->s[cid],0,53,4);y=152;}
        for(unsigned i=0;i<count;i++,y+=row_step){if(i==m->choice){box(f,27,y-1,264,row_step-1,0x4368);original_sprite(a,14,f,29,y);}const char *s=t->s[ids[i]];
            if(m->page==M_OPTIONS&&i<3){snprintf(b,sizeof b,"%s%s",s,(i==0&&m->native_music)?"Q2":t->s[(i==2?p->status_display:i?p->fx:p->music)?78:79]);s=b;}else if(m->page==M_OPTIONS&&i==3&&m->dim_supported){snprintf(b,sizeof b,"%s%s",s,m->dimmed?"DIM":t->s[91]);s=b;}else if(m->page==M_OPTIONS&&i==4){snprintf(b,sizeof b,"%s%s",s,t->s[44+p->player]);s=b;}line(a,f,47,y,s);if(unavailable(m,i))line(a,f,267,y,"-");}
        if(m->page==M_MAIN||m->page==M_PAUSE||m->page==M_OPTIONS){int disabled=0;for(unsigned i=0;i<count;i++)disabled|=unavailable(m,i);if(disabled)line(a,f,47,211,"- NOT AVAILABLE");}}
    original_fit(f,land);
}
