#ifndef GOLF_RENDER_H
#define GOLF_RENDER_H
#include "game.h"
#define FRAME_W 320
#define FRAME_H 375
#define VIEW_Y 25
#define VIEW_SIZE 320
/* Cache the rotated background once per hole; no full course bitmap needed. */
int golf_background(const CourseHole *h,const uint8_t *data,size_t dn,const uint8_t *index,size_t in,uint16_t *frame);
void golf_frame(const Golf *g,const uint16_t *background,uint16_t *frame);
#endif
