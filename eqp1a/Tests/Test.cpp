#include "OH_EQP1A.h"
#include <cstdio>
int main(){
    for(int fs:{44100,48000,88200,96000,176400,192000}){
        oh::EQP1A eq;oh::Settings p;p.power=false;
        if(!eq.prepare(fs,p))return 1;
        float a[256]={1},b[256]={};
        eq.process(a,b,256,p);
        for(int i=0;i<256;i++)if(a[i]!=(i==108?1.f:0.f)||b[i]!=0)return 2;
        p.power=true;p.hfBoost=9;p.lfBoost=6;p.lfAtten=4;
        if(!eq.prepare(fs,p))return 3;
        double sum=0;
        for(int k=0;k<80;k++){
            p.highFreq=k%7;p.lowFreq=k%4;p.hfCutFreq=k%3;
            for(int i=0;i<256;i++)a[i]=float(.1*std::sin((256*k+i)*.1));
            eq.process(a,b,256,p);
            for(int i=0;i<256;i++){
                if(!std::isfinite(a[i])||std::abs(b[i])>1.e-6)return 4;
                sum+=a[i]*a[i];
            }
        }
        if(sum<1.e-6)return 5;
        std::printf("%d Hz OK\n",fs);
    }
}
