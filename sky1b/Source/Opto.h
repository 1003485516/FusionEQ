#pragma once
#include <algorithm>
#include <cmath>
namespace sky {
struct Settings {
 float output=0,ratio=4,threshold=-10,attackMs=10,releaseSec=.5f,mix=100;
 int timing=2,lowCut=0,external=0;
};
struct Meter {double in=0,out=0,gr=0;};
class Opto {
 double fs=48000, smooth=0, vu=0, hold=0, peak=0, gr=0, exposure=0,fastLeft=0;
 double slope=0,threshold=0,enabled=1,makeup=1,mix=1,aux=0,hp=0;
 double low[2]{},dc[2]{},last[2]{},dcRate=0;
 bool first=true;
 double rate(double t)const{return -std::expm1(-1.0/(fs*t));}
 static double colour(double x){
  // Weak asymmetric residual. Apply only the distortion at interpolated sub-samples.
  constexpr double drive=.215,bias=.045;
  const double z=std::tanh(bias);
  return (std::tanh(drive*x+bias)-z)/(drive*(1-z*z))-x;
 }
public:
 Meter meter;
 void prepare(double sampleRate){
  *this=Opto{};fs=std::max(8000.,sampleRate);smooth=rate(.008);vu=rate(.065);dcRate=rate(.04);
 }
 // Static soft knee in dB. Exactly 1 dB at threshold, slope 1/R above knee.
 static double curve(double over,double s){
  const double h=4/s;
  if(over<=-h)return 0;
  if(over>=h)return s*over;
  const double a=1+over/h;return a*a;
 }
 double reduction()const{return gr;}
 // Main buffer is in-place. Key channels, if present, share the same number of frames.
 void process(float* const* io,int channels,int frames,const float* const* key,int keys,const Settings& p){
  if(channels<1||channels>2)return;
  const double S=1-1/std::clamp(double(p.ratio),2.,10.), T=p.threshold;
  const double M=std::clamp(p.mix*.01,0.,1.), E=T>=19.999?0:1;
  const double G=p.output<-10?std::max(0.,(p.output+20.)*.1)*.31622776601684:std::pow(10.,p.output*.05);
  const double A=std::clamp(.001*p.attackMs,.0005,.3),R=std::clamp(double(p.releaseSec),.05,10.);
  const double attack=rate(p.timing==2?A:.001),quick=rate(.05),slow=rate(R);
  const double H=p.lowCut==0?0:1,cut=rate(1/(6.28318530718*(p.lowCut==2?220:80)));
  const double K=p.external?1:0;
  if(first){slope=S;threshold=T;makeup=G;mix=M;enabled=E;hp=H;aux=K;first=false;}
  auto follow=[this](double& x,double target){x+=smooth*(target-x);};
  for(int i=0;i<frames;++i){
   follow(slope,S);follow(threshold,T);follow(makeup,G);follow(mix,M);follow(enabled,E);follow(hp,H);follow(aux,K);
   double det=0,input=0,output=0;
   for(int c=0;c<std::max(channels,std::min(keys,2));++c){
    double dry=io[std::min(c,channels-1)][i],side=keys&&key?key[std::min(c,keys-1)][i]:0;
    double k=dry+aux*(side-dry);
    low[c]+=cut*(k-low[c]);
    det=std::max(det,std::abs(k-hp*low[c]));
    input=std::max(input,std::abs(dry));
   }
   // Sine peak convention: -18 dBFS corresponds to +4 dBu.
   if(det>=peak){peak=det;hold=fs*.0012;}
   else if(--hold<=0){peak=det;hold=0;}
   const double demand=enabled*curve(22+20*std::log10(peak+1e-14)-threshold,slope);
   if(demand>=gr && demand>.00001){
    exposure=std::min(exposure+1/fs,1.);
    fastLeft=std::max(0.,A-exposure);
   }else{
    fastLeft=std::max(0.,fastLeft-1/fs);
    if(demand<gr*.9)exposure=0;
   }
   const bool fast=p.timing==0||(p.timing==1&&fastLeft>0);
   gr+=(demand>gr?attack:(fast?quick:slow))*(demand-gr);
   const double gain=std::exp(-.11512925464970229*gr)*makeup;
   for(int c=0;c<channels;++c){
    double dry=io[c][i],x=dry*gain;
    double residual=.5*(colour(x)+colour(.5*(last[c]+x)));
    last[c]=x;dc[c]+=dcRate*(residual-dc[c]);
    double y=dry+mix*(x+residual-dc[c]-dry);
    io[c][i]=float(y);output=std::max(output,std::abs(y));
   }
   meter.in+=vu*(input-meter.in);meter.out+=vu*(output-meter.out);meter.gr+=vu*(gr-meter.gr);
  }
 }
};
}
