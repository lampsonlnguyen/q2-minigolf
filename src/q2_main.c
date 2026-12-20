#define _POSIX_C_SOURCE 200809L
#include "original.h"
#include "camera.h"
#include "menu.h"
#include "audio.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#define DIM_PATH "/tmp/q2-minigolf.dim"
#define SOCKET_PATH "/tmp/q2-minigolf.input.sock"
#define Q2_APP_ID "minigolf"
#include "q2_app_dir.h"   /* .minigolf, or .q2/apps/minigolf on Q2 Pod 2.x */
static char default_assets[512];
static const char *default_assets_dir(void){
    if(!*default_assets)snprintf(default_assets,sizeof default_assets,"%s/assets",q2_app_dir());
    return default_assets;
}
#define DEFAULT_ASSETS default_assets_dir()
/* Development builds before 1.0 installed to .mini-golf. */
#define LEGACY_ASSETS "/mnt/mmc/.mini-golf/assets"
static volatile sig_atomic_t stop;
static void halt(int sig){(void)sig;stop=1;}
static CourseHole hole;
static Golf golf;
static uint16_t bg[ORIGINAL_W*ORIGINAL_H],scene_bg[ORIGINAL_W*ORIGINAL_H],land[QW*QH];
static OriginalArt art;
static uint8_t *art_data[4];
static unsigned par;
static Menu menu;
static MenuText menu_strings;
static uint8_t *text_data;
static CourseArt course_assets;
static CourseObjects course_objects_data;
static uint16_t linked_slots;
static CoursePlacements placements,world_scene;
static CourseWindmills windmills;
static unsigned scene_course=3;
static double scene_clock;
static uint32_t scene_tick;
static int scene_valid;
static CameraPath camera;
static uint8_t *course_data[4];
static size_t course_sizes[4];
static void release_course(void){
    memset(&course_assets,0,sizeof course_assets);
    for(unsigned i=0;i<4;i++){free(course_data[i]);course_data[i]=NULL;course_sizes[i]=0;}
}
static uint8_t *load(const char *path,size_t *n){FILE *f=fopen(path,"rb");if(!f)return NULL;uint8_t *b=NULL;if(fseek(f,0,SEEK_END))goto done;long s=ftell(f);if(s<=0||s>16*1024*1024||fseek(f,0,SEEK_SET))goto done;b=malloc((size_t)s);if(!b)goto done;if(fread(b,1,(size_t)s,f)!=(size_t)s){free(b);b=NULL;goto done;}*n=(size_t)s;done:fclose(f);return b;}
static int setup_art(const char *assets){
    const char *names[]={"jdmg","jdmg0","jdmgsheets","jdmgsheets0"};size_t n[4]={0};char path[1024];
    for(unsigned i=0;i<4;i++){int len=snprintf(path,sizeof path,"%s/%s",assets,names[i]);if(len<0||(size_t)len>=sizeof path)return -1;art_data[i]=load(path,&n[i]);if(!art_data[i]){fprintf(stderr,"Cannot load %s\n",path);return -1;}}
    if(original_art(&art,art_data[0],n[0],art_data[1],n[1],art_data[2],n[2],art_data[3],n[3])){fprintf(stderr,"Invalid UI artwork\n");return -1;}
    int len=snprintf(path,sizeof path,"%s/jdmg.en",assets);if(len<0||(size_t)len>=sizeof path)return -1;
    size_t tn=0,in=0;text_data=load(path,&tn);
    if(original_font(&art,text_data,tn)){fprintf(stderr,"Missing or invalid font: %s\n",path);return -1;}
    len=snprintf(path,sizeof path,"%s/jdmg0.en",assets);if(len<0||(size_t)len>=sizeof path)return -1;
    uint8_t *ix=load(path,&in);int rc=menu_text(&menu_strings,text_data,tn,ix,in);free(ix);if(rc)fprintf(stderr,"Missing or invalid menu index: %s\n",path);return rc;
}
static int setup(const char *assets,const Q2UI *u){
    char path[1024];size_t n[5]={0};uint8_t *d[5]={0};int rc=-1;
    release_course();
    scene_valid=0;
    if(scene_course!=u->course){scene_clock=0;scene_course=u->course;}
    const char *suffix[]={"","0","sheets","sheets0",".en"};
    for(unsigned i=0;i<5;i++){
        int k=snprintf(path,sizeof path,"%s/c%02u%s",assets,u->course,suffix[i]);
        if(k<0||(size_t)k>=sizeof path||!(d[i]=load(path,&n[i])))goto done;
    }
    if(course_hole(d[0],n[0],d[1],n[1],u->hole,&hole)||
       course_objects(&course_objects_data,d[0],n[0],d[1],n[1],u->hole,hole.tail_offset)||
       course_linked_slots(&hole,&course_objects_data,&linked_slots)||golf_init_hole(&golf,&hole)||
       original_background(&hole,d[0],n[0],d[1],n[1],bg)||
       course_art(&course_assets,d[0],n[0],d[1],n[1],d[2],n[2],d[3],n[3])||
       course_placements(&placements,&course_assets,d[0],n[0],d[1],n[1],u->hole)||
       camera_path(&camera,d[0],n[0],d[1],n[1],u->hole)||
       course_world_scene(&world_scene,&course_assets,d[0],n[0],d[1],n[1])||
       course_windmills(&windmills,&course_assets,&placements,&hole))goto done;
    par=original_par(d[4],n[4],u->hole);if(par)rc=0;
 done:
    if(!rc){for(unsigned i=0;i<4;i++){course_data[i]=d[i];course_sizes[i]=n[i];d[i]=NULL;}}
    else memset(&course_assets,0,sizeof course_assets);
    for(unsigned i=0;i<5;i++)free(d[i]);
    if(rc)fprintf(stderr,"Mini Golf: missing or invalid course data under %s\n",assets);
    return rc;
}
static uint32_t current_tick(void){
    return (uint32_t)fmod(scene_clock*COURSE_ANIMATION_HZ,4294967296.0);
}
static int draw_game(const Q2UI *u,uint32_t tick){
    if(!scene_valid||course_scene_changed(&course_assets,&placements,scene_tick,tick)){
        memcpy(scene_bg,bg,sizeof scene_bg);
        if(course_scene_timed(&course_assets,&placements,&hole,tick,scene_bg))return -1;
        scene_tick=tick;scene_valid=1;
    }
    original_frame(&art,u,&golf,par,scene_bg,land);
    return 0;
}
static int setup_session(const char *assets,const Q2UI *u){
    if(setup(assets,u)||round_restore(&menu.profile.round,&golf))return -1;
    /* Attach after any restore: saved shots carry no provider pointers. */
    golf.barriers=course_windmill_provider;golf.barrier_context=&windmills;
    golf.barrier_count=windmills.count*COURSE_WINDMILL_BLADES;
    return 0;
}
static double now(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return 0;return t.tv_sec+t.tv_nsec/1e9;}
/* Use the actual card loader and renderer without opening the framebuffer,
 * audio device, input socket or save file. Can also be run on a Q2 shell. */
static int self_check(const char *assets){
    double start=now(),load_time=0,frame_time=0,camera_time=0;
    unsigned holes=0,frames=0,paths=0;
    Q2UI u={0};
    menu_init(&menu);
    menu_draw(&menu,&menu_strings,&art,land);
    for(u.course=0;u.course<3;u.course++){
        for(u.hole=0;u.hole<COURSE_HOLES;u.hole++){
            double t=now();
            if(setup(assets,&u))return 1;
            load_time+=now()-t;holes++;
            t=now();
            for(unsigned pose=0;pose<4;pose++){
                if(draw_game(&u,pose*9))return 1;
                frames++;
                golf_select(&golf);
            }
            frame_time+=now()-t;
            if(camera.count>1){
                t=now();
                for(unsigned step=0;step<=CAMERA_STEPS;step+=30){
                    if(camera_frame_timed(&camera,step,course_data[0],course_sizes[0],course_data[1],course_sizes[1],&course_assets,&world_scene,step*2,land))return 1;
                    paths++;
                }
                camera_time+=now()-t;
            }
        }
    }
    struct rusage usage={0};
    if(getrusage(RUSAGE_SELF,&usage))usage.ru_maxrss=0;
    printf("Integrated original asset check: %u holes, %u gameplay frames, %u camera frames\n",holes,frames,paths);
    printf("Elapsed %.3f s; mean setup %.2f ms; mean gameplay render %.2f ms; mean camera render %.2f ms; peak RSS %ld KiB\n",
        now()-start,1000*load_time/holes,1000*frame_time/frames,1000*camera_time/paths,usage.ru_maxrss);
    return holes==54&&frames==216&&paths==153?0:1;
}
/* Read-only system status; unknown values are never presented as real readings. */
static void status_read(char out[32]){
    time_t t=time(NULL);struct tm tm;char clock[8]="--:--";
    if(t!=(time_t)-1&&localtime_r(&t,&tm))strftime(clock,sizeof clock,"%H:%M",&tm);
    int level=-1;FILE *f=fopen("/sys/class/power_supply/battery/capacity","r");
    if(f){int n;if(fscanf(f,"%d",&n)==1&&n>=0&&n<=100)level=n;fclose(f);}
    if(level>=0)snprintf(out,32,"%s  BAT %d%%",clock,level);
    else snprintf(out,32,"%s  BAT --",clock);
}
static void status_draw(const char *s){
    /* Render into a temporary original-size canvas, then fit only its top row band. */
    static uint16_t panel[ORIGINAL_W*ORIGINAL_H];
    memset(panel,0,sizeof panel);original_text(&art,panel,4,0,s,0);
    for(unsigned y=0;y<19;y++)for(unsigned x=0;x<QW;x++)
        land[y*QW+x]=panel[(y*240/281)*ORIGINAL_W+x*ORIGINAL_W/QW];
}
/* The firmware advertises dim as a whole capability word. */
static int has_cap(const char *cap){
    FILE *f=fopen("/tmp/q2-addon.caps","r");if(!f)return 0;
    char word[64];int found=0;
    while(fscanf(f,"%63s",word)==1)if(!strcmp(word,cap)){found=1;break;}
    fclose(f);return found;
}
static int dim_request(unsigned on){
    if(!on)return unlink(DIM_PATH)==0||errno==ENOENT;
    int fd=open(DIM_PATH,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
    if(fd<0)return 0;
    if(close(fd)==0)return 1;
    unlink(DIM_PATH);return 0;
}
#define AUDIO_PATH "/tmp/q2-minigolf.audio"
/* Replace the request atomically: firmware must never observe partial text. */
static int sound_request(const char *request){
    char tmp[]=AUDIO_PATH ".app.XXXXXX";
    int fd=mkstemp(tmp);if(fd<0)return 0;
    size_t n=strlen(request);int ok=write(fd,request,n)==(ssize_t)n;
    if(close(fd))ok=0;
    if(ok&&rename(tmp,AUDIO_PATH)==0)return 1;
    unlink(tmp);return 0;
}
/* 0 pending/invalid, 1 granted. Never open ALSA on an unrecognized reply. */
static int sound_grant(char dev[32],char vol[8]){
    FILE *f=fopen(AUDIO_PATH,"r");if(!f)return 0;
    char line[64],extra[2];int count=0;
    vol[0]=0;
    if(fgets(line,sizeof line,f)&&strchr(line,'\n'))
        count=sscanf(line,"%31s %7s %1s",dev,vol,extra);
    fclose(f);
    if(count<1||count>2)return 0;
    if(strcmp(dev,"plughw:0,0")&&strcmp(dev,"plug:bluealsa")&&strcmp(dev,"usb"))return 0;
    return audio_gain(vol)>=0;
}
int main(int argc,char **argv){
    const char *assets=DEFAULT_ASSETS,*device=NULL,*volume=NULL;
    /* Q2 audio=1 cards receive the output device and volume as argv[1:2].
       Retain the earlier positional asset-directory option for host debugging. */
    int arg=1,self_test=argc>1&&!strcmp(argv[1],"--self-test");
    if(self_test)arg++;
    if(!self_test&&argc>1&&(!strcmp(argv[1],"plughw:0,0")||!strcmp(argv[1],"plug:bluealsa")||!strcmp(argv[1],"usb")||!strcmp(argv[1],"-")||!strcmp(argv[1],"null"))){device=argv[arg++];if(arg<argc&&strncmp(argv[arg],"--",2))volume=argv[arg++];}
    if(arg<argc&&!strcmp(argv[arg],"--assets")&&arg+1<argc){assets=argv[arg+1];arg+=2;}
    else if(arg<argc&&!device){assets=argv[arg++];}
    if(!self_test){
        int log=open(q2_app_path("launch.log"),O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644);
        if(log>=0){if(log!=STDERR_FILENO){dup2(log,STDERR_FILENO);close(log);}setvbuf(stderr,NULL,_IONBF,0);}
        fprintf(stderr,"Mini Golf startup argc=%d uid=%lu\n",argc,(unsigned long)getuid());
    }
    if(arg!=argc){fprintf(stderr,"Mini Golf: unexpected launch arguments\n");return 1;}
    if(!strcmp(assets,DEFAULT_ASSETS)&&access(q2_app_path("assets/jdmg"),R_OK)!=0&&access(LEGACY_ASSETS "/jdmg",R_OK)==0)assets=LEGACY_ASSETS;
    char save_path[768];
    int path_len=snprintf(save_path,sizeof save_path,"%s/../state.dat",assets);
    if(path_len<0||(size_t)path_len>=sizeof save_path)return 1;
    Q2UI u={0};int transition=0,rc=1,fb=-1,input=-1,bound=0,can_pan=0;uint32_t *mem=MAP_FAILED;struct fb_var_screeninfo v={0};struct fb_fix_screeninfo f={0};unsigned front=0,visible=0;
    fprintf(stderr,"Asset directory: %s\n",assets);
    if(self_test){if(!setup_art(assets))rc=self_check(assets);goto done;}
    menu_init(&menu);srand((unsigned)time(NULL));
    if(profile_load(&menu.profile,save_path)<0){
        fprintf(stderr,"Mini Golf: invalid saved state at %s\n",save_path);
        menu.notice=MENU_TEXT_COUNT;menu.parent=M_MAIN;menu.page=M_NOTICE;
    }
    if(menu.profile.round.valid)menu.course=menu.profile.round.course;
    fb=open("/dev/fb0",O_RDWR|O_CLOEXEC);if(fb<0||ioctl(fb,FBIOGET_VSCREENINFO,&v)||ioctl(fb,FBIOGET_FSCREENINFO,&f)){perror("framebuffer");goto done;}
    if(v.xres!=QH||v.yres!=QW||v.xoffset||v.bits_per_pixel!=32||v.red.offset!=16||v.red.length!=8||v.green.offset!=8||v.green.length!=8||v.blue.offset||v.blue.length!=8||f.line_length<QH*4||f.line_length%4){fprintf(stderr,"Unsupported Q2 framebuffer layout: %ux%u bpp=%u stride=%u offsets=%u,%u RGB=%u,%u,%u\n",v.xres,v.yres,v.bits_per_pixel,f.line_length,v.xoffset,v.yoffset,v.red.offset,v.green.offset,v.blue.offset);goto done;}
    unsigned rows=f.smem_len/f.line_length;if(rows>v.yres_virtual)rows=v.yres_virtual;front=visible=v.yoffset;if(rows<QW||front>rows-QW){fprintf(stderr,"Invalid framebuffer rows=%u front=%u\n",rows,front);goto done;}
    mem=mmap(NULL,f.smem_len,PROT_READ|PROT_WRITE,MAP_SHARED,fb,0);if(mem==MAP_FAILED){perror("framebuffer mmap");goto done;}
    can_pan=rows>=2*QW&&(front==0||front==QW);
    input=socket(AF_UNIX,SOCK_DGRAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);if(input<0){perror("input socket");goto done;}
    struct sockaddr_un addr={.sun_family=AF_UNIX,.sun_path=SOCKET_PATH};
    if(bind(input,(struct sockaddr*)&addr,sizeof addr)){perror("input socket (remove stale socket only if no instance is running)");goto done;}bound=1;
    struct sigaction sa={.sa_handler=halt};sigemptyset(&sa.sa_mask);sigaction(SIGTERM,&sa,NULL);sigaction(SIGINT,&sa,NULL);
    fprintf(stderr,"Framebuffer and input ready\n");
    if(setup_art(assets)){
        fprintf(stderr,"Missing or invalid original UI assets\n");
        q2_startup_error(land);
        q2_blit(land,mem+(size_t)visible*f.line_length/4,f.line_length/4);
        while(!stop){
            struct pollfd p={.fd=input,.events=POLLIN};
            int ready=poll(&p,1,250);
            if(ready<0&&errno!=EINTR)break;
            if(ready>0&&(p.revents&(POLLERR|POLLHUP|POLLNVAL)))break;
            if(ready>0&&(p.revents&POLLIN)){
                char msg[64];ssize_t n=recv(input,msg,sizeof msg-1,0);
                if(n>0){msg[n]=0;if(!strncmp(msg,"k u 170",7))break;}
            }
        }
        goto done;
    }
    fprintf(stderr,"Original UI assets ready\n");
    menu.dim_supported=(unsigned)has_cap("dim");
    menu.native_supported=(unsigned)(!device&&has_cap("audio2"));
    int waiting=0;
    if(menu.native_supported){
        waiting=sound_request("game\n");
        if(!waiting){menu.native_music=1;fprintf(stderr,"Mini Golf: audio request failed\n");}
    }else audio_start(assets,device,volume);
    menu.volume=(unsigned)audio_volume_percent();
    double last=now(),transition_time=0,status_next=0;char status[32]={0};int dirty=1;rc=0;fprintf(stderr,"Entering game loop\n");
    while(!stop){
        if(waiting){char dev[32],vol[8];if(sound_grant(dev,vol)){
            waiting=0;
            if(!audio_start(assets,dev,vol))fprintf(stderr,"Mini Golf: audio grant could not start\n");
            menu.volume=(unsigned)audio_volume_percent();dirty=1;
        }}
        unsigned track=menu.round_active?3+u.course:(menu.page==M_COURSE?menu.choice:menu.course);
        audio_control(track,menu.profile.music,menu.profile.fx);
        audio_play(golf.audio_events);golf.audio_events=0;
        int active=transition||menu.page==M_PLAY;
        int moving=transition||(menu.page==M_PLAY&&(golf.mode==ROLL||golf.mode==POWER));
        uint32_t tick=current_tick();
        /* Firmware removes the request when the screen sleeps; do not recreate it. */
        if(menu.dimmed&&access(DIM_PATH,F_OK)!=0&&errno==ENOENT){menu.dimmed=0;dirty=1;}
        if(menu.profile.status_display&&now()>=status_next){char fresh[32];status_read(fresh);status_next=now()+5;if(strcmp(fresh,status)){strcpy(status,fresh);dirty=1;}}
        if(dirty||moving||(active&&course_scene_changed(&course_assets,&placements,scene_tick,tick))){
            if(transition){unsigned step=(unsigned)fmin(CAMERA_STEPS,transition_time*30);
                if(camera_frame_timed(&camera,step,course_data[0],course_sizes[0],course_data[1],course_sizes[1],&course_assets,&world_scene,tick,land)){rc=1;break;}
            }else if(menu.page!=M_PLAY)menu_draw(&menu,&menu_strings,&art,land);
            else if(draw_game(&u,tick)){rc=1;break;}
            if(menu.profile.status_display)status_draw(status);
            if(can_pan){unsigned back=visible?0:QW;q2_blit(land,mem+(size_t)back*f.line_length/4,f.line_length/4);v.yoffset=back;if(ioctl(fb,FBIOPAN_DISPLAY,&v)==0)visible=back;else can_pan=0;}if(!can_pan)q2_blit(land,mem+(size_t)visible*f.line_length/4,f.line_length/4);dirty=0;}
        struct pollfd p={.fd=input,.events=POLLIN};int ready=poll(&p,1,moving?16:active?33:250);double t=now();if(active){double dt=t-last;if(dt>0.1)dt=0.1;if(dt<0)dt=0;if(transition){scene_clock+=dt;transition_time+=dt;if(transition_time>=(CAMERA_STEPS+1)/30.0){transition=0;if(setup_session(assets,&u)){rc=1;break;}}}
            else golf_tick_clock(&golf,dt,&scene_clock);
            if(moving)dirty=1;}last=t;
        if(ready<0){if(errno==EINTR)continue;rc=1;break;}if(p.revents&(POLLERR|POLLHUP|POLLNVAL)){rc=1;break;}
        if(p.revents&POLLIN){for(int i=0;i<64;i++){char msg[64];ssize_t n=recv(input,msg,sizeof msg-1,MSG_TRUNC);if(n<0){if(errno==EAGAIN||errno==EWOULDBLOCK)break;if(errno==EINTR)continue;rc=1;stop=1;break;}if(n<=0||n>=(ssize_t)sizeof msg)continue;msg[n]=0;if(!strncmp(msg,"v ",2)){audio_volume(msg);menu.volume=(unsigned)audio_volume_percent();dirty=1;continue;}if(transition){if(!strcmp(msg,"k u 218")||!strcmp(msg,"k u 170")){transition=0;if(setup_session(assets,&u)){rc=1;stop=1;break;}dirty=1;}continue;}
                unsigned old_course=u.course,old_hole=u.hole;int finished=menu.page==M_PLAY&&golf.mode==FINISHED;
                unsigned old_volume=menu.volume,old_dim=menu.dimmed,old_native=menu.native_music;Action a=menu_game_input(&menu,&u,&golf,msg,par);
                if(menu.native_music!=old_native){
                    if(menu.native_music){audio_stop();waiting=0;if(!sound_request("music\n")){menu.native_music=old_native;waiting=sound_request("game\n");}}
                    else if(!(waiting=sound_request("game\n")))menu.native_music=old_native;
                }
                if(menu.volume!=old_volume)audio_set_volume_percent((int)menu.volume);
                if(menu.dimmed!=old_dim&&!dim_request(menu.dimmed)){menu.dimmed=old_dim;fprintf(stderr,"Mini Golf: dim request failed\n");}
                if(a==ACT_SAVE_HOME||a==ACT_SAVE_EXIT){
                    int ok=profile_save(&menu.profile,save_path)==0;
                    menu_save_result(&menu,ok,a==ACT_SAVE_EXIT);
                    if(ok&&a==ACT_SAVE_EXIT){stop=1;break;}
                    dirty=1;continue;
                }
                if(a==ACT_EXIT){stop=1;break;}
                if(a==ACT_LOAD){
                    if(finished&&u.course==old_course&&u.hole==old_hole+1&&camera.count==CAMERA_STEPS+1){transition=1;transition_time=0;last=now();}
                    else if(setup_session(assets,&u)){rc=1;stop=1;break;}
                }
                if(menu.dirty&&a!=ACT_NONE){
                    if(profile_save(&menu.profile,save_path)==0)menu.dirty=0;
                    else fprintf(stderr,"Mini Golf: checkpoint write failed\n");
                }
                if(a!=ACT_NONE)dirty=1;}}
    }
 done:
    if(!self_test&&!rc&&(menu.dirty||(menu.round_active&&menu.profile.round.valid))){
        int ok=1;
        if(menu.round_active&&menu.profile.round.valid&&!transition)
            ok=round_capture(&menu.profile.round,&golf)==0;
        if(!ok||profile_save(&menu.profile,save_path)){
            fprintf(stderr,"Mini Golf: unable to save game on exit\n");rc=1;
        }
    }
    audio_stop();if(bound&&menu.native_supported)sound_request("music\n");free(text_data);release_course();for(unsigned i=0;i<4;i++)free(art_data[i]);if(mem!=MAP_FAILED){if(visible!=front){v.yoffset=front;ioctl(fb,FBIOPAN_DISPLAY,&v);}munmap(mem,f.smem_len);}if(input>=0)close(input);if(bound){if(menu.dimmed)dim_request(0);unlink(SOCKET_PATH);}if(fb>=0)close(fb);fprintf(stderr,"Mini Golf exit rc=%d\n",rc);return rc;
}
