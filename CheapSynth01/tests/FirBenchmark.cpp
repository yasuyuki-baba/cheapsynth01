#include "SynthEngine.h"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>

namespace {
constexpr int sampleRate = 48000;
constexpr int blockSize = 64;
constexpr int blockCount = 4096;

struct Scenario {
    const char* name;
    float filter;
    float resonance;
    bool note;
    float waveform = 1;
    float feet = 2;
    float lfoTarget = 0;
    float modulation = 0;
    bool liveEdits = false;
};

constexpr Scenario scenarios[] = {{"idle", 0, .2f, false},
                                  {"original", 0, .2f, true},
                                  {"modern", 1, .2f, true},
                                  {"modern-high", 1, 1.f, true},
                                  {"filter-lfo", 1, .65f, true, 1, 2, 1, .35f},
                                  {"triangle", 0, .2f, true, 0},
                                  {"square", 0, .2f, true, 2},
                                  {"pulse", 0, .2f, true, 3},
                                  {"pwm-vibrato", 0, .2f, true, 4, 2, 0, .15f},
                                  {"noise", 1, .2f, true, 1, 4},
                                  {"live-controls", 1, .7f, true, 1, 2, 1, .25f, true}};

void measure(cs01::OutputFir fir, const char* kernel, int stages, const Scenario& scenario) {
    cs01::ParameterState parameters;
    parameters.set(cs01::Param::Oversampling, static_cast<float>(stages));
    parameters.set(cs01::Param::FilterType, scenario.filter);
    parameters.set(cs01::Param::Cutoff, 2200.f);
    parameters.set(cs01::Param::Resonance, scenario.resonance);
    parameters.set(cs01::Param::WaveType, scenario.waveform);
    parameters.set(cs01::Param::Feet, scenario.feet);
    parameters.set(cs01::Param::LfoTarget, scenario.lfoTarget);
    parameters.set(cs01::Param::ModDepth, scenario.modulation);
    SynthEngine engine(parameters, fir);
    engine.prepare(sampleRate);
    if (scenario.note)
        engine.handleMidi({0x90, 60, 100});
    for (int i = 0; i < sampleRate; ++i)
        engine.renderSample();

    std::array<double, blockCount> times{};
    std::array<float, blockSize> samples{};
    std::uint64_t checksum = 0;
    for (int block = 0; block < blockCount; ++block) {
        if (scenario.liveEdits) {
            parameters.set(cs01::Param::Cutoff, 1600.f + 70.f * (block % 32));
            parameters.set(cs01::Param::Resonance, .7f + .01f * (block % 31));
            parameters.set(cs01::Param::Volume, .2f + .02f * (block % 32));
            parameters.set(cs01::Param::Pitch, .05f * (block % 31) - .75f);
            if (block % 32 == 8)
                engine.handleMidi({0x80, 60, 0});
            if (block % 32 == 24)
                engine.handleMidi({0x90, 60, 100});
        }
        const auto start = std::chrono::steady_clock::now();
        for (float& sample : samples)
            sample = engine.renderSample();
        times[block] =
            std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start)
                .count();
        for (float sample : samples)
            checksum = checksum * 31 + std::bit_cast<std::uint32_t>(sample);
    }

    std::sort(times.begin(), times.end());
    const double median = (times[blockCount / 2 - 1] + times[blockCount / 2]) / 2;
    const double p99 = times[(99 * blockCount + 99) / 100 - 1];
    std::cout << kernel << ',' << (1 << stages) << ',' << scenario.name << ',' << std::fixed
              << std::setprecision(2) << median << ',' << p99 << ',' << std::hex << checksum
              << std::dec << '\n';
}
}  // namespace

int main() {
    using cs01::OutputFir;
    struct Mode {
        OutputFir fir;
        const char* label;
        bool available;
    };
    const Mode modes[] = {
        {OutputFir::Sse2, "sse2",
         cs01::OutputConverter(OutputFir::Sse2).getFir() == OutputFir::Sse2},
        {OutputFir::Avx2, "avx2",
         cs01::OutputConverter(OutputFir::Avx2).getFir() == OutputFir::Avx2},
        {OutputFir::Neon, "neon",
         cs01::OutputConverter(OutputFir::Neon).getFir() == OutputFir::Neon},
    };

    std::cout << "fir,factor,scenario,median_us,p99_us,checksum\n";
    for (int stages : {0, 2, 4}) {
        for (const auto& scenario : scenarios) {
            measure(OutputFir::Scalar, "scalar", stages, scenario);
            for (const auto& mode : modes)
                if (stages > 0 && mode.available)
                    measure(mode.fir, mode.label, stages, scenario);
        }
    }
}
