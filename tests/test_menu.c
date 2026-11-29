#include "menu.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *load(const char *root,const char *name,size_t *n){char path[512];int k=snprintf(path,sizeof path,"%s/%s",root,name);assert(k>0&&(size_t)k<sizeof path);FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long l=ftell(f);assert(l>0);rewind(f);uint8_t *p=malloc((size_t)l);assert(p&&fread(p,1,(size_t)l,f)==(size_t)l);fclose(f);*n=(size_t)l;return p;}
static void input(void){Menu m;menu_init(&m);assert(m.page==M_MAIN);assert(menu_input(&m,"k u 218")==M_DRAW&&m.page==M_MAIN);assert(menu_input(&m,"w -13")==M_DRAW&&m.choice==1);menu_input(&m,"k u 218");assert(m.page==M_MODES);menu_input(&m,"w 13");assert(m.choice==2);menu_input(&m,"k u 218");assert(m.page==M_COURSE&&m.practice);menu_input(&m,"w -26");menu_input(&m,"k u 218");assert(m.page==M_HOLE&&m.course==2);menu_input(&m,"w 13");assert(m.choice==17);assert(menu_input(&m,"k u 218")==M_START&&m.hole==17&&m.page==M_PLAY);menu_pause(&m);menu_input(&m,"w -39");menu_input(&m,"k u 218");assert(m.page==M_SCORE);menu_record(&m,17,4,3);assert(m.strokes[17]==4&&m.pars[17]==3);menu_input(&m,"k u 170");assert(m.page==M_PAUSE);assert(menu_input(&m,"k u 170")==M_RESUME);menu_init(&m);menu_input(&m,"w 13");menu_input(&m,"k u 218");assert(m.page==M_CONFIRM_EXIT);menu_input(&m,"w -13");assert(menu_input(&m,"k u 218")==M_EXIT);}
static void dispatch(void){Menu m;Q2UI u={0};Golf g;golf_init(&g,0,0);menu_init(&m);
    assert(menu_game_input(&m,&u,&g,"w -13",3)==ACT_REDRAW);menu_game_input(&m,&u,&g,"k u 218",3);menu_game_input(&m,&u,&g,"k u 218",3);
    m.player=1;assert(menu_game_input(&m,&u,&g,"k u 218",3)==ACT_LOAD&&m.page==M_PLAY&&u.female);
    assert(menu_game_input(&m,&u,&g,"k u 170",3)==ACT_REDRAW&&m.page==M_PAUSE&&!u.menu);
    assert(menu_game_input(&m,&u,&g,"k u 170",3)==ACT_REDRAW&&m.page==M_PLAY);
    g.mode=FINISHED;g.strokes=4;assert(menu_game_input(&m,&u,&g,"k u 218",3)==ACT_LOAD&&u.hole==1&&m.strokes[0]==4);
    m.practice=1;assert(menu_game_input(&m,&u,&g,"k u 218",3)==ACT_LOAD&&u.hole==1);
    m.practice=0;u.hole=17;assert(menu_game_input(&m,&u,&g,"k u 218",3)==ACT_REDRAW&&m.page==M_END&&m.strokes[17]==4);
    assert(menu_game_input(&m,&u,&g,"k u 218",3)==ACT_REDRAW&&m.page==M_MAIN);
}
int main(int argc,char **argv){input();dispatch();if(argc>1){size_t n[6];const char *names[]={"jdmg","jdmg0","jdmgsheets","jdmgsheets0","jdmg.en","jdmg0.en"};uint8_t *d[6];for(unsigned i=0;i<6;i++)d[i]=load(argv[1],names[i],&n[i]);MenuText t;OriginalArt a;assert(!menu_text(&t,d[4],n[4],d[5],n[5]));assert(!strcmp(t.s[22],"NEW GAME"));assert(!menu_text(&t,d[4],n[4],d[5],n[5]));assert(menu_text(&t,d[4],n[4],d[5],n[5]-1));assert(menu_text(&t,d[4],1,d[5],n[5]));assert(!original_art(&a,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3]));assert(!original_font(&a,d[4],n[4]));static uint16_t land[QW*QH];Menu m;menu_init(&m);for(int p=M_MAIN;p<=M_END;p++){m.page=(MenuPage)p;menu_draw(&m,&t,&a,land);assert(!land[0]&&!land[QW*QH-1]);unsigned count=0;for(unsigned i=0;i<QW*QH;i++)count+=land[i]!=0;assert(count>10000);}for(unsigned i=0;i<6;i++)free(d[i]);puts("Original menu text and 12 menu screens checked");}puts("Menu navigation checks passed");return 0;}
