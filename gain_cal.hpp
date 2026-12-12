#pragma once

class VNAMeasurement;

#ifdef DT_V2
#include "common.hpp"
int performGainCal(VNAMeasurement&, complexf*, int);
#else
void performGainCal(VNAMeasurement& vnaMeasurement, float* gainTable, int maxGain);
#endif
