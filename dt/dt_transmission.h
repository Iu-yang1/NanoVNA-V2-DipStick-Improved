/* S21 analysis, shared by ARM UI and host numerical tests. GPL-3.0-or-later. */
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
enum { TX_DB, TX_PHASE, TX_LINEAR, TX_UNWRAP, TX_DELAY, TX_REAL, TX_IMAG, TX_FORMATS };
typedef struct { float peak, minimum, left, right, ripple; int index; uint8_t edges, valid; } tx_result_t;
static inline int tx_finite(float f) {
  uint32_t u; memcpy(&u,&f,4); return (u & 0x7f800000u) != 0x7f800000u;
}
static inline float tx_db(const float *z) {
  if(!tx_finite(z[0])||!tx_finite(z[1]))return NAN;
  float p=z[0]*z[0]+z[1]*z[1]; return p>0&&tx_finite(p)?10.0f*log10f(p):NAN;
}
static inline float tx_phase(const float *z) { return atan2f(z[1],z[0]); }
static inline float tx_diff(const float *a,const float *b) {
  return atan2f(a[0]*b[1]-a[1]*b[0],a[0]*b[0]+a[1]*b[1]);
}
static inline float tx_unwrap(const float (*z)[2],int k) {
  float p=tx_phase(z[0]); for(int i=1;i<=k;i++) p+=tx_diff(z[i-1],z[i]); return p;
}
static inline float tx_value(const float (*z)[2],int n,int k,int fmt,int aperture,float df) {
  const float *v=z[k];
  if(!tx_finite(v[0])||!tx_finite(v[1]))return NAN;
  switch(fmt) {
    case TX_PHASE: return tx_phase(v)*57.2957795f;
    case TX_LINEAR: return sqrtf(v[0]*v[0]+v[1]*v[1]);
    case TX_UNWRAP: return tx_unwrap(z,k)*57.2957795f;
    case TX_DELAY: {
      int a=k-aperture,b=k+aperture;
      if(a<0)a=0;
      if(b>=n)b=n-1;
      if(b<=a || df<=0) return NAN;
      float p=0;
      for(int i=a;i<b;i++) {
        if(z[i][0]*z[i][0]+z[i][1]*z[i][1]<1e-20f || z[i+1][0]*z[i+1][0]+z[i+1][1]*z[i+1][1]<1e-20f) return NAN;
        p+=tx_diff(z[i],z[i+1]);
      }
      return -p*159154943.092f/((b-a)*df); // ns
    }
    case TX_REAL: return v[0];
    case TX_IMAG: return v[1];
    default: return tx_db(v);
  }
}
// Threshold relative to selected local peak; indices are fractional for
// interpolated crossing frequencies. Missing edges are never extrapolated.
static inline tx_result_t tx_analyze(const float (*z)[2],int n,int peak,float drop) {
  tx_result_t r={.peak=-300,.minimum=300,.left=0,.right=0,.ripple=0,.index=0,.edges=0};
  if(n<2)return r;
  for(int i=0;i<n;i++) {float d=tx_db(z[i]);if(!tx_finite(d))continue;if(!r.valid||d>r.peak){r.peak=d;r.index=i;}if(!r.valid||d<r.minimum)r.minimum=d;r.valid=1;}
  if(!r.valid){r.peak=r.minimum=NAN;return r;}
  if(peak>=0 && peak<n && tx_finite(tx_db(z[peak]))){r.index=peak;r.peak=tx_db(z[peak]);}
  float target=r.peak-drop;
  for(int i=r.index;i>0;i--){float a=tx_db(z[i-1]),b=tx_db(z[i]);if(tx_finite(a)&&tx_finite(b)&&a<=target && b>target){r.left=i-1+(target-a)/(b-a);r.edges|=1;break;}}
  for(int i=r.index;i<n-1;i++){float a=tx_db(z[i]),b=tx_db(z[i+1]);if(tx_finite(a)&&tx_finite(b)&&b<=target && a>target){r.right=i+(target-a)/(b-a);r.edges|=2;break;}}
  if(r.edges==3){float hi=-300,lo=300;for(int i=(int)ceilf(r.left);i<=r.right;i++){float d=tx_db(z[i]);if(!tx_finite(d))continue;if(d>hi)hi=d;if(d<lo)lo=d;}r.ripple=hi-lo;}
  return r;
}

// Same leakage model as main2.cpp. Reject a singular SOL pair or a
// non-finite/zero corrected THRU denominator; weak but valid THRU is not
// rejected based on an arbitrary fixed insertion-loss threshold.
static inline int tx_thru_usable(const float *o,const float *s,const float *yo,const float *ys,const float *r,const float *t) {
  float x=s[0]-o[0],y=s[1]-o[1],p=x*x+y*y;
  if(!tx_finite(p)||p<=1e-20f)return 0;
  float a=ys[0]-yo[0],b=ys[1]-yo[1];
  float lr=(a*x+b*y)/p,li=(b*x-a*y)/p;
  x=r[0]-o[0];y=r[1]-o[1];
  float re=t[0]-yo[0]-(lr*x-li*y),im=t[1]-yo[1]-(lr*y+li*x);
  p=re*re+im*im;
  return tx_finite(p)&&p>1e-20f;
}
