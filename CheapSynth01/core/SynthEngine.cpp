#include "SynthEngine.h"
SynthEngine::SynthEngine(cs01::ParameterState& p, cs01::OutputFir fir)
    : parameters(p),
      vco(p),
      eg(p),
      lfo(p),
      midi(p),
      original(p),
      modern(p),
      vca(p),
      converter(fir) {
    midi.setSoundGenerator(vco.getSoundGenerator());
    midi.setEGProcessor(&eg);
}
void SynthEngine::prepare(double rate) {
    noteOwnership.reset();
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000)
        rate = 44100.0;  // Protect host reset callbacks from invalid/uninitialized rates.
    hostSampleRate = rate;
    oversamplingStages = static_cast<int>(parameters.get(cs01::Param::Oversampling));
    converter.setStages(oversamplingStages);
    lastOutput = transitionStart = 0;
    transitionRemaining = 0;
    transitionLength = std::max(32, static_cast<int>(rate * .005));
    const double internal = rate * converter.getFactor();
    vco.prepare(internal);
    eg.prepare(internal);
    lfo.prepare(internal);
    original.prepare(internal);
    modern.prepare(internal);
    vca.prepare(internal);
    midi.setSoundGenerator(vco.getSoundGenerator());
    midi.prepare(internal);
    converter.reset();
}
void SynthEngine::panic() {
    noteOwnership.reset();
    midi.reset();
    original.reset();
    modern.reset();
    vca.reset();
    converter.reset();
    lastOutput = transitionStart = 0;
    transitionRemaining = 0;
}
void SynthEngine::handleMidi(const cs01::MidiMessage& message) {
    noteOwnership.process(message, false, [this](auto event) { applyMidi(event); });
}
void SynthEngine::handleUiMidi(const cs01::MidiMessage& message) {
    noteOwnership.process(message, true, [this](auto event) { applyMidi(event); });
}
void SynthEngine::applyMidi(const cs01::MidiMessage& message) {
    updateOversampling();
    vco.applyPendingGeneratorChange();
    midi.setSoundGenerator(vco.getSoundGenerator());
    midi.handleMidiEvent(message);
    if (message.isAllSoundOff())
        panic();
}
void SynthEngine::updateOversampling() {
    const int requested = static_cast<int>(parameters.get(cs01::Param::Oversampling));
    if (requested == oversamplingStages)
        return;
    oversamplingStages = requested;
    converter.setStages(requested);
    const double internal = hostSampleRate * converter.getFactor();
    vco.setSampleRate(internal);
    eg.setSampleRate(internal);
    lfo.setSampleRate(internal);
    original.prepare(internal);
    modern.prepare(internal);
    vca.prepare(internal);
    transitionStart = lastOutput;
    transitionRemaining = transitionLength;
}
float SynthEngine::renderSample() {
    updateOversampling();
    // Only an active release needs its clock refreshed before a source switch.
    // The envelope reads the other controls when it advances below.
    const auto remainingRelease =
        eg.currentReleaseSamplesRemaining() > 0 ? eg.getReleaseSamplesRemaining() : 0;
    vco.getSoundGenerator()->setReleaseSamplesRemaining(static_cast<int>(remainingRelease));
    vco.applyPendingGeneratorChange();
    auto* const generator = vco.getSoundGenerator();
    midi.setSoundGenerator(generator);
    const bool pitchTarget = parameters.get(ParameterIds::lfoTarget) == 0;
    const bool originalFilter = parameters.get(ParameterIds::filterType) == 0;
    float output = 0;
    const int factor = converter.getFactor();
    for (int i = 0; i < factor; ++i) {
        const float modulation = lfo.processSample();
        const float envelope = eg.processSample();
        generator->setReleaseSamplesRemaining(
            static_cast<int>(eg.currentReleaseSamplesRemaining()));
        float audio = vco.processSample(pitchTarget ? modulation : 0);
        if (originalFilter)
            audio = original.processSample(audio, envelope, pitchTarget ? 0 : modulation);
        else
            audio = modern.processSample(audio, envelope, pitchTarget ? 0 : modulation);
        converter.push(vca.processSample(audio, envelope, eg.getNoteGate()));
        // Sample at the first internal tick; all factors have the same 16-frame delay.
        if (i == 0)
            output = converter.output();
    }
    if (transitionRemaining > 0) {
        const float mix = 1.f - static_cast<float>(--transitionRemaining) / transitionLength;
        output = transitionStart + (output - transitionStart) * mix;
    }
    lastOutput = output;
    return output;
}
