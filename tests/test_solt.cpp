#include "../calibration.hpp"
#include <cassert>
#include <cstdio>
static properties_t p;
static complexf d(.04f,-.02f), er(.82f,.15f), es(.24f,-.19f), leak(.018f,.006f), slope(.03f,-.015f);
static complexf tracking=std::polar(std::pow(10.f,-2.5f/20.f),.7f);
static complexf reflection(complexf g){return d+er*g/(1.f-es*g);}
static complexf transmission(complexf g,complexf t){return tracking*t/(1.f-es*g)+leak+slope*reflection(g);}
static void close(complexf a,complexf b){assert(std::abs(a-b)<2e-5f);}
int main(){
 const int i=0;
 const complexf gref(.08f,-.04f);
 p._cal_data[CAL_OPEN][i]=reflection(1.f);p._cal_data[CAL_SHORT][i]=reflection(-1.f);
 p._cal_data[CAL_LOAD][i]=reflection(0.f);
 p._cal_data[CAL_ISOLN_OPEN][i]=transmission(1.f,0.f);
 p._cal_data[CAL_ISOLN_SHORT][i]=transmission(-1.f,0.f);
 p._cal_data[CAL_THRU_REFL][i]=reflection(gref);
 p._cal_data[CAL_THRU][i]=transmission(gref,1.f);
 for(int enhanced=0;enhanced<2;enhanced++){
   p._cal_status=CALSTAT_APPLY|CALSTAT_THRU|CALSTAT_OPEN|CALSTAT_SHORT|CALSTAT_LOAD|(enhanced?CALSTAT_ENHANCED_RESPONSE:0);
   auto a=reflection(gref),b=transmission(gref,1.f);SOLT_correct(p,i,a,b);close(a,gref);close(b,1.f);
   for(int k=0;k<41;k++){
     auto g=std::polar(.65f,k*.151f),t=std::polar(.1f,k*.07f);
     a=reflection(g);b=transmission(g,t);SOLT_correct(p,i,a,b);close(a,g);
     close(b,enhanced?t:t*(1.f-es*gref)/(1.f-es*g));
   }
 }
 // SOL-only correction must remain valid even with invalid transmission.
 p._cal_status=CALSTAT_APPLY|CALSTAT_OPEN|CALSTAT_SHORT|CALSTAT_LOAD;
 p._cal_data[CAL_ISOLN_OPEN][i]=complexf(NAN,NAN);
 auto a=reflection(complexf(.35f,-.2f)),b=complexf(NAN,NAN);
 SOLT_correct(p,i,a,b);close(a,complexf(.35f,-.2f));
 for(auto g:{complexf(1,0),complexf(-1,0),complexf(0,0)}){
   a=reflection(g);b=0.f;SOLT_correct(p,i,a,b);close(a,g);
 }
 // Residual THRU reflection must survive calibration; toggling ER cannot
 // alter S11. Independently test deeply matched DUT and strong directivity.
 for(float directivity:{.04f,.25f,.7f}){
   d=complexf(directivity,-.02f);er=complexf(.15f,.07f);
   p._cal_data[CAL_OPEN][i]=reflection(1.f);p._cal_data[CAL_SHORT][i]=reflection(-1.f);
   p._cal_data[CAL_LOAD][i]=reflection(0.f);
   p._cal_data[CAL_ISOLN_OPEN][i]=transmission(1.f,0.f);
   p._cal_data[CAL_ISOLN_SHORT][i]=transmission(-1.f,0.f);
   p._cal_data[CAL_THRU_REFL][i]=reflection(gref);p._cal_data[CAL_THRU][i]=transmission(gref,1.f);
   for(auto g:{complexf(0,0),complexf(.0001f,.0002f),gref,complexf(.8f,-.3f)}){
     for(int enhanced=0;enhanced<2;enhanced++){
       p._cal_status=CALSTAT_APPLY|CALSTAT_OPEN|CALSTAT_SHORT|CALSTAT_LOAD|CALSTAT_THRU|(enhanced?CALSTAT_ENHANCED_RESPONSE:0);
       a=reflection(g);b=transmission(g,.1f);SOLT_correct(p,i,a,b);close(a,g);
     }
   }
 }
 std::puts("SOLT: 2.5 dB raw loss, complex leakage, mismatched DUT, THRU unity and ER modes passed");
}
