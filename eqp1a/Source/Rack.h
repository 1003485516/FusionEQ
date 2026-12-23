#pragma once
#include "OHArt.h"
class Rack final:public AudioProcessorEditor, private Timer {
    struct Dial {int x,y,l,t,w,h,n; float scale,sweep;};
    const Dial d[10]={
        {462,147,354,33,216,228,0,0.84f,134.0f},
        {798,147,690,33,216,228,0,0.84f,134.0f},
        {1182,147,1074,33,216,228,0,0.84f,134.0f},
        {1518,147,1410,33,216,228,0,0.84f,134.0f},
        {1824,152,1714,38,220,228,2,0.88f,38.0f},
        {630,398,520,284,220,228,3,0.88f,51.0f},
        {990,398,886,288,208,220,0,0.80f,134.0f},
        {1350,398,1240,284,220,228,6,0.88f,78.0f},
        {200,398,120,314,160,168,1,1.00f,0.0f},
        {1730,398,1648,302,324,192,1,1.00f,0.0f}
    };
    RangedAudioParameter* par[10]{};
    float last[10]{},initial=0;
    int active=-1;
    Image tiles[10],body,grip;
    static Image image(const String& name){
        int bytes=0;
        auto data=OHArt::getNamedResource(name.toRawUTF8(),bytes);
        return data?ImageFileFormat::loadFrom(data,(size_t)bytes):Image{};
    }
    void timerCallback()override{
        for(int i=0;i<10;++i)if(last[i]!=par[i]->getValue()){repaint();break;}
    }
    void finish(){
        if(active>=0)par[active]->endChangeGesture();
        active=-1;
    }
public:
    explicit Rack(Processor& p):AudioProcessorEditor(p){
        body=image("body_png");grip=image("grip_png");
        for(int i=0;i<10;i++){
            par[i]=p.tree.getParameter(ids[i]);
            if(d[i].n)tiles[i]=image("part"+String(i)+"_png");
        }
        setResizable(true,true);setResizeLimits(836,231,2052,567);
        getConstrainer()->setFixedAspectRatio(2052./567.);
        setSize(1292,357);startTimerHz(30);
    }
    ~Rack()override{stopTimer();finish();}
    void paint(Graphics& g)override{
        g.addTransform(AffineTransform::scale(getWidth()/2052.f,getHeight()/567.f));
        g.drawImageAt(body,0,0);
        for(int i=0;i<10;i++){
            auto a=d[i];float u=last[i]=par[i]->getValue();
            if(a.n){
                g.drawImage(tiles[i],a.l,a.t,a.w,a.h,0,roundToInt(u*a.n)*a.h,a.w,a.h);
            }else{
                float deg=(2*u-1)*a.sweep,rad=degreesToRadians(deg);
                int k=(roundToInt(deg)+360)%36,r=roundToInt(84*a.scale);
                g.drawImage(grip,a.x-r,a.y-r,2*r,2*r,168*(k%6),168*(k/6),168,168);
                float dx=std::sin(rad)*a.scale,dy=-std::cos(rad)*a.scale;
                g.setColour(Colour(0xfffbe7b8));
                g.drawLine(a.x+23*dx,a.y+23*dy,a.x+80*dx,a.y+80*dy,5.5f*a.scale);
            }
        }
    }
    void mouseDown(const MouseEvent& e)override{
        finish();
        for(int i=0;i<10;i++){
            auto a=d[i];float x=e.position.x*2052/getWidth()-a.x,y=e.position.y*567/getHeight()-a.y;
            if(std::hypot(x,y)>(a.n==1?68.f:109.f))continue;
            active=i;auto* p=par[i];initial=p->getValue();p->beginChangeGesture();
            if(a.n==1){p->setValueNotifyingHost(1-initial);finish();}
            else if(e.getNumberOfClicks()>1){p->setValueNotifyingHost(p->getDefaultValue());finish();}
            else if(a.n && std::hypot(x,y)>76){
                float u=0.5f+std::atan2(x,-y)/(2*degreesToRadians(a.sweep));
                initial=std::round(jlimit(0.f,1.f,u)*a.n)/a.n;p->setValueNotifyingHost(initial);
            }
            repaint();return;
        }
    }
    void mouseDrag(const MouseEvent& e)override{
        if(active<0)return;
        float u=jlimit(0.f,1.f,initial-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?1200.f:180.f));
        int n=d[active].n;
        par[active]->setValueNotifyingHost(n?std::round(u*n)/n:u);repaint();
    }
    void mouseUp(const MouseEvent&)override{finish();}
};
