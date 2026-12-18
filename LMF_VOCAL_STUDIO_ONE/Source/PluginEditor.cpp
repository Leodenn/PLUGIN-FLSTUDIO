#include "PluginEditor.h"
#include <cmath>

LMFVocalStudioOneAudioProcessorEditor::LMFVocalStudioOneAudioProcessorEditor(LMFVocalStudioOneAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      gatePanel_(p.getAPVTS(), "gate_active", "GATE", "NOISE CONTROL", lmf::ui::Colors::modGate, lmf::ui::ModulePanel::IconType::Gate),
      nrPanel_(p.getAPVTS(), "nr_active", "NOISE REDUCTION", "CLEANER SOUND", lmf::ui::Colors::modNR, lmf::ui::ModulePanel::IconType::NoiseReduction),
      eqPanel_(p.getAPVTS(), "eq_active", "EQUALIZER", "TONE CONTROL", lmf::ui::Colors::modEQ, lmf::ui::ModulePanel::IconType::Equalizer),
      compPanel_(p.getAPVTS(), "comp_active", "COMPRESSOR", "DYNAMICS", lmf::ui::Colors::modComp, lmf::ui::ModulePanel::IconType::Compressor),
      deessPanel_(p.getAPVTS(), "deess_active", "DE-ESSER", "SIBILANCE CONTROL", lmf::ui::Colors::modDeEss, lmf::ui::ModulePanel::IconType::DeEsser),
      reverbPanel_(p.getAPVTS(), "reverb_active", "REVERB", "SPACE", lmf::ui::Colors::modReverb, lmf::ui::ModulePanel::IconType::Reverb),
      delayPanel_(p.getAPVTS(), "delay_active", "DELAY", "ECHO", lmf::ui::Colors::modDelay, lmf::ui::ModulePanel::IconType::Delay),
      stereoPanel_(p.getAPVTS(), "stereo_active", "STEREO", "WIDTH", lmf::ui::Colors::modStereo, lmf::ui::ModulePanel::IconType::Stereo),
      limiterPanel_(p.getAPVTS(), "out_active", "LIMITER", "FINAL LEVEL", lmf::ui::Colors::modLimiter, lmf::ui::ModulePanel::IconType::Limiter),
      gateThreshKnob_(p.getAPVTS(), "gate_threshold", "Threshold", lmf::ui::Colors::modGate, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-90", "0"),
      gateAttackKnob_(p.getAPVTS(), "gate_attack", "Attack", lmf::ui::Colors::modGate, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0.1", "100"),
      gateReleaseKnob_(p.getAPVTS(), "gate_release", "Release", lmf::ui::Colors::modGate, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1000"),
      gateRangeKnob_(p.getAPVTS(), "gate_range", "Range", lmf::ui::Colors::modGate, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-100", "0"),
      nrAmountKnob_(p.getAPVTS(), "nr_amount", "Amount", lmf::ui::Colors::modNR, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      nrThreshKnob_(p.getAPVTS(), "nr_threshold", "Threshold", lmf::ui::Colors::modNR, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-70", "0"),
      nrAttackKnob_(p.getAPVTS(), "nr_attack", "Attack", lmf::ui::Colors::modNR, "ms", lmf::ui::KnobComponent::Layout::Vertical, "1", "50"),
      nrReleaseKnob_(p.getAPVTS(), "nr_release", "Release", lmf::ui::Colors::modNR, "ms", lmf::ui::KnobComponent::Layout::Vertical, "50", "1000"),
      eqLowKnob_(p.getAPVTS(), "eq_low", "Low", lmf::ui::Colors::modEQ, "dB", lmf::ui::KnobComponent::Layout::HorizontalRight),
      eqMidKnob_(p.getAPVTS(), "eq_mid", "Mid", lmf::ui::Colors::modEQ, "dB", lmf::ui::KnobComponent::Layout::HorizontalRight),
      eqHighKnob_(p.getAPVTS(), "eq_high", "High", lmf::ui::Colors::modEQ, "dB", lmf::ui::KnobComponent::Layout::HorizontalRight),
      compThreshKnob_(p.getAPVTS(), "comp_threshold", "Threshold", lmf::ui::Colors::modComp, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-60", "0"),
      compRatioKnob_(p.getAPVTS(), "comp_ratio", "Ratio", lmf::ui::Colors::modComp, ":1", lmf::ui::KnobComponent::Layout::Vertical, "1", "20"),
      compAttackKnob_(p.getAPVTS(), "comp_attack", "Attack", lmf::ui::Colors::modComp, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0.5", "100"),
      compReleaseKnob_(p.getAPVTS(), "comp_release", "Release", lmf::ui::Colors::modComp, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1000"),
      compKneeKnob_(p.getAPVTS(), "comp_knee", "Knee", lmf::ui::Colors::modComp, "%", lmf::ui::KnobComponent::Layout::Vertical, "Hard", "Soft"),
      compMakeupKnob_(p.getAPVTS(), "comp_makeup", "Makeup", lmf::ui::Colors::modComp, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-12", "+24"),
      deessThreshKnob_(p.getAPVTS(), "deess_threshold", "Threshold", lmf::ui::Colors::modDeEss, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-60", "0"),
      deessFreqKnob_(p.getAPVTS(), "deess_freq", "Freq", lmf::ui::Colors::modDeEss, "Hz", lmf::ui::KnobComponent::Layout::Vertical, "1k", "16k"),
      deessAttackKnob_(p.getAPVTS(), "deess_attack", "Attack", lmf::ui::Colors::modDeEss, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0.1", "100"),
      deessReleaseKnob_(p.getAPVTS(), "deess_release", "Release", lmf::ui::Colors::modDeEss, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1000"),
      deessAmountKnob_(p.getAPVTS(), "deess_amount", "Amount", lmf::ui::Colors::modDeEss, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      reverbMixKnob_(p.getAPVTS(), "reverb_mix", "Mix", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      reverbPredelayKnob_(p.getAPVTS(), "reverb_predelay", "Pre-Delay", lmf::ui::Colors::modReverb, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0", "200"),
      reverbDecayKnob_(p.getAPVTS(), "reverb_decay", "Decay", lmf::ui::Colors::modReverb, "s", lmf::ui::KnobComponent::Layout::Vertical, "0.1", "10"),
      reverbToneKnob_(p.getAPVTS(), "reverb_tone", "Tone", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      delayMixKnob_(p.getAPVTS(), "delay_mix", "Mix", lmf::ui::Colors::modDelay, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      delayTimeKnob_(p.getAPVTS(), "delay_time", "Time", lmf::ui::Colors::modDelay, "ms", lmf::ui::KnobComponent::Layout::Vertical, "10", "1000"),
      delayFeedbackKnob_(p.getAPVTS(), "delay_feedback", "Feedback", lmf::ui::Colors::modDelay, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "85"),
      delayLowCutKnob_(p.getAPVTS(), "delay_lowcut", "Low Cut", lmf::ui::Colors::modDelay, "Hz", lmf::ui::KnobComponent::Layout::Vertical, "20", "2k"),
      delayHighCutKnob_(p.getAPVTS(), "delay_highcut", "High Cut", lmf::ui::Colors::modDelay, "Hz", lmf::ui::KnobComponent::Layout::Vertical, "1k", "20k"),
      stereoWidthKnob_(p.getAPVTS(), "stereo_width", "Width", lmf::ui::Colors::modStereo, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "200"),
      stereoPanKnob_(p.getAPVTS(), "stereo_pan", "Pan", lmf::ui::Colors::modStereo, "%", lmf::ui::KnobComponent::Layout::Vertical, "L", "R"),
      stereoPresenceKnob_(p.getAPVTS(), "stereo_presence", "Presence", lmf::ui::Colors::modStereo, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      limThreshKnob_(p.getAPVTS(), "out_lim_thresh", "Threshold", lmf::ui::Colors::modLimiter, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-12", "0"),
      limCeilingKnob_(p.getAPVTS(), "out_lim_ceiling", "Ceiling", lmf::ui::Colors::modLimiter, "dB", lmf::ui::KnobComponent::Layout::Vertical, "-6", "-0.1"),
      inGainKnob_(p.getAPVTS(), "in_gain", "", lmf::ui::Colors::gold, "dB", lmf::ui::KnobComponent::Layout::Vertical),
      outGainKnob_(p.getAPVTS(), "out_gain", "", lmf::ui::Colors::gold, "dB", lmf::ui::KnobComponent::Layout::Vertical) {
    setLookAndFeel(&lookAndFeel_);

    // Custom value formatters matching hardware readouts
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

    // Add 9 Module Panels
    for (auto* panel : { &gatePanel_, &nrPanel_, &eqPanel_, &compPanel_, &deessPanel_,
                         &reverbPanel_, &delayPanel_, &stereoPanel_, &limiterPanel_ }) {
        addAndMakeVisible(panel);
        panel->setOnActiveChanged([this](bool) { syncModuleEnableStates(); });
    }

    // A. Gate
    gatePanel_.addAndMakeVisible(gateThreshKnob_);
    gatePanel_.addAndMakeVisible(gateAttackKnob_);
    gatePanel_.addAndMakeVisible(gateReleaseKnob_);
    gatePanel_.addAndMakeVisible(gateRangeKnob_);
    gatePanel_.addAndMakeVisible(gateMeter_);
    gateKeyLabel_.setText("Key Filter", juce::dontSendNotification);
    gateKeyLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, false));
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
    nrModeLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, false));
    nrModeLabel_.setColour(juce::Label::textColourId, lmf::ui::Colors::textSecondary);
    nrPanel_.addAndMakeVisible(nrModeLabel_);
    nrModeBox_.addItemList({ "Gentle", "Standard", "Aggressive" }, 1);
    nrPanel_.addAndMakeVisible(nrModeBox_);
    nrModeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "nr_mode", nrModeBox_);

    // C. Equalizer
    eqPanel_.addAndMakeVisible(eqCurve_);
    eqPanel_.addAndMakeVisible(eqLowKnob_);
    eqPanel_.addAndMakeVisible(eqMidKnob_);
    eqPanel_.addAndMakeVisible(eqHighKnob_);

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
    reverbPanel_.addAndMakeVisible(reverbMixKnob_);
    reverbPanel_.addAndMakeVisible(reverbPredelayKnob_);
    reverbPanel_.addAndMakeVisible(reverbDecayKnob_);
    reverbPanel_.addAndMakeVisible(reverbToneKnob_);
    reverbTypeLabel_.setText("Type", juce::dontSendNotification);
    reverbTypeLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, false));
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
    delayTypeLabel_.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, false));
    delayTypeLabel_.setColour(juce::Label::textColourId, lmf::ui::Colors::textSecondary);
    delayPanel_.addAndMakeVisible(delayTypeLabel_);
    delayTypeBox_.addItemList({ "Mono", "Stereo", "Ping Pong" }, 1);
    delayPanel_.addAndMakeVisible(delayTypeBox_);
    delayTypeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "delay_type", delayTypeBox_);

    // H. Stereo
    stereoPanel_.addAndMakeVisible(stereoWidthKnob_);
    stereoPanel_.addAndMakeVisible(stereoPanKnob_);
    stereoPanel_.addAndMakeVisible(stereoPresenceKnob_);
    stereoPanel_.addAndMakeVisible(stereoMeter_);

    // I. Limiter
    limiterPanel_.addAndMakeVisible(limThreshKnob_);
    limiterPanel_.addAndMakeVisible(limCeilingKnob_);
    limOutputMeter_.setOnClipClicked([this]() { audioProcessor_.resetClipIndicator(); });
    limiterPanel_.addAndMakeVisible(limOutputMeter_);

    // Bottom Master Console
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
    setResizeLimits(1080, 700, 1920, 1200);
    setSize(1280, 820);

    startTimerHz(30);
}

LMFVocalStudioOneAudioProcessorEditor::~LMFVocalStudioOneAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void LMFVocalStudioOneAudioProcessorEditor::updateABButtonLabel() {
    abButton_.setButtonText(audioProcessor_.isSlotBActive() ? "A / B*" : "A* / B");
    abButton_.setColour(juce::TextButton::buttonColourId,
                        audioProcessor_.isSlotBActive() ? juce::Colour(0xFF282012) : juce::Colour(0xFF1D222C));
}

void LMFVocalStudioOneAudioProcessorEditor::updateAnalogAppearance() {
    const bool on = analogModeBtn_.getToggleState();
    const juce::String txt = on ? "ON" : "OFF";
    if (analogModeBtn_.getButtonText() == txt) {
        return;
    }
    analogModeBtn_.setButtonText(txt);
    analogModeBtn_.setColour(juce::TextButton::buttonOnColourId, lmf::ui::Colors::gold);
    analogModeBtn_.setColour(juce::TextButton::buttonColourId, lmf::ui::Colors::recessedBg);
    analogModeBtn_.setColour(juce::TextButton::textColourOnId, juce::Colour(0xFF111318));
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
    globalBypassBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1D222C));
    globalBypassBtn_.setColour(juce::TextButton::buttonOnColourId, lmf::ui::Colors::ledRed);
    globalBypassBtn_.setColour(juce::TextButton::textColourOffId, lmf::ui::Colors::textPrimary);
    globalBypassBtn_.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    globalBypassBtn_.repaint();
}

void LMFVocalStudioOneAudioProcessorEditor::syncModuleEnableStates() {
    const bool gateOn = gatePanel_.isModuleActive();
    for (auto* k : { &gateThreshKnob_, &gateAttackKnob_, &gateReleaseKnob_, &gateRangeKnob_ }) k->setModuleEnabled(gateOn);
    gateKeyFilterBox_.setEnabled(gateOn);

    const bool nrOn = nrPanel_.isModuleActive();
    for (auto* k : { &nrAmountKnob_, &nrThreshKnob_, &nrAttackKnob_, &nrReleaseKnob_ }) k->setModuleEnabled(nrOn);
    nrModeBox_.setEnabled(nrOn);

    const bool eqOn = eqPanel_.isModuleActive();
    for (auto* k : { &eqLowKnob_, &eqMidKnob_, &eqHighKnob_ }) k->setModuleEnabled(eqOn);

    const bool compOn = compPanel_.isModuleActive();
    for (auto* k : { &compThreshKnob_, &compRatioKnob_, &compAttackKnob_, &compReleaseKnob_, &compKneeKnob_, &compMakeupKnob_ }) k->setModuleEnabled(compOn);

    const bool deessOn = deessPanel_.isModuleActive();
    for (auto* k : { &deessThreshKnob_, &deessFreqKnob_, &deessAttackKnob_, &deessReleaseKnob_, &deessAmountKnob_ }) k->setModuleEnabled(deessOn);

    const bool revOn = reverbPanel_.isModuleActive();
    for (auto* k : { &reverbMixKnob_, &reverbPredelayKnob_, &reverbDecayKnob_, &reverbToneKnob_ }) k->setModuleEnabled(revOn);
    reverbTypeBox_.setEnabled(revOn);

    const bool delOn = delayPanel_.isModuleActive();
    for (auto* k : { &delayMixKnob_, &delayTimeKnob_, &delayFeedbackKnob_, &delayLowCutKnob_, &delayHighCutKnob_ }) k->setModuleEnabled(delOn);
    delayTypeBox_.setEnabled(delOn);

    const bool stereoOn = stereoPanel_.isModuleActive();
    for (auto* k : { &stereoWidthKnob_, &stereoPanKnob_, &stereoPresenceKnob_ }) k->setModuleEnabled(stereoOn);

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
    masterInputMeter_.setStereoLevels(snap.inputPeakL, snap.inputPeakR, false);
    masterOutputMeter_.setStereoLevels(snap.outputPeakL, snap.outputPeakR, snap.outputClipping);

    const auto& apvts = audioProcessor_.getAPVTS();
    const bool bypassed = apvts.getRawParameterValue("global_bypass")->load(std::memory_order_relaxed) >= 0.5f;
    waveform_.updateWaveform(snap.waveformBars, bypassed);

    const bool eqActive = apvts.getRawParameterValue("eq_active")->load(std::memory_order_relaxed) >= 0.5f;
    const float lowDb = apvts.getRawParameterValue("eq_low")->load(std::memory_order_relaxed);
    const float midDb = apvts.getRawParameterValue("eq_mid")->load(std::memory_order_relaxed);
    const float highDb = apvts.getRawParameterValue("eq_high")->load(std::memory_order_relaxed);
    const double sr = audioProcessor_.getSampleRate() > 1000.0 ? audioProcessor_.getSampleRate() : 48000.0;

    eqCurve_.setTargetParameters(eqActive, lowDb, midDb, highDb, sr);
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

    // Brushed metallic dark hardware chassis
    juce::ColourGradient chassisGrad(juce::Colour(0xFF141820), 0.0f, 0.0f,
                                     lmf::ui::Colors::chassisDark, 0.0f, static_cast<float>(h), false);
    g.setGradientFill(chassisGrad);
    g.fillAll();

    // Outer metallic rack bevel
    g.setColour(lmf::ui::Colors::borderHighlight.withAlpha(0.5f));
    g.drawRoundedRectangle(1.0f, 1.0f, static_cast<float>(w) - 2.0f, static_cast<float>(h) - 2.0f, 4.0f, 1.2f);

    // Top Header Plate
    const float headerH = 68.0f;
    juce::ColourGradient headerGrad(juce::Colour(0xFF1B202B), 0.0f, 0.0f,
                                    lmf::ui::Colors::headerBar, 0.0f, headerH, false);
    g.setGradientFill(headerGrad);
    g.fillRect(0.0f, 0.0f, static_cast<float>(w), headerH);
    g.setColour(lmf::ui::Colors::borderHighlight);
    g.drawHorizontalLine(static_cast<int>(headerH), 0.0f, static_cast<float>(w));

    // Left Brand Crown + LMF RECORD'S
    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(16.0f, 14.0f, 40.0f, 36.0f),
                                              lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(18.0f, true));
    g.setColour(lmf::ui::Colors::goldBright);
    g.drawText("LMF RECORD'S", 64, 15, 190, 22, juce::Justification::centredLeft, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, false));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("PRO AUDIO ENGINEERING", 64, 38, 190, 13, juce::Justification::centredLeft, false);

    // Center VOCAL STUDIO ONE Title
    const int centerX = w / 2 - 220;
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(28.0f, true, true));
    g.setColour(lmf::ui::Colors::goldBright);
    g.drawText("VOCAL", centerX - 10, 8, 145, 34, juce::Justification::centredRight, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(27.0f, true));
    g.setColour(lmf::ui::Colors::textPrimary);
    g.drawText("STUDIO ONE", centerX + 142, 9, 220, 34, juce::Justification::centredLeft, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(10.0f, false));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("PROFESSIONAL VOCAL CHANNEL STRIP", centerX, 44, 420, 14, juce::Justification::centred, false);

    // Right Preset Panel Frame + VST3 64-BIT Badge
    const int vstBoxX = w - 76;
    const juce::Rectangle<float> vstBox(static_cast<float>(vstBoxX), 13.0f, 60.0f, 22.0f);
    g.setColour(lmf::ui::Colors::gold.withAlpha(0.14f));
    g.fillRoundedRectangle(vstBox, 4.0f);
    g.setColour(lmf::ui::Colors::gold);
    g.drawRoundedRectangle(vstBox, 4.0f, 1.2f);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(11.5f, true));
    g.setColour(lmf::ui::Colors::goldBright);
    g.drawText("VST3", vstBox, juce::Justification::centred, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("64 BIT", vstBoxX, 38, 60, 13, juce::Justification::centred, false);

    // Preset label inside top-right rack
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, false));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("Preset:", w - 310, 11, 46, 20, juce::Justification::centredLeft, false);

    // Bottom Master Console Framing
    const int footerH = 26;
    const int masterH = 142;
    const int masterY = h - footerH - masterH - 6;

    auto drawWellBox = [&g](juce::Rectangle<float> r) {
        g.setColour(lmf::ui::Colors::panelBg);
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(lmf::ui::Colors::borderMetal);
        g.drawRoundedRectangle(r, 6.0f, 1.0f);
    };

    const int leftBrandW = static_cast<int>(w * 0.21f);
    const int inOutW = static_cast<int>(w * 0.14f);
    const int rightCtrlW = static_cast<int>(w * 0.21f);
    const int centerWaveW = w - 24 - leftBrandW - inOutW * 2 - rightCtrlW - 32;

    int cx = 12;
    // Far Left Brand Box
    const juce::Rectangle<float> brandBox(static_cast<float>(cx), static_cast<float>(masterY),
                                          static_cast<float>(leftBrandW), static_cast<float>(masterH));
    drawWellBox(brandBox);
    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(brandBox.getX() + 26.0f, brandBox.getY() + 34.0f, 26.0f, 20.0f),
                                              lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(14.0f, true));
    g.setColour(lmf::ui::Colors::goldBright);
    g.drawText("LMF RECORD'S", static_cast<int>(brandBox.getX()) + 58, masterY + 34, leftBrandW - 68, 22,
               juce::Justification::centredLeft, false);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(16.0f, false, true));
    g.setColour(lmf::ui::Colors::gold);
    g.drawText("Tu voz, nuestro sonido...", static_cast<int>(brandBox.getX()) + 12, masterY + 72, leftBrandW - 24, 24,
               juce::Justification::centred, false);

    cx += leftBrandW + 8;

    // Input Box
    const juce::Rectangle<float> inBox(static_cast<float>(cx), static_cast<float>(masterY),
                                       static_cast<float>(inOutW), static_cast<float>(masterH));
    drawWellBox(inBox);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(10.0f, true));
    g.setColour(lmf::ui::Colors::textPrimary);
    g.drawText("INPUT", static_cast<int>(inBox.getX()), masterY + 6, inOutW, 14, juce::Justification::centred, false);
    cx += inOutW + 8 + centerWaveW + 8;

    // Output Box
    const juce::Rectangle<float> outBox(static_cast<float>(cx), static_cast<float>(masterY),
                                        static_cast<float>(inOutW), static_cast<float>(masterH));
    drawWellBox(outBox);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(10.0f, true));
    g.setColour(lmf::ui::Colors::textPrimary);
    g.drawText("OUTPUT", static_cast<int>(outBox.getX()), masterY + 6, inOutW, 14, juce::Justification::centred, false);
    cx += inOutW + 8;

    // Right Control Box
    const juce::Rectangle<float> ctrlBox(static_cast<float>(cx), static_cast<float>(masterY),
                                         static_cast<float>(rightCtrlW), static_cast<float>(masterH));
    drawWellBox(ctrlBox);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("ANALOG MODE", static_cast<int>(ctrlBox.getX()) + 12, masterY + 14, 110, 12,
               juce::Justification::centredLeft, false);

    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(ctrlBox.getRight() - 62.0f, masterY + 46.0f, 34.0f, 24.0f),
                                              lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(10.0f, true, true));
    g.setColour(lmf::ui::Colors::gold);
    g.drawText("LMF RECORD'S", static_cast<int>(ctrlBox.getRight()) - 86, masterY + 74, 80, 16,
               juce::Justification::centred, false);

    // Very Bottom Status Strip
    const int footY = h - footerH;
    g.setColour(lmf::ui::Colors::headerBar);
    g.fillRect(0, footY, w, footerH);
    g.setColour(lmf::ui::Colors::borderMetal);
    g.drawHorizontalLine(footY, 0.0f, static_cast<float>(w));

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, false));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("NOISE GATE   |   NOISE REDUCTION   |   EQ   |   COMPRESSOR   |   DE-ESSER   |   REVERB   |   DELAY   |   STEREO   |   LIMITER",
               16, footY, w - 260, footerH, juce::Justification::centredLeft, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(lmf::ui::Colors::gold);
    g.drawText("LMF RECORD'S  |  VOCAL STUDIO ONE v1.0", w - 250, footY, 236, footerH,
               juce::Justification::centredRight, false);
}

void LMFVocalStudioOneAudioProcessorEditor::resized() {
    const int w = getWidth();
    const int h = getHeight();

    // Header right preset rack
    const int pRight = w - 88;
    prevPresetBtn_.setBounds(pRight - 248, 10, 20, 22);
    nextPresetBtn_.setBounds(pRight - 248, 35, 20, 22);
    presetBox_.setBounds(pRight - 174, 12, 174, 22);

    abButton_.setBounds(pRight - 222, 38, 52, 22);
    savePresetBtn_.setBounds(pRight - 166, 38, 52, 22);
    loadPresetBtn_.setBounds(pRight - 110, 38, 52, 22);
    settingsDefaultBtn_.setBounds(pRight - 54, 38, 54, 22);

    // 9 Channel Strip Columns
    const int footerH = 26;
    const int masterH = 142;
    const int rackTop = 76;
    const int rackH = h - rackTop - masterH - footerH - 14;
    const int availW = w - 24;
    const int gap = 6;
    const int colSpace = availW - gap * 8;

    const float weights[9] = { 0.112f, 0.105f, 0.145f, 0.132f, 0.098f, 0.102f, 0.106f, 0.088f, 0.112f };
    juce::Component* panels[9] = {
        &gatePanel_, &nrPanel_, &eqPanel_, &compPanel_, &deessPanel_,
        &reverbPanel_, &delayPanel_, &stereoPanel_, &limiterPanel_
    };

    int rx = 12;
    for (int i = 0; i < 9; ++i) {
        const int cw = (i == 8) ? (w - 12 - rx) : static_cast<int>(colSpace * weights[i]);
        panels[i]->setBounds(rx, rackTop, cw, rackH);
        rx += cw + gap;
    }

    // 1. GATE layout
    {
        auto a = gatePanel_.getContentArea();
        const int rowH = static_cast<int>(a.getHeight() * 0.27f);
        gateThreshKnob_.setBounds(a.removeFromTop(rowH).reduced(6, 0));

        auto r2 = a.removeFromTop(rowH);
        gateAttackKnob_.setBounds(r2.removeFromLeft(r2.getWidth() / 2));
        gateReleaseKnob_.setBounds(r2);

        auto bottomCtrl = a.removeFromBottom(40);
        gateKeyLabel_.setBounds(bottomCtrl.removeFromTop(14));
        gateKeyFilterBox_.setBounds(bottomCtrl.reduced(2, 2));

        auto r3 = a;
        gateMeter_.setBounds(r3.removeFromRight(24).reduced(2, 6));
        gateRangeKnob_.setBounds(r3);
    }

    // 2. NOISE REDUCTION layout
    {
        auto a = nrPanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(40);
        nrModeLabel_.setBounds(bottomCtrl.removeFromTop(14));
        nrModeBox_.setBounds(bottomCtrl.reduced(2, 2));

        const int rowH = a.getHeight() / 3;
        nrAmountKnob_.setBounds(a.removeFromTop(rowH).reduced(8, 0));
        nrThreshKnob_.setBounds(a.removeFromTop(rowH).reduced(8, 0));
        nrAttackKnob_.setBounds(a.removeFromLeft(a.getWidth() / 2));
        nrReleaseKnob_.setBounds(a);
    }

    // 3. EQUALIZER layout
    {
        auto a = eqPanel_.getContentArea();
        eqCurve_.setBounds(a.removeFromTop(static_cast<int>(a.getHeight() * 0.34f)));
        a.removeFromTop(6);
        const int bandH = a.getHeight() / 3;
        eqLowKnob_.setBounds(a.removeFromTop(bandH));
        eqMidKnob_.setBounds(a.removeFromTop(bandH));
        eqHighKnob_.setBounds(a);
    }

    // 4. COMPRESSOR layout
    {
        auto a = compPanel_.getContentArea();
        const int r1H = static_cast<int>(a.getHeight() * 0.31f);
        auto r1 = a.removeFromTop(r1H);
        compThreshKnob_.setBounds(r1.removeFromLeft(r1.getWidth() / 2));
        compRatioKnob_.setBounds(r1);

        auto r2 = a.removeFromTop(r1H);
        compAttackKnob_.setBounds(r2.removeFromLeft(r2.getWidth() / 2));
        compReleaseKnob_.setBounds(r2);

        compGrMeter_.setBounds(a.removeFromRight(42).reduced(2, 4));
        auto leftBot = a;
        compKneeKnob_.setBounds(leftBot.removeFromTop(leftBot.getHeight() / 2));
        compMakeupKnob_.setBounds(leftBot);
    }

    // 5. DE-ESSER layout
    {
        auto a = deessPanel_.getContentArea();
        const int rH = a.getHeight() / 4;
        deessThreshKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        deessFreqKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        auto midRow = a.removeFromTop(rH);
        deessAttackKnob_.setBounds(midRow.removeFromLeft(midRow.getWidth() / 2));
        deessReleaseKnob_.setBounds(midRow);
        deessAmountKnob_.setBounds(a.reduced(6, 0));
    }

    // 6. REVERB layout
    {
        auto a = reverbPanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(40);
        reverbTypeLabel_.setBounds(bottomCtrl.removeFromTop(14));
        reverbTypeBox_.setBounds(bottomCtrl.reduced(2, 2));

        const int rH = a.getHeight() / 4;
        reverbMixKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        reverbPredelayKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        reverbDecayKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        reverbToneKnob_.setBounds(a.reduced(6, 0));
    }

    // 7. DELAY layout
    {
        auto a = delayPanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(40);
        delayTypeLabel_.setBounds(bottomCtrl.removeFromTop(14));
        delayTypeBox_.setBounds(bottomCtrl.reduced(2, 2));

        const int rH = a.getHeight() / 4;
        delayMixKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        delayTimeKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        delayFeedbackKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        delayLowCutKnob_.setBounds(a.removeFromLeft(a.getWidth() / 2));
        delayHighCutKnob_.setBounds(a);
    }

    // 8. STEREO layout
    {
        auto a = stereoPanel_.getContentArea();
        const int kH = static_cast<int>(a.getHeight() * 0.23f);
        stereoWidthKnob_.setBounds(a.removeFromTop(kH));
        stereoPanKnob_.setBounds(a.removeFromTop(kH));
        stereoPresenceKnob_.setBounds(a.removeFromTop(kH));
        stereoMeter_.setBounds(a.reduced(6, 4));
    }

    // 9. LIMITER layout
    {
        auto a = limiterPanel_.getContentArea();
        const int kH = static_cast<int>(a.getHeight() * 0.28f);
        limThreshKnob_.setBounds(a.removeFromTop(kH).reduced(4, 0));
        limCeilingKnob_.setBounds(a.removeFromTop(kH).reduced(4, 0));
        limOutputMeter_.setBounds(a.reduced(6, 4));
    }

    // Bottom Master Console bounds
    const int masterY = h - footerH - masterH - 6;
    const int leftBrandW = static_cast<int>(w * 0.21f);
    const int inOutW = static_cast<int>(w * 0.14f);
    const int rightCtrlW = static_cast<int>(w * 0.21f);
    const int centerWaveW = w - 24 - leftBrandW - inOutW * 2 - rightCtrlW - 32;

    int mx = 12 + leftBrandW + 8;

    // Input section
    masterInputMeter_.setBounds(mx + 8, masterY + 22, 46, masterH - 30);
    inGainKnob_.setBounds(mx + 60, masterY + 24, inOutW - 68, masterH - 30);
    mx += inOutW + 8;

    // Center live gold waveform
    waveform_.setBounds(mx, masterY, centerWaveW, masterH);
    mx += centerWaveW + 8;

    // Output section
    outGainKnob_.setBounds(mx + 8, masterY + 24, inOutW - 68, masterH - 30);
    masterOutputMeter_.setBounds(mx + inOutW - 54, masterY + 22, 46, masterH - 30);
    mx += inOutW + 8;

    // Analog / Bypass / Reset buttons
    analogModeBtn_.setBounds(mx + 14, masterY + 32, 72, 22);
    globalBypassBtn_.setBounds(mx + 14, masterY + 76, 62, 28);
    resetBtn_.setBounds(mx + 82, masterY + 76, 62, 28);
}
