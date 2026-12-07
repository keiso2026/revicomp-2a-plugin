#pragma once
#include <JuceHeader.h>
#include <cmath>
// Core DSP helpers for ReviComp 2A, shared by processor and tests.
// Optical (T4B-style) levelling: fixed ~10 ms attack, two-stage
// history-dependent release. Saturation is a gentle tanh tube-style
// curve; the processor applies it in a 2x oversampled stage only.
namespace rc2a
{
inline float saturateSample (float x)
{
    // Gentle: drive 1.2, normalised so 0.5 in is near unity-ish.
    return std::tanh (1.2f * x) / std::tanh (1.2f * 0.5f) * 0.5f;
}
// Peak Reduction lowers the effective threshold.
// PR 0% -> threshold -6 dBFS (a 0.5-amplitude sine gives no GR),
// PR 100% -> threshold -30 dBFS.
inline float thresholdDbForPeakReduction (float peakReductionPercent)
{
    return -6.0f - juce::jlimit (0.0f, 100.0f, peakReductionPercent) * 0.24f;
}
inline float computeGainReductionDb (float detectorDb, float peakReductionPercent, bool limitMode)
{
    if (peakReductionPercent <= 0.0f) return 0.0f;
    const float over = detectorDb - thresholdDbForPeakReduction (peakReductionPercent);
    if (over <= 0.0f) return 0.0f;
    const float ratio = limitMode ? 20.0f : 3.0f;
    return -over * (1.0f - 1.0f / ratio);
}
// Optical cell state: two release branches plus a memory charge.
//  - fast branch: half-recovery in ~60 ms (tau = 60ms / ln2)
//  - slow branch: tau 0.5 s .. 4.0 s, driven by the memory charge
//  - memory charge: builds up with depth x duration of recent GR
//    (charge tau ~1.2 s scaled by GR depth) and decays with a ~4 s
//    tau when no GR is happening. This is the optical memory.
struct OptoCell
{
    static constexpr float attackSeconds = 0.010f;
    static constexpr float fastTauSeconds = 0.060f / 0.69314718f; // ~86.6 ms
    float envFast = 0.0f;
    float envSlow = 0.0f;
    float memory = 0.0f; // 0..1
    void reset() { envFast = 0.0f; envSlow = 0.0f; memory = 0.0f; }
    float slowTauSeconds() const { return 0.5f + memory * 3.5f; }
    // Advance one sample. level = linked stereo peak (linear, >= 0).
    // currentGrDb = GR (<= 0) computed from the previous envelope, used
    // to charge the memory. Returns the combined detector envelope.
    float process (float level, float currentGrDb, double sampleRate)
    {
        const float dt = (float) (1.0 / sampleRate);
        // Memory charge / decay.
        const float depth = juce::jlimit (0.0f, 1.0f, -currentGrDb / 15.0f);
        if (depth > 0.001f)
            memory += depth * (1.0f - memory) * dt / 1.2f;
        else
            memory *= std::exp (-dt / 4.0f);
        memory = juce::jlimit (0.0f, 1.0f, memory);
        const float atk = std::exp (-dt / attackSeconds);
        if (level > envFast) envFast = atk * envFast + (1.0f - atk) * level;
        else                 envFast *= std::exp (-dt / fastTauSeconds);
        if (level > envSlow) envSlow = atk * envSlow + (1.0f - atk) * level;
        else                 envSlow *= std::exp (-dt / slowTauSeconds());
        return 0.5f * envFast + 0.5f * envSlow;
    }
};
} // namespace rc2a
