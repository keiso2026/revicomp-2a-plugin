#include "PluginProcessor.h"
#include "PluginEditor.h"
ReviComp2AAudioProcessor::ReviComp2AAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"Parameters",createParameterLayout())
{
 bypassParameter=apvts.getRawParameterValue(bypassParameterID); peakReductionParameter=apvts.getRawParameterValue(peakReductionParameterID);
 gainParameter=apvts.getRawParameterValue(gainParameterID); modeParameter=apvts.getRawParameterValue(modeParameterID);
 mixParameter=apvts.getRawParameterValue(mixParameterID); presetParameter=apvts.getRawParameterValue(presetParameterID);
}
ReviComp2AAudioProcessor::~ReviComp2AAudioProcessor()=default;
juce::AudioProcessorValueTreeState::ParameterLayout ReviComp2AAudioProcessor::createParameterLayout()
{
 juce::AudioProcessorValueTreeState::ParameterLayout layout;
 auto pct=juce::AudioParameterFloatAttributes().withLabel("%").withStringFromValueFunction([](float v,int){return juce::String((int)std::lround(v))+" %";});
 layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{bypassParameterID,1},"Bypass",false));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{peakReductionParameterID,1},"Peak Reduction",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),30.0f,pct));
 auto gainRange=juce::NormalisableRange<float>(0.0f,40.0f,0.1f);
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{gainParameterID,1},"Gain",gainRange,0.0f,juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction([](float v,int){return juce::String(v,1)+" dB";})));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{modeParameterID,1},"Mode",juce::StringArray{"Compress","Limit"},0));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{mixParameterID,1},"Mix",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),100.0f,pct));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{presetParameterID,1},"Preset",juce::StringArray{"Init","Vocal Smooth","Vocal Upfront","Bass Levelling","Bass Firm","Acoustic Guitar Gentle","Piano Even","String Pad Smooth","Voiceover Steady","Broadcast Limit","Parallel Vocal Glow","Barely There"},0));
 return layout;
}
void ReviComp2AAudioProcessor::setParameterValue(const char* id,float v){ if(auto* p=apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }
namespace { const char* const snapIDs[]={ReviComp2AAudioProcessor::bypassParameterID,ReviComp2AAudioProcessor::peakReductionParameterID,ReviComp2AAudioProcessor::gainParameterID,ReviComp2AAudioProcessor::modeParameterID,ReviComp2AAudioProcessor::mixParameterID}; }
rc2a::ParameterSnapshot ReviComp2AAudioProcessor::captureParameterSnapshot(){ rc2a::ParameterSnapshot s; s.initialised=true; for(auto* id:snapIDs) if(auto* r=apvts.getRawParameterValue(id)) s.values[id]=r->load(); return s; }
void ReviComp2AAudioProcessor::applyParameterSnapshot(const rc2a::ParameterSnapshot& s){ if(!s.initialised) return; for(auto* id:snapIDs){ auto it=s.values.find(id); if(it!=s.values.end()) setParameterValue(id,it->second);} }
void ReviComp2AAudioProcessor::setActiveABSlot(int slot){ slot=juce::jlimit(0,1,slot); if(slot==activeABSlot) return; auto cur=captureParameterSnapshot(); (activeABSlot==0?abSlotA:abSlotB)=cur; activeABSlot=slot; auto& inc=(slot==0?abSlotA:abSlotB); if(!inc.initialised) inc=cur; else applyParameterSnapshot(inc); }
void ReviComp2AAudioProcessor::copyABSlotAToB(){ if(activeABSlot==0||!abSlotA.initialised) abSlotA=captureParameterSnapshot(); abSlotB=abSlotA; }
bool ReviComp2AAudioProcessor::saveUserPreset(const juce::String& n){ return rc2a::saveUserPreset(n,captureParameterSnapshot()); }
bool ReviComp2AAudioProcessor::loadUserPreset(const juce::String& n){ rc2a::ParameterSnapshot s; if(!rc2a::loadUserPreset(n,s)) return false; applyParameterSnapshot(s); return true; }
void ReviComp2AAudioProcessor::applyPresetIfChanged()
{
 const int p=(int)presetParameter->load(); if(lastPreset<0){lastPreset=p;return;} if(p==lastPreset) return; lastPreset=p;
 struct P{float pr; int mode; float gain; float mix;};
 static const P presets[12]={{30,0,0,100},{40,0,0,100},{60,0,0,100},{50,0,0,100},{45,1,0,100},{25,0,0,100},{35,0,0,100},{30,0,0,100},{55,1,0,100},{70,1,0,100},{80,0,0,50},{15,0,0,100}};
 const auto& pr=presets[juce::jlimit(0,11,p)];
 setParameterValue(peakReductionParameterID,pr.pr); setParameterValue(modeParameterID,(float)pr.mode);
 setParameterValue(gainParameterID,pr.gain); setParameterValue(mixParameterID,pr.mix);
}
void ReviComp2AAudioProcessor::prepareToPlay(double sr,int samplesPerBlock)
{
 currentSampleRate=sr; opto.reset(); lastGrDb=0.0f; meterGR=0.0f; currentGRdB.store(0.0f);
 oversampling.initProcessing((juce::uint32)juce::jmax(1,samplesPerBlock));
 wetBuffer.setSize(2, juce::jmax(1,samplesPerBlock));
 smoothedPeakReduction.reset(sr,0.005); smoothedGain.reset(sr,0.005); smoothedMix.reset(sr,0.005); smoothedBypassGain.reset(sr,0.04);
 smoothedPeakReduction.setCurrentAndTargetValue(peakReductionParameter->load());
 smoothedGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(gainParameter->load()));
 smoothedMix.setCurrentAndTargetValue(mixParameter->load()/100.0f);
 smoothedBypassGain.setCurrentAndTargetValue(bypassParameter->load()>0.5f?0.0f:1.0f);
 lastPreset=-1;
 setLatencySamples((int)std::ceil(oversampling.getLatencyInSamples()));
}
void ReviComp2AAudioProcessor::releaseResources(){}
bool ReviComp2AAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{ const auto& in=layouts.getMainInputChannelSet(); const auto& out=layouts.getMainOutputChannelSet(); return (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo()) && out==juce::AudioChannelSet::stereo(); }
void ReviComp2AAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
 juce::ScopedNoDenormals noDenormals;
 for(auto i=getTotalNumInputChannels(); i<getTotalNumOutputChannels(); ++i) buffer.clear(i,0,buffer.getNumSamples());
 applyPresetIfChanged();
 const int numIn=getTotalNumInputChannels(); const int numSamples=buffer.getNumSamples(); if(numIn<1||getTotalNumOutputChannels()<2) return;
 if(wetBuffer.getNumSamples()<numSamples) wetBuffer.setSize(2,numSamples);
 smoothedPeakReduction.setTargetValue(peakReductionParameter->load());
 smoothedGain.setTargetValue(juce::Decibels::decibelsToGain(gainParameter->load()));
 smoothedMix.setTargetValue(mixParameter->load()/100.0f);
 smoothedBypassGain.setTargetValue(bypassParameter->load()>0.5f?0.0f:1.0f);
 const bool limitMode=modeParameter->load()>0.5f;
 const float* inL=buffer.getReadPointer(0); const float* inR=numIn>1?buffer.getReadPointer(1):inL;
 // Pass 1: opto GR at base rate (linked stereo), fill wetBuffer.
 for(int n=0;n<numSamples;++n){
   const float pr=smoothedPeakReduction.getNextValue();
   const float dryL=inL[n], dryR=inR[n];
   const float detIn=std::max(std::abs(dryL),std::abs(dryR));
   const float env=opto.process(detIn, lastGrDb, currentSampleRate);
   const float detDb=juce::Decibels::gainToDecibels(env, -100.0f);
   const float grDb=rc2a::computeGainReductionDb(detDb, pr, limitMode);
   lastGrDb=grDb;
   // VU-like meter ballistics: fast fall (more GR), slower return.
   const float mCoeff = grDb < meterGR ? 0.05f : 0.005f;
   meterGR += mCoeff*(grDb-meterGR); if(n==numSamples-1) currentGRdB.store(meterGR);
   const float grGain=juce::Decibels::decibelsToGain(grDb);
   wetBuffer.setSample(0,n,dryL*grGain); wetBuffer.setSample(1,n,dryR*grGain);
 }
 // Pass 2: gentle saturation, 2x oversampled ONLY here.
 {
   juce::dsp::AudioBlock<float> block(wetBuffer.getArrayOfWritePointers(),2,(size_t)numSamples);
   auto up=oversampling.processSamplesUp(block);
   for(size_t i=0;i<up.getNumSamples();++i) for(int ch=0;ch<2;++ch){ float* d=up.getChannelPointer((size_t)ch); d[i]=rc2a::saturateSample(d[i]); }
   oversampling.processSamplesDown(block);
 }
 float* outL=buffer.getWritePointer(0); float* outR=buffer.getWritePointer(1);
 for(int n=0;n<numSamples;++n){
   const float mix=smoothedMix.getNextValue(); const float outGain=smoothedGain.getNextValue(); const float wetAmt=smoothedBypassGain.getNextValue();
   const float dryL=inL[n], dryR=inR[n];
   const float procL=(dryL*(1.0f-mix)+wetBuffer.getSample(0,n)*mix)*outGain;
   const float procR=(dryR*(1.0f-mix)+wetBuffer.getSample(1,n)*mix)*outGain;
   outL[n]=dryL*(1.0f-wetAmt)+procL*wetAmt;
   outR[n]=dryR*(1.0f-wetAmt)+procR*wetAmt;
 }
}
juce::AudioProcessorEditor* ReviComp2AAudioProcessor::createEditor(){ return new ReviComp2AAudioProcessorEditor(*this); }
void ReviComp2AAudioProcessor::getStateInformation(juce::MemoryBlock& dest){ if(auto state=apvts.copyState(); state.isValid()){ juce::ValueTree ab("ABState"); ab.setProperty("activeSlot",activeABSlot,nullptr); ab.setProperty("slotA",rc2a::snapshotToJSONString(abSlotA),nullptr); ab.setProperty("slotB",rc2a::snapshotToJSONString(abSlotB),nullptr); state.addChild(ab,-1,nullptr); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest);} }
void ReviComp2AAudioProcessor::setStateInformation(const void* data,int size){ std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size)); if(xml!=nullptr&&xml->hasTagName(apvts.state.getType())){ auto tree=juce::ValueTree::fromXml(*xml); auto ab=tree.getChildWithName("ABState"); abSlotA={}; abSlotB={}; activeABSlot=0; if(ab.isValid()){ abSlotA=rc2a::snapshotFromJSONString(ab.getProperty("slotA","").toString()); abSlotB=rc2a::snapshotFromJSONString(ab.getProperty("slotB","").toString()); activeABSlot=juce::jlimit(0,1,(int)ab.getProperty("activeSlot",0)); } apvts.replaceState(tree); lastPreset=-1; } }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new ReviComp2AAudioProcessor(); }
