#include "../vna_measurement.hpp"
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
}
