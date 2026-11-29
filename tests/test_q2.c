#include "q2_ui.h"
#include <assert.h>
#include <stdio.h>
static uint16_t portrait[FRAME_W*FRAME_H],land[QW*QH];
static uint32_t pixels[QW*324];
int main(void){Q2UI u={0};Golf g;golf_init(&g,0,0);assert(q2_input(&u,&g,"k d 218")==ACT_NONE);assert(q2_input(&u,&g,"k u 218")==ACT_REDRAW&&g.mode==AIM);assert(q2_input(&u,&g,"w -6")==ACT_NONE);assert(q2_input(&u,&g,"w -7")==ACT_REDRAW&&g.angle>0);assert(q2_input(&u,&g,"w -999999999999999999999")==ACT_NONE);assert(q2_input(&u,&g,"k u 170")==ACT_REDRAW&&g.mode==PLACE&&!u.menu);assert(q2_input(&u,&g,"k u 170")==ACT_REDRAW&&u.menu);assert(q2_input(&u,&g,"w 13")==ACT_REDRAW&&u.choice==4);assert(q2_input(&u,&g,"k u 218")==ACT_EXIT);u=(Q2UI){.course=2,.hole=17};g.mode=FINISHED;assert(q2_input(&u,&g,"k u 218")==ACT_LOAD&&u.course==0&&u.hole==0);portrait[VIEW_Y*FRAME_W]=0xf800;portrait[(VIEW_Y+319)*FRAME_W+319]=0x001f;q2_compose(&u,&g,portrait,land);q2_blit(land,pixels,324);assert(pixels[319]==0xffff0000u);assert(pixels[319*324]==0xff0000ffu);assert(pixels[320]==0);puts("Q2 input, menu, progression, landscape mapping and stride passed");}
