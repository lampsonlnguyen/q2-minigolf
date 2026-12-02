#include "../src/curve.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    CurvePoint a={0,0},b={20,0},p[256];
    assert(curve_signed_byte(0xff,0)==-1);
    assert(curve_signed_byte(0x8000,8)==-128);
    assert(curve_flatten(a,b,0,1,.25,p,256)==2);
    size_t n=curve_flatten(a,b,0x14f6140a,1,.25,p,256);
    assert(n>2&&p[0].x==0&&p[n-1].x==20&&p[n-1].y==0);
    assert(curve_flatten(a,b,0x14f6140a,1,.25,p,2)==0);
    assert(curve_flatten(a,b,0,1,0,p,256)==0);
    assert(curve_flatten(a,b,0,NAN,.25,p,256)==0);
    n=curve_flatten(a,b,0x00000064,1,.25,p,256);
    assert(n>2);int overshoot=0;for(size_t i=0;i<n;i++)if(p[i].x>20)overshoot=1;
    assert(overshoot);
    puts("curve tests passed");return 0;
}
