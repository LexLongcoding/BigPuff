#include "DistrhoPlugin.hpp"
#include "../dsp/Processor.h"
#include "../ui/PuffUI.h"
START_NAMESPACE_DISTRHO
class BigPuff : public Plugin {
    Params p; Processor proc;
public:
    BigPuff() : Plugin(pCount,0,0) { proc.prepare(getSampleRate(),p); }
protected:
    const char*getLabel() const override { return "BigPuff"; }
    const char*getDescription() const override { return "Circuit-modeled fuzz with nine selectable vintage component sets."; }
    const char*getMaker() const override { return "Big Puff"; }
    const char*getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(1,0,1); }
    void initAudioPort(bool input,uint32_t i,AudioPort&port) override { port.groupId=kPortGroupStereo; Plugin::initAudioPort(input,i,port); }
    void initParameter(uint32_t i,Parameter&q) override {
        q.hints=kParameterIsAutomatable;
        auto f=[&](const char*n,const char*s,float d,float a,float b,const char*u=""){ q.name=n;q.symbol=s;q.unit=u;q.ranges.def=d;q.ranges.min=a;q.ranges.max=b; };
        switch(i){
        case pSustain: f("Sustain","sustain",5,0,10); break; case pTone: f("Tone","tone",5,0,10); break; case pVolume: f("Volume","volume",5,0,10); break;
        case pToneBypass: f("Tone Bypass","tonebypass",0,0,1); q.hints|=kParameterIsBoolean|kParameterIsInteger; break;
        case pVersion: { f("Version","version",kDefaultVersion,0,kNumVersions-1); q.hints|=kParameterIsInteger; auto*e=new ParameterEnumerationValue[kNumVersions];
            for(int k=0;k<kNumVersions;k++){ e[k].value=k; e[k].label=String(kVersions[k].name)+" "+kVersions[k].year; } q.enumValues.count=kNumVersions; q.enumValues.restrictedMode=true; q.enumValues.values=e; } break;
        case pInTrim: f("Input Trim","intrim",0,-24,24,"dB"); break; case pOutTrim: f("Output Trim","outtrim",0,-24,24,"dB"); break;
        case pBypass: q.initDesignation(kParameterDesignationBypass); break;
        case pInMeter: f("Input Level","inlevel",0,0,4); q.hints=kParameterIsOutput; break; case pOutMeter: f("Output Level","outlevel",0,0,4); q.hints=kParameterIsOutput; break; }
    }
    float getParameterValue(uint32_t i) const override { switch(i){ case pSustain:return p.sustain;case pTone:return p.tone;case pVolume:return p.volume;case pToneBypass:return p.toneBypass;case pVersion:return p.version;case pInTrim:return p.inTrim;case pOutTrim:return p.outTrim;case pBypass:return p.bypass;case pInMeter:return std::min(4.f,proc.inPk.load());case pOutMeter:return std::min(4.f,proc.outPk.load()); } return 0; }
    void setParameterValue(uint32_t i,float v) override { switch(i){ case pSustain:p.sustain=v;break;case pTone:p.tone=v;break;case pVolume:p.volume=v;break;case pToneBypass:p.toneBypass=v>.5f;break;case pVersion:p.version=std::min(std::max((int)std::lround(v),0),kNumVersions-1);break;case pInTrim:p.inTrim=v;break;case pOutTrim:p.outTrim=v;break;case pBypass:p.bypass=v>.5f;break; } }
    void activate() override { proc.prepare(getSampleRate(),p); }
    void sampleRateChanged(double r) override { proc.prepare(r,p); }
    void run(const float**in,float**out,uint32_t n) override { proc.run(in,out,(int)n,p); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BigPuff)
};
Plugin*createPlugin(){ return new BigPuff(); }
END_NAMESPACE_DISTRHO
