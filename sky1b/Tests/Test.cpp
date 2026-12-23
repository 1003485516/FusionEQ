#include "../Source/Opto.h"
#include <iostream>
int main(){
 for(double fs:{44100.,48000.,96000.}){
  sky::Opto c; sky::Settings p;
  float a[256],b[256],*io[]={a,b};
  auto feed=[&](float level){
   for(int j=0;j<400;j++){
    std::fill_n(a,256,level);std::fill_n(b,256,level*.5f);
    c.process(io,2,256,nullptr,0,p);
    if(!std::isfinite(a[255]))return false;
   }
   return true;
  };
  c.prepare(fs);p.threshold=-10;
  const float ref=std::pow(10.f,(-10-22)/20.f);
  if(!feed(ref)||std::abs(c.reduction()-1)>.01)return 1;
  if(!feed(ref*10)||std::abs(c.reduction()-15)>.02)return 2;
  c.prepare(fs);p.mix=0;
  if(!feed(.1f)||a[0]!=.1f)return 3;
  c.prepare(fs);p.external=1;p.mix=100;
  if(!feed(.2f)||c.reduction()>.001)return 4;
  std::cout<<fs<<" OK\n";
 }
}
