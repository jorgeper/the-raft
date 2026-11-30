#include <math.h>
#define RATE 32000
#define N (RATE*64)
static short pcm[N*2];
static double note(int n){return 440.*pow(2.,(n-69)/12.);}
static void compose(void){
 int chord[]={38,34,41,36},arp[]={0,7,12,15,19,15,12,7};
 unsigned rng=1;double bass=0,lead=0,prev=0;
 for(int i=0;i<N;i++){
  double t=(double)i/RATE,b=t*2,u=b-(int)b,s=b*4-(int)(b*4);
  int bar=(int)b/4,root=chord[(bar/2)%4],act=(int)b/32;
  rng=rng*1664525u+1013904223u;double noise=(rng>>8)/8388608.-1.;
  double kick=.63*exp(-u*8)*sin(6.283*(24*u+5*(1-exp(-u*17))));
  double sn=((int)b%4==1||(int)b%4==3)?(.25*noise+.13*sin(u*580))*exp(-u*14):0;
  double hh=(noise-prev)*exp(-s*10)*.065;prev=noise;
  bass+=note(root-12)/RATE; bass-=floor(bass);
  lead+=note(root+12+arp[(int)(b*4)%8])/RATE;lead-=floor(lead);
  double low=.27*(sin(6.283*bass)+.24*sin(18.85*bass))*(1-.8*exp(-u*8));
  double pluck=.16*(1-4*fabs(lead-.5))*exp(-s*(act==2?2:4));
  double pad=.05*(sin(6.283*t*note(root+7)) + sin(6.283*t*note(root+15)*1.001));
  double end=(64-t)*.65;double fade=(t<1?t:1)*(end<1?end:1);
  for(int ch=0;ch<2;ch++){
   int delay=ch?12000:8000;
   double v=(kick+sn+hh+low+pad+pluck*(.76+.24*sin(b*.41+3.14*ch)))*fade;
   if(i>delay)v+=.19*pcm[(i-delay)*2+ch]/27000.*fade;
   pcm[2*i+ch]=(short)(27000*v/(1+.42*fabs(v)));
  }
 }
}
