#include "cs01synth/YM10150.h"

#include "cs01synth/WaveformStrategies.h"

#include <cmath>

namespace {
constexpr float masterDrive = 1.2f;
const cs01::detail::BlepSaturator masterSaturator(masterDrive);
}  // namespace

float YM10150::generateSample(float finalPitch, float sampleRate, float& phase,
                              cs01::Oscillator& pwmLfo) {
    if (finalPitch != previousPitch || sampleRate != previousSampleRate) {
        const float frequency =
            440.0f *
            static_cast<float>(std::exp2(static_cast<double>((finalPitch - 69.0f) / 12.0f)));
        cachedIncrement = frequency / sampleRate;
        previousPitch = finalPitch;
        previousSampleRate = sampleRate;
    }
    float masterSquare = 0.0f;
    if (needsMasterSquare) {
        masterSquare = phase < 0.5f ? 1.0f : -1.0f;
        masterSquare += poly_blep(phase, cachedIncrement);
        masterSquare -= poly_blep(cs01::detail::wrapBlepPhase(phase + 0.5f), cachedIncrement);
        if (needsMasterAmplitude)
            masterSquare = masterSaturator(masterSquare);
    }

    // Update phase for next sample
    phase += cachedIncrement;
    if (phase >= 1.0f)
        phase -= 1.0f;

    const float value = selected->generate(masterSquare, phase, cachedIncrement, sampleRate,
                                           previousSample, pwmLfo);
    return std::tanh(value * masterDrive);
}

YM10150::YM10150() = default;

IWaveformStrategy* YM10150::strategyFor(Waveform waveform) noexcept {
    switch (waveform) {
        case Waveform::Triangle:
            return &triangle;
        case Waveform::Sawtooth:
            return &sawtooth;
        case Waveform::Square:
            return &square;
        case Waveform::Pulse:
            return &pulse;
        case Waveform::Pwm:
            return &pwm;
    }
    return &sawtooth;
}

void YM10150::selectWaveform(Waveform waveform) {
    if (previous == waveform)
        return;
    selected->reset();
    selected = strategyFor(waveform);
    // Pulse and PWM use the clock phase directly. Saw only uses the square's sign.
    needsMasterSquare = selected != &pulse && selected != &pwm;
    needsMasterAmplitude = selected == &triangle || selected == &square;
    previous = waveform;
}
void YM10150::reset() {
    previousSample = 0.0f;
    triangle.reset();
    sawtooth.reset();
    square.reset();
    pulse.reset();
    pwm.reset();
}
