#include <assert.h>
#include "../dt/dt_transmission.h"
int main(void){
 float z[201][2];
 for(int i=0;i<201;i++){float p=-6.283185307f*i*100000.f*50e-9f;z[i][0]=0.1f*cosf(p);z[i][1]=0.1f*sinf(p);}
 assert(fabsf(tx_db(z[100])+20)<0.001f);
 for(int a=1;a<=8;a*=2)for(int k=0;k<201;k++)assert(fabsf(tx_value(z,201,k,TX_DELAY,a,100000)-50)<0.02f);
 for(int i=0;i<201;i++){z[i][0]=powf(10,-3.f*(i-100)*(i-100)/400.f/20);z[i][1]=0;}
 tx_result_t q=tx_analyze(z,201,-1,3);assert(q.edges==3&&q.index==100&&fabsf(q.right-q.left-40)<0.01f);
 q=tx_analyze(z,110,-1,3);assert(q.edges==1);
 float o[]={1,0},s[]={-1,0},yo[]={0.02f,0},ys[]={0,0},refl[]={0,0},thru[]={1.01f,0},leak[]={0.01f,0};
 assert(tx_thru_usable(o,s,yo,ys,refl,thru));
 assert(!tx_thru_usable(o,o,yo,ys,refl,thru));
 assert(!tx_thru_usable(o,s,yo,ys,refl,leak));
 memset(z,0,sizeof(z));q=tx_analyze(z,201,-1,3);assert(!q.valid&&!tx_finite(q.peak));
 z[50][0]=0.1f;q=tx_analyze(z,201,-1,3);assert(q.valid&&q.index==50);
 return 0;
}
