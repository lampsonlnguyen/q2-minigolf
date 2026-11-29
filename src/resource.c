#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t le32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned char *readfile(const char *path,size_t *n){FILE *f=fopen(path,"rb"); if(!f)return NULL; if(fseek(f,0,SEEK_END)){fclose(f);return NULL;} long s=ftell(f); if(s<0||s>64*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;} unsigned char *p=malloc((size_t)s+1); if(!p||fread(p,1,(size_t)s,f)!=(size_t)s){free(p);fclose(f);return NULL;} fclose(f);*n=(size_t)s;return p;}
/* Decode type 0x20, tightly packed indexed images only. Palette is RGB plus an unverified fourth byte. */
int main(int argc,char **argv){if(argc!=5){fprintf(stderr,"usage: %s DATA INDEX RECORD OUTPUT.ppm\n",argv[0]);return 2;} char *end; unsigned long i=strtoul(argv[3],&end,10); if(!*argv[3]||*end||i>100000)return 2; size_t dn=0,in=0; unsigned char *d=readfile(argv[1],&dn),*ix=readfile(argv[2],&in); int rc=1; if(!d||!ix||in<12||i>=(in-12)/16)goto done; const unsigned char *r=ix+12+16*i; uint32_t tag=le32(r),off=tag&0xffffff,s=le32(r+4),wh=le32(r+12),w=wh&65535,h=wh>>16; if(tag>>24!=0x20||!w||!h||w>4096||h>4096||s!=1024+w*h||off>dn||s>dn-off)goto done; const unsigned char *p=d+off; FILE *f=fopen(argv[4],"wb");if(!f)goto done; if(fprintf(f,"P6\n%u %u\n255\n",w,h)<0){fclose(f);goto done;} for(uint32_t j=0;j<w*h;j++)if(fwrite(p+4*p[1024+j],1,3,f)!=3){fclose(f);goto done;} rc=fclose(f)!=0; done:free(d);free(ix);if(rc)fprintf(stderr,"invalid or unsupported resource\n");return rc;}
