#include "../vna_measurement.hpp"
#include "../sin_rom.hpp"
#include <cmath>
#include <cassert>
#include <vector>
int main(){
 VNAMeasurement m;
 m.init();m.nPeriods=2;m.nPeriodsCalibrating=2;m.nWaitSwitch=1;m.nWaitSynth=0;m.gainMin=0;m.gainMax=3;m.adcFullScale=1000;
 m.measurement_mode=MEASURE_MODE_REFL_THRU_REFRENCE;
 m.phaseChanged=[&](VNAMeasurementPhases ph){m.activeGain=ph==VNAMeasurementPhases::THRU?m.currThruGain:2;};
 m.frequencyChanged=[](freqHz_t){};m.sweepSetupChanged=[](freqHz_t,freqHz_t){};
 m.gainChanged=[&](int g){m.activeGain=g;};
 int emitted=0;
 m.emitDataPoint=[&](int,freqHz_t,const VNAObservation& v,const complexf*){
  ++emitted;assert(m.referenceGain==1);assert(m.reflectionGain==2);assert(m.thruGain==0);
  assert(m.sampleFlags==VNAMeasurement::THRU_CLIP);
  assert(v[1]==complexf(200,0));assert(v[0]==complexf(100,0));assert(v[2]==complexf(500,0));
 };
 m.setSweep(1000000,10000,2,1);
 for(int i=0;i<1000&&!emitted;i++){
  auto p=m.measurementPhase;
  bool clip=(p==VNAMeasurementPhases::REFERENCE&&m.activeGain>1)||p==VNAMeasurementPhases::THRU;
  int value=p==VNAMeasurementPhases::REFERENCE?200:p==VNAMeasurementPhases::REFL?100:500;
  m.sampleProcessor_emitValue(value,0,clip);
 }
 assert(emitted==1&&m.gainRetries==4);
 // The actual ADC correlator must discard the rest of a DMA block and
 // resume at the same oscillator phase after a non-integral-cycle gap.
 int16_t table[]={0,512,512,0,0,-512,-512,0};
 struct Sink{void* context;void(*cb)(void*,int32_t*,int32_t*);void operator()(int32_t*r,int32_t*i){cb(context,r,i);}};
 struct Context{int calls=0;void* proc=nullptr;} c;
 SampleProcessor<Sink> sp(Sink{&c,[](void* v,int32_t*r,int32_t*i){auto &c=*static_cast<Context*>(v);assert(*r==200&&*i==0);if(++c.calls==1)static_cast<SampleProcessor<Sink>*>(c.proc)->discardBlock=true;}});
 c.proc=&sp;sp.init();sp.setCorrelationTable(table,4);
 uint16_t adc[]={2148,2048,1948,2048,2148,2048,1948,2048,2148};
 sp.process(adc,9);assert(c.calls==1&&sp.discardedTail==5);
 sp.resync(5);assert(sp.skipSamples==3);
 uint16_t next[]={2048,1948,2048,2148,2048,1948,2048};
 sp.process(next,7);assert(c.calls==2&&sp.skipSamples==0);

 // Independent synthetic ADC sine waves through the actual ROM correlator.
 struct Result{int32_t re=0,im=0;};
 const std::pair<const int16_t*,int> tables[]={{sinROM50x1,50},{sinROM48x1,48},{sinROM25x2,50},{sinROM24x2,48}};
 for(auto item:tables){
  const int n=item.second, cycle=item.first==sinROM25x2||item.first==sinROM24x2?n/2:n;
  m.setCorrelationTable(item.first,n);
  const float expected=cycle==n?64000.f*n:32000.f*n;
  assert(std::abs(m.adcFullScale/expected-1.f)<0.001f);
  Result out;
  SampleProcessor<Sink> real(Sink{&out,[](void* v,int32_t*r,int32_t*i){auto &o=*static_cast<Result*>(v);o.re=*r;o.im=*i;}});
  real.init();real.setCorrelationTable(item.first,n);
  for(int phase=0;phase<8;phase++){
   uint16_t signal[50];
   for(int k=0;k<n;k++)signal[k]=2048+(int)std::lround(2000*std::cos(6.283185307179586*k/cycle+phase*.7853981633974483));
   real.process(signal,n);
   assert(std::abs(std::hypot((double)out.re,(double)out.im)/m.adcFullScale-1)<.01);
  }
 }
 // Consecutive gain rise on weak signal; no AGC during fixed calibration.
 for(bool fixed:{false,true}){
  VNAMeasurement q;q.init();q.nPeriods=2;q.nWaitSwitch=1;q.nWaitSynth=0;q.gainMax=3;q.adcFullScale=1000;
  q.fixedGainCalibration=fixed;q.measurement_mode=MEASURE_MODE_REFL_THRU_REFRENCE;
  q.phaseChanged=[&](VNAMeasurementPhases ph){q.activeGain=0;if(ph==VNAMeasurementPhases::THRU)q.currThruGain=0;};
  q.frequencyChanged=[](freqHz_t){};q.sweepSetupChanged=[](freqHz_t,freqHz_t){};
  q.gainChanged=[&](int g){q.activeGain=g;};
  int done=0;q.emitDataPoint=[&](int,freqHz_t,const VNAObservation&,const complexf*){assert(q.thruGain==(fixed?0:2));assert(!q.sampleFlags);++done;};
  q.setSweep(1000000,10000,2,1);
  for(int i=0;i<1000&&!done;i++){int amp=q.measurementPhase==VNAMeasurementPhases::THRU?50*(1<<q.activeGain):200;q.sampleProcessor_emitValue(amp,0,false);}
  assert(done==1&&q.gainRetries==(fixed?0:2));
 }
}
