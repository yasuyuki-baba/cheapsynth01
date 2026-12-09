#include "CheapSynth01.h"
#include "Utf8Path.h"
#include "ParameterSetup.h"
#include "IPlug_include_in_plug_src.h"
#include "IPlugPaths.h"
#include <algorithm>
#include <limits>
#include <cstring>
#include <cstdlib>
using namespace iplug;
namespace {
std::filesystem::path userPresetDirectory() {
#ifdef OS_MAC
    WDL_String home;
    UserHomePath(home);
    return std::filesystem::path(home.Get()) / "Library" / "Application Support" / "CheapSynth01" /
           "UserPresets";
#elif defined OS_WIN
    const char* roaming = std::getenv("APPDATA");
    if (roaming && *roaming)
        return cs01::utf8Path(roaming) / "CheapSynth01" / "UserPresets";
#elif defined OS_LINUX
    const char* data = std::getenv("XDG_DATA_HOME");
    if (data && *data && cs01::utf8Path(data).is_absolute())
        return cs01::utf8Path(data) / "CheapSynth01" / "UserPresets";
    const char* home = std::getenv("HOME");
    if (home && *home)
        return cs01::utf8Path(home) / ".local" / "share" / "CheapSynth01" / "UserPresets";
#endif
    return {};
}
std::vector<PreparedProgram> initialHostCatalogue() {
    cs01::ParameterState parameters;
    ProgramManager programs(parameters);
    programs.setUserDirectory(userPresetDirectory());
    return programs.preparePrograms();
}
}  // namespace
CheapSynth01::CheapSynth01(const InstanceInfo& info) : CheapSynth01(info, initialHostCatalogue()) {}
CheapSynth01::CheapSynth01(const InstanceInfo& info, std::vector<PreparedProgram> catalogue)
    : cs01::PluginAPI(info, MakeConfig(cs01::parameterCount, static_cast<int>(catalogue.size()))),
      hostPrograms(std::make_unique<cs01::HostProgramBank>(std::move(catalogue))) {
    for (int i = 0; i < cs01::parameterCount; ++i)
        cs01::initializeHostParameter(*GetParam(i), static_cast<cs01::Param>(i));
    programs.setBeforePatchCommit([this] { hostPrograms->cancel(); });
    programs.setUserDirectory(userPresetDirectory());
    programs.setCurrentProgram(0);
    syncParameters();
#if IPLUG_DSP
    parameters.tryCopyTo(renderParameters);
#endif
    // Host metadata is immutable for the lifetime of this instance. A host may
    // cache names/count; additions/renames appear after recreating the instance.
    for (size_t i = 0; i < hostPrograms->programs().size(); ++i) {
        const auto& program = hostPrograms->programs()[i];
        auto* preset = GetPreset(static_cast<int>(i));
        preset->mInitialized = true;
        // Cut at a UTF-8 boundary when the SDK's fixed name buffer is shorter.
        size_t length = std::min(program.identity.name.size(), sizeof(preset->mName) - 1);
        if (length < program.identity.name.size())
            while (length &&
                   (static_cast<unsigned char>(program.identity.name[length]) & 0xc0) == 0x80)
                --length;
        std::memcpy(preset->mName, program.identity.name.data(), length);
        preset->mName[length] = 0;
        const auto bytes = cs01::HostProgramBank::requestChunk(static_cast<unsigned>(i));
        preset->mChunk.PutBytes(bytes.data(), static_cast<int>(bytes.size()));
    }
#if IPLUG_EDITOR
    mMakeGraphicsFunc = [this]() {
        return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS,
                            GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
    };
    mLayoutFunc = [this](igraphics::IGraphics* graphics) { layoutEditor(graphics); };
#endif
}
void CheapSynth01::OnParamChange(int index) {
    if (index < 0 || index >= cs01::parameterCount)
        return;
    parameters.set(static_cast<cs01::Param>(index),
                   static_cast<float>(cs01::fromHostValue(static_cast<cs01::Param>(index),
                                                          GetParam(index)->Value())));
    // Host automation can arrive on the audio thread. Schedule the same UI
    // refresh as preset restores; the pinned VST3 timer does not drain the
    // SDK's parameter-to-editor queue for non-distributed plugins.
    refreshUI.store(true, std::memory_order_release);
#if IPLUG_DSP
    if (index == static_cast<int>(cs01::Param::PitchBend))
        pendingPanelBend.store(true);
#endif
}
void CheapSynth01::syncParameters(bool notifyHost) {
    if (notifyHost && hostPrograms) {
        syncHostProgramIndex();
    }
    const auto values = parameters.snapshot();
    for (int i = 0; i < cs01::parameterCount; ++i) {
        GetParam(i)->Set(cs01::toHostValue(static_cast<cs01::Param>(i), values[i]));
    }
    if (notifyHost) {
        // Panel preset/import actions already run on the UI thread. Update the
        // controls before returning from the action instead of waiting for idle.
        SendCurrentParamValuesFromDelegate();
        DirtyParametersFromUI();
        InformHostOfPresetChange();
    }
    refreshUI.store(true, std::memory_order_release);
}
void CheapSynth01::syncHostProgramIndex() {
    if (!hostPrograms)
        return;
    const auto selected = programs.currentProgramIdentity();
    const auto selectedId = programs.currentPreparedProgram().metadata.id;
    int hostIndex = 0;
    bool found = false;
    for (size_t i = 0; i < hostPrograms->programs().size(); ++i) {
        const auto& program = hostPrograms->programs()[i];
        if (program.identity.filename == selected.filename &&
            program.identity.type == selected.type) {
            hostIndex = static_cast<int>(i);
            found = true;
            break;
        }
    }
    // Host names are fixed per instance; a renamed user sound keeps its id.
    if (!found && selected.type == PresetType::User && !selectedId.empty())
        for (size_t i = 0; i < hostPrograms->programs().size(); ++i) {
            const auto& program = hostPrograms->programs()[i];
            if (program.identity.type == PresetType::User && program.metadata.id == selectedId) {
                hostIndex = static_cast<int>(i);
                break;
            }
        }
    SetCurrentPresetIdx(hostIndex);
}
bool CheapSynth01::SerializeState(IByteChunk& chunk) const {
    const auto xml =
        hostPrograms ? hostPrograms->serializeSession(programs) : programs.getStateInformation();
    chunk.PutBytes(xml.data(), static_cast<int>(xml.size()));
    return true;
}
int CheapSynth01::UnserializeState(const IByteChunk& chunk, int pos) {
    if (pos < 0 || pos >= chunk.Size())
        return -1;
    const std::string_view bytes{reinterpret_cast<const char*>(chunk.GetData() + pos),
                                 static_cast<size_t>(chunk.Size() - pos)};
    if (bytes.size() == 12 && bytes.substr(0, 4) == "CSHP") {
        if (!hostPrograms || !hostPrograms->requestChunk(bytes))
            return -1;
        return chunk.Size();
    }
    if (!programs.setStateInformation(bytes))
        return -1;
    syncHostProgramIndex();
    syncParameters();
    return chunk.Size();
}
#if IPLUG_DSP
void CheapSynth01::OnReset() {
    parameters.tryCopyTo(renderParameters);
    engine.prepare(GetSampleRate());
    outputMeter.reset(GetSampleRate());
    meteringWasEnabled = false;
    midi.clear();
    bypassedSinceLastBlock.store(false, std::memory_order_relaxed);
    uiNotes.resetAudio();
    uiNotes.publishExternal(engine.externalNotes());
    appliedStateReset = renderParameters.stateResetSerial();
    SetLatency(SynthEngine::latency);
    SetTailSize(static_cast<int>(std::ceil(EGTiming::maximumTailSeconds() * GetSampleRate())) +
                SynthEngine::latency);
}
void CheapSynth01::ProcessMidiMsg(const IMidiMsg& message) {
    if (GetBypassed()) {
        bypassedSinceLastBlock.store(true, std::memory_order_relaxed);
        return;
    }
    midi.add(message.mOffset, {message.mStatus, message.mData1, message.mData2});
}
void CheapSynth01::ProcessBlock(sample**, sample** outputs, int frames) {
    const bool programApplied = hostPrograms && hostPrograms->applyPending(parameters) >= 0;
    const bool copied = parameters.tryCopyTo(renderParameters);
    if (programApplied) {
        if (copied)
            for (int i = 0; i < cs01::parameterCount; ++i)
                GetParam(i)->Set(
                    cs01::toHostValue(static_cast<cs01::Param>(i),
                                      renderParameters.get(static_cast<cs01::Param>(i))));
        refreshUI.store(true, std::memory_order_release);
    }
    const auto resetSerial = renderParameters.stateResetSerial();
    const bool restored = resetSerial != appliedStateReset;
    appliedStateReset = resetSerial;
    const bool overflowed = midi.takeOverflow();
    const bool unbypassed = bypassedSinceLastBlock.exchange(false, std::memory_order_relaxed);
    if (unbypassed)
        midi.clear();
    if (restored || overflowed || unbypassed)
        engine.panic();
    if (pendingPanelBend.exchange(false) && !midi.containsPitchBend(frames)) {
        const float bend = parameters.get(cs01::Param::PitchBend);
        renderParameters.set(cs01::Param::PitchBend, bend);
        const int value = 8192 + static_cast<int>(std::lround(bend * (bend >= 0 ? 8191 : 8192)));
        engine.handleMidi(cs01::MidiMessage::pitchBend(1, value));
    }
    uiNotes.consume([this](auto message) { engine.handleUiMidi(message); });
    // Even an empty callback must apply events due at its block boundary.
    if (frames <= 0)
        midi.consumeThrough(0, [this](auto message) { engine.handleMidi(message); });
    const int connectedOutputs = NOutChansConnected();
    sample* const mono = connectedOutputs > 0 ? outputs[0] : nullptr;
    for (int i = 0; i < frames; ++i) {
        midi.consumeThrough(i, [this](auto message) { engine.handleMidi(message); });
        const float output = engine.renderSample();
        if (mono)
            mono[i] = output;
    }
    // Bulk copies let the standard library use the platform's vectorized copy.
    for (int channel = 1; channel < connectedOutputs && frames > 0; ++channel) {
        if (outputs[channel] != mono)
            std::copy_n(mono, frames, outputs[channel]);
    }
    midi.flush(frames);
    uiNotes.publishExternal(engine.externalNotes());
    // Publish parameter values atomically; the idle callback refreshes controls.
    const unsigned changed = renderParameters.takeMidiChanges();
    for (int i = 0; i < cs01::parameterCount; ++i)
        if (changed & (1u << i)) {
            const auto value = renderParameters.get(static_cast<cs01::Param>(i));
            parameters.set(static_cast<cs01::Param>(i), value);
            GetParam(i)->Set(cs01::toHostValue(static_cast<cs01::Param>(i), value));
            refreshUI.store(true, std::memory_order_release);
        }
    const bool metering = monitorEnabled.load() && connectedOutputs > 0;
    if (metering && !meteringWasEnabled)
        outputMeter.reset(GetSampleRate());
    meteringWasEnabled = metering;
    if (metering) {
        scope.ProcessBlock(outputs, frames, Scope, 1);
        outputMeter.processBlock(mono, frames, [this](const auto& reading) {
            iplug::ISenderData<1, std::pair<float, float>> data{OutputMeter, 1, 0};
            data.vals[0] = {reading.peak, reading.rms};
            meterSender.PushData(data);
        });
    }
}
#endif
void CheapSynth01::OnRestoreState() {
    // SDK default touches controls directly. Hosts can restore from an audio
    // callback, so only schedule the main-thread idle update here.
    refreshUI.store(true, std::memory_order_release);
}
void CheapSynth01::OnIdle() {
#if IPLUG_EDITOR
    updateKeyboardInput();
#endif
    if (refreshUI.exchange(false, std::memory_order_acquire)) {
        if (hostPrograms)
            hostPrograms->applyPending(parameters);
        // Control/API values can be updated during rendering; use one completed
        // patch for both the editor and the separate VST3 controller cache.
        const auto values = parameters.snapshot();
        for (int i = 0; i < NParams(); ++i)
            GetParam(i)->Set(cs01::toHostValue(static_cast<cs01::Param>(i), values[i]));
        if (hostPrograms) {
            const auto selection = hostPrograms->selection();
            if (selection.program && selection.token != displayedHostProgramToken)
                programs.selectPreparedProgram(*selection.program);
            displayedHostProgramToken = selection.token;
        }
#if defined VST3_API
        // VST3 keeps a separate controller parameter cache; changing IParam
        // alone leaves host queries stale after a deferred preset or MIDI CC.
        for (int i = 0; i < NParams(); ++i)
            IPlugVST3ControllerBase::SetVST3ParamNormalized(i, GetParam(i)->GetNormalized());
        if (NPresets() > 1)
            IPlugVST3ControllerBase::SetVST3ParamNormalized(
                kPresetParam, static_cast<double>(GetCurrentPresetIdx()) / (NPresets() - 1));
#endif
        SendCurrentParamValuesFromDelegate();
#if IPLUG_EDITOR
        updateFilterControls();
#endif
    }
#if IPLUG_EDITOR
    // Poll the small sound snapshot so panel edits, automation and MIDI all
    // update the modified marker, including when no delegate refresh is needed.
    updateProgramLabel();
#endif
#if IPLUG_DSP
    scope.TransmitData(*this);
    meterSender.TransmitData(*this);
#endif
}
