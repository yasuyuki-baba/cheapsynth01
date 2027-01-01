#include "CheapSynth01.h"
#include "interaction/EditorGeometry.h"
#include "Utf8Path.h"
#if IPLUG_EDITOR
#include "ui/PanelControls.h"
#include "ui/OwnedKeyboardControl.h"
#include "ui/EditorUtilities.h"
#include "ui/AboutPanel.h"
#include "IBubbleControl.h"
#include "ITextEntryControl.h"
#include "KeyboardFocus.h"
#include "IVNumberBoxControl.h"
#endif
#if IPLUG_EDITOR
using namespace iplug;
using namespace iplug::igraphics;
namespace {
constexpr int index(cs01::Param id) {
    return static_cast<int>(id);
}
}  // namespace
void CheapSynth01::layoutEditor(IGraphics* g) {
    editorSession.begin();
    using namespace cs01::ui;
    using cs01::Param;
    g->AttachPanelBackground(background);
    g->LoadFont("Roboto-Regular", ROBOTO_FN);
    g->AttachControl(new HardwarePanel());
    g->AttachTextEntryControl();
    // Use platform menus: the SDK's in-editor popup positions an oversized
    // list above the editor bounds, hiding the first factory sounds.
    // Native menus also support the preset menu's Windows column breaks.
    g->EnableMouseOver(true);
    g->EnableTooltips(true);
    g->SetScaleConstraints(minimumEditorScale, maximumEditorScale);
    g->AttachCornerResizer(EUIResizerMode::Scale, false);
    g->AttachBubbleControl(new IBubbleControl(text(12), handle, dim));
    const auto style = DEFAULT_STYLE.WithDrawShadows(false)
                           .WithRoundness(.08f)
                           .WithColor(kBG, background)
                           .WithColor(kFG, handle)
                           .WithColor(kPR, IColor(255, 36, 104, 99))
                           .WithColor(kX1, cyan)
                           .WithColor(kFR, dim)
                           .WithLabelText(text(11))
                           .WithValueText(text(11));
    const auto parameterStyle =
        style.WithLabelOrientation(EOrientation::South)
            .WithLabelText(text(10).WithVAlign(EVAlign::Bottom))
            .WithValueText(text(10).WithFGColor(cyan).WithVAlign(EVAlign::Top))
            .WithWidgetFrac(.85f);
    const auto choiceStyle =
        style.WithValueText(text(10)).WithColor(kX1, ink).WithColor(kON, cyan).WithShowLabel(false);
    auto label = [g](IRECT bounds, const char* title, float size = 11.f) {
        g->AttachControl(new ITextControl(bounds, title, text(size)));
    };
    auto parameterLabel = [g, parameterStyle](IRECT bounds, const char* title, int tag = kNoTag) {
        g->AttachControl(new ITextControl(bounds, title, parameterStyle.labelText), tag);
    };
    auto button = [g, style](IRECT bounds, const char* title, IActionFunction action,
                             int tag = kNoTag) {
        // Custom actions replace IVButtonControl's default click animation, which
        // also clears its pressed value. Retain it for every momentary button.
        auto click = [action = std::move(action)](IControl* control) {
            SplashClickActionFunc(control);
            if (action)
                action(control);
        };
        return g->AttachControl(new IVButtonControl(bounds, std::move(click), title, style), tag);
    };
    auto section = [g](IRECT bounds, const char* title) {
        g->AttachControl(new Section(bounds, title));
    };
    auto fader = [g, parameterStyle](IRECT bounds, Param parameter, const char* title,
                                     int tag = kNoTag) {
        // iPlug2 fills empty labels with the parameter name; these use separate panel labels.
        auto* control =
            new HardwareSlider(bounds.GetPadded(-2.f, 0.f, -2.f, 0.f), index(parameter), title,
                               parameterStyle.WithShowLabel(*title != '\0'), true);
        const auto help = std::string(cs01::definition(parameter).name) +
                          ". Drag or scroll to adjust; Shift/Ctrl for fine adjustment. "
                          "Click the value to type; double-click the slider to reset. "
                          "Right-click for the DAW parameter menu where supported.";
        control->SetTooltip(help.c_str());
        control->SetActionFunction(ShowBubbleVerticalActionFunc);
        return g->AttachControl(control, tag);
    };
    auto knob = [g, parameterStyle](IRECT bounds, Param parameter, const char* title) {
        auto* control = new HardwareKnob(bounds, index(parameter), title, parameterStyle, true);
        const auto help = std::string(cs01::definition(parameter).name) +
                          ". Drag or scroll to adjust; Shift/Ctrl for fine adjustment. "
                          "Click the value to type; double-click the knob to reset. "
                          "Right-click for the DAW parameter menu where supported.";
        control->SetTooltip(help.c_str());
        control->SetActionFunction(ShowBubbleVerticalActionFunc);
        return g->AttachControl(control);
    };
    auto choices = [g, choiceStyle](IRECT bounds, Param parameter,
                                    std::initializer_list<const char*> options, int tag = kNoTag) {
        auto* control = new IVRadioButtonControl(bounds, index(parameter), options, "", choiceStyle,
                                                 EVShape::Rectangle, EDirection::Vertical, 6.f);
        control->SetTooltip(cs01::definition(parameter).name.data());
        return g->AttachControl(control, tag);
    };
    auto number = [g, style](IRECT bounds, Param parameter) {
        const auto& def = cs01::definition(parameter);
        auto* control = new IVNumberBoxControl(bounds, index(parameter), nullptr, "",
                                               style.WithShowLabel(false), true, def.initial,
                                               def.minimum, def.maximum, "%0.0f", false);
        control->SetTooltip(
            "Pitch bend range in semitones. Double-click the value to type a number.");
        g->AttachControl(control);
    };
    // Original 1240x400 panel: header at y=20, common sound columns at y=82.
    g->AttachControl(
        new BrandMark(IRECT(20, 16, 205, 64), [this](IControl*) { OnHostRequestingAboutBox(); }));
    g->AttachControl(new IPanelControl(IRECT(226, 20, 786, 64), background));
    g->AttachControl(
        new ITextControl(IRECT(265, 20, 525, 35), "MEMORY / FACTORY / READ ONLY", text(10)),
        ProgramTypeLabel);
    auto display = [this]() {
        return static_cast<PresetDisplay*>(GetUI()->GetControlWithTag(ProgramLabel));
    };
    g->AttachControl(new PresetDisplay(
                         IRECT(265, 36, 525, 59), [this]() { return programs.programs(); },
                         [this]() { return programs.currentProgramIdentity(); },
                         [this](const Program& selected) {
                             if (programs.loadProgramIdentity(selected)) {
                                 syncParameters(true);
                                 updateProgramLabel();
                                 updateFilterControls();
                             }
                         }),
                     ProgramLabel);
    button(IRECT(236, 36, 260, 59), "<", [this](IControl*) {
        if (programs.setCurrentProgram(programs.getCurrentProgram() - 1)) {
            syncParameters(true);
            updateProgramLabel();
            updateFilterControls();
        }
    });
    button(IRECT(530, 36, 554, 59), ">", [this](IControl*) {
        if (programs.setCurrentProgram(programs.getCurrentProgram() + 1)) {
            syncParameters(true);
            updateProgramLabel();
            updateFilterControls();
        }
    });
    button(
        IRECT(559, 36, 603, 59), "Save",
        [this](IControl*) {
            if (!programs.saveCurrentUserPreset())
                reportPresetError();
            else {
                hostPrograms->cancel();
                hostPrograms->updateUserProgram(programs.currentPreparedProgram());
                syncHostProgramIndex();
            }
            updateProgramLabel();
        },
        SavePreset)
        ->SetTooltip("Overwrite the current user patch. Use Save As for factory sounds.");
    button(IRECT(608, 36, 674, 59), "Save As", [this, display](IControl*) {
        const auto selected = programs.currentProgramIdentity();
        display()->PromptName(selected.name.c_str(), editorSession.wrap([this](const char* name) {
            if (!programs.saveCurrentStateAsNewPreset(name))
                reportPresetError();
            else {
                hostPrograms->cancel();
                syncHostProgramIndex();
            }
            updateProgramLabel();
        }));
    })->SetTooltip("Save a new user patch. Existing names get a numbered suffix.");
    button(
        IRECT(679, 36, 729, 59), "Rename",
        [this, display](IControl*) {
            const auto target = programs.currentProgramIdentity();
            display()->PromptName(target.name.c_str(),
                                  editorSession.wrap([this, target](const char* name) {
                                      if (!programs.renameUserPreset(target, name))
                                          reportPresetError();
                                      else {
                                          hostPrograms->cancel();
                                          syncHostProgramIndex();
                                      }
                                      updateProgramLabel();
                                  }));
        },
        RenamePreset);
    button(
        IRECT(734, 36, 780, 59), "Delete",
        [this](IControl*) {
            const auto target = programs.currentProgramIdentity();
            const auto message = "Delete the user preset \"" + target.name + "\"?";
            GetUI()->ShowMessageBox(message.c_str(), "Delete preset", EMsgBoxType::kMB_YESNO,
                                    editorSession.wrap([this, target](EMsgBoxResult result) {
                                        if (result != EMsgBoxResult::kYES)
                                            return;
                                        if (!programs.deleteUserPreset(target))
                                            reportPresetError();
                                        else
                                            syncParameters(true);
                                        updateProgramLabel();
                                        updateFilterControls();
                                    }));
        },
        DeletePreset);
    g->AttachControl(new EditorMenuControl(IRECT(792, 28, 856, 56), style,
                                           [this]() { OnHostRequestingAboutBox(); }));
    button(IRECT(866, 28, 972, 56), "Import XML", [this](IControl*) {
        GetUI()->PromptForFile(
            dialogFile, dialogPath, EFileAction::Open, "xml",
            editorSession.wrap([this](const WDL_String& file, const WDL_String&) {
                if (!file.GetLength())
                    return;
                if (programs.loadPresetFile(cs01::utf8Path(file.Get()))) {
                    syncParameters(true);
                    updateProgramLabel();
                    updateFilterControls();
                } else
                    reportPresetError();
            }));
    });
    g->AttachControl(new IVToggleControl(
        IRECT(1000, 20, 1220, 64),
        [this](IControl* control) {
            const bool enabled = control->GetValue() > .5;
            if (!enabled)
                releaseEditorNotes();
            monitorEnabled.store(enabled);
            GetUI()->GetControlWithTag(Keyboard)->Hide(!enabled);
            GetUI()->GetControlWithTag(Scope)->Hide(!enabled);
            GetUI()->GetControlWithTag(OutputMeter)->Hide(!enabled);
            GetUI()->Resize(PLUG_WIDTH, enabled ? 640 : 400, GetUI()->GetDrawScale());
        },
        "", style, "KEYBOARD + MONITOR", "KEYBOARD + MONITOR"));

    section(IRECT(20, 82, 144, 231), "BREATH");
    knob(IRECT(28, 105, 136, 164), Param::BreathVcf, "VCF");
    knob(IRECT(28, 164, 136, 223), Param::BreathVca, "VCA");
    section(IRECT(20, 231, 144, 380), "VOLUME");
    knob(IRECT(28, 259, 136, 371), Param::Volume, "MASTER");
    section(IRECT(156, 82, 360, 380), "CONTROL");
    label(IRECT(167, 110, 248, 134), "BEND");
    label(IRECT(269, 110, 350, 134), "MOD");
    fader(IRECT(167, 134, 248, 286), Param::PitchBend, "");
    fader(IRECT(269, 134, 350, 286), Param::ModDepth, "");
    label(IRECT(167, 286, 248, 304), "UP");
    number(IRECT(167, 304, 248, 326), Param::BendUp);
    label(IRECT(167, 326, 248, 344), "DOWN");
    number(IRECT(167, 344, 248, 366), Param::BendDown);
    label(IRECT(269, 286, 350, 308), "TARGET");
    choices(IRECT(269, 308, 350, 364), Param::LfoTarget, {"VCO", "VCF"});

    constexpr float origin = 372, width = 848;
    auto column = [](int left, int right, float top = 112, float bottom = 370) {
        return IRECT(origin + width * left / 14, top, origin + width * right / 14, bottom);
    };
    section(column(0, 1, 82, 380), "LFO");
    section(column(1, 6, 82, 380), "VCO");
    section(column(6, 9, 82, 380), "VCF");
    section(column(9, 10, 82, 380), "VCA");
    section(column(10, 14, 82, 380), "EG");
    fader(column(0, 1), Param::LfoSpeed, "SPEED");
    fader(column(1, 2), Param::Glissando, "GLISS.");
    fader(column(2, 3), Param::Pitch, "PITCH");
    fader(column(3, 4), Param::PwmSpeed, "PWM SPEED");
    choices(column(4, 5, 114, 274), Param::WaveType,
            {"Triangle", "Sawtooth", "Square", "Pulse", "PWM"});
    parameterLabel(column(4, 5, 338, 370), "WAVEFORM");
    choices(column(5, 6, 114, 274), Param::Feet, {"32'", "16'", "8'", "4'", "WN"});
    parameterLabel(column(5, 6, 338, 370), "FEET");
    const float filterX = origin + width * 6 / 14;
    g->AttachControl(new IPanelControl(IRECT(filterX + 48, 82, filterX + 120, 104), background));
    g->AttachControl(new IVTabSwitchControl(IRECT(filterX + 48, 82, filterX + 120, 104),
                                            index(Param::FilterType), {"I", "II"}, "",
                                            choiceStyle));
    fader(column(6, 7), Param::Cutoff, "CUTOFF");
    fader(column(7, 8), Param::Resonance, "RES", Resonance);
    choices(column(7, 8, 195, 259), Param::Resonance, {"LOW", "HIGH"}, ResonanceHigh);
    parameterLabel(column(7, 8, 338, 370), "RES", ResonanceHighLabel);
    fader(column(8, 9), Param::VcfEgDepth, "EG DEPTH");
    fader(column(9, 10), Param::VcaEgDepth, "EG DEPTH");
    fader(column(10, 11), Param::Attack, "A");
    fader(column(11, 12), Param::Decay, "D");
    fader(column(12, 13), Param::Sustain, "S");
    fader(column(13, 14), Param::Release, "R");

    label(IRECT(820, 382, 955, 399), "OVERSAMPLING", 10);
    auto* oversampling =
        new IVTabSwitchControl(IRECT(960, 382, 1220, 399), index(Param::Oversampling),
                               {"OFF", "2x", "4x", "8x", "16x"}, "", choiceStyle);
    oversampling->SetTooltip(
        "Oversampling for both playback and export. Higher factors use more CPU. "
        "Default: 4x. Saved with the project; unchanged by sound presets.");
    g->AttachControl(oversampling);

    auto* keyboard = new OwnedKeyboardControl(IRECT(20, 420, 808, 620), uiNotes);
    keyboard->SetBlackToWhiteRatios(.6f, .6f);
    g->AttachControl(keyboard, Keyboard)->Hide(true);
    g->AttachControl(new OutputMeterControl(IRECT(820, 420, 884, 620),
                                            style.WithColor(kFG, cyan)
                                                .WithColor(kX1, ink)
                                                .WithColor(kX2, IColor(255, 235, 90, 72))
                                                .WithShowValue(false)),
                     OutputMeter)
        ->Hide(true);
    g->AttachControl(new IVScopeControl<1, 512>(IRECT(896, 420, 1220, 620), "Output",
                                                style.WithColor(kFG, cyan)),
                     Scope)
        ->Hide(true);
    auto* about = new babab::AboutPanel(
        g->GetBounds(), {PLUG_NAME, "cheapsynth01", "Roboto-Regular", cyan}, BrandMark::drawAt);
    g->AttachControl(about, About);
    g->SetKeyHandlerFunc([this, g, about](const IKeyPress& key, bool up) {
        // Keyboard input can also reach this handler with the pointer outside the panel.
        if (!about->IsHidden())
            return up || about->OnKeyDown(0, 0, key);
        if (!monitorEnabled.load() || g->GetControlInTextEntry() ||
            !keyboardHasFocus(g->GetWindow())) {
            releasePcNotes();
            return false;
        }
        const bool handled =
            qwerty.handle(key.VK, up, key.C || key.A, [this](int note, int velocity) {
                uiNotes.set(note, velocity, cs01::UiNoteBridge::PC);
            });
        static_cast<OwnedKeyboardControl*>(g->GetControlWithTag(Keyboard))->refresh();
        return handled;
    });
    monitorEnabled.store(false);
    updateProgramLabel();
    updateFilterControls();
}

bool CheapSynth01::OnHostRequestingAboutBox() {
    auto* g = GetUI();
    auto* panel = g ? static_cast<babab::AboutPanel*>(g->GetControlWithTag(About)) : nullptr;
    if (!panel)
        return false;
    // A native standalone menu command can arrive during text entry or a held note.
    if (auto* entry = g->GetTextEntryControl(); entry && entry->EditInProgress())
        entry->DismissEdit();
    releaseEditorNotes();
    panel->Open();
    return true;
}
#if defined AU_API
void CheapSynth01::OnParentWindowResize(int width, int height) {
    auto* graphics = GetUI();
    if (!graphics || resizingFromHost)
        return;
    const auto scale = cs01::ui::fitEditorScale(width, height, PLUG_WIDTH, graphics->Height(),
                                                graphics->GetPlatformWindowScale());
    if (!scale)
        return;
    // Keep the current compact/expanded canvas and avoid asking the host to
    // resize in response to its own notification. The guard also covers hosts
    // which synchronously echo the fitted view size.
    resizingFromHost = true;
    graphics->Resize(PLUG_WIDTH, graphics->Height(), *scale, false);
    resizingFromHost = false;
}
#endif

void CheapSynth01::OnUIOpen() {
    // An idle refresh may have been consumed while the editor was closed.
    // The SDK base resends every current parameter to the new controls.
    cs01::PluginAPI::OnUIOpen();
    // layoutEditor starts with the monitor hidden on every open. Preserve the
    // user's scale, but discard an expanded height cached by the SDK on close.
    if (auto* graphics = GetUI())
        graphics->Resize(PLUG_WIDTH, PLUG_HEIGHT, graphics->GetDrawScale());
    releaseEditorNotes();
    programs.refreshUserPresets();
    updateProgramLabel();
    updateFilterControls();
}
void CheapSynth01::OnUIClose() {
    editorSession.end();
    releaseEditorNotes();
    monitorEnabled.store(false);
}
void CheapSynth01::releasePcNotes() {
    qwerty.release(
        [this](int note, int velocity) { uiNotes.set(note, velocity, cs01::UiNoteBridge::PC); });
}
void CheapSynth01::releaseEditorNotes() {
    releasePcNotes();
    uiNotes.releaseAll();
    if (GetUI())
        if (auto* keyboard =
                static_cast<cs01::ui::OwnedKeyboardControl*>(GetUI()->GetControlWithTag(Keyboard)))
            keyboard->resetMouse();
}
void CheapSynth01::updateKeyboardInput() {
    auto* g = GetUI();
    if (!g || !monitorEnabled.load())
        return;
    if (g->GetControlInTextEntry() || !cs01::ui::keyboardHasFocus(g->GetWindow()))
        releasePcNotes();
    if (auto* keyboard =
            static_cast<cs01::ui::OwnedKeyboardControl*>(g->GetControlWithTag(Keyboard)))
        keyboard->refresh();
}
void CheapSynth01::updateProgramLabel() {
    if (!GetUI())
        return;
    auto* label = static_cast<ITextControl*>(GetUI()->GetControlWithTag(ProgramLabel));
    const auto selected = programs.currentProgramIdentity();
    const bool user = selected.type == PresetType::User;
    const auto name = selected.name + (programs.isCurrentProgramModified() ? " *" : "");
    if (label)
        label->SetStr(name.c_str());
    if (auto* typeLabel = static_cast<ITextControl*>(GetUI()->GetControlWithTag(ProgramTypeLabel)))
        typeLabel->SetStr(user ? "MEMORY / USER / EDITABLE" : "MEMORY / FACTORY / READ ONLY");
    for (int tag : {SavePreset, RenamePreset, DeletePreset})
        if (auto* control = GetUI()->GetControlWithTag(tag);
            control && control->IsDisabled() != !user)
            control->SetDisabled(!user);
}
void CheapSynth01::updateFilterControls() {
    if (!GetUI())
        return;
    const bool modern = GetParam(index(cs01::Param::FilterType))->Int() != 0;
    auto* resonance = GetUI()->GetControlWithTag(Resonance);
    auto* resonanceHigh = GetUI()->GetControlWithTag(ResonanceHigh);
    auto* resonanceHighLabel = GetUI()->GetControlWithTag(ResonanceHighLabel);
    if (resonance && resonance->IsHidden() == !modern && resonanceHigh &&
        resonanceHigh->IsHidden() == modern && resonanceHighLabel &&
        resonanceHighLabel->IsHidden() == modern)
        return;
    if (resonance)
        resonance->Hide(!modern);
    if (resonanceHigh)
        resonanceHigh->Hide(modern);
    if (resonanceHighLabel)
        resonanceHighLabel->Hide(modern);
    // The two controls overlap and have different bounds. Repaint the background
    // and the complete panel after swapping them so the previous view is erased.
    GetUI()->SetAllControlsDirty();
}
void CheapSynth01::OnParamChangeUI(int param, EParamSource) {
    if (param == index(cs01::Param::FilterType))
        updateFilterControls();
}
void CheapSynth01::reportPresetError() {
    if (GetUI())
        GetUI()->ShowMessageBox(
            "Could not update the preset. Choose a user preset and a valid name, or check the XML "
            "file and folder permissions.",
            "CheapSynth01", EMsgBoxType::kMB_OK);
}
#endif
