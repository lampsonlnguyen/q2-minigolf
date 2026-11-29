#include "course.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *load(const char *p,size_t *n){FILE *f=fopen(p,"rb");if(!f)return NULL;if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long s=ftell(f);if(s<=0||s>64*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}uint8_t *b=malloc((size_t)s);if(!b||fread(b,1,(size_t)s,f)!=(size_t)s){free(b);fclose(f);return NULL;}fclose(f);*n=(size_t)s;return b;}
int main(int argc,char **argv){
    if(argc!=4&&argc!=5){fprintf(stderr,"usage: %s DATA INDEX --check | --map OUTPUT.ppm | --geometry OUTPUT.json\n",argv[0]);return 2;}
    size_t dn=0,in=0;uint8_t *d=load(argv[1],&dn),*ix=load(argv[2],&in);CourseHole *h=malloc(sizeof(*h));int rc=1;FILE *f=NULL;
    if(!d||!ix||!h)goto done;
    int check=!strcmp(argv[3],"--check"),map=!strcmp(argv[3],"--map"),geom=!strcmp(argv[3],"--geometry");
    if((check&&argc!=4)||((map||geom)&&argc!=5)||(!check&&!map&&!geom))goto done;
    if(map||geom){f=fopen(argv[4],"wb");if(!f)goto done;}
    uint16_t row[COURSE_W];if(map)fprintf(f,"P6\n%u %u\n255\n",COURSE_W,COURSE_H);
    for(unsigned y=0;y<COURSE_H;y++){if(course_row(d,dn,ix,in,y,row))goto done;if(map){for(unsigned x=0;x<COURSE_W;x++){unsigned v=row[x];uint8_t rgb[3]={(uint8_t)((v>>11)*255/31),(uint8_t)(((v>>5)&63)*255/63),(uint8_t)((v&31)*255/31)};if(fwrite(rgb,1,3,f)!=3)goto done;}}}
    if(geom)fputs("[\n",f);
    for(unsigned i=0;i<COURSE_HOLES;i++){
        if(course_hole(d,dn,ix,in,i,h))goto done;
        if(check)printf("hole %u: %zu vertices, %zu + %zu edges\n",i+1,h->vertex_count,h->edge_count[0],h->edge_count[1]);
        if(geom){fprintf(f,"%s{\"hole\":%u,\"header_hex\":\"",i?",\n":"",i+1);for(unsigned j=0;j<104;j++)fprintf(f,"%02x",h->header[j]);fputs("\",\"vertices\":[",f);
            for(size_t j=0;j<h->vertex_count;j++)fprintf(f,"%s[%d,%d]",j?",":"",h->vertices[j].x,h->vertices[j].y);
            fputs("],\"edge_groups\":[",f);for(unsigned k=0;k<2;k++){if(k)fputc(',',f);fputc('[',f);for(size_t j=0;j<h->edge_count[k];j++){CourseEdge e=h->edges[k][j];fprintf(f,"%s[%u,%u,%u,%u,%u]",j?",":"",e.a,e.b,e.property,e.material,e.flags);}fputc(']',f);}fprintf(f,"],\"tail_offset\":%zu}",h->tail_offset);
        }
    }if(geom)fputs("\n]\n",f);rc=0;
 done:if(f&&fclose(f))rc=1;free(h);free(d);free(ix);if(rc)fprintf(stderr,"course decode failed\n");return rc;
}
