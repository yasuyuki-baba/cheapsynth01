#include "cs01synth/CS01IIVCFCircuit.h"

#include "dsp/Primitives.h"

#include <cmath>

void CS01IIVCFCircuit::prepare(double sampleRate) {
    maximumCutoff = std::min(20000.0f, static_cast<float>(sampleRate) * 0.49f);
    model.prepare(sampleRate);
}

void CS01IIVCFCircuit::reset() {
    model.reset();
}

void CS01IIVCFCircuit::setCutoffFrequency(float frequency) {
    if (!std::isfinite(frequency))
        frequency = 1000.0f;
    model.setCutoffFrequency(cs01::ModernVCFCircuitSettings::internalCutoff(
        std::clamp(frequency, 20.0f, maximumCutoff), maximumCutoff));
}

void CS01IIVCFCircuit::setResonance(float resonance) {
    resonance = std::isfinite(resonance) ? std::clamp(resonance, 0.0f, 1.0f) : 0.0f;
    if (resonance == appliedResonance)
        return;
    appliedResonance = resonance;
    model.setFeedback(cs01::ModernVCFCircuitSettings::playingFeedback(resonance),
                      cs01::ModernVCFCircuitSettings::feedbackLimiting(resonance));
}

float CS01IIVCFCircuit::processSample(int channel, float sample) {
    (void)channel;  // The circuit is monophonic.
    return model.processSample(sample);
}
