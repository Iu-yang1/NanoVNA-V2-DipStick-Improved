#include "vna_measurement.hpp"
#include "rf_observation.hpp"
#include "ui.hpp"
#include "fifo.hpp"
#include "main.hpp"
#include "ili9341.hpp"
#include "globals.hpp"
#include <board.hpp>
#include <mculib/printf.hpp>
#include <mculib/message_log.hpp>
#include <mculib/printk.hpp>
#include <libopencm3/cm3/scb.h>

using namespace mculib;
using namespace board;


#ifndef DT_V2
template<int fifoSize>
static void discardPoints(FIFO<complexf, fifoSize>& dpFIFO, int n) {
	dpFIFO.clear();

	// skip n data points
	for(int i=0; i<n; i++) {
		while(!dpFIFO.readable());
		dpFIFO.dequeue();
	}
}


// measure the attenuation at each gain setting
void performGainCal(VNAMeasurement& vnaMeasurement, float* gainTable, int maxGain) {
	int j;
	volatile int currGain = 0;
	auto old_emitDataPoint = vnaMeasurement.emitDataPoint;
	auto old_phaseChanged = vnaMeasurement.phaseChanged;
	auto old_avg = current_props._avg;
	auto old_pow = current_props._adf4350_txPower;
	FIFO<complexf, 32> dpFIFO;
	current_props._avg = 40;            // Use 40 x avg for bbgain cal
	current_props._adf4350_txPower = 0; // Use 0 power for prevent bbgain0 overflow

	// override phaseChanged, set bbgain to desired value
	vnaMeasurement.phaseChanged = [&](VNAMeasurementPhases ph) {
		rfsw(RFSW_REFL, RFSW_REFL_ON);
		rfsw(RFSW_RECV, RFSW_RECV_REFL);
		rfsw(RFSW_ECAL, RFSW_ECAL_OPEN);
		rfsw(RFSW_BBGAIN, RFSW_BBGAIN_GAIN(currGain));
	};

	// disable ecal during gain cal
	vnaMeasurement.ecalIntervalPoints = 10000;
	vnaMeasurement.setSweep(DEFAULT_FREQ, 0, 1, 1);
	vnaMeasurement.emitDataPoint = [&](int freqIndex, freqHz_t freqHz, const VNAObservation& v, const complexf* ecal) {
		dpFIFO.enqueue(v[1]);
	};

	for(j = 0; j <= maxGain; j++) {
		currGain = j;
		discardPoints(dpFIFO, 1);
		while(!dpFIFO.readable());
		gainTable[j] = abs(dpFIFO.read()); // Measure magnitude
	}

	// normalize first entry to 1.0
	float norm = gainTable[0];
	gainTable[0] = 1.f; // norm / gainTable[0];
	for(j = 1; j <= maxGain; j++) {
		gainTable[j] = norm / gainTable[j];
	}

	current_props._avg = old_avg;
	current_props._adf4350_txPower = old_pow;
	// reset callbacks
	vnaMeasurement.emitDataPoint = old_emitDataPoint;
	vnaMeasurement.phaseChanged = old_phaseChanged;
}

#else
// Each pair uses the same RF path and adjacent gain settings. Taking the
// complex ratio within one observation avoids coherent averaging of an
// unrelated free-running IF phase. Only valid, unclipped pairs contribute.
extern volatile uint32_t systemTimeCounter;
int performGainCal(VNAMeasurement& m, complexf* table, int maxGain) {
	auto oldEmit=m.emitDataPoint;
	auto oldPhase=m.phaseChanged;
	auto oldMode=m.measurement_mode;
	auto oldPower=current_props._adf4350_txPower;
	auto oldWait=m.nWaitSwitch;
	auto oldPeriods=m.nPeriods;
	auto oldMultiplier=m.nPeriodsMultiplier;
	auto oldInterval=m.ecalIntervalPoints;
	auto oldMin=m.gainMin;
	auto oldMax=m.gainMax;
	struct Context {VNAMeasurement* m;volatile int target;volatile bool weak;volatile unsigned count;complexf sum;} ctx{&m,1,false,0,{0,0}};
	nvic_disable_irq(NVIC_TIM1_UP_IRQ);
	current_props._adf4350_txPower=0;
	m.fixedGainCalibration=true;
	m.measurement_mode=MEASURE_MODE_REFL_THRU_REFRENCE;
	m.nPeriods=30;m.nPeriodsMultiplier=1;m.nWaitSwitch=oldWait;
	m.phaseChanged=[&ctx](VNAMeasurementPhases ph){
		auto &m=*ctx.m;
		rfsw(RFSW_REFL,RFSW_REFL_ON);
		rfsw(RFSW_RECV,RFSW_RECV_REFL);
		rfsw(RFSW_ECAL,ctx.weak?RFSW_ECAL_LOAD:RFSW_ECAL_OPEN);
		m.activeGain=ctx.target-(ph==VNAMeasurementPhases::REFERENCE);
		rfsw(RFSW_BBGAIN,RFSW_BBGAIN_GAIN(m.activeGain));
	};
	m.emitDataPoint=[&ctx](int,freqHz_t,const VNAObservation& v,const complexf*){
		auto &m=*ctx.m;
		if(ctx.count>=40||m.referenceGain!=ctx.target-1||m.reflectionGain!=ctx.target)return;
		if(m.sampleFlags&(VNAMeasurement::REF_CLIP|VNAMeasurement::REFL_CLIP))return;
		if(!rfNonzero(v[0])||!rfNonzero(v[1]))return;
		auto ratio=v[1]/v[0];
		if(!rfNonzero(ratio))return;
		ctx.sum+=ratio;
		++ctx.count;
	};
	table[0]=1.f;
	for(int i=1;i<=maxGain;i++)table[i]=1.f;
	m.setSweep(DEFAULT_FREQ,0,1,1);
	nvic_enable_irq(NVIC_TIM1_UP_IRQ);
	int valid=0;
	for(int g=1;g<=maxGain;g++){
		bool ok=false;
		for(int path=0;path<2&&!ok;path++){
			nvic_disable_irq(NVIC_TIM1_UP_IRQ);
			ctx.target=g;ctx.weak=path!=0;ctx.count=0;ctx.sum=0.f;
			m.resetSweep();
			nvic_enable_irq(NVIC_TIM1_UP_IRQ);
			uint32_t start=systemTimeCounter;
			while(ctx.count<40 && uint32_t(systemTimeCounter-start)<1500000u) {}
			nvic_disable_irq(NVIC_TIM1_UP_IRQ);
			if(ctx.count==40 && rfNonzero(ctx.sum)){
				auto ratio=ctx.sum/40.f;
				// Adjacent paths must have increasing analog gain. Do not
				// install a clipped, absent or non-monotonic calibration.
				if(norm(ratio)<1.f){table[g]=table[g-1]*ratio;ok=rfNonzero(table[g]);}
			}
			nvic_enable_irq(NVIC_TIM1_UP_IRQ);
		}
		if(!ok)break;
		valid=g;
	}
	nvic_disable_irq(NVIC_TIM1_UP_IRQ);
	m.emitDataPoint=oldEmit;m.phaseChanged=oldPhase;
	m.fixedGainCalibration=false;m.measurement_mode=oldMode;
	m.nWaitSwitch=oldWait;m.nPeriods=oldPeriods;m.nPeriodsMultiplier=oldMultiplier;
	m.ecalIntervalPoints=oldInterval;m.gainMin=oldMin;m.gainMax=valid<oldMax?valid:oldMax;
	current_props._adf4350_txPower=oldPower;
	m.resetSweep();
	nvic_enable_irq(NVIC_TIM1_UP_IRQ);
	return valid;
}
#endif
