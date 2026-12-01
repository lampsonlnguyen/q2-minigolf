#define _POSIX_C_SOURCE 200809L
#include "audio.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

/* Stable ALSA ABI, as used by Q2's video player and Diamond Crush. */
typedef struct _snd_pcm snd_pcm_t;
extern int snd_pcm_open(snd_pcm_t **,const char *,int,int),snd_pcm_close(snd_pcm_t *),snd_pcm_drop(snd_pcm_t *);
extern int snd_pcm_set_params(snd_pcm_t *,int,int,unsigned,unsigned,int,unsigned);
extern int snd_pcm_recover(snd_pcm_t *,int,int),snd_pcm_wait(snd_pcm_t *,int);
extern long snd_pcm_writei(snd_pcm_t *,const void *,unsigned long);

static void shut(FILE **f){if(*f)fclose(*f);*f=NULL;}
static FILE *stream(const AudioMix *m,int track,int cue){
    char path[896];int n;
    if(cue<0)n=snprintf(path,sizeof path,"%s/audio/%c%d.pcm",m->root,track<3?'m':'a',track%3);
    else n=snprintf(path,sizeof path,"%s/audio/c%02dbank/%d.pcm",m->root,track%3,cue);
    if(n<0||(size_t)n>=sizeof path)return NULL;
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long bytes=ftell(f);
    if(bytes<=0||bytes%4||bytes>64*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    return f;
}
int audio_mix_init(AudioMix *m,const char *root){
    if(!m||!root||strlen(root)>=sizeof m->root)return 0;
    memset(m,0,sizeof *m);strcpy(m->root,root);m->track=-1;
    /* Unnamed samples: 0/1 are provisional putt/rebound candidates.
       No default for cup/hazard until their triggers are verified. */
    for(unsigned c=0;c<3;c++){m->cue[c][0]=0;m->cue[c][1]=1;m->cue[c][2]=-1;m->cue[c][3]=-1;}
    char path[896];snprintf(path,sizeof path,"%s/audio-cues.txt",root);FILE *f=fopen(path,"r");
    if(f){
        int map[3][AUDIO_CUES];int ok=1;
        for(unsigned c=0;c<3&&ok;c++){
            for(unsigned i=0;i<AUDIO_CUES;i++){
                char word[16];if(fscanf(f,"%15s",word)!=1){ok=0;break;}char *end;errno=0;long v=strtol(word,&end,10);
                if(errno||*end||v< -1||v>9){ok=0;break;}map[c][i]=(int)v;
            }
        }
        char extra[2];if(fscanf(f,"%1s",extra)==1)ok=0;
        if(ok)memcpy(m->cue,map,sizeof map);
        fclose(f);
    }
    return 1;
}
void audio_mix_control(AudioMix *m,unsigned track,int music,int fx,unsigned events){
    if(track>=6)return;
    if(m->track!=(int)track){shut(&m->music);for(unsigned i=0;i<AUDIO_CUES;i++)shut(&m->voice[i]);m->track=(int)track;if(music)m->music=stream(m,m->track,-1);}
    else if(music&&!(m->fx&2u)&&!m->music){m->music=stream(m,m->track,-1);}
    /* Keep stream position while muted; resume from same point. */
    m->fx=(unsigned)(!!fx)|((unsigned)(!!music)<<1);
    if(!fx){for(unsigned i=0;i<AUDIO_CUES;i++)shut(&m->voice[i]);return;}
    if(track<3)return;
    for(unsigned i=0;i<AUDIO_CUES;i++)if(events&(1u<<i)){
        int id=m->cue[track%3][i];shut(&m->voice[i]);if(id>=0)m->voice[i]=stream(m,(int)track,id);
    }
}
static void add(FILE **f,int32_t *acc,int loop,int gain){
    unsigned char data[4*AUDIO_BLOCK];size_t done=0;
    while(*f&&done<AUDIO_BLOCK){size_t n=fread(data,4,AUDIO_BLOCK-done,*f);
        for(size_t i=0;i<2*n;i++){unsigned v=data[2*i]|((unsigned)data[2*i+1]<<8);int s=v>=32768?(int)v-65536:(int)v;acc[2*done+i]+=s*gain/256;}
        done+=n;if(done==AUDIO_BLOCK)break;
        if(!loop||ferror(*f)||(!n&&!feof(*f))){shut(f);break;}
        if(fseek(*f,0,SEEK_SET)){shut(f);break;}
        /* A validated nonempty file could be truncated after opening. */
        int first=fgetc(*f);if(first==EOF||ungetc(first,*f)==EOF){shut(f);break;}
    }
}
void audio_mix_block(AudioMix *m,int16_t out[2*AUDIO_BLOCK]){
    int32_t acc[2*AUDIO_BLOCK]={0};
    if(m->fx&2u){if(m->music)add(&m->music,acc,1,128);}
    for(unsigned i=0;i<AUDIO_CUES;i++)if(m->voice[i])add(&m->voice[i],acc,0,192);
    for(unsigned i=0;i<2*AUDIO_BLOCK;i++)out[i]=(int16_t)(acc[i]>32767?32767:acc[i]<-32768?-32768:acc[i]);
}
void audio_mix_close(AudioMix *m){shut(&m->music);for(unsigned i=0;i<AUDIO_CUES;i++)shut(&m->voice[i]);}

static struct { AudioMix mix; pthread_t thread; int started; char device[32]; atomic_uint control,events; atomic_int stop,gain,volume; } a = {.volume=ATOMIC_VAR_INIT(100)};
static int volume_gain(unsigned v){return (int)(65536u*(v<50?2*v:18*v-800)/1000);}
static int percent_for_gain(int gain){
    unsigned best=0;int distance=65537;
    for(unsigned v=0;v<=100;v++){int d=volume_gain(v)-gain;if(d<0)d=-d;if(d<distance){distance=d;best=v;}}
    return (int)best;
}
int audio_gain(const char *s){
    if(!s||!*s)return 65536;
    int hard=*s=='h';if(hard)s++;
    unsigned v=0,n=0;while(*s>='0'&&*s<='9'){if(++n>3)return -1;v=v*10+(unsigned)(*s++-'0');}
    if(*s||!n||v>100)return -1;
    return hard?65536:volume_gain(v);
}
static void nap(void){struct timespec t={0,10000000};nanosleep(&t,NULL);}
static int usb(char *out,size_t n){
    FILE *f=fopen("/proc/asound/cards","r");if(!f)return 0;char line[256];int card=-1,found=0;
    while(fgets(line,sizeof line,f)){int v;if(sscanf(line,"%d",&v)==1&&v>=0&&v<1000&&strstr(line,"]: USB-Audio")){card=v;found++;}}
    fclose(f);if(found!=1)return 0;int z=snprintf(out,n,"plughw:%d,0",card);return z>0&&(size_t)z<n;
}
static volatile int *flag(const char *path){int fd=open(path,O_RDONLY|O_CLOEXEC);if(fd<0)return NULL;void *p=mmap(NULL,sizeof(int),PROT_READ,MAP_SHARED,fd,0);close(fd);return p==MAP_FAILED?NULL:p;}
static void *worker(void *unused){
    (void)unused;char dev[32];snd_pcm_t *pcm=NULL;int dac=-1,rc=-1,off=0,on=1;
    volatile int *mono=NULL,*swap=NULL;
    if(!strcmp(a.device,"usb")){if(!usb(dev,sizeof dev))goto done;}else strcpy(dev,a.device);
    for(unsigned i=0;i<50&&!atomic_load(&a.stop);i++){
        rc=snd_pcm_open(&pcm,dev,0,1); /* nonblocking playback */
        if(!rc)break;
        pcm=NULL;for(unsigned j=0;j<10&&!atomic_load(&a.stop);j++)nap();
    }
    if(!pcm||atomic_load(&a.stop))goto done;
    for(unsigned i=0;i<50&&!atomic_load(&a.stop);i++){
        rc=snd_pcm_set_params(pcm,2,3,2,AUDIO_RATE,1,!strcmp(dev,"plughw:0,0")?60000:200000);
        if(rc!=-EBUSY)break;
        for(unsigned j=0;j<10&&!atomic_load(&a.stop);j++)nap();
    }
    if(rc||atomic_load(&a.stop))goto done;
    if(!strcmp(dev,"plughw:0,0")&&(dac=open("/dev/shanling_dac",O_RDWR|O_CLOEXEC))>=0){ioctl(dac,0xc0044d1bu,&off);ioctl(dac,0xc0044d1fu,&off);}
    mono=flag("/tmp/q2mono");swap=flag("/tmp/q2swap");
    unsigned errors=0;
    while(!atomic_load(&a.stop)){
        unsigned control=atomic_load(&a.control),events=atomic_exchange(&a.events,0);
        audio_mix_control(&a.mix,control&7u,control&8u,control&16u,events);
        int16_t b[2*AUDIO_BLOCK];audio_mix_block(&a.mix,b);int gain=atomic_load(&a.gain);
        for(unsigned i=0;i<AUDIO_BLOCK;i++){
            int l=b[2*i]*gain/65536,r=b[2*i+1]*gain/65536;if(mono&&*mono)l=r=(l+r)/2;
            b[2*i]=(int16_t)(swap&&*swap?r:l);b[2*i+1]=(int16_t)(swap&&*swap?l:r);
        }
        unsigned written=0;while(written<AUDIO_BLOCK&&!atomic_load(&a.stop)){
            long n=snd_pcm_writei(pcm,b+2*written,AUDIO_BLOCK-written);
            if(n>0&&(unsigned long)n<=AUDIO_BLOCK-written){written+=(unsigned)n;errors=0;continue;}
            if(n==-EAGAIN||!n){int w=snd_pcm_wait(pcm,20);if(w>=0){if(!w)nap();continue;}n=w;}
            if(n==-EINTR)continue;
            if(n>=0||snd_pcm_recover(pcm,(int)n,1)<0||++errors>20)goto done;
        }
    }
 done:
    if(pcm){snd_pcm_drop(pcm);snd_pcm_close(pcm);}if(dac>=0){ioctl(dac,0xc0044d1fu,&on);close(dac);}
    if(mono)munmap((void *)mono,sizeof(int));
    if(swap)munmap((void *)swap,sizeof(int));
    audio_mix_close(&a.mix);if(!atomic_load(&a.stop))fprintf(stderr,"Mini Golf: audio output unavailable; continuing silently\n");return NULL;
}
int audio_start(const char *root,const char *device,const char *volume){
    if(a.started||!device||(strcmp(device,"plughw:0,0")&&strcmp(device,"plug:bluealsa")&&strcmp(device,"usb")&&strcmp(device,"null")))return 0;
    int gain=audio_gain(volume);if(gain<0||!audio_mix_init(&a.mix,root))return 0;
    strcpy(a.device,device);atomic_store(&a.gain,gain);atomic_store(&a.volume,percent_for_gain(gain));atomic_store(&a.stop,0);atomic_store(&a.control,24);atomic_store(&a.events,0);
    if(pthread_create(&a.thread,NULL,worker,NULL)){audio_mix_close(&a.mix);return 0;}a.started=1;return 1;
}
void audio_control(unsigned track,int music,int fx){if(track<6)atomic_store(&a.control,track|(music?8u:0)|(fx?16u:0));}
void audio_play(unsigned events){if(a.started&&(atomic_load(&a.control)&16u))atomic_fetch_or(&a.events,events&15u);}
void audio_volume(const char *msg){
    if(!msg||strncmp(msg,"v ",2))return;
    const char *p=strchr(msg+2,' ');if(!p||p==msg+2)return;
    int gain=audio_gain(p+1);if(gain>=0){atomic_store(&a.gain,gain);atomic_store(&a.volume,percent_for_gain(gain));}
}
void audio_set_volume_percent(int percent){if(percent<0)percent=0;if(percent>100)percent=100;atomic_store(&a.volume,percent);atomic_store(&a.gain,volume_gain((unsigned)percent));}
int audio_volume_percent(void){return atomic_load(&a.volume);}
void audio_stop(void){if(a.started){atomic_store(&a.stop,1);pthread_join(a.thread,NULL);a.started=0;}}
