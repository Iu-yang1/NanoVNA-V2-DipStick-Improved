/* Shared calibration selection policy for both workspaces. */
#pragma once
#include <stdint.h>
typedef struct {int slot;uint32_t span;unsigned quality;unsigned origin;} dt_cal_choice;
static inline void dt_cal_consider(dt_cal_choice *c,int id,unsigned status,int points,
 uint32_t start,uint32_t stop,uint32_t lo,uint32_t hi,int preferred,unsigned origin){
  const unsigned sol=0x107,solt=0x10f; // APPLY + O/S/L [+ THRU]
  if((status&sol)!=sol||points<2||points>201||start>lo||stop<hi||start>=stop||lo>hi)return;
  unsigned quality=(status&solt)==solt?2:1;
  uint32_t span=stop-start;
  if(c->slot<0||quality>c->quality||(quality==c->quality&&(origin<c->origin||
    (origin==c->origin&&(span<c->span||(span==c->span&&id==preferred)))))){
    c->slot=id;c->span=span;c->quality=quality;c->origin=origin;
  }
}
