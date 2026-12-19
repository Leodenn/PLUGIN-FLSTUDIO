#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

LMFVocalStudioOneAudioProcessorEditor::LMFVocalStudioOneAudioProcessorEditor(LMFVocalStudioOneAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      gatePanel_(p.getAPVTS(), "gate_active", "GATE", "NOISE CONTROL", lmf::ui::Colors::modGate, lmf::ui::ModulePanel::IconType::Gate),
      nrPanel_(p.getAPVTS(), "nr_active", "NOISE RED.", "CLEANER SOUND", lmf::ui::Colors::modNR, lmf::ui::ModulePanel::IconType::NoiseReduction),
      eqPanel_(p.getAPVTS(), "eq_active", "EQUALIZER", "6-BAND VOCAL EQ", lmf::ui::Colors::modEQ, lmf::ui::ModulePanel::IconType::Equalizer),
      compPanel_(p.getAPVTS(), "comp_active", "COMPRESSOR", "DYNAMICS", lmf::ui::Colors::modComp, lmf::ui::ModulePanel::IconType::Compressor),
      deessPanel_(p.getAPVTS(), "deess_active", "DE-ESSER", "SIBILANCE", lmf::ui::Colors::modDeEss, lmf::ui::ModulePanel::IconType::DeEsser),
      reverbPanel_(p.getAPVTS(), "reverb_active", "REVERB", "SPACE", lmf::ui::Colors::modReverb, lmf::ui::ModulePanel::IconType::Reverb),
      delayPanel_(p.getAPVTS(), "delay_active", "DELAY", "ECHO", lmf::ui::Colors::modDelay, lmf::ui::ModulePanel::IconType::Delay),
      stereoPanel_(p.getAPVTS(), "stereo_active", "PRESENCE", "STEREO & AIR", lmf::ui::Colors::modStereo, lmf::ui::ModulePanel::IconType::Stereo),
      limiterPanel_(p.getAPVTS(), "out_active", "LIMITER", "PROTECTION", lmf::ui::Colors::modLimiter, lmf::ui::ModulePanel::IconType::Limiter),
      gateThreshKnob_(p.getAPVTS(), "gate_threshold", "Threshold", lmf::ui::Colors::modGate, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-90", "0"),
      gateAttackKnob_(p.getAPVTS(), "gate_attack", "Attack", lmf::ui::Colors::modGate, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0.1", "100"),
      gateHoldKnob_(p.getAPVTS(), "gate_hold", "Hold", lmf::ui::Colors::modGate, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0", "500"),
      gateReleaseKnob_(p.getAPVTS(), "gate_release", "Release", lmf::ui::Colors::modGate, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1k"),
      gateRangeKnob_(p.getAPVTS(), "gate_range", "Range", lmf::ui::Colors::modGate, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-100", "0"),
      nrAmountKnob_(p.getAPVTS(), "nr_amount", "Intensity", lmf::ui::Colors::modNR, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      nrThreshKnob_(p.getAPVTS(), "nr_threshold", "Threshold", lmf::ui::Colors::modNR, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-70", "0"),
      nrAttackKnob_(p.getAPVTS(), "nr_attack", "Attack", lmf::ui::Colors::modNR, "ms", lmf::ui::KnobComponent::Layout::Vertical, "1", "50"),
      nrReleaseKnob_(p.getAPVTS(), "nr_release", "Release", lmf::ui::Colors::modNR, "ms", lmf::ui::KnobComponent::Layout::Vertical, "50", "1k"),
      compThreshKnob_(p.getAPVTS(), "comp_threshold", "Threshold", lmf::ui::Colors::modComp, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-60", "0"),
      compRatioKnob_(p.getAPVTS(), "comp_ratio", "Ratio", lmf::ui::Colors::modComp, ":1", lmf::ui::KnobComponent::Layout::Vertical, "1", "20"),
      compAttackKnob_(p.getAPVTS(), "comp_attack", "Attack", lmf::ui::Colors::modComp, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0.5", "100"),
      compReleaseKnob_(p.getAPVTS(), "comp_release", "Release", lmf::ui::Colors::modComp, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1k"),
      compKneeKnob_(p.getAPVTS(), "comp_knee", "Knee", lmf::ui::Colors::modComp, "%", lmf::ui::KnobComponent::Layout::Vertical, "Hard", "Soft"),
      compMakeupKnob_(p.getAPVTS(), "comp_makeup", "Makeup", lmf::ui::Colors::modComp, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-12", "+24"),
      deessThreshKnob_(p.getAPVTS(), "deess_threshold", "Threshold", lmf::ui::Colors::modDeEss, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-60", "0"),
      deessFreqKnob_(p.getAPVTS(), "deess_freq", "Freq", lmf::ui::Colors::modDeEss, "Hz", lmf::ui::KnobComponent::Layout::Vertical, "1k", "16k"),
      deessAttackKnob_(p.getAPVTS(), "deess_attack", "Attack", lmf::ui::Colors::modDeEss, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0.1", "100"),
      deessReleaseKnob_(p.getAPVTS(), "deess_release", "Release", lmf::ui::Colors::modDeEss, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1k"),
      deessAmountKnob_(p.getAPVTS(), "deess_amount", "Intensity", lmf::ui::Colors::modDeEss, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      reverbRoomSizeKnob_(p.getAPVTS(), "reverb_room_size", "Room Size", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      reverbDecayKnob_(p.getAPVTS(), "reverb_decay", "Decay", lmf::ui::Colors::modReverb, "s", lmf::ui::KnobComponent::Layout::Vertical, "0.1", "10"),
      reverbDampingKnob_(p.getAPVTS(), "reverb_damping", "Damping", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      reverbMixKnob_(p.getAPVTS(), "reverb_mix", "Wet/Dry", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      reverbPredelayKnob_(p.getAPVTS(), "reverb_predelay", "Pre-Delay", lmf::ui::Colors::modReverb, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0", "200"),
      delayMixKnob_(p.getAPVTS(), "delay_mix", "Mix", lmf::ui::Colors::modDelay, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      delayTimeKnob_(p.getAPVTS(), "delay_time", "Time", lmf::ui::Colors::modDelay, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1k"),
      delayFeedbackKnob_(p.getAPVTS(), "delay_feedback", "Feedback", lmf::ui::Colors::modDelay, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "85"),
      delayLowCutKnob_(p.getAPVTS(), "delay_lowcut", "Low Cut", lmf::ui::Colors::modDelay, "Hz", lmf::ui::KnobComponent::Layout::Vertical, "20", "2k"),
      delayHighCutKnob_(p.getAPVTS(), "delay_highcut", "High Cut", lmf::ui::Colors::modDelay, "Hz", lmf::ui::KnobComponent::Layout::Vertical, "1k", "20k"),
      stereoPresenceKnob_(p.getAPVTS(), "stereo_presence", "Presence", lmf::ui::Colors::modStereo, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      stereoWidthKnob_(p.getAPVTS(), "stereo_width", "Width", lmf::ui::Colors::modStereo, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "200"),
      stereoPanKnob_(p.getAPVTS(), "stereo_pan", "Pan", lmf::ui::Colors::modStereo, "%", lmf::ui::KnobComponent::Layout::Vertical, "L", "R"),
      limThreshKnob_(p.getAPVTS(), "out_lim_thresh", "Threshold", lmf::ui::Colors::modLimiter, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-12", "0"),
      limCeilingKnob_(p.getAPVTS(), "out_lim_ceiling", "Ceiling", lmf::ui::Colors::modLimiter, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-6", "-0.1"),
      inGainKnob_(p.getAPVTS(), "in_gain", "Gain", lmf::ui::Colors::gold, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-24", "+12"),
      outGainKnob_(p.getAPVTS(), "out_gain", "Gain", lmf::ui::Colors::gold, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-24", "+12") {
    setLookAndFeel(&lookAndFeel_);

    compKneeKnob_.setCustomFormatter([](double v) -> juce::String {
        if (v >= 66.0) return "Soft";
        if (v <= 33.0) return "Hard";
        return "Med";
    });
    stereoPanKnob_.setCustomFormatter([](double v) -> juce::String {
        const int iv = static_cast<int>(std::round(v));
        if (std::abs(iv) <= 1) return "Center";
        return iv < 0 ? ("L " + juce::String(-iv) + "%") : ("R " + juce::String(iv) + "%");
    });

    // Header Controls
    presetBox_.addItemList(audioProcessor_.getPresetManager().getFactoryPresetNames(), 1);
    const int curIdx = audioProcessor_.getPresetManager().getCurrentPresetIndex();
    if (curIdx >= 0) {
        presetBox_.setSelectedId(curIdx + 1, juce::dontSendNotification);
    } else {
        presetBox_.setText(audioProcessor_.getPresetManager().getCurrentPresetName(), juce::dontSendNotification);
    }
    presetBox_.onChange = [this]() {
        const int sel = presetBox_.getSelectedId();
        if (sel >= 1) {
            audioProcessor_.getPresetManager().applyFactoryPreset(sel - 1);
            syncModuleEnableStates();
        }
    };
    addAndMakeVisible(presetBox_);

    prevPresetBtn_.onClick = [this]() {
        const int total = presetBox_.getNumItems();
        if (total > 0) {
            const int cur = std::max(1, presetBox_.getSelectedId());
            const int next = (cur <= 1) ? total : (cur - 1);
            presetBox_.setSelectedId(next, juce::sendNotificationSync);
        }
    };
    nextPresetBtn_.onClick = [this]() {
        const int total = presetBox_.getNumItems();
        if (total > 0) {
            const int cur = std::max(1, presetBox_.getSelectedId());
            const int next = (cur >= total) ? 1 : (cur + 1);
            presetBox_.setSelectedId(next, juce::sendNotificationSync);
        }
    };
    addAndMakeVisible(prevPresetBtn_);
    addAndMakeVisible(nextPresetBtn_);

    abButton_.onClick = [this]() {
        audioProcessor_.toggleAB();
        updateABButtonLabel();
        syncModuleEnableStates();
    };
    addAndMakeVisible(abButton_);

    copyAbButton_.onClick = [this]() {
        audioProcessor_.copyActiveToOtherSlot();
    };
    addAndMakeVisible(copyAbButton_);
    updateABButtonLabel();

    savePresetBtn_.onClick = [this]() {
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Save LMF Vocal Studio One Preset",
            lmf::PresetManager::getDefaultPresetDirectory(),
            "*.lmfvocal");
        fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this](const juce::FileChooser& chooser) {
                                      auto file = chooser.getResult();
                                      if (file != juce::File{}) {
                                          if (!file.hasFileExtension(".lmfvocal")) {
                                              file = file.withFileExtension(".lmfvocal");
                                          }
                                          audioProcessor_.getPresetManager().savePresetToFile(file);
                                      }
                                  });
    };
    addAndMakeVisible(savePresetBtn_);

    loadPresetBtn_.onClick = [this]() {
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Load LMF Vocal Studio One Preset",
            lmf::PresetManager::getDefaultPresetDirectory(),
            "*.lmfvocal;*.xml");
        fileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this](const juce::FileChooser& chooser) {
                                      const auto file = chooser.getResult();
                                      if (file.existsAsFile() && audioProcessor_.getPresetManager().loadPresetFromFile(file)) {
                                          presetBox_.setText(audioProcessor_.getPresetManager().getCurrentPresetName(),
                                                             juce::dontSendNotification);
                                          syncModuleEnableStates();
                                      }
                                  });
    };
    addAndMakeVisible(loadPresetBtn_);

    settingsDefaultBtn_.onClick = [this]() {
        audioProcessor_.getPresetManager().restoreDefaults();
        presetBox_.setSelectedId(1, juce::dontSendNotification);
        syncModuleEnableStates();
    };
    addAndMakeVisible(settingsDefaultBtn_);

    tabs_.addTab("INPUT", lmf::ui::Colors::modNR, &inputPage_, false);
    tabs_.addTab("GATE", lmf::ui::Colors::modGate, &gatePage_, false);
    tabs_.addTab("EQ", lmf::ui::Colors::modEQ, &eqPage_, false);
    tabs_.addTab("COMPRESSOR", lmf::ui::Colors::modComp, &compPage_, false);
    tabs_.addTab("DE-ESSER", lmf::ui::Colors::modDeEss, &deessPage_, false);
    tabs_.addTab("FX", lmf::ui::Colors::modReverb, &fxPage_, false);
    tabs_.addTab("STEREO", lmf::ui::Colors::modStereo, &stereoPage_, false);
    tabs_.addTab("OUTPUT", lmf::ui::Colors::modLimiter, &outputPage_, false);
    addAndMakeVisible(tabs_);

    inputPage_.addAndMakeVisible(nrPanel_);
    gatePage_.addAndMakeVisible(gatePanel_);
    eqPage_.addAndMakeVisible(eqPanel_);
    compPage_.addAndMakeVisible(compPanel_);
    deessPage_.addAndMakeVisible(deessPanel_);
    fxPage_.addAndMakeVisible(reverbPanel_);
    fxPage_.addAndMakeVisible(delayPanel_);
    stereoPage_.addAndMakeVisible(stereoPanel_);
    outputPage_.addAndMakeVisible(limiterPanel_);

    for (auto* panel : { &gatePanel_, &nrPanel_, &eqPanel_, &compPanel_, &deessPanel_,
                         &reverbPanel_, &delayPanel_, &stereoPanel_, &limiterPanel_ }) {
        panel->setOnActiveChanged([this](bool) { syncModuleEnableStates(); });
    }

    // A. Gate
    gatePanel_.addAndMakeVisible(gateThreshKnob_);
    gatePanel_.addAndMakeVisible(gateAttackKnob_);
    gatePanel_.addAndMakeVisible(gateHoldKnob_);
    gatePanel_.addAndMakeVisible(gateReleaseKnob_);
    gatePanel_.addAndMakeVisible(gateRangeKnob_);
    gatePanel_.addAndMakeVisible(gateMeter_);
    gateKeyLabel_.setText("Key Filter", juce::dontSendNotification);
    gateKeyLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    gateKeyLabel_.setColour(juce::Label::textColourId, lmf::ui::Colors::textSecondary);
    gatePanel_.addAndMakeVisible(gateKeyLabel_);
    gateKeyFilterBox_.addItemList({ "Off", "80 Hz HPF", "120 Hz HPF", "Vocal Band" }, 1);
    gatePanel_.addAndMakeVisible(gateKeyFilterBox_);
    gateKeyAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "gate_key_filter", gateKeyFilterBox_);

    // B. Noise Reduction
    nrPanel_.addAndMakeVisible(nrAmountKnob_);
    nrPanel_.addAndMakeVisible(nrThreshKnob_);
    nrPanel_.addAndMakeVisible(nrAttackKnob_);
    nrPanel_.addAndMakeVisible(nrReleaseKnob_);
    nrModeLabel_.setText("Mode", juce::dontSendNotification);
    nrModeLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    nrModeLabel_.setColour(juce::Label::textColourId, lmf::ui::Colors::textSecondary);
    nrPanel_.addAndMakeVisible(nrModeLabel_);
    nrModeBox_.addItemList({ "Gentle", "Standard", "Aggressive" }, 1);
    nrPanel_.addAndMakeVisible(nrModeBox_);
    nrModeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "nr_mode", nrModeBox_);

    // C. 6-Band Equalizer
    eqPanel_.addAndMakeVisible(eqCurve_);

    struct EqBandMeta {
        const char* tabName;
        const char* fullName;
        const char* prefix;
        bool hasGain;
        const char* minFreq;
        const char* maxFreq;
    };
    const EqBandMeta eqMeta[lmf::dsp::Equalizer::kNumBands] = {
        { "HPF", "HPF On",  "eq_hp",  false, "20",   "300" },
        { "LS",  "Low Sh",  "eq_ls",  true,  "40",   "400" },
        { "LM",  "Low Mid", "eq_lm",  true,  "120",  "1k"  },
        { "MID", "Mid",     "eq_mid", true,  "400",  "4k"  },
        { "HM",  "Hi Mid",  "eq_hm",  true,  "1.5k", "8k"  },
        { "HS",  "Hi Sh",   "eq_hs",  true,  "4k",   "16k" }
    };

    for (int i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
        const auto& m = eqMeta[i];
        auto& tab = eqBandTabBtns_[static_cast<size_t>(i)];
        tab.setButtonText(m.tabName);
        tab.setClickingTogglesState(false);
        tab.onClick = [this, i]() { selectEqBand(i); };
        eqPanel_.addAndMakeVisible(tab);

        auto& set = eqBandSets_[static_cast<size_t>(i)];
        set.onBtn.setButtonText(juce::String(m.fullName) + " Active");
        set.onBtn.setClickingTogglesState(true);
        set.onBtn.setColour(juce::TextButton::buttonOnColourId, lmf::ui::Colors::electricBlue);
        set.onBtn.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        eqPanel_.addChildComponent(set.onBtn);

        const juce::String pfx(m.prefix);
        set.onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            audioProcessor_.getAPVTS(), pfx + "_on", set.onBtn);

        set.freqKnob = std::make_unique<lmf::ui::KnobComponent>(
            audioProcessor_.getAPVTS(), pfx + "_freq", "Freq", lmf::ui::Colors::gold, "Hz",
            lmf::ui::KnobComponent::Layout::Vertical, m.minFreq, m.maxFreq);
        eqPanel_.addChildComponent(*set.freqKnob);

        if (m.hasGain) {
            set.gainKnob = std::make_unique<lmf::ui::KnobComponent>(
                audioProcessor_.getAPVTS(), pfx + "_gain", "Gain", lmf::ui::Colors::electricBlue, "dB",
                lmf::ui::KnobComponent::Layout::Vertical, "-12", "+12");
            eqPanel_.addChildComponent(*set.gainKnob);
        }

        set.qKnob = std::make_unique<lmf::ui::KnobComponent>(
            audioProcessor_.getAPVTS(), pfx + "_q", "Q", lmf::ui::Colors::goldDark, "Q",
            lmf::ui::KnobComponent::Layout::Vertical, "0.4", "6");
        eqPanel_.addChildComponent(*set.qKnob);

        set.onBtn.onClick = [this]() { syncModuleEnableStates(); };
    }
    selectEqBand(3);

    // D. Compressor
    compPanel_.addAndMakeVisible(compThreshKnob_);
    compPanel_.addAndMakeVisible(compRatioKnob_);
    compPanel_.addAndMakeVisible(compAttackKnob_);
    compPanel_.addAndMakeVisible(compReleaseKnob_);
    compPanel_.addAndMakeVisible(compKneeKnob_);
    compPanel_.addAndMakeVisible(compMakeupKnob_);
    compPanel_.addAndMakeVisible(compGrMeter_);

    // E. De-Esser
    deessPanel_.addAndMakeVisible(deessThreshKnob_);
    deessPanel_.addAndMakeVisible(deessFreqKnob_);
    deessPanel_.addAndMakeVisible(deessAttackKnob_);
    deessPanel_.addAndMakeVisible(deessReleaseKnob_);
    deessPanel_.addAndMakeVisible(deessAmountKnob_);

    // F. Reverb
    reverbPanel_.addAndMakeVisible(reverbRoomSizeKnob_);
    reverbPanel_.addAndMakeVisible(reverbDecayKnob_);
    reverbPanel_.addAndMakeVisible(reverbDampingKnob_);
    reverbPanel_.addAndMakeVisible(reverbMixKnob_);
    reverbPanel_.addAndMakeVisible(reverbPredelayKnob_);
    reverbTypeLabel_.setText("Type", juce::dontSendNotification);
    reverbTypeLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    reverbTypeLabel_.setColour(juce::Label::textColourId, lmf::ui::Colors::textSecondary);
    reverbPanel_.addAndMakeVisible(reverbTypeLabel_);
    reverbTypeBox_.addItemList({ "Room", "Hall", "Plate" }, 1);
    reverbPanel_.addAndMakeVisible(reverbTypeBox_);
    reverbTypeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "reverb_type", reverbTypeBox_);

    // G. Delay
    delayPanel_.addAndMakeVisible(delayMixKnob_);
    delayPanel_.addAndMakeVisible(delayTimeKnob_);
    delayPanel_.addAndMakeVisible(delayFeedbackKnob_);
    delayPanel_.addAndMakeVisible(delayLowCutKnob_);
    delayPanel_.addAndMakeVisible(delayHighCutKnob_);
    delayTypeLabel_.setText("Type", juce::dontSendNotification);
    delayTypeLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    delayTypeLabel_.setColour(juce::Label::textColourId, lmf::ui::Colors::textSecondary);
    delayPanel_.addAndMakeVisible(delayTypeLabel_);
    delayTypeBox_.addItemList({ "Mono", "Stereo", "Ping Pong" }, 1);
    delayPanel_.addAndMakeVisible(delayTypeBox_);
    delayTypeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "delay_type", delayTypeBox_);

    // H. Presence / Stereo
    stereoPanel_.addAndMakeVisible(stereoPresenceKnob_);
    stereoPanel_.addAndMakeVisible(stereoWidthKnob_);
    stereoPanel_.addAndMakeVisible(stereoPanKnob_);
    stereoMeter_.setOnClipClicked([this]() { audioProcessor_.resetClipIndicator(); });
    stereoPanel_.addAndMakeVisible(stereoMeter_);

    // I. Protection Limiter
    limiterPanel_.addAndMakeVisible(limThreshKnob_);
    limiterPanel_.addAndMakeVisible(limCeilingKnob_);
    limOutputMeter_.setOnClipClicked([this]() { audioProcessor_.resetClipIndicator(); });
    limiterPanel_.addAndMakeVisible(limOutputMeter_);

    // Bottom Master Console
    masterInputMeter_.setOnClipClicked([this]() { audioProcessor_.resetClipIndicator(); });
    addAndMakeVisible(masterInputMeter_);
    addAndMakeVisible(inGainKnob_);
    addAndMakeVisible(waveform_);
    addAndMakeVisible(outGainKnob_);
    masterOutputMeter_.setOnClipClicked([this]() { audioProcessor_.resetClipIndicator(); });
    addAndMakeVisible(masterOutputMeter_);

    analogModeBtn_.setClickingTogglesState(true);
    analogModeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor_.getAPVTS(), "analog_mode", analogModeBtn_);
    analogModeBtn_.onClick = [this]() { updateAnalogAppearance(); };
    addAndMakeVisible(analogModeBtn_);
    updateAnalogAppearance();

    globalBypassBtn_.setClickingTogglesState(true);
    globalBypassAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor_.getAPVTS(), "global_bypass", globalBypassBtn_);
    globalBypassBtn_.onClick = [this]() { updateBypassAppearance(); };
    addAndMakeVisible(globalBypassBtn_);
    updateBypassAppearance();

    resetBtn_.onClick = [this]() {
        audioProcessor_.getPresetManager().restoreDefaults();
        presetBox_.setSelectedId(1, juce::dontSendNotification);
        audioProcessor_.resetClipIndicator();
        syncModuleEnableStates();
    };
    addAndMakeVisible(resetBtn_);

    syncModuleEnableStates();

    setResizable(true, true);
    setResizeLimits(720, 480, 1920, 1080);
    setSize(900, 600);

    startTimerHz(30);
}

LMFVocalStudioOneAudioProcessorEditor::~LMFVocalStudioOneAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void LMFVocalStudioOneAudioProcessorEditor::selectEqBand(int bandIdx) {
    selectedEqBand_ = std::clamp(bandIdx, 0, lmf::dsp::Equalizer::kNumBands - 1);
    for (int i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
        const bool sel = (i == selectedEqBand_);
        auto& tab = eqBandTabBtns_[static_cast<size_t>(i)];
        tab.setColour(juce::TextButton::buttonColourId,
                      sel ? lmf::ui::Colors::electricBlue : juce::Colour(0xFFFFFFFF));
        tab.setColour(juce::TextButton::textColourOffId,
                      sel ? juce::Colours::white : lmf::ui::Colors::textPrimary);
        tab.repaint();

        auto& set = eqBandSets_[static_cast<size_t>(i)];
        set.onBtn.setVisible(sel);
        if (set.freqKnob) set.freqKnob->setVisible(sel);
        if (set.gainKnob) set.gainKnob->setVisible(sel);
        if (set.qKnob) set.qKnob->setVisible(sel);
    }
    syncModuleEnableStates();
    resized();
}

void LMFVocalStudioOneAudioProcessorEditor::updateABButtonLabel() {
    const bool isB = audioProcessor_.isSlotBActive();
    abButton_.setButtonText(isB ? "A / [B]" : "[A] / B");
    abButton_.setColour(juce::TextButton::buttonColourId,
                        isB ? lmf::ui::Colors::electricBlue : lmf::ui::Colors::gold);
    abButton_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
}

void LMFVocalStudioOneAudioProcessorEditor::updateAnalogAppearance() {
    const bool on = analogModeBtn_.getToggleState();
    const juce::String txt = on ? "ANALOG ON" : "ANALOG OFF";
    if (analogModeBtn_.getButtonText() == txt) {
        return;
    }
    analogModeBtn_.setButtonText(txt);
    analogModeBtn_.setColour(juce::TextButton::buttonOnColourId, lmf::ui::Colors::gold);
    analogModeBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFFFFFF));
    analogModeBtn_.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    analogModeBtn_.setColour(juce::TextButton::textColourOffId, lmf::ui::Colors::textSecondary);
    analogModeBtn_.repaint();
}

void LMFVocalStudioOneAudioProcessorEditor::updateBypassAppearance() {
    const bool bypassed = globalBypassBtn_.getToggleState();
    const juce::String txt = bypassed ? "BYPASSED" : "BYPASS";
    if (globalBypassBtn_.getButtonText() == txt) {
        return;
    }
    globalBypassBtn_.setButtonText(txt);
    globalBypassBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFFFFFF));
    globalBypassBtn_.setColour(juce::TextButton::buttonOnColourId, lmf::ui::Colors::ledRed);
    globalBypassBtn_.setColour(juce::TextButton::textColourOffId, lmf::ui::Colors::textPrimary);
    globalBypassBtn_.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    globalBypassBtn_.repaint();
}

void LMFVocalStudioOneAudioProcessorEditor::syncModuleEnableStates() {
    const bool gateOn = gatePanel_.isModuleActive();
    for (auto* k : { &gateThreshKnob_, &gateAttackKnob_, &gateHoldKnob_, &gateReleaseKnob_, &gateRangeKnob_ }) {
        k->setModuleEnabled(gateOn);
    }
    gateKeyFilterBox_.setEnabled(gateOn);

    const bool nrOn = nrPanel_.isModuleActive();
    for (auto* k : { &nrAmountKnob_, &nrThreshKnob_, &nrAttackKnob_, &nrReleaseKnob_ }) {
        k->setModuleEnabled(nrOn);
    }
    nrModeBox_.setEnabled(nrOn);

    const bool eqOn = eqPanel_.isModuleActive();
    for (int i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
        auto& set = eqBandSets_[static_cast<size_t>(i)];
        set.onBtn.setEnabled(eqOn);
        const bool bandEnabled = eqOn && set.onBtn.getToggleState();
        if (set.freqKnob) set.freqKnob->setModuleEnabled(bandEnabled);
        if (set.gainKnob) set.gainKnob->setModuleEnabled(bandEnabled);
        if (set.qKnob) set.qKnob->setModuleEnabled(bandEnabled);
    }

    const bool compOn = compPanel_.isModuleActive();
    for (auto* k : { &compThreshKnob_, &compRatioKnob_, &compAttackKnob_, &compReleaseKnob_, &compKneeKnob_, &compMakeupKnob_ }) {
        k->setModuleEnabled(compOn);
    }

    const bool deessOn = deessPanel_.isModuleActive();
    for (auto* k : { &deessThreshKnob_, &deessFreqKnob_, &deessAttackKnob_, &deessReleaseKnob_, &deessAmountKnob_ }) {
        k->setModuleEnabled(deessOn);
    }

    const bool revOn = reverbPanel_.isModuleActive();
    for (auto* k : { &reverbRoomSizeKnob_, &reverbDecayKnob_, &reverbDampingKnob_, &reverbMixKnob_, &reverbPredelayKnob_ }) {
        k->setModuleEnabled(revOn);
    }
    reverbTypeBox_.setEnabled(revOn);

    const bool delOn = delayPanel_.isModuleActive();
    for (auto* k : { &delayMixKnob_, &delayTimeKnob_, &delayFeedbackKnob_, &delayLowCutKnob_, &delayHighCutKnob_ }) {
        k->setModuleEnabled(delOn);
    }
    delayTypeBox_.setEnabled(delOn);

    const bool stereoOn = stereoPanel_.isModuleActive();
    for (auto* k : { &stereoPresenceKnob_, &stereoWidthKnob_, &stereoPanKnob_ }) {
        k->setModuleEnabled(stereoOn);
    }

    const bool limOn = limiterPanel_.isModuleActive();
    limThreshKnob_.setModuleEnabled(limOn);
    limCeilingKnob_.setModuleEnabled(limOn);
}

void LMFVocalStudioOneAudioProcessorEditor::timerCallback() {
    const auto snap = audioProcessor_.getMeterSnapshot();

    gateMeter_.setGateLinear(snap.gateGainLinear);
    compGrMeter_.setGainReductionDb(snap.compGainReductionDb);
    stereoMeter_.setStereoLevels(snap.outputPeakL, snap.outputPeakR, snap.outputClipping);
    limOutputMeter_.setStereoLevels(snap.outputPeakL, snap.outputPeakR, snap.outputClipping);
    masterInputMeter_.setStereoLevels(snap.inputPeakL, snap.inputPeakR, snap.inputClipping);
    masterOutputMeter_.setStereoLevels(snap.outputPeakL, snap.outputPeakR, snap.outputClipping);

    const auto& apvts = audioProcessor_.getAPVTS();
    const bool bypassed = apvts.getRawParameterValue("global_bypass")->load(std::memory_order_relaxed) >= 0.5f;
    waveform_.updateWaveform(snap.waveformBars, bypassed);

    const double sr = audioProcessor_.getSampleRate() > 1000.0 ? audioProcessor_.getSampleRate() : 48000.0;
    eqCurve_.setTargetParameters(audioProcessor_.getCurrentEqParameters(), selectedEqBand_, sr);
    eqCurve_.tickAnimation();

    for (auto* panel : { &gatePanel_, &nrPanel_, &eqPanel_, &compPanel_, &deessPanel_,
                         &reverbPanel_, &delayPanel_, &stereoPanel_, &limiterPanel_ }) {
        panel->tickAnimation();
    }

    updateAnalogAppearance();
    updateBypassAppearance();
}

void LMFVocalStudioOneAudioProcessorEditor::paint(juce::Graphics& g) {
    const int w = getWidth();
    const int h = getHeight();
    constexpr int headerH = 46;
    constexpr int footerH = 18;
    constexpr int masterH = 80;
    const int masterY = h - footerH - masterH - 5;

    juce::ColourGradient background(lmf::ui::Colors::chassisLight, 0.0f, 0.0f,
                                    lmf::ui::Colors::chassisBottom, 0.0f, static_cast<float>(h), false);
    g.setGradientFill(background);
    g.fillAll();

    g.setColour(lmf::ui::Colors::headerBar);
    g.fillRect(0, 0, w, headerH);
    g.setColour(lmf::ui::Colors::borderLight);
    g.drawHorizontalLine(headerH - 1, 0.0f, static_cast<float>(w));
    g.setColour(lmf::ui::Colors::gold.withAlpha(0.65f));
    g.fillRect(0, headerH - 2, w, 2);

    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, { 11.0f, 8.0f, 30.0f, 29.0f }, lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(14.0f, true));
    g.setColour(lmf::ui::Colors::goldDark);
    g.drawText("LMF RECORD'S", 46, 7, 150, 18, juce::Justification::centredLeft, false);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("VOCAL STUDIO ONE  |  VST3", 47, 25, 170, 13, juce::Justification::centredLeft, false);

    const juce::Rectangle<float> console(8.0f, static_cast<float>(masterY), static_cast<float>(w - 16),
                                         static_cast<float>(masterH));
    g.setColour(juce::Colour(0xFF94A3B8).withAlpha(0.14f));
    g.fillRoundedRectangle(console.translated(0.0f, 1.0f), 7.0f);
    g.setColour(lmf::ui::Colors::panelBgTop);
    g.fillRoundedRectangle(console, 7.0f);
    g.setColour(lmf::ui::Colors::borderLight);
    g.drawRoundedRectangle(console, 7.0f, 1.0f);
    g.setColour(lmf::ui::Colors::gold.withAlpha(0.65f));
    g.fillRoundedRectangle(console.getX() + 10.0f, console.getY() + 1.0f, console.getWidth() - 20.0f, 2.0f, 1.0f);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(8.5f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("INPUT", 17, masterY + 4, 100, 11, juce::Justification::centredLeft, false);
    g.drawText("OUTPUT", w - 340, masterY + 4, 100, 11, juce::Justification::centredLeft, false);
    g.drawText("MASTER", w - 190, masterY + 4, 150, 11, juce::Justification::centredLeft, false);

    const int footerY = h - footerH;
    g.setColour(lmf::ui::Colors::headerBar);
    g.fillRect(0, footerY, w, footerH);
    g.setColour(lmf::ui::Colors::borderLight);
    g.drawHorizontalLine(footerY, 0.0f, static_cast<float>(w));
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(8.5f, false));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("LMF RECORD'S  |  VOCAL STUDIO ONE v1.0", 12, footerY, w - 24, footerH,
               juce::Justification::centredRight, false);
}

void LMFVocalStudioOneAudioProcessorEditor::resized() {
    const int w = getWidth();
    const int h = getHeight();
    constexpr int headerH = 46;
    constexpr int footerH = 18;
    constexpr int masterH = 80;
    const int masterY = h - footerH - masterH - 5;

    int right = w - 10;
    const auto placeHeaderControl = [&right](juce::Component& component, int width) {
        right -= width;
        component.setBounds(right, 10, width, 24);
        right -= 4;
    };
    placeHeaderControl(settingsDefaultBtn_, 54);
    placeHeaderControl(loadPresetBtn_, 44);
    placeHeaderControl(savePresetBtn_, 44);
    placeHeaderControl(copyAbButton_, 40);
    placeHeaderControl(abButton_, 50);
    placeHeaderControl(presetBox_, 138);
    placeHeaderControl(nextPresetBtn_, 20);
    placeHeaderControl(prevPresetBtn_, 20);

    const int tabsBottom = masterY - 5;
    tabs_.setBounds(8, headerH, w - 16, std::max(0, tabsBottom - headerH));

    const auto cell = [](juce::Rectangle<int> row, int index, int count) {
        const int left = row.getX() + row.getWidth() * index / count;
        const int rightEdge = row.getX() + row.getWidth() * (index + 1) / count;
        return juce::Rectangle<int>(left, row.getY(), rightEdge - left, row.getHeight());
    };
    const auto panelBounds = [](juce::Component& page) {
        return page.getLocalBounds().reduced(8, 6);
    };

    gatePanel_.setBounds(panelBounds(gatePage_));
    nrPanel_.setBounds(panelBounds(inputPage_));
    eqPanel_.setBounds(panelBounds(eqPage_));
    compPanel_.setBounds(panelBounds(compPage_));
    deessPanel_.setBounds(panelBounds(deessPage_));
    stereoPanel_.setBounds(panelBounds(stereoPage_));
    limiterPanel_.setBounds(panelBounds(outputPage_));

    auto fxArea = panelBounds(fxPage_);
    const int fxGap = 8;
    const int fxWidth = std::max(0, (fxArea.getWidth() - fxGap) / 2);
    reverbPanel_.setBounds(fxArea.removeFromLeft(fxWidth));
    fxArea.removeFromLeft(fxGap);
    delayPanel_.setBounds(fxArea);

    // Gate: five controls, activity meter and side-chain filter in a compact two-row layout.
    {
        auto area = gatePanel_.getContentArea();
        auto filterRow = area.removeFromBottom(34);
        gateKeyLabel_.setBounds(filterRow.removeFromTop(13));
        gateKeyFilterBox_.setBounds(filterRow.reduced(2, 0));
        auto meterArea = area.removeFromRight(26).reduced(1, 3);
        gateMeter_.setBounds(meterArea);
        auto top = area.removeFromTop(area.getHeight() / 2);
        gateThreshKnob_.setBounds(cell(top, 0, 3).reduced(2, 0));
        gateAttackKnob_.setBounds(cell(top, 1, 3).reduced(2, 0));
        gateHoldKnob_.setBounds(cell(top, 2, 3).reduced(2, 0));
        gateReleaseKnob_.setBounds(cell(area, 0, 2).reduced(2, 0));
        gateRangeKnob_.setBounds(cell(area, 1, 2).reduced(2, 0));
    }

    // Input noise reduction: four controls in a two-by-two grid, with mode selection below.
    {
        auto area = nrPanel_.getContentArea();
        auto modeRow = area.removeFromBottom(34);
        nrModeLabel_.setBounds(modeRow.removeFromTop(13));
        nrModeBox_.setBounds(modeRow.reduced(2, 0));
        auto top = area.removeFromTop(area.getHeight() / 2);
        nrAmountKnob_.setBounds(cell(top, 0, 2).reduced(3, 0));
        nrThreshKnob_.setBounds(cell(top, 1, 2).reduced(3, 0));
        nrAttackKnob_.setBounds(cell(area, 0, 2).reduced(3, 0));
        nrReleaseKnob_.setBounds(cell(area, 1, 2).reduced(3, 0));
    }

    // EQ: responsive curve, band selector and three controls for the selected band.
    {
        auto area = eqPanel_.getContentArea();
        const int curveHeight = std::min(100, std::max(54, area.getHeight() / 3));
        eqCurve_.setBounds(area.removeFromTop(std::min(curveHeight, area.getHeight())));
        area.removeFromTop(std::min(4, area.getHeight()));
        auto tabRow = area.removeFromTop(std::min(22, area.getHeight()));
        for (int i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
            eqBandTabBtns_[static_cast<size_t>(i)].setBounds(cell(tabRow, i, lmf::dsp::Equalizer::kNumBands).reduced(1, 0));
        }
        auto onRow = area.removeFromTop(std::min(22, area.getHeight()));
        for (auto& set : eqBandSets_)
            set.onBtn.setBounds(onRow.reduced(4, 0));
        auto controls = area.reduced(3, 0);
        for (auto& set : eqBandSets_) {
            if (set.gainKnob) {
                set.freqKnob->setBounds(cell(controls, 0, 3));
                set.gainKnob->setBounds(cell(controls, 1, 3));
                set.qKnob->setBounds(cell(controls, 2, 3));
            } else {
                set.freqKnob->setBounds(cell(controls, 0, 2));
                set.qKnob->setBounds(cell(controls, 1, 2));
            }
        }
    }

    // Compressor: paired controls with a dedicated gain-reduction meter.
    {
        auto area = compPanel_.getContentArea();
        auto meterArea = area.removeFromRight(34).reduced(2, 3);
        compGrMeter_.setBounds(meterArea);
        auto top = area.removeFromTop(area.getHeight() / 2);
        compThreshKnob_.setBounds(cell(top, 0, 2).reduced(2, 0));
        compRatioKnob_.setBounds(cell(top, 1, 2).reduced(2, 0));
        auto bottom = area;
        const int rowHeight = bottom.getHeight() / 2;
        compAttackKnob_.setBounds(cell(bottom.withHeight(rowHeight), 0, 2).reduced(2, 0));
        compReleaseKnob_.setBounds(cell(bottom.withHeight(rowHeight), 1, 2).reduced(2, 0));
        auto secondRow = bottom.withY(bottom.getY() + rowHeight).withHeight(bottom.getHeight() - rowHeight);
        compKneeKnob_.setBounds(cell(secondRow, 0, 2).reduced(2, 0));
        compMakeupKnob_.setBounds(cell(secondRow, 1, 2).reduced(2, 0));
    }

    // De-Esser: three controls above two controls, preserving usable dial dimensions.
    {
        auto area = deessPanel_.getContentArea();
        auto top = area.removeFromTop(area.getHeight() / 2);
        deessThreshKnob_.setBounds(cell(top, 0, 3).reduced(2, 0));
        deessFreqKnob_.setBounds(cell(top, 1, 3).reduced(2, 0));
        deessAmountKnob_.setBounds(cell(top, 2, 3).reduced(2, 0));
        deessAttackKnob_.setBounds(cell(area, 0, 2).reduced(2, 0));
        deessReleaseKnob_.setBounds(cell(area, 1, 2).reduced(2, 0));
    }

    // FX: reverb and delay sit side by side, each with a two-column control grid.
    {
        auto area = reverbPanel_.getContentArea();
        auto typeRow = area.removeFromBottom(34);
        reverbTypeLabel_.setBounds(typeRow.removeFromTop(13));
        reverbTypeBox_.setBounds(typeRow.reduced(2, 0));
        auto firstRow = area.removeFromTop(area.getHeight() / 2);
        reverbRoomSizeKnob_.setBounds(cell(firstRow, 0, 2).reduced(2, 0));
        reverbDecayKnob_.setBounds(cell(firstRow, 1, 2).reduced(2, 0));
        auto secondRow = area.removeFromTop(area.getHeight() / 2);
        reverbDampingKnob_.setBounds(cell(secondRow, 0, 2).reduced(2, 0));
        reverbMixKnob_.setBounds(cell(secondRow, 1, 2).reduced(2, 0));
        reverbPredelayKnob_.setBounds(area.reduced(4, 0));
    }
    {
        auto area = delayPanel_.getContentArea();
        auto typeRow = area.removeFromBottom(34);
        delayTypeLabel_.setBounds(typeRow.removeFromTop(13));
        delayTypeBox_.setBounds(typeRow.reduced(2, 0));
        auto firstRow = area.removeFromTop(area.getHeight() / 3);
        delayMixKnob_.setBounds(cell(firstRow, 0, 2).reduced(2, 0));
        delayTimeKnob_.setBounds(cell(firstRow, 1, 2).reduced(2, 0));
        auto secondRow = area.removeFromTop(area.getHeight() / 2);
        delayFeedbackKnob_.setBounds(cell(secondRow, 0, 2).reduced(2, 0));
        delayLowCutKnob_.setBounds(cell(secondRow, 1, 2).reduced(2, 0));
        delayHighCutKnob_.setBounds(area.reduced(4, 0));
    }

    // Stereo and output retain their meters while sharing available space proportionally.
    {
        auto area = stereoPanel_.getContentArea();
        auto knobs = area.removeFromTop(static_cast<int>(area.getHeight() * 0.58f));
        stereoPresenceKnob_.setBounds(cell(knobs, 0, 3).reduced(2, 0));
        stereoWidthKnob_.setBounds(cell(knobs, 1, 3).reduced(2, 0));
        stereoPanKnob_.setBounds(cell(knobs, 2, 3).reduced(2, 0));
        stereoMeter_.setBounds(area.reduced(4, 2));
    }
    {
        auto area = limiterPanel_.getContentArea();
        auto knobs = area.removeFromTop(static_cast<int>(area.getHeight() * 0.55f));
        limThreshKnob_.setBounds(cell(knobs, 0, 2).reduced(2, 0));
        limCeilingKnob_.setBounds(cell(knobs, 1, 2).reduced(2, 0));
        limOutputMeter_.setBounds(area.reduced(4, 2));
    }

    // Master strip: meters and gain controls flank the waveform; utility buttons remain visible.
    const int innerX = 14;
    const int innerWidth = std::max(0, w - 28);
    constexpr int stageWidth = 142;
    constexpr int utilityWidth = 184;
    constexpr int sectionGap = 8;
    const int waveWidth = std::max(0, innerWidth - stageWidth * 2 - utilityWidth - sectionGap * 3);
    int x = innerX;
    masterInputMeter_.setBounds(x + 2, masterY + 17, 48, masterH - 22);
    inGainKnob_.setBounds(x + 56, masterY + 7, 78, masterH - 12);
    x += stageWidth + sectionGap;
    waveform_.setBounds(x, masterY + 7, waveWidth, masterH - 14);
    x += waveWidth + sectionGap;
    outGainKnob_.setBounds(x + 4, masterY + 7, 78, masterH - 12);
    masterOutputMeter_.setBounds(x + 88, masterY + 17, 48, masterH - 22);
    x += stageWidth + sectionGap;
    analogModeBtn_.setBounds(x + 4, masterY + 10, 78, 23);
    globalBypassBtn_.setBounds(x + 4, masterY + 44, 76, 25);
    resetBtn_.setBounds(x + 86, masterY + 44, 72, 25);
}
