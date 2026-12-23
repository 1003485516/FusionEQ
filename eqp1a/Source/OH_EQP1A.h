#pragma once
// OH AUDIO EQP-1A, C++17. Estimates from the passive topology in
// Barrera et al., SMC 2024, Fig. 3, and published response curves.
// Values are effective model parameters, not measured component data.
#include <cmath>
#include <algorithm>
namespace oh {
struct Settings {
    double lfBoost=0,lfAtten=0,hfBoost=0,hfAtten=0;
    int hfCutFreq=1,lowFreq=2;
    double bandwidth=5;
    int highFreq=3;
    bool engaged=true,power=true;
};
class EQP1A {
    static constexpr double pi=3.14159265358979323846;
    static constexpr double load=14478.028804241483;
    static constexpr double recover=11.0+10000.0/load;
    enum Index { LB,LA,HB,HA,Q,Cb,Ca,Ct,Cr,Lr,EQ,Power,Count };
    struct Values { double v[Count]{}; };
    struct Ports {
        double kr,kt,kb,ka,ir,it,ib,ia,gr,gb,ga,z,rc,rl,rt,rb,ra,top,cut;
    };
    struct Memory { double cr=0,lr=0,ct=0,cb=0,ca=0,iron=0,dc=0,lp=0; };
    struct Colour { double in=0,out=0,hf=0; };
    static double dial(double x) noexcept {
        return std::isfinite(x)?std::clamp(x*.1,0.,1.):0.;
    }
    static void configure(Values& t,const Settings& p,double rate) noexcept {
        constexpr double bassB[]={1.5e-6,820e-9,330e-9,220e-9};
        constexpr double bassA[]={56e-9,27e-9,12e-9,8.2e-9};
        constexpr double trebleA[]={220e-9,68e-9,34e-9};
        constexpr double hz[]={3000,4000,5000,8000,10000,12000,16000};
        constexpr double coil[]={.150,.082,.068,.047,.033,.033,.027};
        const int lo=std::clamp(p.lowFreq,0,3);
        const int hi=std::clamp(p.highFreq,0,6);
        const int att=std::clamp(p.hfCutFreq,0,2);
        const double f=hz[hi],g=std::tan(pi*f/rate),rho=2*pi*f*coil[hi];
        t.v[LB]=11818.618910794432*std::pow(dial(p.lfBoost),1.233);
        t.v[LA]=100000*std::pow(dial(p.lfAtten),1.548);
        t.v[HB]=10000*dial(p.hfBoost);
        t.v[HA]=1000*dial(p.hfAtten);
        t.v[Q]=461.664940466062+3711.938794552834*dial(p.bandwidth);
        // Square roots of trapezoidal port resistances, LC resonance prewarped.
        t.v[Cb]=std::sqrt(.5/(rate*bassB[lo]));
        t.v[Ca]=std::sqrt(.5/(rate*bassA[lo]));
        t.v[Ct]=std::sqrt(.5/(rate*trebleA[att]));
        t.v[Cr]=std::sqrt(rho*g);
        t.v[Lr]=std::sqrt(rho/g);
        t.v[EQ]=p.engaged?1.:0.;
        t.v[Power]=p.power?1.:0.;
    }
    static void design(Ports& k,const Values& u) noexcept {
        k.rc=u.v[Cr]*u.v[Cr];k.rl=u.v[Lr]*u.v[Lr];
        k.rt=u.v[Ct]*u.v[Ct];k.rb=u.v[Cb]*u.v[Cb];k.ra=u.v[Ca]*u.v[Ca];
        k.top=u.v[HB];k.cut=u.v[HA];
        k.ir=1./(k.top+u.v[Q]+k.rc+k.rl);
        k.it=1./(k.cut+161.10157487212814+k.rt);
        k.ib=1./(u.v[LB]+k.rb);k.ia=1./(u.v[LA]+k.ra);
        k.kr=k.top*k.ir;k.kt=k.cut*k.it;
        k.kb=u.v[LB]*k.ib;k.ka=u.v[LA]*k.ia;
        k.gr=1./(10000.-k.top*k.kr);
        k.gb=1./(1000.-k.cut*k.kt+k.kb*k.rb);
        k.ga=1./(load+k.ka*k.ra);
        k.z=1./(k.gr+k.gb+k.ga);
    }
    static double clean(double v) noexcept {return std::abs(v)<1e-27?0.:v;}
    static double circuit(Memory& m,const Ports& k,double x) noexcept {
        // Solve the common voltage of the three mutually loading arms.
        const double er=m.cr+m.lr;
        const double a=x-k.kr*er;
        const double b=k.kt*m.ct+k.kb*m.cb;
        const double c=k.ka*m.ca;
        const double node=k.z*(k.gr*a+k.gb*b+k.ga*c);
        const double input=(a-node)*k.gr;
        const double shunt=(node-b)*k.gb;
        const double output=(node-c)*k.ga;
        const double coilI=k.kr*input-k.ir*er;
        const double trebleI=k.kt*shunt-k.it*m.ct;
        const double bassI=k.kb*shunt-k.ib*m.cb;
        const double cutI=k.ka*output-k.ia*m.ca;
        m.cr=clean(m.cr+2*k.rc*coilI);
        m.lr=clean(-m.lr-2*k.rl*coilI);
        m.ct=clean(m.ct+2*k.rt*trebleI);
        m.cb=k.kb==0.?0.:clean(m.cb+2*k.rb*bassI);
        m.ca=k.ka==0.?0.:clean(m.ca+2*k.ra*cutI);
        return recover*load*output;
    }
    static double path(Memory& m,const Ports& k,const Colour& c,double eq,double x,bool colour) noexcept {
        if(colour){
            const double flux=m.iron*m.iron;
            m.iron=clean(m.iron+c.in*(x-m.iron)*(1.+.65*flux/(.12+flux)));
            x-=m.iron;
        }
        const double wet=circuit(m,k,x);
        const double v=x+eq*(wet-x);
        if(!colour)return v;
        // Behavioural push-pull approximation, not a valve-level simulation.
        const double u=v/std::sqrt(1.+.076*v*v);
        const double y=u+.0032*u*u;
        m.dc=clean(m.dc+c.out*(y-m.dc));
        m.lp=clean(m.lp+c.hf*(y-m.dc-m.lp));
        return m.lp;
    }
    struct Kernel {double h[48]{};int d=16;};
    struct Ring {double data[192]{};int pos=0;};
    struct Stage {Ring up,even,odd;};
    struct Channel {Stage s1,s2,s3;Memory m;double dry[108]{};int rd=0;};
    static double bessel(double x) noexcept {
        double a=1,s=1;for(int i=1;i<22;++i){a*=.25*x*x/(i*i);s+=a;}return s;
    }
    static void setup(Kernel& f,int d) noexcept {
        f.d=d;double s=0;
        for(int j=0;j<d/2;++j){
            const double r=2.*j+1.-d;
            f.h[j]=std::sin(.5*pi*r)*bessel(9.*std::sqrt(1.-r*r/(d*d)))/(pi*r);
            s+=f.h[j];
        }
        for(int j=0;j<d/2;++j)f.h[j]*=.25/s;
    }
    static void push(Ring& b,int d,double v) noexcept {
        b.pos=b.pos==0?d-1:b.pos-1;b.data[b.pos]=v;b.data[b.pos+d]=v;
    }
    static double oddPhase(const Ring& b,const Kernel& f) noexcept {
        double s=0;const int end=b.pos+f.d-1;
        for(int j=0;j<f.d/2;++j)s+=f.h[j]*(b.data[b.pos+j]+b.data[end-j]);
        return s;
    }
    static void up2(Stage& s,const Kernel& f,double x,double* pair) noexcept {
        push(s.up,f.d,x);pair[0]=s.up.data[s.up.pos+f.d/2];pair[1]=2*oddPhase(s.up,f);
    }
    static double down2(Stage& s,const Kernel& f,double x,double y) noexcept {
        push(s.even,f.d,x);
        const double v=.5*s.even.data[s.even.pos+f.d/2]+oddPhase(s.odd,f);
        push(s.odd,f.d,y);return v;
    }
    Channel left{},right{};
    Kernel first{},next{};
    Values now{},goal{};
    Ports ports{};
    Colour colourRates{};
    bool colour=true;
    int remain=0,length=1;
    double rate=0;
    double frame(Channel& ch,double x) noexcept {
        if(!std::isfinite(x))x=0.;
        const double dry=ch.dry[ch.rd];ch.dry[ch.rd]=x;
        ch.rd=(ch.rd+1)%latencySamples;
        double a[2],b[2],d[2];
        up2(ch.s1,first,x,a);
        for(int i=0;i<2;++i){
            up2(ch.s2,next,a[i],b);
            for(int j=0;j<2;++j){
                up2(ch.s3,next,b[j],d);
                const double y0=path(ch.m,ports,colourRates,now.v[EQ],d[0],colour);
                const double y1=path(ch.m,ports,colourRates,now.v[EQ],d[1],colour);
                b[j]=down2(ch.s3,next,y0,y1);
            }
            a[i]=down2(ch.s2,next,b[0],b[1]);
        }
        const double wet=down2(ch.s1,first,a[0],a[1]);
        return now.v[Power]==0.?dry:dry+now.v[Power]*(wet-dry);
    }
    void advance() noexcept {
        if(remain==0)return;
        for(int i=0;i<Count;++i){
            const double old=now.v[i];
            const double v=remain==1?goal.v[i]:old+(goal.v[i]-old)/remain;
            now.v[i]=v;
            if(i>=Cb&&i<=Lr&&old!=v){
                const double f=v/old;
                if(i==Cb){left.m.cb*=f;right.m.cb*=f;}
                if(i==Ca){left.m.ca*=f;right.m.ca*=f;}
                if(i==Ct){left.m.ct*=f;right.m.ct*=f;}
                if(i==Cr){left.m.cr*=f;right.m.cr*=f;}
                if(i==Lr){left.m.lr*=f;right.m.lr*=f;}
            }
        }
        --remain;design(ports,now);
    }
public:
    static constexpr int latencySamples=108;
    bool prepare(double fs,const Settings& s=Settings{},bool enableColour=true) noexcept {
        rate=0;if(!std::isfinite(fs)||fs<44100||fs>384000)return false;
        rate=8*fs;colour=enableColour;length=static_cast<int>(fs*.008+.5);
        setup(first,96);setup(next,16);
        colourRates.in=1.-std::exp(-2*pi*2.3/rate);
        colourRates.out=1.-std::exp(-2*pi*1.8/rate);
        colourRates.hf=1.-std::exp(-2*pi*95000./rate);
        configure(goal,s,rate);reset();return true;
    }
    void reset() noexcept {
        left=Channel{};right=Channel{};remain=0;now=goal;
        if(rate>0)design(ports,now);
    }
    template<class Sample> void process(Sample* l,Sample* r,int n,const Settings& s) noexcept {
        if(!rate||!l||n<=0)return;
        Values t;configure(t,s,rate);
        for(int i=0;i<Count;++i)if(goal.v[i]!=t.v[i]){goal=t;remain=length;break;}
        for(int j=0;j<n;++j){
            advance();l[j]=static_cast<Sample>(frame(left,l[j]));
            if(r&&r!=l)r[j]=static_cast<Sample>(frame(right,r[j]));
        }
    }
};
}
