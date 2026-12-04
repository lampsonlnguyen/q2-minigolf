#include "game.h"
#include <math.h>
#include "curve.h"
/* Opt-in until original scale and region geometry are validated. */
#ifndef GOLF_EXPERIMENTAL_CURVES
#define GOLF_EXPERIMENTAL_CURVES 0
#endif

/* These values remain tuning defaults, not recovered iPod constants. */
#define BALL_RADIUS 2.0
#define CUP_RADIUS 4.0
#define CUP_SPEED 90.0
#define REBOUND 0.78
#define DRAG 1.6
#define EPS 1e-6

void golf_init(Golf *g,double x,double y){*g=(Golf){.mode=PLACE,.x=x,.y=y};}
int golf_init_hole(Golf *g,const CourseHole *h){if(!g||!h||!h->has_playfield)return -1;golf_init(g,h->tee_x,h->tee_y);g->hole=h;g->angle=-1.5707963267948966;return 0;}
void golf_wheel(Golf *g,int steps){if(g->mode==AIM)g->angle=remainder(g->angle+steps*0.05235987756,6.28318530718);else if(g->mode==PLACE&&g->hole)g->x=fmax(g->hole->tee_min_x,fmin(g->hole->tee_max_x,g->x+steps));}
void golf_select(Golf *g){switch(g->mode){case PLACE:g->mode=AIM;break;case AIM:g->mode=POWER;g->phase=g->power=0;break;case POWER:g->audio_events|=GOLF_PUTT;g->strokes++;g->shot_x=g->x;g->shot_y=g->y;g->roll_time=0;g->fast=0;g->vx=cos(g->angle)*g->power*360;g->vy=sin(g->angle)*g->power*360;g->mode=ROLL;break;case ROLL:g->fast=1;break;case PAUSED:g->mode=g->previous;break;default:break;}}
void golf_menu(Golf *g){switch(g->mode){case POWER:g->mode=AIM;break;case AIM:if(!g->strokes)g->mode=PLACE;else{g->previous=AIM;g->mode=PAUSED;}break;case PAUSED:g->mode=g->previous;break;case FINISHED:break;default:g->previous=g->mode;g->mode=PAUSED;break;}}

typedef struct {double t,nx,ny,ux,uy;} Hit;
static void candidate(Hit *hit,double t,double nx,double ny,double dx,double dy){
    if(t>=-EPS&&t<=1&&t<hit->t&&dx*nx+dy*ny< -EPS)
        *hit=(Hit){fmax(0,t),nx,ny,0,0};
}
/* Sweep a circle against the segment body and its two round endpoints. */
static void wall_hit(Hit *hit,double x,double y,double dx,double dy,CurvePoint a,CurvePoint b){
    double sx=b.x-a.x,sy=b.y-a.y,len=hypot(sx,sy);
    if(len>EPS){
        sx/=len;sy/=len;double nx=-sy,ny=sx;
        double dist=(x-a.x)*nx+(y-a.y)*ny,dv=dx*nx+dy*ny;
        if(fabs(dv)>EPS)for(int side=-1;side<=1;side+=2){
            double t=(side*BALL_RADIUS-dist)/dv;
            double along=(x+dx*t-a.x)*sx+(y+dy*t-a.y)*sy;
            if(along>=0&&along<=len)candidate(hit,t,side*nx,side*ny,dx,dy);
        }
    }
    double aa=dx*dx+dy*dy;if(aa<EPS*EPS)return;
    CurvePoint ends[]={a,b};
    for(unsigned i=0;i<2;i++){
        double px=x-ends[i].x,py=y-ends[i].y,bb=px*dx+py*dy;
        double cc=px*px+py*py-BALL_RADIUS*BALL_RADIUS,disc=bb*bb-aa*cc;
        if(disc<0)continue;
        double t=(-bb-sqrt(disc))/aa,nx=(px+t*dx)/BALL_RADIUS,ny=(py+t*dy)/BALL_RADIUS;
        candidate(hit,t,nx,ny,dx,dy);
    }
}
/* Translation-only sweep in the barrier's reference frame. */
static void moving_wall_hit(Hit *hit,double x,double y,double dx,double dy,
    CurvePoint a,CurvePoint b,double ux,double uy,double dt){
    Hit local={hit->t,0,0,0,0};
    wall_hit(&local,x,y,dx-ux*dt,dy-uy*dt,a,b);
    if(local.t<hit->t){local.ux=ux;local.uy=uy;*hit=local;}
}
/* Shared provider collision path for rolling and resting balls. */
static void barrier_hit(Hit *hit,double x,double y,double dx,double dy,
    const GolfBarrier *b,double dt){
    if(!isfinite(b->omega))return;
    double sx=b->bx-b->ax,sy=b->by-b->ay;
    double len2=sx*sx+sy*sy;
    double u=len2>EPS?fmax(0,fmin(1,((x-b->ax)*sx+(y-b->ay)*sy)/len2)):.5;
    /* Local tangent velocity at the nearest point, frozen over the
       bounded 5 ms physics interval. This is a first-order sweep. */
    double ux=b->vx-b->omega*(u-.5)*sy;
    double uy=b->vy+b->omega*(u-.5)*sx;
    if(!isfinite(ux)||!isfinite(uy))return;
    moving_wall_hit(hit,x,y,dx,dy,(CurvePoint){b->ax,b->ay},
        (CurvePoint){b->bx,b->by},ux,uy,dt);
}
static int cup_cross(Golf *g,double dx,double dy){
    if(!g->hole||hypot(g->vx,g->vy)>=CUP_SPEED)return 0;
    double px=g->hole->cup.x-g->x,py=g->hole->cup.y-g->y,dd=dx*dx+dy*dy;
    double t=dd>0?fmax(0,fmin(1,(px*dx+py*dy)/dd)):0;
    if(hypot(px-t*dx,py-t*dy)>=CUP_RADIUS)return 0;
    g->x=g->hole->cup.x;g->y=g->hole->cup.y;g->sunk=1;g->audio_events|=GOLF_CUP;g->mode=FINISHED;return 1;
}
static void finish_shot(Golf *g,int reset){
    if(reset){g->audio_events|=GOLF_HAZARD;g->x=g->shot_x;g->y=g->shot_y;}
    g->mode=g->strokes>=10?FINISHED:AIM;
}
static void advance(Golf *g,double dt,double time){
    /* Bound collision iterations, but consume the remaining time after a hit.
       Group 1 is not used: its reflected/offset pairs are not proven walls. */
    for(unsigned iter=0;iter<4&&dt>EPS;iter++){
        double dx=g->vx*dt,dy=g->vy*dt;Hit hit={2,0,0,0,0};
        int before=g->hole?course_surface(g->hole,g->x,g->y):-1;
        if(g->hole)for(size_t i=0;i<g->hole->edge_count[0];i++){
            CourseEdge e=g->hole->edges[0][i];if(!course_wall(&e))continue;
            CoursePoint va=g->hole->vertices[e.a],vb=g->hole->vertices[e.b];
            CurvePoint a={va.x,va.y},b={vb.x,vb.y};
            if(GOLF_EXPERIMENTAL_CURVES&&e.property){
                CurvePoint points[128];
                size_t n=curve_flatten(a,b,e.property,1.0,.25,points,128);
                if(n>=2){
                    for(size_t j=1;j<n;j++)
                        wall_hit(&hit,g->x,g->y,dx,dy,points[j-1],points[j]);
                    continue;
                }
            }
            moving_wall_hit(&hit,g->x,g->y,dx,dy,a,b,0,0,dt);
        }
        if(g->barriers)for(unsigned i=0;i<g->barrier_count&&i<256;i++){
            GolfBarrier b={0};
            if(g->barriers(g->barrier_context,i,time,&b)!=1)continue;
            if(!isfinite(b.ax)||!isfinite(b.ay)||!isfinite(b.bx)||!isfinite(b.by)||
               !isfinite(b.vx)||!isfinite(b.vy))continue;
            barrier_hit(&hit,g->x,g->y,dx,dy,&b,dt);
        }
        double t=fmin(1,hit.t);
        /* Water is a directed region, not a reflecting wall. Sweep the
           center to avoid skipping narrow channels at high putt speed.
           A solid wall encountered first protects the ball. */
        double water=course_region_entry(g->hole,COURSE_WATER,g->x,g->y,dx,dy);
        /* Sweep confirmed exterior crossings as well, so a narrow gap
           cannot be skipped between two otherwise playable positions. */
        if(before>1)water=fmin(water,course_region_entry(g->hole,1,g->x,g->y,dx,dy));
        double tx=0,ty=0;int transport=0;
        double entry=course_transport_entry(g->hole,g->x,g->y,dx,dy,fmin(water,hit.t),&tx,&ty,&transport);
        if(transport&&entry<=t){
            if(entry>EPS&&cup_cross(g,dx*(entry-EPS),dy*(entry-EPS)))return;
            g->x=tx;g->y=ty;
            /* Provisional: tunnels release at rest, relative passages
               preserve momentum. Do not add a stroke or infer a sound. */
            if(transport==1){g->vx=g->vy=0;return;}
            /* Relative passages preserve both momentum and the unused
               substep. The outer iteration cap also bounds portal loops. */
            time+=dt*entry;dt*=1-entry;
            continue;
        }
        if(water<=t&&water<hit.t){
            /* Give water precedence on an exact tie with cup capture;
               a cup strictly before it remains valid. */
            if(water>EPS&&cup_cross(g,dx*(water-EPS),dy*(water-EPS)))return;
            finish_shot(g,1);return;
        }
        if(cup_cross(g,dx*t,dy*t))return;
        g->x+=dx*t;g->y+=dy*t;
        /* A confirmed transition from a non-exterior region to material 1
           returns the ball to its previous shot position. Unknown regions
           (including slope/object candidates) are deliberately not hazards. */
        if(g->hole&&before>1&&course_surface(g->hole,g->x,g->y)==1){finish_shot(g,1);return;}
        if(hit.t>1)return;
        g->audio_events|=GOLF_BOUNCE;
        double vx=g->vx-hit.ux,vy=g->vy-hit.uy;
        double dot=vx*hit.nx+vy*hit.ny;
        g->vx=hit.ux+(vx-2*dot*hit.nx)*REBOUND;
        g->vy=hit.uy+(vy-2*dot*hit.ny)*REBOUND;
        g->x+=hit.nx*EPS*8;g->y+=hit.ny*EPS*8;time+=dt*t;dt*=1-t;
    }
}
void golf_tick_clock(Golf *g,double dt,double *clock){
    if(!isfinite(dt)||dt<=0||dt>0.1||g->mode==PAUSED)return;
    /* After a putt, an approaching verified barrier can restart a resting
       ball without charging another stroke. Tee placement remains protected. */
    if(g->mode==AIM&&g->strokes&&g->barriers){
        double time=clock?*clock:g->roll_time;
        double elapsed=0;
        while(elapsed<dt-1e-9){
            double step=fmin(dt-elapsed,.005);
            Hit hit={2,0,0,0,0};
            for(unsigned i=0;i<g->barrier_count&&i<256;i++){
                GolfBarrier b={0};
                if(g->barriers(g->barrier_context,i,time+elapsed,&b)!=1)continue;
                if(!isfinite(b.ax)||!isfinite(b.ay)||!isfinite(b.bx)||!isfinite(b.by)||
                   !isfinite(b.vx)||!isfinite(b.vy))continue;
                barrier_hit(&hit,g->x,g->y,0,0,&b,step);
            }
            if(hit.t<=1){
                g->mode=ROLL;g->fast=0;g->roll_time=0;
                g->vx=g->vy=0;g->shot_x=g->x;g->shot_y=g->y;
                if(clock)*clock+=elapsed;
                dt-=elapsed;
                break;
            }
            elapsed+=step;
        }
    }
    if(g->mode!=ROLL&&clock)*clock+=dt;
    if(g->mode==POWER){g->phase=fmod(g->phase+dt,2);g->power=1-fabs(1-g->phase);return;}
    if(g->mode!=ROLL)return;
    double rate=g->fast?4:1;
    double remaining=dt*rate;
    while(remaining>1e-9&&g->mode==ROLL){double step=fmin(remaining,0.005);remaining-=step;g->roll_time+=step;if(clock)*clock+=step;
        double ax=0,ay=0;
        course_slope(course_surface(g->hole,g->x,g->y),&ax,&ay);
        g->vx+=ax*step;g->vy+=ay*step;
        advance(g,step,clock?*clock-step:g->roll_time-step);
        if(g->mode==ROLL){double drag=exp(-DRAG*step);g->vx*=drag;g->vy*=drag;double speed=hypot(g->vx,g->vy);
            if(g->hole&&(g->x<0||g->x>256||g->y<0||g->y>256))finish_shot(g,1);
            else if(g->roll_time>15)finish_shot(g,0);
            else if(speed<1&&!course_slope(course_surface(g->hole,g->x,g->y),&ax,&ay))finish_shot(g,0);
        }
        if(g->mode!=ROLL)g->vx=g->vy=0;
    }
    if(clock&&remaining>0)*clock+=remaining/rate;
}
void golf_tick(Golf *g,double dt){golf_tick_clock(g,dt,NULL);}
