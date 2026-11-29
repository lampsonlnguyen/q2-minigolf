#include "game.h"
#include <math.h>
void golf_init(Golf *g,double x,double y){*g=(Golf){.mode=PLACE,.x=x,.y=y};}
int golf_init_hole(Golf *g,const CourseHole *h){if(!g||!h||!h->has_playfield)return -1;golf_init(g,h->tee_x,h->tee_y);g->hole=h;g->angle=-1.5707963267948966;return 0;}
void golf_wheel(Golf *g,int steps){if(g->mode==AIM)g->angle=remainder(g->angle+steps*0.05235987756,6.28318530718);else if(g->mode==PLACE&&g->hole)g->x=fmax(g->hole->tee_min_x,fmin(g->hole->tee_max_x,g->x+steps));}
void golf_select(Golf *g){switch(g->mode){case PLACE:g->mode=AIM;break;case AIM:g->mode=POWER;g->phase=g->power=0;break;case POWER:g->strokes++;g->shot_x=g->x;g->shot_y=g->y;g->roll_time=0;g->fast=0;g->vx=cos(g->angle)*g->power*360;g->vy=sin(g->angle)*g->power*360;g->mode=ROLL;break;case ROLL:g->fast=1;break;case PAUSED:g->mode=g->previous;break;default:break;}}
void golf_menu(Golf *g){switch(g->mode){case POWER:g->mode=AIM;break;case AIM:if(!g->strokes)g->mode=PLACE;else{g->previous=AIM;g->mode=PAUSED;}break;case PAUSED:g->mode=g->previous;break;case FINISHED:break;default:g->previous=g->mode;g->mode=PAUSED;break;}}
static double cross(double ax,double ay,double bx,double by){return ax*by-ay*bx;}
/* Swept point/segment collisions. Radius, slopes and hazards are not yet modeled. */
static void advance(Golf *g,double dt){
    double dx=g->vx*dt,dy=g->vy*dt;
    if(g->hole){
        double best=2,nx=0,ny=0;
        for(size_t i=0;i<g->hole->edge_count[0];i++){
            CourseEdge e=g->hole->edges[0][i];if(!course_wall(&e))continue;
            CoursePoint a=g->hole->vertices[e.a],b=g->hole->vertices[e.b];double sx=b.x-a.x,sy=b.y-a.y;
            double den=cross(dx,dy,sx,sy);if(fabs(den)<1e-9)continue;
            double ax=a.x-g->x,ay=a.y-g->y,t=cross(ax,ay,sx,sy)/den,u=cross(ax,ay,dx,dy)/den;
            if(t>=0&&t<=1&&u>=0&&u<=1&&t<best){double len=hypot(sx,sy);best=t;nx=-sy/len;ny=sx/len;}
        }
        if(best<=1){double dot=g->vx*nx+g->vy*ny;g->x+=dx*fmax(0,best-0.001);g->y+=dy*fmax(0,best-0.001);g->vx=(g->vx-2*dot*nx)*0.78;g->vy=(g->vy-2*dot*ny)*0.78;return;}
    }
    g->x+=dx;g->y+=dy;
}
void golf_tick(Golf *g,double dt){
    if(!isfinite(dt)||dt<=0||dt>0.1)return;
    if(g->mode==POWER){g->phase=fmod(g->phase+dt,2);g->power=1-fabs(1-g->phase);return;}
    if(g->mode!=ROLL)return;
    double remaining=dt*(g->fast?4:1);
    while(remaining>1e-9&&g->mode==ROLL){double step=fmin(remaining,0.005);remaining-=step;g->roll_time+=step;advance(g,step);
        double drag=exp(-1.6*step);g->vx*=drag;g->vy*=drag;double speed=hypot(g->vx,g->vy);
        if(g->hole&&hypot(g->x-g->hole->cup.x,g->y-g->hole->cup.y)<4&&speed<90){g->x=g->hole->cup.x;g->y=g->hole->cup.y;g->sunk=1;g->mode=FINISHED;}
        else if(g->hole&&(g->x<0||g->x>256||g->y<0||g->y>256)){g->x=g->shot_x;g->y=g->shot_y;g->mode=g->strokes>=10?FINISHED:AIM;}
        else if(speed<1||g->roll_time>15)g->mode=g->strokes>=10?FINISHED:AIM;
        if(g->mode!=ROLL)g->vx=g->vy=0;
    }
}
