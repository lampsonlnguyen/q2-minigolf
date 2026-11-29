#include "original.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static uint8_t *read_asset(const char *root,const char *name,size_t *n){char path[1024];int k=snprintf(path,sizeof path,"%s/%s",root,name);if(k<0||(size_t)k>=sizeof path)return NULL;FILE *f=fopen(path,"rb");if(!f)return NULL;if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long len=ftell(f);if(len<=0||len>16*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}uint8_t *d=malloc((size_t)len);if(!d||fread(d,1,(size_t)len,f)!=(size_t)len){free(d);fclose(f);return NULL;}fclose(f);*n=(size_t)len;return d;}
static uint16_t bg[ORIGINAL_W*ORIGINAL_H],land[QW*QH];
static CourseHole hole;
static int ppm(const char *p){FILE *f=fopen(p,"wb");if(!f)return -1;fprintf(f,"P6\n%d %d\n255\n",QW,QH);for(unsigned i=0;i<QW*QH;i++){unsigned c=land[i];unsigned char r[3]={(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};if(fwrite(r,1,3,f)!=3){fclose(f);return -1;}}return fclose(f);}
int main(int argc,char **argv){if(argc!=2&&argc!=3){fprintf(stderr,"usage: %s ASSETS [OUTPUT_PREFIX]\n",argv[0]);return 2;}
 const char *names[]={"jdmg","jdmg0","jdmgsheets","jdmgsheets0","jdmg.en"};uint8_t *data[5]={0};size_t n[5]={0};OriginalArt a;int rc=1;unsigned count=0;
 for(unsigned i=0;i<5;i++)if(!(data[i]=read_asset(argv[1],names[i],&n[i])))goto end;
 if(original_art(&a,data[0],n[0],data[1],n[1],data[2],n[2],data[3],n[3])||original_font(&a,data[4],n[4]))goto end;
 for(unsigned i=0;i<34;i++)count+=a.sprites[i].valid;
 printf("Decoded %u shared sprite records, 4 shared atlases and Latin bitmap font\n",count);
 if(count!=26)goto end;
 for(unsigned c=0;c<3;c++){
  char name[16];size_t dn=0,in=0,tn=0;snprintf(name,sizeof name,"c%02u",c);uint8_t *d=read_asset(argv[1],name,&dn);snprintf(name,sizeof name,"c%02u0",c);uint8_t *ix=read_asset(argv[1],name,&in);snprintf(name,sizeof name,"c%02u.en",c);uint8_t *t=read_asset(argv[1],name,&tn);int bad=!d||!ix||!t;
  if(!bad)for(unsigned h=0;h<18;h++){Golf g;Q2UI u={.course=c,.hole=h};unsigned par=original_par(t,tn,h);if(!par||course_hole(d,dn,ix,in,h,&hole)||golf_init_hole(&g,&hole)||original_background(&hole,d,dn,ix,in,bg)){bad=1;break;}for(int mode=0;mode<4;mode++){g.mode=(GolfMode)mode;g.power=.6;original_frame(&a,&u,&g,par,bg,land);if(land[0]!=0||land[QW*QH-1]!=0){bad=1;break;}if(argc==3&&!c&&!h){char p[1024];snprintf(p,sizeof p,"%s-%d.ppm",argv[2],mode);if(ppm(p))bad=1;}}if(bad)break;}
  free(d);free(ix);free(t);if(bad)goto end;
  original_title(&a,c,land);if(argc==3){char p[1024];snprintf(p,sizeof p,"%s-title-%u.ppm",argv[2],c);if(ppm(p))goto end;}
  printf("Course %u: 18 holes x 4 gameplay states, title rendered\n",c+1);
 }
 { OriginalArt bad; if(!original_art(&bad,data[0],n[0],data[1],n[1],data[2],n[2]-1,data[3],n[3])||!original_font(&a,data[4],181)||original_par((const uint8_t*)"1) broken",9,0))goto end; }
 puts("Original art, 216 game states, 3 titles, and malformed input checks passed");rc=0;
 end:for(unsigned i=0;i<5;i++)free(data[i]);return rc;
}
