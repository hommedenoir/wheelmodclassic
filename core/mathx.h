/* Small maths helpers without a C library (x87 instructions). Work in 32- and 64-bit builds. */
#ifndef WM_MATHX_H
#define WM_MATHX_H
static float fabsf_(float x){ return x<0?-x:x; }
static float minf(float a,float b){ return a<b?a:b; }
static float maxf(float a,float b){ return a>b?a:b; }
static float clampf(float x,float a,float b){ return x<a?a:(x>b?b:x); }
static float signf(float x){ return x<0?-1.0f:(x>0?1.0f:0.0f); }
static float sqrtf_(float x){ float r; if(x<=0) return 0; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }
static float sinf_(float x){ float r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static float atan2f_(float y,float x){ float r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
#define WM_PI 3.14159265f
#endif
