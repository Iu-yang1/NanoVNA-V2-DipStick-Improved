#include "../dt/dt_cal_select.h"
#include <assert.h>
int main(void){
 dt_cal_choice c={-1,0,0,0};
 dt_cal_consider(&c,0,0x107,201,902,928,902,928,-1,0);assert(c.slot==0);
 dt_cal_consider(&c,1,0x10f,201,800,1000,902,928,-1,0);assert(c.slot==1);
 dt_cal_consider(&c,4,0x50f,201,902,928,902,928,-1,0);assert(c.slot==4);
 dt_cal_consider(&c,2,0x50f,201,902,928,902,928,2,0);assert(c.slot==2);
 dt_cal_consider(&c,3,0x50f,201,910,928,902,928,3,0);assert(c.slot==2);
 dt_cal_consider(&c,3,0x50f,1,902,928,902,928,3,0);assert(c.slot==2);
 dt_cal_consider(&c,3,0x108,201,902,928,902,928,3,0);assert(c.slot==2);
 dt_cal_consider(&c,3,0x50f,201,902,928,902,928,3,2);assert(c.slot==2);
 dt_cal_consider(&c,3,0x107,201,902,928,902,928,3,0);assert(c.slot==2);
}

