#pragma once
#include "common.hpp"
#include <cstring>
// Bitwise classification remains valid with the firmware's -ffast-math.
inline bool rfFinite(float x){uint32_t b;memcpy(&b,&x,4);return (b&0x7f800000u)!=0x7f800000u;}
inline bool rfFinite(complexf z){return rfFinite(z.real())&&rfFinite(z.imag());}
inline bool rfNonzero(complexf z){return rfFinite(z)&&norm(z)>1e-30f;}
inline complexf rfNormalize(complexf z,complexf ref,const complexf *gain,unsigned g,unsigned gr){
	return (z/ref)*(gain[g]/gain[gr]);
}
struct RfOrderedSweep {
	int next=-1;
	void reset(){next=-1;}
	bool accept(int i,int count,bool valid){
		if(i==0)next=0;
		if(!valid||i!=next||i<0||i>=count){reset();return false;}
		++next;return true;
	}
};
