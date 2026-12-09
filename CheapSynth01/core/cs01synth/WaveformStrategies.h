#pragma once

#include "dsp/Primitives.h"

#include "cs01synth/IWaveformStrategy.h"

#include <cmath>

namespace cs01::detail {
inline float wrapBlepPhase(float phase) {
    // Keep the general wrap for high notes at rates where phase can exceed a cycle per tick.
    if (phase >= 0.f && phase < 2.f)
        return phase >= 1.f ? phase - 1.f : phase;
    return static_cast<float>(std::fmod(static_cast<double>(phase), 1.0));
}

class BlepSaturator {
   public:
    explicit BlepSaturator(float drive)
        : drive(drive), high(std::tanh(drive)), low(std::tanh(-drive)) {}

    float operator()(float value) const {
        // BLEP only changes samples near the edges. The plateaus stay at ±1.
        if (value == 1.0f)
            return high;
        if (value == -1.0f)
            return low;
        return std::tanh(value * drive);
    }

   private:
    float drive, high, low;
};

inline const BlepSaturator pulseSaturator(1.5f);
inline const BlepSaturator pwmSaturator(1.3f);
}  // namespace cs01::detail

namespace {
float poly_blep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
}  // namespace

// Preserve empirical 44.1 kHz time constants, not hardware-calibrated values.
class WaveformTimeConstants {
   public:
    void update(float sampleRate) {
        if (sampleRate == cachedSampleRate || sampleRate <= 0.0f)
            return;
        cachedSampleRate = sampleRate;
        const double ratio = 44100.0 / sampleRate;
        triangleLeak = static_cast<float>(std::pow(static_cast<double>(0.9999f), ratio));
        triangleDcAmount =
            static_cast<float>(-std::expm1(std::log(1.0 - static_cast<double>(0.005f)) * ratio));
        sawLeak = static_cast<float>(std::pow(static_cast<double>(0.998f), ratio));
        pwmPole = static_cast<float>(std::pow(static_cast<double>(0.98f), ratio));
    }
    float triangleLeak = 0.9999f;
    float triangleDcAmount = 0.005f;
    float sawLeak = 0.998f;
    float pwmPole = 0.98f;

   private:
    float cachedSampleRate = 44100.0f;
};

/**
 * TriangleWaveformStrategy - Generates CS-01 style triangle wave
 */
class TriangleWaveformStrategy : public IWaveformStrategy {
   public:
    float generate(float masterSquare, float phase, float phaseIncrement, float sampleRate,
                   float& previousSample, cs01::Oscillator& pwmLfo) override {
        // Use internal state like other waveforms for independence
        timeConstants.update(sampleRate);
        triangleIntegrator += masterSquare * phaseIncrement * 8.0f;

        // Apply gentle leaky integration
        triangleIntegrator *= timeConstants.triangleLeak;

        // Simple DC blocker
        float output = triangleIntegrator - triangleDCBlocker;
        triangleDCBlocker +=
            (triangleIntegrator - triangleDCBlocker) * timeConstants.triangleDcAmount;

        // CS-01 triangle wave characteristics - proper amplitude
        float triangleWave = output * 1.2f;

        // Add slight harmonic coloration typical of CS-01
        triangleWave += std::sin(triangleWave * std::numbers::pi_v<float>) * 0.1f;

        return triangleWave;
    }

    void reset() override {
        triangleIntegrator = 0.0f;
        triangleDCBlocker = 0.0f;
    }

   private:
    float triangleIntegrator = 0.0f;
    WaveformTimeConstants timeConstants;
    float triangleDCBlocker = 0.0f;
};

/**
 * SawtoothWaveformStrategy - Generates CS-01 style sawtooth wave
 */
class SawtoothWaveformStrategy : public IWaveformStrategy {
   public:
    float generate(float masterSquare, float phase, float phaseIncrement, float sampleRate,
                   float& previousSample, cs01::Oscillator& pwmLfo) override {
        // Convert square to sawtooth using integration-like process
        timeConstants.update(sampleRate);
        sawtoothState += (masterSquare > 0 ? phaseIncrement : -phaseIncrement) * 2.0f;
        sawtoothState *= timeConstants.sawLeak;  // Decay to prevent buildup

        // CS-01 sawtooth wave characteristics with downward slope
        float sawValue = 1.0f - (phase * 2.0f) + sawtoothState * 0.1f;

        // Emphasize higher harmonics (CS-01 characteristic)
        return sawValue * 0.7f + std::sin(sawValue * std::numbers::pi_v<float>) * 0.3f;
    }

    void reset() override {
        sawtoothState = 0.0f;
    }

   private:
    float sawtoothState = 0.0f;
    WaveformTimeConstants timeConstants;
};

/**
 * SquareWaveformStrategy - Generates square wave directly from master
 */
class SquareWaveformStrategy : public IWaveformStrategy {
   public:
    float generate(float masterSquare, float phase, float phaseIncrement, float sampleRate,
                   float& previousSample, cs01::Oscillator& pwmLfo) override {
        // Use master square directly
        return masterSquare;
    }
};

/**
 * PulseWaveformStrategy - Generates narrow pulse wave with 12.5% (1/8) duty cycle
 */
class PulseWaveformStrategy : public IWaveformStrategy {
   public:
    static constexpr float defaultPulseWidth = 0.125f;

    float generate(float masterSquare, float phase, float phaseIncrement, float sampleRate,
                   float& previousSample, cs01::Oscillator& pwmLfo) override {
        // Generate pulse from master timing with 12.5% (1/8 counter state) duty cycle
        float t = phase;
        float pulseWidth = defaultPulseWidth;
        float value = (t < pulseWidth) ? 1.0f : -1.0f;

        // Apply poly_blep anti-aliasing
        value += poly_blep(t, phaseIncrement);
        value -= poly_blep(cs01::detail::wrapBlepPhase(t + (1.0f - pulseWidth)), phaseIncrement);

        // Apply analog-style saturation
        return cs01::detail::pulseSaturator(value);
    }
};

/**
 * PWMWaveformStrategy - Generates PWM wave with LFO modulation
 */
class PWMWaveformStrategy : public IWaveformStrategy {
   public:
    float generate(float masterSquare, float phase, float phaseIncrement, float sampleRate,
                   float& previousSample, cs01::Oscillator& pwmLfo) override {
        // Generate PWM from master timing with LFO modulation
        float pwmModulation = pwmLfo.processSample(0.0f);
        float pulseWidth = 0.5f + (pwmModulation * 0.4f);   // 10% to 90% range
        pulseWidth = std::clamp(pulseWidth, 0.05f, 0.95f);  // Safety clamp

        float t = phase;
        float value = (t < pulseWidth) ? 1.0f : -1.0f;

        // Apply poly_blep anti-aliasing
        value += poly_blep(t, phaseIncrement);
        value -= poly_blep(cs01::detail::wrapBlepPhase(t + (1.0f - pulseWidth)), phaseIncrement);

        // Apply analog-style saturation with PWM character
        value = cs01::detail::pwmSaturator(value);

        // Subtle high-frequency roll-off
        timeConstants.update(sampleRate);
        previousSample =
            previousSample * timeConstants.pwmPole + value * (1.0f - timeConstants.pwmPole);
        return value * 0.9f + previousSample * 0.1f;
    }

   private:
    WaveformTimeConstants timeConstants;
};
