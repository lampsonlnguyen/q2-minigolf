#ifndef GOLF_CURVE_H
#define GOLF_CURVE_H
#include <stdint.h>
#include <stddef.h>
#include <math.h>
typedef struct { double x,y; } CurvePoint;
static inline CurvePoint curve_mid(CurvePoint a,CurvePoint b){
    return (CurvePoint){(a.x+b.x)*.5,(a.y+b.y)*.5};
}
static inline int curve_signed_byte(uint32_t word,unsigned shift){
    unsigned b=(word>>shift)&255u;
    return b<128?(int)b:(int)b-256;
}
static inline double curve_distance(CurvePoint p,CurvePoint a,CurvePoint b){
    double x=b.x-a.x,y=b.y-a.y,d=x*x+y*y;
    double t=d>0?((p.x-a.x)*x+(p.y-a.y)*y)/d:0;
    t=fmax(0,fmin(1,t));
    return hypot(p.x-a.x-t*x,p.y-a.y-t*y);
}
/* Experimental geometry only. Caller owns output; failure invalidates it.
 * Finite-segment flatness handles control points beyond the chord endpoints. */
static inline int curve_split(CurvePoint a,CurvePoint b,CurvePoint c,CurvePoint d,
    double tolerance,unsigned depth,CurvePoint *out,size_t cap,size_t *n){
    if(curve_distance(b,a,d)<=tolerance&&curve_distance(c,a,d)<=tolerance){
        if(*n>=cap)return -1;
        out[(*n)++]=d;return 0;
    }
    if(!depth)return -1;
    CurvePoint ab=curve_mid(a,b),bc=curve_mid(b,c),cd=curve_mid(c,d);
    CurvePoint l=curve_mid(ab,bc),r=curve_mid(bc,cd),m=curve_mid(l,r);
    if(curve_split(a,ab,l,m,tolerance,depth-1,out,cap,n))return -1;
    return curve_split(m,r,cd,d,tolerance,depth-1,out,cap,n);
}
static inline size_t curve_flatten(CurvePoint a,CurvePoint d,uint32_t property,
    double scale,double tolerance,CurvePoint *out,size_t cap){
    if(!out||cap<2||!isfinite(scale)||scale<0||scale>16||
       !isfinite(tolerance)||tolerance<=0||!isfinite(a.x)||!isfinite(a.y)||
       !isfinite(d.x)||!isfinite(d.y))return 0;
    CurvePoint b={a.x+scale*curve_signed_byte(property,0),a.y+scale*curve_signed_byte(property,8)};
    CurvePoint c={d.x+scale*curve_signed_byte(property,16),d.y+scale*curve_signed_byte(property,24)};
    size_t n=1;out[0]=a;
    return curve_split(a,b,c,d,tolerance,12,out,cap,&n)?0:n;
}
#endif
