#include "menu.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *load(const char *root,const char *name,size_t *n){char path[512];int k=snprintf(path,sizeof path,"%s/%s",root,name);assert(k>0&&(size_t)k<sizeof path);FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long l=ftell(f);assert(l>0);rewind(f);uint8_t *p=malloc((size_t)l);assert(p&&fread(p,1,(size_t)l,f)==(size_t)l);fclose(f);*n=(size_t)l;return p;}
#define CENTRE "k u 218"
#define RETURN "k u 170"
static Action key(Menu *m,Q2UI *u,Golf *g,const char *msg){return menu_game_input(m,u,g,msg,3);}
static void choose(Menu *m,Q2UI *u,Golf *g,unsigned n){assert(m->page!=M_PLAY);char b[24];snprintf(b,sizeof b,"w %d",-13*((int)n-(int)m->choice));key(m,u,g,b);assert(m->choice==n);}
static void start(Menu *m,Q2UI *u,Golf *g,unsigned mode,unsigned c){choose(m,u,g,1);key(m,u,g,CENTRE);if(m->page==M_CONFIRM_NEW){choose(m,u,g,1);key(m,u,g,CENTRE);}assert(m->page==M_MODES);choose(m,u,g,mode);key(m,u,g,CENTRE);assert(m->page==M_COURSE);choose(m,u,g,c);}
static void finish(Golf *g,unsigned strokes){golf_init(g,30,40);g->mode=FINISHED;g->strokes=strokes;g->sunk=1;}
static void flow(void){Menu m;Q2UI u={0};Golf g;golf_init(&g,0,0);menu_init(&m);
    assert(key(&m,&u,&g,CENTRE)==ACT_REDRAW&&m.page==M_MAIN);choose(&m,&u,&g,2);assert(key(&m,&u,&g,CENTRE)==ACT_REDRAW&&m.page==M_VOLUME);m.volume=50;assert(key(&m,&u,&g,"w -13")==ACT_REDRAW&&m.volume==52);assert(key(&m,&u,&g,"w 1000")==ACT_REDRAW&&m.volume==0);assert(key(&m,&u,&g,"w -1000")==ACT_REDRAW&&m.volume==100);assert(key(&m,&u,&g,CENTRE)==ACT_REDRAW&&m.page==M_MAIN);start(&m,&u,&g,ROUND_PRACTICE,2);assert(key(&m,&u,&g,CENTRE)==ACT_REDRAW&&m.page==M_COURSE);
    choose(&m,&u,&g,0);key(&m,&u,&g,CENTRE);assert(m.page==M_HOLE);choose(&m,&u,&g,17);assert(key(&m,&u,&g,CENTRE)==ACT_LOAD&&m.page==M_PLAY&&u.hole==17);
    finish(&g,2);assert(key(&m,&u,&g,CENTRE)==ACT_LOAD&&u.hole==17&&!m.profile.holes);golf_init(&g,12,40);
    key(&m,&u,&g,RETURN);assert(m.page==M_PAUSE);choose(&m,&u,&g,1);assert(key(&m,&u,&g,CENTRE)==ACT_REDRAW&&m.page==M_VOLUME);assert(key(&m,&u,&g,"w 13")==ACT_REDRAW&&m.volume==98);assert(key(&m,&u,&g,RETURN)==ACT_REDRAW&&m.page==M_PAUSE);choose(&m,&u,&g,6);key(&m,&u,&g,CENTRE);assert(m.page==M_CONFIRM_SAVE);choose(&m,&u,&g,1);assert(key(&m,&u,&g,CENTRE)==ACT_SAVE_EXIT);menu_save_result(&m,0,1);assert(m.page==M_NOTICE&&m.round_active);key(&m,&u,&g,CENTRE);assert(m.page==M_PAUSE);choose(&m,&u,&g,5);key(&m,&u,&g,CENTRE);assert(m.page==M_RETURN);key(&m,&u,&g,CENTRE);choose(&m,&u,&g,1);assert(key(&m,&u,&g,CENTRE)==ACT_SAVE_HOME);menu_save_result(&m,1,0);assert(m.page==M_NOTICE&&!m.round_active);key(&m,&u,&g,CENTRE);assert(m.page==M_MAIN&&m.profile.round.valid);
    assert(key(&m,&u,&g,CENTRE)==ACT_LOAD&&m.page==M_PLAY&&u.hole==17&&m.profile.round.has_shot);key(&m,&u,&g,RETURN);choose(&m,&u,&g,5);key(&m,&u,&g,CENTRE);choose(&m,&u,&g,1);key(&m,&u,&g,CENTRE);choose(&m,&u,&g,1);key(&m,&u,&g,CENTRE);assert(m.page==M_MAIN&&!m.profile.round.valid);
    m.profile.player=1;start(&m,&u,&g,ROUND_SINGLE,0);assert(key(&m,&u,&g,CENTRE)==ACT_LOAD&&u.female&&u.hole==0);
    for(unsigned i=0;i<18;i++){finish(&g,3);assert(key(&m,&u,&g,CENTRE)==(i==17?ACT_REDRAW:ACT_LOAD));}assert(m.page==M_END&&m.profile.unlocked==2&&m.profile.holes==18&&m.notice==55);key(&m,&u,&g,CENTRE);assert(m.page==M_RESULT);key(&m,&u,&g,CENTRE);assert(m.page==M_MAIN);
    start(&m,&u,&g,ROUND_PASS,1);assert(key(&m,&u,&g,CENTRE)==ACT_LOAD&&m.page==M_TURN);
    for(unsigned i=0;i<18;i++){key(&m,&u,&g,CENTRE);assert(m.page==M_PLAY&&u.hole==i);finish(&g,2);assert(key(&m,&u,&g,CENTRE)==ACT_LOAD&&m.page==M_TURN&&m.profile.round.turn==1&&u.hole==i);key(&m,&u,&g,CENTRE);finish(&g,3);assert(key(&m,&u,&g,CENTRE)==(i==17?ACT_REDRAW:ACT_LOAD));}assert(m.page==M_END&&m.notice==56&&m.profile.holes==18&&m.profile.unlocked==2);key(&m,&u,&g,RETURN);assert(m.page==M_MAIN);
    choose(&m,&u,&g,4);key(&m,&u,&g,CENTRE);assert(m.page==M_STATS);key(&m,&u,&g,RETURN);choose(&m,&u,&g,3);key(&m,&u,&g,CENTRE);assert(m.page==M_OPTIONS);key(&m,&u,&g,CENTRE);assert(!m.profile.music);m.native_supported=1;key(&m,&u,&g,CENTRE);assert(m.native_music);choose(&m,&u,&g,1);key(&m,&u,&g,CENTRE);assert(m.profile.fx);choose(&m,&u,&g,0);key(&m,&u,&g,CENTRE);assert(!m.native_music&&m.profile.music);key(&m,&u,&g,CENTRE);assert(!m.profile.music);choose(&m,&u,&g,2);key(&m,&u,&g,CENTRE);assert(m.profile.status_display==1);choose(&m,&u,&g,3);key(&m,&u,&g,CENTRE);assert(!m.dimmed);m.dim_supported=1;key(&m,&u,&g,CENTRE);assert(m.dimmed);key(&m,&u,&g,CENTRE);assert(!m.dimmed);choose(&m,&u,&g,5);key(&m,&u,&g,CENTRE);assert(m.page==M_CONFIRM_RESET);choose(&m,&u,&g,1);key(&m,&u,&g,CENTRE);assert(m.profile.unlocked==1&&!m.profile.holes&&!m.profile.music&&m.profile.status_display==1&&m.page==M_NOTICE);
}
static void focus_flow(void){
    Menu m;menu_init(&m);
    m.choice=2;assert(menu_input(&m,CENTRE)==M_DRAW&&m.page==M_VOLUME);
    assert(menu_input(&m,RETURN)==M_DRAW&&m.page==M_MAIN&&m.choice==2);
    m.choice=5;menu_input(&m,CENTRE);m.choice=2;menu_input(&m,CENTRE);
    assert(m.page==M_INFO);menu_input(&m,"w -26");menu_input(&m,RETURN);
    assert(m.page==M_HELP&&m.choice==2&&!m.wheel&&!m.scroll);
    menu_input(&m,RETURN);assert(m.page==M_MAIN&&m.choice==5);
    m.choice=1;menu_input(&m,CENTRE);m.choice=ROUND_PRACTICE;menu_input(&m,CENTRE);
    menu_input(&m,RETURN);assert(m.page==M_MODES&&m.choice==ROUND_PRACTICE);
    menu_input(&m,RETURN);assert(m.page==M_MAIN&&m.choice==1);
    m.page=M_PAUSE;m.choice=1;menu_input(&m,CENTRE);menu_input(&m,CENTRE);
    assert(m.page==M_PAUSE&&m.choice==1);
    m.choice=6;menu_input(&m,CENTRE);assert(m.page==M_CONFIRM_SAVE&&m.choice==0);
    menu_input(&m,CENTRE);assert(m.page==M_PAUSE&&m.choice==6);
    m.choice=5;menu_input(&m,CENTRE);m.choice=1;menu_input(&m,CENTRE);
    assert(m.page==M_CONFIRM_ABANDON&&m.choice==0);menu_input(&m,RETURN);
    assert(m.page==M_RETURN&&m.choice==1);menu_input(&m,RETURN);
    assert(m.page==M_PAUSE&&m.choice==5);
}
int main(int argc,char **argv){focus_flow();flow();if(argc>1){size_t n[6];const char *names[]={"jdmg","jdmg0","jdmgsheets","jdmgsheets0","jdmg.en","jdmg0.en"};uint8_t *d[6];for(unsigned i=0;i<6;i++)d[i]=load(argv[1],names[i],&n[i]);MenuText t;OriginalArt a;assert(!menu_text(&t,d[4],n[4],d[5],n[5]));assert(!strcmp(t.s[22],"NEW GAME"));assert(menu_text(&t,d[4],n[4],d[5],n[5]-1));assert(menu_text(&t,d[4],1,d[5],n[5]));assert(!original_art(&a,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3]));assert(!original_font(&a,d[4],n[4]));static uint16_t land[QW*QH];Menu m;menu_init(&m);for(int p=M_MAIN;p<=M_NOTICE;p++){m.page=(MenuPage)p;menu_draw(&m,&t,&a,land);assert(!land[0]&&!land[QW*QH-1]);unsigned count=0;for(unsigned i=0;i<QW*QH;i++)count+=land[i]!=0;assert(count>10000);}for(unsigned i=0;i<6;i++)free(d[i]);puts("Original menu text and 21 menu screens checked");}puts("Menu progression, save, abandon, turn, statistics and reset checks passed");return 0;}
