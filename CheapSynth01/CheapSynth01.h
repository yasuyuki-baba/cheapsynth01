#pragma once
#include "PluginAPI.h"
// iPlug2 generates a format-specific bundle ID; use a shared macOS ID.
#ifdef OS_MAC
#undef BUNDLE_ID
#define BUNDLE_ID "org.github.yasuyukibaba.cheapsynth01"
#endif
#include "Parameters.h"
#include "ProgramManager.h"
#include "HostProgramBank.h"
#include <memory>
#include "SynthEngine.h"
#include "dsp/MidiQueue.h"
#include "dsp/OutputMeter.h"
#include "interaction/KeyboardInput.h"
#include "interaction/EditorSession.h"
#include "ISender.h"
#if IPLUG_EDITOR
#include "IControls.h"
#endif

class CheapSynth01 final : public cs01::PluginAPI {
   public:
    explicit CheapSynth01(const iplug::InstanceInfo& info);
    bool SerializeState(iplug::IByteChunk& chunk) const override;
    int UnserializeState(const iplug::IByteChunk& chunk, int startPos) override;
    void OnParamChange(int index) override;
    void OnIdle() override;
    void OnRestoreState() override;
#if IPLUG_DSP
    void ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int frames) override;
    void ProcessMidiMsg(const iplug::IMidiMsg& message) override;
    void OnReset() override;
#endif
#if IPLUG_EDITOR
    void OnUIOpen() override;
    void OnUIClose() override;
    bool OnHostRequestingAboutBox() override;
#if defined AU_API
    void OnParentWindowResize(int width, int height) override;
#endif
#endif
   private:
    CheapSynth01(const iplug::InstanceInfo& info, std::vector<PreparedProgram> catalogue);
    enum ControlTag {
        ProgramLabel = 100,
        PresetName,
        Scope,
        Keyboard,
        Resonance,
        ResonanceHigh,
        RenamePreset,
        DeletePreset,
        ResonanceHighLabel,
        OutputMeter,
        SavePreset,
        ProgramTypeLabel,
        About
    };
    void syncParameters(bool notifyHost = false);
    void syncHostProgramIndex();
    cs01::ParameterState parameters;
    ProgramManager programs{parameters};
    std::unique_ptr<cs01::HostProgramBank> hostPrograms;
    std::atomic<bool> refreshUI{false};
    uint64_t displayedHostProgramToken = 0;
#if IPLUG_DSP
    cs01::ParameterState renderParameters;
    SynthEngine engine{renderParameters};
    cs01::MidiQueue midi;
    iplug::IBufferSender<1, 64, 512> scope{-100, 512};
    cs01::OutputMeter outputMeter;
    bool meteringWasEnabled = false;
    iplug::ISender<1, 64, std::pair<float, float>> meterSender;
    uint64_t appliedStateReset = 0;
    std::atomic<bool> pendingPanelBend{false};
    std::atomic<bool> bypassedSinceLastBlock{false};
#endif
    cs01::UiNoteBridge uiNotes;
    cs01::QwertyKeyboard qwerty;
    std::atomic<bool> monitorEnabled{false};
#if IPLUG_EDITOR
    void layoutEditor(iplug::igraphics::IGraphics* graphics);
    void updateProgramLabel();
    void updateFilterControls();
    void reportPresetError();
    void releasePcNotes();
    void releaseEditorNotes();
    void updateKeyboardInput();
    void OnParamChangeUI(int index, iplug::EParamSource source) override;
#if defined AU_API
    bool resizingFromHost = false;
#endif
    cs01::EditorSession editorSession;
    WDL_String dialogFile, dialogPath;
#endif
};
