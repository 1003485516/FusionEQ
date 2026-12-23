#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"
#include "Opto.h"
using namespace juce;
namespace {
constexpr const char* ids[]={"output","ratio","threshold","meter","lowCut","attack","release","mode","key","mix"};
// Only text is rounded. Host automation and DSP keep the continuous parameter value.
String displayValue(int i,float n){
 if((i==0&&n<=-20.f)||(i==2&&n>=20.f))return "OFF";
 if(i==0&&n<-10.f)n=-10.f+20.f*std::log10((n+20.f)/10.f);
 if(i==6&&n<1.f)return String(n*1000.f,1)+" ms";
 const char* units[]={" dB",":1"," dBu","",""," ms"," s","","","%"};
 return String(std::abs(n)<.05f?0.f:n,1)+units[i];
}
float parseValue(int i,const String& text){
 auto s=text.trim().toLowerCase();
 if(s=="off")return i==0?-20.f:20.f;
 float v=s.getFloatValue();
 if(i==6&&s.endsWith("ms"))v*=.001f;
 if(i==0&&v<-10.f)v=10.f*std::pow(10.f,(v+10.f)/20.f)-20.f;
 return v;
}
using State=AudioProcessorValueTreeState;
State::ParameterLayout layout(){
 State::ParameterLayout l;
 auto num=[&](int i,const char* name,float a,float b,float v,float mid){
  NormalisableRange<float> range(a,b);range.setSkewForCentre(mid);
  l.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},name,range,v,
   AudioParameterFloatAttributes()
    .withStringFromValueFunction([i](float n,int){return displayValue(i,n);})
    .withValueFromStringFunction([i](const String& text){return parseValue(i,text);}))); 
 };
 auto menu=[&](int i,const char* name,StringArray labels,int d){
  l.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[i],1},name,labels,d));
 };
 num(0,"Output",-20,30,0,10);num(1,"Ratio",2,10,4,5);
 num(2,"Threshold",-40,20,-10,-20);menu(3,"Meter",{"IN","GR","OUT"},1);
 menu(4,"Sidechain HPF",{"Off","80 Hz","220 Hz"},0);
 num(5,"Attack ms",.5f,300,10,10);num(6,"Release s",.05f,10,.5f,.5f);
 menu(7,"Timing",{"Fixed","Fix/Man","Manual"},2);menu(8,"Sidechain",{"Int","Ext"},0);
 num(9,"Parallel %",0,100,100,50);return l;
}
struct Processor final:AudioProcessor{
 State state{*this,nullptr,"SKY1B",layout()};
 std::atomic<float>* values[10]{};
 std::atomic<float> level{-0.f};
 sky::Opto core;
 Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
  .withOutput("Output",AudioChannelSet::stereo(),true).withInput("Sidechain",AudioChannelSet::stereo(),false)){
  for(int i=0;i<10;++i)values[i]=state.getRawParameterValue(ids[i]);
 }
 float get(int i)const{return values[i]->load();}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{
  auto n=b.getMainInputChannelSet();
  return n==b.getMainOutputChannelSet()&&(n==AudioChannelSet::mono()||n==AudioChannelSet::stereo())&&b.getNumChannels(true,1)<=2;
 }
 void prepareToPlay(double rate,int)override{core.prepare(rate);}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
  ScopedNoDenormals guard;
  auto main=getBusBuffer(b,false,0);
  auto side=getBusBuffer(b,true,1);
  sky::Settings p{get(0),get(1),get(2),get(5),get(6),get(9),int(get(7)),int(get(4)),int(get(8))};
  core.process(main.getArrayOfWritePointers(),main.getNumChannels(),b.getNumSamples(),
               side.getArrayOfReadPointers(),side.getNumChannels(),p);
  auto m=core.meter;int mode=int(get(3));
  level.store(float(mode==1?-m.gr:18+20*std::log10(1e-12+1.570796327*(mode?m.out:m.in))));
 }
 const String getName()const override{return "OH SKY 1B";}
 bool acceptsMidi()const override{return false;}
 bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 0;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 void getStateInformation(MemoryBlock& dest)override{
  if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,dest);
 }
 void setStateInformation(const void* d,int len)override{
  if(auto xml=getXmlFromBinary(d,len))if(xml->hasTagName("SKY1B"))state.replaceState(ValueTree::fromXml(*xml));
 }
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
};
#include "Panel.h"
AudioProcessorEditor* Processor::createEditor(){return new Panel(*this);}
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
