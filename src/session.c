#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Q2-specific portable format; not the iPod's unknown save format.
 * Integer fields and IEEE binary64 bit patterns are encoded little-endian. */
_Static_assert(sizeof(double)==8 && DBL_MANT_DIG==53 && DBL_MAX_EXP==1024,"binary64 required");
enum { SAVE_SIZE=240 };
void profile_init(Profile *p){memset(p,0,sizeof *p);p->music=p->fx=1;p->player=2;p->unlocked=1;}
int round_start(Profile *p,unsigned mode,unsigned course,unsigned hole,unsigned sex1,unsigned sex2){
    if(mode>ROUND_PRACTICE||course>=p->unlocked||course>=3||hole>=18||sex1>1||sex2>1||(mode!=ROUND_PRACTICE&&hole))return -1;
    p->round=(GolfRound){.valid=1,.mode=mode,.course=course,.hole=hole,.sex={sex1,sex2}};return 0;
}
unsigned round_total(const GolfRound *r,unsigned player){unsigned n=0;if(player<2)for(unsigned i=0;i<18;i++)n+=r->scores[player][i];return n;}
unsigned round_par(const GolfRound *r){unsigned n=0;for(unsigned i=0;i<18;i++)n+=r->pars[i];return n;}
RoundResult round_finish(Profile *p,unsigned strokes,unsigned par,unsigned sunk){
    GolfRound *r=&p->round;if(!r->valid||r->hole>=18||r->turn>1||!strokes||strokes>10||!par||par>99||sunk>1||(!sunk&&strokes!=10))return ROUND_INVALID;
    if(r->scores[r->turn][r->hole]||(r->pars[r->hole]&&r->pars[r->hole]!=par))return ROUND_INVALID;
    r->has_shot=0;r->shot=(Golf){0};
    if(r->mode==ROUND_PRACTICE)return ROUND_REPEAT;
    r->scores[r->turn][r->hole]=(uint8_t)strokes;r->pars[r->hole]=(uint8_t)par;
    if(r->mode==ROUND_SINGLE){if(p->holes<UINT32_MAX)p->holes++;if(sunk&&strokes==1&&p->aces<p->holes)p->aces++;}
    if(r->mode==ROUND_PASS&&!r->turn){r->turn=1;return ROUND_HANDOFF;}
    r->turn=0;
    if(r->hole<17){r->hole++;return ROUND_NEXT;}
    if(r->mode==ROUND_SINGLE){unsigned total=round_total(r,0);if(!p->best[r->course]||total<p->best[r->course])p->best[r->course]=total;
        if(total<=round_par(r)&&r->course+1==p->unlocked&&p->unlocked<3)p->unlocked++;}
    r->valid=0;return ROUND_DONE;
}
static int within(double v,double lo,double hi){return isfinite(v)&&v>=lo&&v<=hi;}
static int shot_ok(const Golf *g){
    return (g->mode==PLACE||g->mode==AIM||g->mode==POWER||g->mode==ROLL||g->mode==FINISHED)&&g->strokes<=10&&g->sunk<=1&&g->fast<=1&&
        (g->mode==FINISHED?(g->strokes>0&&(g->sunk||g->strokes==10)):(!g->sunk&&g->strokes<10))&&
        (g->mode!=PLACE||!g->strokes)&&(g->mode!=ROLL||g->strokes)&&
        within(g->angle,-16,16)&&within(g->power,0,1)&&within(g->phase,0,2)&&within(g->roll_time,0,16)&&
        within(g->x,-512,512)&&within(g->y,-512,512)&&within(g->shot_x,-512,512)&&within(g->shot_y,-512,512)&&
        within(g->vx,-10000,10000)&&within(g->vy,-10000,10000);
}
int round_capture(GolfRound *r,const Golf *g){
    if(!r->valid||!g||!shot_ok(g))return -1;
    r->shot=*g;r->shot.hole=NULL;r->shot.audio_events=0;r->has_shot=1;return 0;
}
int round_restore(const GolfRound *r,Golf *g){
    if(!r->valid||!g)return -1;
    if(!r->has_shot)return 0;
    if(!g->hole||!shot_ok(&r->shot))return -1;
    const CourseHole *h=g->hole;*g=r->shot;g->hole=h;g->audio_events=0;return 0;
}
static int valid(const Profile *p){
    if(p->status_display>1||p->music>1||p->fx>1||p->player>2||!p->unlocked||p->unlocked>3||p->aces>p->holes)return 0;
    for(unsigned i=0;i<3;i++)if(p->best[i]&&(p->best[i]<18||p->best[i]>180||i>=p->unlocked))return 0;
    const GolfRound *r=&p->round;if(r->valid>1)return 0;if(!r->valid)return 1;
    if(r->mode>ROUND_PRACTICE||r->course>=p->unlocked||r->hole>=18||r->turn>(r->mode==ROUND_PASS?1u:0u)||r->sex[0]>1||r->sex[1]>1||r->has_shot>1)return 0;
    for(unsigned i=0;i<18;i++){
        unsigned a=r->mode!=ROUND_PRACTICE&&(i<r->hole||(i==r->hole&&r->turn));
        unsigned b=r->mode==ROUND_PASS&&i<r->hole;
        if((r->scores[0][i]!=0)!=a||(r->scores[1][i]!=0)!=b||(r->pars[i]!=0)!=a||r->scores[0][i]>10||r->scores[1][i]>10||r->pars[i]>99)return 0;
    }
    return !r->has_shot||shot_ok(&r->shot);
}
static void put32(uint8_t **p,uint32_t n){for(unsigned i=0;i<4;i++)*(*p)++=(uint8_t)(n>>(8*i));}
static uint32_t get32(const uint8_t **p){uint32_t n=0;for(unsigned i=0;i<4;i++)n|=(uint32_t)*(*p)++<<(8*i);return n;}
static void putd(uint8_t **p,double d){uint64_t n;memcpy(&n,&d,8);put32(p,(uint32_t)n);put32(p,(uint32_t)(n>>32));}
static double getd(const uint8_t **p){uint64_t n=get32(p);n|=(uint64_t)get32(p)<<32;double d;memcpy(&d,&n,8);return d;}
static uint32_t checksum(const uint8_t *b,size_t n){uint32_t h=2166136261u;while(n--)h=(h^*b++)*16777619u;return h;}
static int encode(const Profile *p,uint8_t b[SAVE_SIZE]){
    if(!valid(p))return -1;
    memset(b,0,SAVE_SIZE);memcpy(b,"Q2MG\1",5);uint8_t *w=b+8;
    const unsigned v[]={p->music,p->fx,p->player,p->unlocked,p->holes,p->aces,p->best[0],p->best[1],p->best[2]};
    for(unsigned i=0;i<9;i++)put32(&w,v[i]);
    GolfRound empty={0};const GolfRound *r=p->round.valid?&p->round:&empty;
    const unsigned fields[]={r->valid,r->mode,r->course,r->hole,r->turn,r->sex[0],r->sex[1],r->has_shot};
    for(unsigned i=0;i<8;i++)put32(&w,fields[i]);
    memcpy(w,r->scores,36);w+=36;memcpy(w,r->pars,18);w+=18;
    const Golf *g=&r->shot;put32(&w,g->mode);put32(&w,g->strokes);put32(&w,g->sunk);put32(&w,g->fast);
    const double values[]={g->angle,g->power,g->phase,g->x,g->y,g->vx,g->vy,g->shot_x,g->shot_y,g->roll_time};
    for(unsigned i=0;i<10;i++)putd(&w,values[i]);
    if(w>=b+SAVE_SIZE-4)return -1;
    *w++=(uint8_t)p->status_display;
    w=b+SAVE_SIZE-4;put32(&w,checksum(b,SAVE_SIZE-4));return 0;
}
static int decode(Profile *p,const uint8_t b[SAVE_SIZE]){
    const uint8_t *q=b+SAVE_SIZE-4;if(memcmp(b,"Q2MG\1\0\0\0",8)||get32(&q)!=checksum(b,SAVE_SIZE-4))return -1;
    Profile t={0};GolfRound *r=&t.round;Golf *g=&r->shot;q=b+8;
    t.music=get32(&q);t.fx=get32(&q);t.player=get32(&q);t.unlocked=get32(&q);t.holes=get32(&q);t.aces=get32(&q);for(unsigned i=0;i<3;i++)t.best[i]=get32(&q);
    r->valid=get32(&q);r->mode=get32(&q);r->course=get32(&q);r->hole=get32(&q);r->turn=get32(&q);r->sex[0]=get32(&q);r->sex[1]=get32(&q);r->has_shot=get32(&q);
    memcpy(r->scores,q,36);q+=36;memcpy(r->pars,q,18);q+=18;
    unsigned mode=get32(&q);if(mode>FINISHED)return -1;g->mode=(GolfMode)mode;g->strokes=get32(&q);g->sunk=get32(&q);g->fast=get32(&q);
    double *values[]={&g->angle,&g->power,&g->phase,&g->x,&g->y,&g->vx,&g->vy,&g->shot_x,&g->shot_y,&g->roll_time};for(unsigned i=0;i<10;i++)*values[i]=getd(&q);
    t.status_display=*q;
    if(!valid(&t))return -1;
    if(!r->valid)t.round=(GolfRound){0};
    *p=t;return 0;
}
int profile_load(Profile *p,const char *path){
    FILE *f=fopen(path,"rb");if(!f)return errno==ENOENT?0:-1;
    uint8_t b[SAVE_SIZE];int ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);if(fclose(f))ok=0;
    return ok&&!decode(p,b)?1:-1;
}
int profile_save(const Profile *p,const char *path){
    uint8_t b[SAVE_SIZE];if(encode(p,b))return -1;
    char tmp[1024];int n=snprintf(tmp,sizeof tmp,"%s.tmp.XXXXXX",path);if(n<0||(size_t)n>=sizeof tmp)return -1;
    int fd=mkstemp(tmp);if(fd<0)return -1;FILE *f=fdopen(fd,"wb");
    if(!f){close(fd);unlink(tmp);return -1;}
    int ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0&&fsync(fd)==0;if(fclose(f))ok=0;
    if(ok&&rename(tmp,path)==0)return 0;
    unlink(tmp);return -1;
}
