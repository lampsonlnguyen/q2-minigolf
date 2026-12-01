#define _POSIX_C_SOURCE 200809L
#include "audio.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static void write_pcm(const char *root,const char *name,unsigned frames,int l,int r){
    char p[1024];int n=snprintf(p,sizeof p,"%s/audio/%s",root,name);assert(n>0&&(size_t)n<sizeof p);
    FILE *f=fopen(p,"wb");assert(f);unsigned char b[]={l&255,(l>>8)&255,r&255,(r>>8)&255};
    for(unsigned i=0;i<frames;i++)assert(fwrite(b,4,1,f)==1);
    assert(!fclose(f));
}
static void synthetic(void){
    char root[]="/tmp/golf-audio-XXXXXX";assert(mkdtemp(root));char p[1024];
    snprintf(p,sizeof p,"%s/audio",root);assert(!mkdir(p,0700));snprintf(p,sizeof p,"%s/audio/c00bank",root);assert(!mkdir(p,0700));
    write_pcm(root,"m0.pcm",7,2000,-2000);write_pcm(root,"a0.pcm",3,1000,-1000);write_pcm(root,"c00bank/0.pcm",2,4000,-4000);
    AudioMix m;int16_t b[AUDIO_BLOCK*2];assert(audio_mix_init(&m,root));
    audio_mix_control(&m,0,0,1,0);audio_mix_block(&m,b);assert(!b[0]);
    audio_mix_control(&m,0,1,1,0);audio_mix_block(&m,b);for(unsigned i=0;i<AUDIO_BLOCK;i++)assert(b[2*i]==1000&&b[2*i+1]==-1000);
    audio_mix_control(&m,3,1,1,1);audio_mix_block(&m,b);assert(b[0]==3500&&b[1]==-3500&&b[4]==500&&b[5]==-500);
    audio_mix_control(&m,3,0,0,1);audio_mix_block(&m,b);for(unsigned i=0;i<2*AUDIO_BLOCK;i++)assert(!b[i]);
    audio_mix_control(&m,3,1,1,4);audio_mix_block(&m,b);assert(b[0]==500&&!m.voice[2]);
    audio_mix_close(&m);assert(!m.music);
    snprintf(p,sizeof p,"%s/audio-cues.txt",root);FILE *map=fopen(p,"w");assert(map);fputs("-1 -1 0 -1\n-1 -1 -1 -1\n-1 -1 -1 -1\n",map);fclose(map);
    assert(audio_mix_init(&m,root));audio_mix_control(&m,3,0,1,4);audio_mix_block(&m,b);assert(b[0]==3000&&b[1]==-3000&&b[4]==0);audio_mix_close(&m);
    assert(audio_gain("h100")==65536&&audio_gain("100")==65536&&audio_gain("0")==0&&audio_gain("50")==6553&&audio_gain("101")<0&&audio_gain("h")<0);
    for(int v=0;v<=100;v++){audio_set_volume_percent(v);assert(audio_volume_percent()==v);}audio_set_volume_percent(120);assert(audio_volume_percent()==100);audio_set_volume_percent(-5);assert(audio_volume_percent()==0);audio_set_volume_percent(50);
    assert(!audio_start(root,"-",NULL));assert(audio_start(root,"null","50"));assert(audio_volume_percent()==50);struct timespec t={0,30000000};nanosleep(&t,NULL);audio_control(3,1,1);audio_play(1);audio_volume("v 50 75");assert(audio_volume_percent()==75);audio_set_volume_percent(60);assert(audio_volume_percent()==60);audio_stop();audio_stop();
    assert(!unlink(p));const char *names[]={"audio/c00bank/0.pcm","audio/a0.pcm","audio/m0.pcm","audio/c00bank","audio"};for(unsigned i=0;i<5;i++){snprintf(p,sizeof p,"%s/%s",root,names[i]);assert(!(i<3?unlink(p):rmdir(p)));}assert(!rmdir(root));
}
static void original(const char *root){AudioMix m;int16_t b[2*AUDIO_BLOCK];assert(audio_mix_init(&m,root));unsigned streams=0;
    for(unsigned track=0;track<6;track++){audio_mix_control(&m,track,1,1,0);assert(m.music);audio_mix_block(&m,b);streams++;}
    for(unsigned c=0;c<3;c++)for(unsigned id=0;id<10;id++){m.cue[c][0]=(int)id;audio_mix_control(&m,c+3,0,1,1);assert(m.voice[0]);audio_mix_block(&m,b);streams++;}
    audio_mix_close(&m);printf("%u original audio streams opened and mixed\n",streams);
}
int main(int argc,char **argv){synthetic();if(argc>1)original(argv[1]);puts("Audio mixer checks passed");return 0;}
