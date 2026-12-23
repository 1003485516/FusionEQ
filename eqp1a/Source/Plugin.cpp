#include <juce_audio_processors/juce_audio_processors.h>
#include "OH_EQP1A.h"
using namespace juce;
using Tree = AudioProcessorValueTreeState;
static const char* ids[] = {"lfBoost","lfAtten","hfBoost","hfAtten","hfCutFreq","lowFreq","bandwidth","highFreq","engaged","power"};
static Tree::ParameterLayout parameters(){
    Tree::ParameterLayout p;
    auto dial=[&](int i,const char* name,float def=0.f){
        p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},name,NormalisableRange<float>(0.f,10.f),def));
    };
    auto freq=[&](int i,const char* name,StringArray choices,int def){
        p.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[i],1},name,choices,def));
    };
    dial(0,"LF Boost"); dial(1,"LF Atten"); dial(2,"HF Boost"); dial(3,"HF Atten");
    freq(4,"HF Atten kHz",{"5","10","20"},1);
    freq(5,"Low Hz",{"20","30","60","100"},2);
    dial(6,"Bandwidth",5.f);
    freq(7,"High kHz",{"3","4","5","8","10","12","16"},3);
    for(int i=8;i<10;++i)
        p.add(std::make_unique<AudioParameterBool>(ParameterID{ids[i],1},i==8?"EQ In":"Power",true));
    return p;
}
class Processor final : public AudioProcessor {
    oh::EQP1A eq;
    std::atomic<float>* raw[10]{};
    oh::Settings snapshot() const {
        auto v=[this](int i){return raw[i]->load(std::memory_order_relaxed);};
        return {v(0),v(1),v(2),v(3),int(v(4)),int(v(5)),v(6),int(v(7)),v(8)>.5f,v(9)>.5f};
    }
    void run(AudioBuffer<float>& b,bool bypass){
        ScopedNoDenormals guard;
        auto p=snapshot(); if(bypass)p.power=false;
        if(b.getNumChannels() && b.getNumSamples())
            eq.process(b.getWritePointer(0),b.getNumChannels()>1?b.getWritePointer(1):nullptr,b.getNumSamples(),p);
    }
public:
    Tree tree{*this,nullptr,"OHState",::parameters()};
    Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
        for(int i=0;i<10;i++)raw[i]=tree.getRawParameterValue(ids[i]);
    }
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        auto s=b.getMainInputChannelSet();
        return s==b.getMainOutputChannelSet()&&(s==AudioChannelSet::mono()||s==AudioChannelSet::stereo());
    }
    void prepareToPlay(double fs,int)override{setLatencySamples(eq.prepare(fs,snapshot())?oh::EQP1A::latencySamples:0);}
    void releaseResources()override{eq.reset();}
    void reset()override{eq.reset();}
    void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{run(b,false);}
    void processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&)override{run(b,true);}
    const String getName()const override{return "OH EQP-1A";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 0.5;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return "Default";}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& b)override{
        if(auto x=tree.copyState().createXml())copyXmlToBinary(*x,b);
    }
    void setStateInformation(const void* data,int size)override{
        if(auto x=getXmlFromBinary(data,size))if(x->hasTagName("OHState"))tree.replaceState(ValueTree::fromXml(*x));
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
#ifdef OH_PANEL
#include "Rack.h"
AudioProcessorEditor* Processor::createEditor(){return new Rack(*this);}
#else
AudioProcessorEditor* Processor::createEditor(){return new GenericAudioProcessorEditor(*this);}
#endif
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
