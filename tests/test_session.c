#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void complete(Profile *p,unsigned course,unsigned strokes,unsigned par){
    assert(!round_start(p,ROUND_SINGLE,course,0,0,1));
    for(unsigned i=0;i<18;i++)assert(round_finish(p,strokes,par,1)==(i==17?ROUND_DONE:ROUND_NEXT));
}
static void progression(void){Profile p;profile_init(&p);assert(p.unlocked==1);assert(round_start(&p,ROUND_SINGLE,1,0,0,1));
    complete(&p,0,4,3);assert(p.unlocked==1&&p.best[0]==72&&p.holes==18);
    complete(&p,0,3,3);assert(p.unlocked==2&&p.best[0]==54&&p.holes==36);
    complete(&p,1,1,3);assert(p.unlocked==3&&p.aces==18&&p.best[1]==18);
    complete(&p,0,1,3);assert(p.unlocked==3&&p.best[0]==18&&p.aces==36);
    unsigned holes=p.holes,aces=p.aces;assert(!round_start(&p,ROUND_PRACTICE,2,17,0,1));
    for(unsigned i=0;i<3;i++)assert(round_finish(&p,1,3,1)==ROUND_REPEAT&&p.round.hole==17);
    assert(!round_start(&p,ROUND_PASS,2,0,0,1));for(unsigned i=0;i<18;i++){
        assert(round_finish(&p,2,3,1)==ROUND_HANDOFF&&p.round.turn==1&&p.round.hole==i);
        assert(round_finish(&p,3,3,1)==(i==17?ROUND_DONE:ROUND_NEXT));}
    assert(round_total(&p.round,0)==36&&round_total(&p.round,1)==54&&round_par(&p.round)==54);
    assert(p.holes==holes&&p.aces==aces&&!p.best[2]);assert(round_finish(&p,1,3,1)==ROUND_INVALID);
}
static void saves(void){char dir[]="/tmp/q2-golf-save-XXXXXX";assert(mkdtemp(dir));char path[256];snprintf(path,sizeof path,"%s/state.dat",dir);
    Profile p,q;profile_init(&p);profile_init(&q);assert(!profile_load(&q,path));assert(!round_start(&p,ROUND_PASS,0,0,1,0));
    assert(round_finish(&p,4,3,1)==ROUND_HANDOFF);p.music=0;p.fx=0;p.player=1;p.status_display=1;
    static CourseHole h;Golf g={.mode=ROLL,.x=12.123456789,.y=90,.angle=1.5,.power=.6,.phase=.7,.vx=120,.vy=-40,.shot_x=10,.shot_y=90,.roll_time=.325,.strokes=2,.fast=1,.audio_events=99,.hole=&h};
    assert(!round_capture(&p.round,&g));assert(!profile_save(&p,path));assert(profile_load(&q,path)==1);
    assert(q.round.turn==1&&q.round.scores[0][0]==4&&!q.music&&!q.fx&&q.player==1&&q.status_display==1);
    Golf restored={.hole=&h};assert(!round_restore(&q.round,&restored));assert(restored.x==g.x&&restored.vy==g.vy&&restored.roll_time==g.roll_time&&restored.mode==ROLL&&restored.hole==&h&&!restored.audio_events);
    Profile bad=q;bad.status_display=2;assert(profile_save(&bad,path)==-1);bad=q;bad.unlocked=0;assert(profile_save(&bad,path)==-1&&profile_load(&q,path)==1);
    g.x=NAN;assert(round_capture(&p.round,&g)==-1);
    FILE *f=fopen(path,"r+b");assert(f&&fseek(f,30,SEEK_SET)==0&&fputc(123,f)!=EOF&&fclose(f)==0);assert(profile_load(&q,path)==-1&&q.round.turn==1);
    assert(!profile_save(&p,path));f=fopen(path,"ab");assert(f&&fputc(0,f)!=EOF&&fclose(f)==0);assert(profile_load(&q,path)==-1);
    assert(!profile_save(&p,path));assert(unlink(path)==0&&rmdir(dir)==0);
}
int main(void){progression();saves();puts("Progression, two-player scoring, save/restore and corruption checks passed");return 0;}
