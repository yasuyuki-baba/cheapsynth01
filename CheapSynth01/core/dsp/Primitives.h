#pragma once
#include "dsp/OutputFir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numbers>
namespace cs01 {
class LinearRamp {
   public:
    void reset(double rate, double seconds) {
        length = std::max(1, static_cast<int>(rate * seconds));
        remaining = 0;
    }
    void setCurrentAndTargetValue(float v) {
        current = target = v;
        remaining = 0;
    }
    void setTargetValue(float v) {
        if (v == target)
            return;
        target = v;
        remaining = length;
        increment = (target - current) / length;
    }
    float getNextValue() {
        if (remaining > 0) {
            current += increment;
            if (--remaining == 0)
                current = target;
        }
        return current;
    }

   private:
    float current = 0, target = 0, increment = 0;
    int length = 1, remaining = 0;
};
class Oscillator {
   public:
    void prepare(double rate) {
        sampleRate = rate;
        reset();
    }
    void setSampleRate(double rate) {
        remaining = static_cast<int>(std::lround(remaining * rate / sampleRate));
        sampleRate = rate;
        if (remaining > 0)
            step = (target - frequency) / remaining;
        else
            frequency = target;
        updatePhaseIncrement();
    }
    void initialise(std::function<double(double)> f) {
        waveform = std::move(f);
    }
    void setFrequency(double hz, bool immediate = false) {
        if (hz == target && !immediate)
            return;
        target = hz;
        if (immediate) {
            frequency = target;
            remaining = 0;
            updatePhaseIncrement();
        } else {
            remaining = std::max(1, static_cast<int>(sampleRate * .05));
            step = (target - frequency) / remaining;
        }
    }
    void reset() {
        phase = 0;
        frequency = target;
        remaining = 0;
        updatePhaseIncrement();
    }
    double processSample(double input = 0) {
        const double out = input + waveform(phase - std::numbers::pi);
        if (remaining > 0) {
            frequency += step;
            if (--remaining == 0)
                frequency = target;
            updatePhaseIncrement();
        }
        phase += phaseIncrement;
        if (!(phase >= 0.0 && phase < fullTurn))
            phase -= fullTurn * std::floor(phase / fullTurn);
        return out;
    }

   private:
    static constexpr double fullTurn = 2 * std::numbers::pi;

    void updatePhaseIncrement() {
        phaseIncrement = fullTurn * frequency / sampleRate;
    }

    std::function<double(double)> waveform = [](double p) { return std::sin(p); };
    double sampleRate = 44100, phase = 0, frequency = 440, target = 440, step = 0;
    double phaseIncrement = fullTurn * frequency / sampleRate;
    int remaining = 0;
};
class Biquad {
   public:
    void lowPass(double rate, double hz) {
        configure(rate, hz, false);
    }
    void highPass(double rate, double hz) {
        configure(rate, hz, true);
    }
    void firstOrderLowPass(double rate, double hz) {
        const double k = std::tan(std::numbers::pi * hz / rate);
        b0 = static_cast<float>(k / (1 + k));
        b1 = b0;
        b2 = 0;
        a1 = static_cast<float>((k - 1) / (k + 1));
        a2 = 0;
    }
    float processSample(float x) {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() {
        z1 = z2 = 0;
    }

   private:
    void configure(double rate, double hz, bool high) {
        const double w = 2 * std::numbers::pi * std::clamp(hz, 1.0, rate * .49) / rate;
        const double c = std::cos(w), alpha = std::sin(w) / std::sqrt(2.0), inv = 1 / (1 + alpha);
        b0 = static_cast<float>((high ? 1 + c : 1 - c) * .5 * inv);
        b1 = static_cast<float>((high ? -(1 + c) : 1 - c) * inv);
        b2 = b0;
        a1 = static_cast<float>(-2 * c * inv);
        a2 = static_cast<float>((1 - alpha) * inv);
    }
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
};
// Linear-phase Blackman FIR with a fixed 16-host-sample delay at every factor.
// Coefficients are built at construction, never in the audio callback. OFF uses
// only a matching delay, without filtering. The default 4x path retains its FIR.
class OutputConverter {
   public:
    static constexpr int factor = 4, taps = 129, latency = 16;
    static constexpr int maxStages = 4, maxTaps = 2 * latency * (1 << maxStages) + 1;
    explicit OutputConverter(OutputFir fir = OutputFir::Default)
        : selectedFir(detail::selectOutputFir(fir)) {
        for (int stage = 1; stage <= maxStages; ++stage) {
            const int count = 2 * latency * (1 << stage) + 1;
            const double fc = .45 / (1 << stage);
            double sum = 0;
            for (int i = 0; i < count; ++i) {
                const int n = i - (count - 1) / 2;
                const double sinc =
                    n == 0 ? 2 * fc
                           : std::sin(2 * std::numbers::pi * fc * n) / (std::numbers::pi * n);
                const double w = .42 - .5 * std::cos(2 * std::numbers::pi * i / (count - 1)) +
                                 .08 * std::cos(4 * std::numbers::pi * i / (count - 1));
                coefficients[stage][i] = sinc * w;
                sum += coefficients[stage][i];
            }
            for (auto& c : coefficients[stage])
                c /= sum;
        }
        coefficients[0][latency] = 1;
    }
    void setStages(int value) {
        stages = std::clamp(value, 0, maxStages);
        activeTaps = stages == 0 ? latency + 1 : 2 * latency * getFactor() + 1;
        reset();
    }
    int getFactor() const {
        return 1 << stages;
    }
    OutputFir getFir() const {
        return selectedFir.implementation;
    }
    void reset() {
        history.fill(0);
        cursor = 0;
    }
    void push(float sample) {
        history[cursor++] = sample;
        if (cursor == activeTaps)
            cursor = 0;
    }
    float output() const {
        if (stages == 0)
            return history[cursor];
        const auto& weights = coefficients[stages];
        if (selectedFir.kernel)
            return selectedFir.kernel(weights.data(), history.data(), activeTaps, cursor);
        double result = 0.0;
        int tap = 0;
        for (int index = cursor - 1; index >= 0; --index)
            result += weights[tap++] * history[index];
        for (int index = activeTaps - 1; index >= cursor; --index)
            result += weights[tap++] * history[index];
        return static_cast<float>(result);
    }

   private:
    std::array<std::array<double, maxTaps>, maxStages + 1> coefficients{};
    std::array<float, maxTaps> history{};
    detail::OutputFirSelection selectedFir;
    int cursor = 0, stages = 2, activeTaps = taps;
};
struct EnvelopeSettings {
    float attack = .1f, decay = .1f, sustain = .8f, release = .1f;
};
}  // namespace cs01
