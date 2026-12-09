#pragma once

#include "cs01synth/IG05630BehavioralModel.h"
#include "cs01synth/VCFCircuitSettings.h"

// Circuit boundary for Modern, analogous to CS01VCFCircuit in Original.
// External coupling is currently unity: no uncalibrated stages are added.
class CS01IIVCFCircuit {
   public:
    void prepare(double sampleRate);
    void reset();
    void setCutoffFrequency(float frequency);
    void setResonance(float resonance);
    float processSample(int channel, float sample);

   private:
    IG05630BehavioralModel model{cs01::ModernVCFCircuitSettings::feedback(0.0f)};
    float maximumCutoff = 20000.0f;
    float appliedResonance = -1.0f;
};
