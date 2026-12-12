#pragma once
#include "common.hpp"
#include "rf_observation.hpp"

// given the measured raw values for short, open, and load, compute the 3 calibration coefficients
inline array<complexf, 3> SOL_compute_coefficients(complexf sc, complexf oc, complexf load) {
	complexf a=load, b=oc, c=sc;
	complexf cal_X, cal_Y, cal_Z;
	cal_Z=(2.f*a-b-c)/(b-c);
	cal_X=a-c*(1.f-cal_Z);
	cal_Y=a/cal_X;

	return {cal_X, cal_Y, cal_Z};
}
// given the calibration coefficients and a raw value, compute the reflection coefficient
inline complexf SOL_compute_reflection(const array<complexf, 3>& coeffs, complexf raw) {
	auto cal_X = coeffs[0];
	auto cal_Y = coeffs[1];
	auto cal_Z = coeffs[2];

	return (cal_X*cal_Y-raw)/(raw*cal_Z-cal_X);
}

// given the measured raw values for S,O,L and a DUT raw value, compute the reflection coefficient
inline complexf SOL_compute_reflection(complexf sc, complexf oc, complexf load, complexf dut) {
	// Difference form of the three-term one-port model:
	// u=Er/(1-Es), v=Er/(1+Es), delta=m-Ed.
	// Subtract directivity before multiplication to avoid cancellation.
	const auto u=oc-load,v=load-sc,delta=dut-load;
	const auto den=2.f*u*v+(u-v)*delta;
	if(!rfNonzero(den))return complexf(NAN,NAN);
	return ((u+v)*delta)/den;
}


// given the measured raw values for S,O,L and a DUT calibrated value, compute the outgoing power
// gain caused by the SFG loop between the DUT and port 1.
inline complexf SOL_compute_thru_gain(complexf sc, complexf oc, complexf load, complexf dut) {
	complexf e11 = -(sc+oc-2.f*load) / (sc-oc);
	complexf loopGain = e11 * dut;
	return 1.f / (1.f - loopGain);
}


// Shared forward T/R correction. The THRU is a complex reference at the
// calibration plane, not a display offset. Both response modes must map
// the measured calibration standard itself to 1 + j0.
inline void SOLT_correct(const properties_t &p, int i, complexf &refl, complexf &thru) {
	const auto sc=p._cal_data[CAL_SHORT][i], oc=p._cal_data[CAL_OPEN][i], load=p._cal_data[CAL_LOAD][i];
	if((p._cal_status&(CALSTAT_OPEN|CALSTAT_SHORT|CALSTAT_LOAD))!=(CALSTAT_OPEN|CALSTAT_SHORT|CALSTAT_LOAD))return;
	if(!rfNonzero(sc-oc)||!rfNonzero(oc-load)||!rfNonzero(sc-load)){refl=complexf(NAN,NAN);thru=refl;return;}
	const auto slope=(p._cal_data[CAL_ISOLN_SHORT][i]-p._cal_data[CAL_ISOLN_OPEN][i])/(sc-oc);
	const auto intercept=p._cal_data[CAL_ISOLN_OPEN][i]-slope*oc;
	const auto newRefl=SOL_compute_reflection(sc,oc,load,refl);
	thru-=intercept+slope*refl;
	if(p._cal_status&CALSTAT_THRU){
		const auto rawRef=p._cal_data[CAL_THRU_REFL][i];
		const auto ref=p._cal_data[CAL_THRU][i]-(intercept+slope*rawRef);
		if(!rfNonzero(ref)){thru=complexf(NAN,NAN);refl=newRefl;return;}
		thru/=ref;
		if(p._cal_status&CALSTAT_ENHANCED_RESPONSE){
			const auto es=((oc-load)-(load-sc))/(oc-sc);
			const auto gammaRef=SOL_compute_reflection(sc,oc,load,rawRef);
			thru*=(1.f-es*newRefl)/(1.f-es*gammaRef);
		}
	}
	refl=newRefl;
}
