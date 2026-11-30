#ifndef GOLF_ORIGINAL_H
#define GOLF_ORIGINAL_H
#include "q2_ui.h"
#define ORIGINAL_W 320
#define ORIGINAL_H 240
typedef struct { const uint8_t *data; unsigned w,h; } OriginalImage;
typedef struct { unsigned sheet,x,y,w,h,dx,dy,canvas_w,canvas_h; int valid; } OriginalSprite;
typedef struct { OriginalImage images[4],font; uint8_t widths[182]; OriginalSprite sprites[34]; } OriginalArt;
/* Storage is owned by the caller; keep both source blobs alive. */
int original_art(OriginalArt *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const uint8_t *sheet,size_t sn,const uint8_t *si,size_t sin);
int original_font(OriginalArt *a,const uint8_t *text,size_t n);
int original_image(const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned i,OriginalImage *out);
void original_sprite(const OriginalArt *a,unsigned id,uint16_t *frame,int x,int y);
int original_background(const CourseHole *h,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,uint16_t *bg);
void original_frame(const OriginalArt *a,const Q2UI *u,const Golf *g,unsigned par,const uint16_t *bg,uint16_t *land);
void original_fit(const uint16_t *frame,uint16_t *land);
unsigned original_direction(double angle);
void original_golfer_pose(const OriginalArt *a,uint16_t *frame,int x,int y,double angle,unsigned female,unsigned ghost);
void original_golfer(const OriginalArt *a,uint16_t *frame,int x,int y,double angle,unsigned female);
void original_text(const OriginalArt *a,uint16_t *f,int x,int y,const char *s,int large);
void original_title(const OriginalArt *a,unsigned course,uint16_t *land);
unsigned original_par(const uint8_t *p,size_t n,unsigned hole);
#endif
