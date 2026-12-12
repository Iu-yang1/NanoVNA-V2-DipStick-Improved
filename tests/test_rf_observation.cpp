#include "../rf_observation.hpp"
#include <cassert>
int main(){
 complexf gain[]={1.f,{.51f,.04f},{.24f,-.03f},{.12f,.012f}};
 complexf ref(.9f,.3f),s11(.2f,.4f),s21(.1f,-.05f);
 for(int a=0;a<4;a++)for(int b=0;b<4;b++){
  assert(abs(rfNormalize(s11*ref/gain[a],ref/gain[b],gain,a,b)-s11)<1e-6f);
  assert(abs(rfNormalize(s21*ref/gain[a],ref/gain[b],gain,a,b)-s21)<1e-6f);
 }
 RfOrderedSweep s;assert(!s.accept(2,4,true));assert(s.accept(0,4,true));assert(!s.accept(2,4,true));
 assert(!s.accept(3,4,true));for(int i=0;i<4;i++)assert(s.accept(i,4,true));assert(s.next==4);
 assert(s.accept(0,4,true));assert(!s.accept(1,4,false));assert(!s.accept(2,4,true));
 assert(!rfNonzero(complexf(0,0)));assert(!rfFinite(complexf(NAN,0)));
}
