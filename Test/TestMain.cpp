// Headless DSP sanity tests for ReviComp 2A.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/ParameterSnapshot.h"
#include "../Source/OptoDSP.h"
#include <cmath>
#include <cstdio>
namespace {
constexpr double SR = 48000.0;
void setParam (ReviComp2AAudioProcessor& p, const char* id, float v) { if (auto* pr = p.getValueTreeState().getParameter (id)) pr->setValueNotifyingHost (pr->convertTo0to1 (v)); }
float getParam (ReviComp2AAudioProcessor& p, const char* id) { return p.getValueTreeState().getRawParameterValue (id)->load(); }
struct Run { double peak=0, rms=0; bool finite=true; float finalGR=0; };
// Renders a sine (amp 0 = silence) into an already-prepared processor,
// keeping its DSP state across calls.
Run render (ReviComp2AAudioProcessor& proc, double seconds, double freq, double amp, long long& sampleIdx)
{
    const int bs=512; int blocks=(int)std::ceil(seconds*SR/bs); juce::AudioBuffer<float> buf(2,bs); juce::MidiBuffer m; Run r; double sum=0; long long tot=0;
    for(int b=0;b<blocks;++b){ buf.clear(); for(int n=0;n<bs;++n){ float s=(float)(amp*std::sin(2*3.141592653589793*freq*sampleIdx/SR)); buf.setSample(0,n,s); buf.setSample(1,n,s); ++sampleIdx; } proc.processBlock(buf,m); for(int n=0;n<bs;++n){ float l=buf.getSample(0,n); if(!std::isfinite(l)) r.finite=false; r.peak=std::max(r.peak,(double)std::abs(l)); sum+=(double)l*l; ++tot; } }
    r.rms=std::sqrt(sum/(double)std::max<long long>(1,tot)); r.finalGR=proc.getCurrentGRdB(); return r;
}
ReviComp2AAudioProcessor* makeProc (float pr, int mode)
{
    auto* p=new ReviComp2AAudioProcessor(); p->prepareToPlay(SR,512);
    setParam(*p, ReviComp2AAudioProcessor::peakReductionParameterID, pr);
    setParam(*p, ReviComp2AAudioProcessor::modeParameterID, (float)mode);
    return p;
}
}
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit; int failures=0;
    auto check=[&failures](bool ok,const char* what){ std::printf("%s: %s\n", ok?"PASS":"FAIL", what); if(!ok) ++failures; };
    // GR increases with Peak Reduction; finite render
    { long long i1=0,i2=0; auto* p1=makeProc(20,0); auto r1=render(*p1,1.0,440,0.5,i1); float m1=p1->getMemoryCharge(); delete p1;
      auto* p2=makeProc(80,0); auto r2=render(*p2,1.0,440,0.5,i2); delete p2;
      std::printf("GR PR20=%.2f dB PR80=%.2f dB\n", r1.finalGR, r2.finalGR);
      check(r1.finite&&r2.finite,"renders finite (no NaN/inf)");
      check(r2.finalGR < r1.finalGR-2.0f,"GR increases with Peak Reduction (>2 dB more)");
      (void)m1; }
    // Compress vs Limit
    { long long i1=0,i2=0; auto* p1=makeProc(60,0); auto r1=render(*p1,1.0,440,0.5,i1); delete p1;
      auto* p2=makeProc(60,1); auto r2=render(*p2,1.0,440,0.5,i2); delete p2;
      std::printf("GR Compress=%.2f dB Limit=%.2f dB\n", r1.finalGR, r2.finalGR);
      check(r2.finalGR < r1.finalGR-0.8f,"Limit gives more GR than Compress (>0.8 dB)"); }
    // Optical memory: short burst vs long deep burst, then silence.
    // Measure GR 0.5 s and 1.0 s after the burst ends.
    float shortGRend=0, shortGR05=0, shortGR10=0, shortMem=0;
    { long long idx=0; auto* p=makeProc(80,0); auto rb=render(*p,0.1,440,0.9,idx); shortGRend=rb.finalGR; shortMem=p->getMemoryCharge();
      auto r05=render(*p,0.5,440,0.0,idx); shortGR05=r05.finalGR;
      auto r10=render(*p,0.5,440,0.0,idx); shortGR10=r10.finalGR; delete p; }
    float longGRend=0, longGR05=0, longGR10=0, longMem=0;
    { long long idx=0; auto* p=makeProc(80,0); auto rb=render(*p,3.0,440,0.9,idx); longGRend=rb.finalGR; longMem=p->getMemoryCharge();
      auto r05=render(*p,0.5,440,0.0,idx); longGR05=r05.finalGR;
      auto r10=render(*p,0.5,440,0.0,idx); longGR10=r10.finalGR; delete p; }
    std::printf("Optical memory: charge short=%.3f long=%.3f\n", shortMem, longMem);
    std::printf("GR at burst end: short=%.2f long=%.2f dB\n", shortGRend, longGRend);
    std::printf("GR +0.5s silence: short=%.2f long=%.2f dB (diff %.2f)\n", shortGR05, longGR05, shortGR05-longGR05);
    std::printf("GR +1.0s silence: short=%.2f long=%.2f dB (diff %.2f)\n", shortGR10, longGR10, shortGR10-longGR10);
    check(longMem > shortMem + 0.3f,"optical memory charge is much higher after long deep burst");
    check(shortGR05 > shortGRend + 3.0f,"short burst: GR recovers substantially within 0.5 s (fast component)");
    check(longGR05 < shortGR05 - 1.5f,"history dependence: GR lingers >1.5 dB more at +0.5 s after long burst");
    check(longGR10 < shortGR10 - 1.5f,"history dependence: GR lingers >1.5 dB more at +1.0 s after long burst");
    // Bypass dry-only
    { long long idx=0; auto* p=makeProc(80,0); setParam(*p,ReviComp2AAudioProcessor::bypassParameterID,1.0f); auto r=render(*p,1.0,440,0.5,idx); std::printf("Bypass rms=%.4f (dry sine rms=%.4f)\n",r.rms,0.5/std::sqrt(2.0)); check(r.finite && std::abs(r.rms-0.5/std::sqrt(2.0))<0.02,"bypass is dry-only (output RMS = dry RMS)"); delete p; }
    // Pure-function checks
    check(rc2a::computeGainReductionDb(-6.0f,0.0f,false)==0.0f,"PR 0% gives no GR");
    check(rc2a::computeGainReductionDb(-1.0f,60.0f,true) < rc2a::computeGainReductionDb(-1.0f,60.0f,false)-0.5f,"pure GR function: Limit > Compress");
    check(std::abs(rc2a::saturateSample(0.0f))<1.0e-6f,"saturation passes zero");
    // Factory presets
    { ReviComp2AAudioProcessor p; p.prepareToPlay(SR,512); juce::AudioBuffer<float> buf(2,512); juce::MidiBuffer mm; buf.clear(); p.processBlock(buf,mm);
      setParam(p,ReviComp2AAudioProcessor::presetParameterID,9.0f); buf.clear(); p.processBlock(buf,mm);
      check(getParam(p,ReviComp2AAudioProcessor::modeParameterID)>0.5f && std::abs(getParam(p,ReviComp2AAudioProcessor::peakReductionParameterID)-70.0f)<0.1f,"Broadcast Limit preset applies Limit + PR 70%");
      setParam(p,ReviComp2AAudioProcessor::presetParameterID,10.0f); buf.clear(); p.processBlock(buf,mm);
      check(std::abs(getParam(p,ReviComp2AAudioProcessor::mixParameterID)-50.0f)<0.1f && std::abs(getParam(p,ReviComp2AAudioProcessor::peakReductionParameterID)-80.0f)<0.1f,"Parallel Vocal Glow preset applies PR 80% + Mix 50%"); }
    // Snapshot / user preset / A-B
    { rc2a::ParameterSnapshot s; s.initialised=true; s.values["peakReduction"]=55.0f; s.values["gain"]=12.0f; auto rt=rc2a::snapshotFromJSONString(rc2a::snapshotToJSONString(s)); check(rt==s,"snapshot JSON round-trip preserves all values"); check(!rc2a::snapshotFromJSONString("").initialised,"empty JSON yields uninitialised snapshot"); }
    { const juce::String tn="__TestRoundTrip__"; rc2a::ParameterSnapshot s; s.initialised=true; s.values["peakReduction"]=42.0f;
      check(rc2a::saveUserPreset(tn,s),"user preset file saves"); check(rc2a::userPresetExists(tn),"user preset exists after save");
      rc2a::ParameterSnapshot ld; bool ok=rc2a::loadUserPreset(tn,ld); check(ok&&ld==s,"user preset file round-trip preserves values");
      check(rc2a::listUserPresetNames().contains(tn),"user preset appears in name list");
      check(rc2a::deleteUserPreset(tn)&&!rc2a::userPresetExists(tn),"user preset deletes");
      check(rc2a::sanitiseUserPresetName("a/b:c")=="a-b-c","preset name sanitiser strips path characters"); }
    { ReviComp2AAudioProcessor p; setParam(p,ReviComp2AAudioProcessor::peakReductionParameterID,70.0f); p.setActiveABSlot(1);
      check(p.getActiveABSlot()==1,"A/B: active slot switches to B"); check(std::abs(getParam(p,ReviComp2AAudioProcessor::peakReductionParameterID)-70.0f)<0.1f,"A/B: first switch to B keeps current settings");
      setParam(p,ReviComp2AAudioProcessor::peakReductionParameterID,25.0f); p.setActiveABSlot(0);
      check(std::abs(getParam(p,ReviComp2AAudioProcessor::peakReductionParameterID)-70.0f)<0.1f,"A/B: switching back restores A");
      p.setActiveABSlot(1); check(std::abs(getParam(p,ReviComp2AAudioProcessor::peakReductionParameterID)-25.0f)<0.1f,"A/B: B edits auto-kept");
      juce::MemoryBlock st; p.getStateInformation(st); ReviComp2AAudioProcessor p2; p2.setStateInformation(st.getData(),(int)st.getSize());
      check(p2.getActiveABSlot()==1 && p2.getABSlot(0).initialised && std::abs(p2.getABSlot(0).values.at("peakReduction")-70.0f)<0.1f,"A/B: slots survive state save/load"); }
    { ReviComp2AAudioProcessor p; setParam(p,ReviComp2AAudioProcessor::peakReductionParameterID,66.0f); p.copyABSlotAToB();
      check(p.getActiveABSlot()==0 && p.getABSlot(1).initialised && std::abs(p.getABSlot(1).values.at("peakReduction")-66.0f)<0.1f,"A->B copy: uninitialised A seeds from live and copies to B");
      setParam(p,ReviComp2AAudioProcessor::peakReductionParameterID,10.0f); check(std::abs(p.getABSlot(1).values.at("peakReduction")-66.0f)<0.1f,"A->B copy: later edits do not alter stored B");
      p.setActiveABSlot(1); check(std::abs(getParam(p,ReviComp2AAudioProcessor::peakReductionParameterID)-66.0f)<0.1f,"A->B copy: switching to B applies copied values"); }
    std::printf(failures==0?"ALL TESTS PASSED\n":"%d TEST(S) FAILED\n",failures); return failures==0?0:1;
}
