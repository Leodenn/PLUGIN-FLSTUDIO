#include "PluginEditor.h"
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
      compLookaheadKnob_(p.getAPVTS(), "comp_lookahead", "Lookahead", lmf::ui::Colors::modComp, "ms", lmf::ui::KnobComponent::Layout::Vertical, "0", "20"),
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
      satDriveKnob_(p.getAPVTS(), "sat_drive", "Drive", lmf::ui::Colors::modReverb, "dB", lmf::ui::KnobComponent::Layout::Vertical, "0", "24"),
      satMixKnob_(p.getAPVTS(), "sat_mix", "Sat Mix", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      exciterAmountKnob_(p.getAPVTS(), "exciter_amount", "Excite", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      doublerAmountKnob_(p.getAPVTS(), "doubler_amount", "Double", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
      micAmountKnob_(p.getAPVTS(), "mic_amount", "Mic", lmf::ui::Colors::modReverb, "%", lmf::ui::KnobComponent::Layout::Vertical, "0", "100"),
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

    // Add 9 Module Panels
    for (auto* panel : { &gatePanel_, &nrPanel_, &eqPanel_, &compPanel_, &deessPanel_,
                         &reverbPanel_, &delayPanel_, &stereoPanel_, &limiterPanel_ }) {
        addAndMakeVisible(panel);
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
    compPanel_.addAndMakeVisible(compLookaheadKnob_);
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
    stereoPanel_.addAndMakeVisible(satDriveKnob_);
    stereoPanel_.addAndMakeVisible(satMixKnob_);
    stereoPanel_.addAndMakeVisible(exciterAmountKnob_);
    stereoPanel_.addAndMakeVisible(doublerAmountKnob_);
    stereoPanel_.addAndMakeVisible(micAmountKnob_);
    micProfileBox_.addItemList({ "Neutral", "Large Diaphragm", "Broadcast", "Ribbon", "Dynamic" }, 1);
    stereoPanel_.addAndMakeVisible(micProfileBox_);
    micProfileAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor_.getAPVTS(), "mic_profile", micProfileBox_);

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
    setResizeLimits(1120, 700, 1920, 1200);
    setSize(1360, 840);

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
    for (auto* k : { &compThreshKnob_, &compRatioKnob_, &compAttackKnob_, &compReleaseKnob_, &compKneeKnob_, &compMakeupKnob_, &compLookaheadKnob_ }) {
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
    satDriveKnob_.setModuleEnabled(audioProcessor_.getAPVTS().getRawParameterValue("sat_active")->load() >= 0.5f);
    satMixKnob_.setModuleEnabled(audioProcessor_.getAPVTS().getRawParameterValue("sat_active")->load() >= 0.5f);
    exciterAmountKnob_.setModuleEnabled(audioProcessor_.getAPVTS().getRawParameterValue("exciter_active")->load() >= 0.5f);
    doublerAmountKnob_.setModuleEnabled(audioProcessor_.getAPVTS().getRawParameterValue("doubler_active")->load() >= 0.5f);
    micAmountKnob_.setModuleEnabled(audioProcessor_.getAPVTS().getRawParameterValue("mic_active")->load() >= 0.5f);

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

    // Clean, modern LIGHT Studio gradient canvas
    juce::ColourGradient chassisGrad(lmf::ui::Colors::chassisLight, 0.0f, 0.0f,
                                     lmf::ui::Colors::chassisBottom, 0.0f, static_cast<float>(h), false);
    g.setGradientFill(chassisGrad);
    g.fillAll();

    // Top White Header Bar
    const float headerH = 68.0f;
    g.setColour(lmf::ui::Colors::headerBar);
    g.fillRect(0.0f, 0.0f, static_cast<float>(w), headerH);
    g.setColour(lmf::ui::Colors::borderLight);
    g.drawHorizontalLine(static_cast<int>(headerH), 0.0f, static_cast<float>(w));
    // Subtle gold accent underline
    g.setColour(lmf::ui::Colors::gold.withAlpha(0.55f));
    g.fillRect(0.0f, headerH - 2.0f, static_cast<float>(w), 2.0f);

    // Left Brand Crown + LMF RECORD'S
    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(16.0f, 15.0f, 38.0f, 34.0f),
                                              lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(17.5f, true));
    g.setColour(lmf::ui::Colors::goldDark);
    g.drawText("LMF RECORD'S", 62, 14, 190, 22, juce::Justification::centredLeft, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("PRO AUDIO ENGINEERING", 62, 37, 190, 13, juce::Justification::centredLeft, false);

    // Center VOCAL STUDIO ONE Title
    const int centerX = w / 2 - 230;
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(26.0f, true, true));
    g.setColour(lmf::ui::Colors::gold);
    g.drawText("VOCAL", centerX - 30, 8, 135, 34, juce::Justification::centredRight, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(25.0f, true));
    g.setColour(lmf::ui::Colors::textPrimary);
    g.drawText("STUDIO ONE", centerX + 112, 9, 220, 34, juce::Justification::centredLeft, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(lmf::ui::Colors::electricBlue);
    g.drawText("PROFESSIONAL VOCAL CHANNEL STRIP", centerX - 20, 43, 390, 14, juce::Justification::centred, false);

    // Right VST3 Badge
    const int vstBoxX = w - 74;
    const juce::Rectangle<float> vstBox(static_cast<float>(vstBoxX), 13.0f, 58.0f, 22.0f);
    g.setColour(lmf::ui::Colors::electricBlue.withAlpha(0.08f));
    g.fillRoundedRectangle(vstBox, 4.5f);
    g.setColour(lmf::ui::Colors::electricBlue);
    g.drawRoundedRectangle(vstBox, 4.5f, 1.2f);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(11.0f, true));
    g.setColour(lmf::ui::Colors::electricBlue);
    g.drawText("VST3", vstBox, juce::Justification::centred, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.0f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("64 BIT", vstBoxX, 38, 58, 13, juce::Justification::centred, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("Preset:", w - 392, 11, 46, 20, juce::Justification::centredLeft, false);

    // Bottom Master Console Cards
    const int footerH = 26;
    const int masterH = 144;
    const int masterY = h - footerH - masterH - 6;

    auto drawWellBox = [&g](juce::Rectangle<float> r) {
        g.setColour(juce::Colour(0xFF94A3B8).withAlpha(0.14f));
        g.fillRoundedRectangle(r.translated(0.0f, 1.2f), 7.5f);
        g.setColour(juce::Colours::white);
        g.fillRoundedRectangle(r, 7.5f);
        g.setColour(lmf::ui::Colors::borderLight);
        g.drawRoundedRectangle(r, 7.5f, 1.0f);
    };

    const int leftBrandW = static_cast<int>(w * 0.20f);
    const int inOutW = static_cast<int>(w * 0.14f);
    const int rightCtrlW = static_cast<int>(w * 0.21f);
    const int centerWaveW = w - 24 - leftBrandW - inOutW * 2 - rightCtrlW - 32;

    int cx = 12;
    const juce::Rectangle<float> brandBox(static_cast<float>(cx), static_cast<float>(masterY),
                                          static_cast<float>(leftBrandW), static_cast<float>(masterH));
    drawWellBox(brandBox);
    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(brandBox.getX() + 24.0f, brandBox.getY() + 34.0f, 26.0f, 20.0f),
                                              lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(13.5f, true));
    g.setColour(lmf::ui::Colors::goldDark);
    g.drawText("LMF RECORD'S", static_cast<int>(brandBox.getX()) + 56, masterY + 34, leftBrandW - 64, 22,
               juce::Justification::centredLeft, false);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(14.5f, false, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("Tu voz, nuestro sonido...", static_cast<int>(brandBox.getX()) + 10, masterY + 72, leftBrandW - 20, 24,
               juce::Justification::centred, false);

    cx += leftBrandW + 8;

    const juce::Rectangle<float> inBox(static_cast<float>(cx), static_cast<float>(masterY),
                                       static_cast<float>(inOutW), static_cast<float>(masterH));
    drawWellBox(inBox);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(10.0f, true));
    g.setColour(lmf::ui::Colors::textPrimary);
    g.drawText("INPUT STAGE", static_cast<int>(inBox.getX()), masterY + 6, inOutW, 14, juce::Justification::centred, false);
    cx += inOutW + 8 + centerWaveW + 8;

    const juce::Rectangle<float> outBox(static_cast<float>(cx), static_cast<float>(masterY),
                                        static_cast<float>(inOutW), static_cast<float>(masterH));
    drawWellBox(outBox);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(10.0f, true));
    g.setColour(lmf::ui::Colors::textPrimary);
    g.drawText("OUTPUT STAGE", static_cast<int>(outBox.getX()), masterY + 6, inOutW, 14, juce::Justification::centred, false);
    cx += inOutW + 8;

    const juce::Rectangle<float> ctrlBox(static_cast<float>(cx), static_cast<float>(masterY),
                                         static_cast<float>(rightCtrlW), static_cast<float>(masterH));
    drawWellBox(ctrlBox);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("MASTER & ANALOG STAGE", static_cast<int>(ctrlBox.getX()) + 12, masterY + 10, rightCtrlW - 24, 14,
               juce::Justification::centredLeft, false);

    lmf::ui::StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(ctrlBox.getRight() - 56.0f, masterY + 48.0f, 32.0f, 22.0f),
                                              lmf::ui::Colors::gold);
    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.5f, true, true));
    g.setColour(lmf::ui::Colors::goldDark);
    g.drawText("LMF RECORD'S", static_cast<int>(ctrlBox.getRight()) - 80, masterY + 74, 76, 16,
               juce::Justification::centred, false);

    // Bottom Status Strip
    const int footY = h - footerH;
    g.setColour(lmf::ui::Colors::headerBar);
    g.fillRect(0, footY, w, footerH);
    g.setColour(lmf::ui::Colors::borderLight);
    g.drawHorizontalLine(footY, 0.0f, static_cast<float>(w));

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(8.8f, false));
    g.setColour(lmf::ui::Colors::textSecondary);
    g.drawText("GATE  ->  NOISE RED.  ->  6-BAND EQ  ->  COMP  ->  DE-ESSER  ->  PRESENCE  ->  DELAY  ->  REVERB  ->  LIMITER",
               16, footY, w - 260, footerH, juce::Justification::centredLeft, false);

    g.setFont(lmf::ui::StudioLookAndFeel::makeFont(9.2f, true));
    g.setColour(lmf::ui::Colors::goldDark);
    g.drawText("LMF RECORD'S  |  VOCAL STUDIO ONE v1.0", w - 250, footY, 236, footerH,
               juce::Justification::centredRight, false);
}

void LMFVocalStudioOneAudioProcessorEditor::resized() {
    const int w = getWidth();
    const int h = getHeight();

    // Header right preset rack
    const int pRight = w - 88;
    prevPresetBtn_.setBounds(pRight - 254, 10, 22, 22);
    nextPresetBtn_.setBounds(pRight - 230, 10, 22, 22);
    presetBox_.setBounds(pRight - 204, 10, 204, 22);

    abButton_.setBounds(pRight - 296, 37, 56, 22);
    copyAbButton_.setBounds(pRight - 236, 37, 46, 22);
    savePresetBtn_.setBounds(pRight - 186, 37, 56, 22);
    loadPresetBtn_.setBounds(pRight - 126, 37, 56, 22);
    settingsDefaultBtn_.setBounds(pRight - 66, 37, 66, 22);

    // 9 Channel Strip Columns
    const int footerH = 26;
    const int masterH = 144;
    const int rackTop = 76;
    const int rackH = h - rackTop - masterH - footerH - 14;
    const int availW = w - 24;
    const int gap = 6;
    const int colSpace = availW - gap * 8;

    const float weights[9] = { 0.114f, 0.100f, 0.156f, 0.128f, 0.098f, 0.112f, 0.104f, 0.090f, 0.098f };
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

    // 1. GATE layout (Threshold, Attack, Hold, Release, Range, Key Filter + Activity Meter)
    {
        auto a = gatePanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(38);
        gateKeyLabel_.setBounds(bottomCtrl.removeFromTop(14));
        gateKeyFilterBox_.setBounds(bottomCtrl.reduced(2, 1));

        const int rowH = static_cast<int>(a.getHeight() * 0.31f);
        gateThreshKnob_.setBounds(a.removeFromTop(rowH).reduced(8, 0));

        auto r2 = a.removeFromTop(rowH);
        gateAttackKnob_.setBounds(r2.removeFromLeft(r2.getWidth() / 2));
        gateHoldKnob_.setBounds(r2);

        gateMeter_.setBounds(a.removeFromRight(22).reduced(2, 4));
        gateReleaseKnob_.setBounds(a.removeFromLeft(a.getWidth() / 2));
        gateRangeKnob_.setBounds(a);
    }

    // 2. NOISE REDUCTION layout
    {
        auto a = nrPanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(38);
        nrModeLabel_.setBounds(bottomCtrl.removeFromTop(14));
        nrModeBox_.setBounds(bottomCtrl.reduced(2, 1));

        const int rowH = a.getHeight() / 3;
        nrAmountKnob_.setBounds(a.removeFromTop(rowH).reduced(8, 0));
        nrThreshKnob_.setBounds(a.removeFromTop(rowH).reduced(8, 0));
        nrAttackKnob_.setBounds(a.removeFromLeft(a.getWidth() / 2));
        nrReleaseKnob_.setBounds(a);
    }

    // 3. 6-BAND EQUALIZER layout
    {
        auto a = eqPanel_.getContentArea();
        eqCurve_.setBounds(a.removeFromTop(static_cast<int>(a.getHeight() * 0.36f)));
        a.removeFromTop(5);

        // 6 band selector tabs
        auto tabRow = a.removeFromTop(24);
        const int tabW = tabRow.getWidth() / lmf::dsp::Equalizer::kNumBands;
        for (int i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
            const int tx = tabRow.getX() + i * tabW;
            const int tw = (i == lmf::dsp::Equalizer::kNumBands - 1) ? (tabRow.getRight() - tx) : (tabW - 2);
            eqBandTabBtns_[static_cast<size_t>(i)].setBounds(tx, tabRow.getY(), tw, tabRow.getHeight());
        }
        a.removeFromTop(6);

        // Active band controls
        auto onRow = a.removeFromTop(24);
        auto knobArea = a.withTrimmedTop(6);
        auto topKnobs = knobArea.removeFromTop(knobArea.getHeight() / 2);

        for (int i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
            auto& set = eqBandSets_[static_cast<size_t>(i)];
            set.onBtn.setBounds(onRow.reduced(4, 0));
            if (set.gainKnob) {
                auto tk = topKnobs;
                set.freqKnob->setBounds(tk.removeFromLeft(tk.getWidth() / 2));
                set.gainKnob->setBounds(tk);
                set.qKnob->setBounds(knobArea.reduced(18, 2));
            } else {
                set.freqKnob->setBounds(topKnobs.reduced(16, 0));
                set.qKnob->setBounds(knobArea.reduced(16, 2));
            }
        }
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

        compGrMeter_.setBounds(a.removeFromRight(40).reduced(2, 4));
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

    // 6. REVERB layout (Room Size, Decay, Damping, Wet/Dry, Pre-Delay, Type)
    {
        auto a = reverbPanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(38);
        reverbTypeLabel_.setBounds(bottomCtrl.removeFromTop(14));
        reverbTypeBox_.setBounds(bottomCtrl.reduced(2, 1));

        const int rH = a.getHeight() / 3;
        auto r1 = a.removeFromTop(rH);
        reverbRoomSizeKnob_.setBounds(r1.removeFromLeft(r1.getWidth() / 2));
        reverbDecayKnob_.setBounds(r1);

        auto r2 = a.removeFromTop(rH);
        reverbDampingKnob_.setBounds(r2.removeFromLeft(r2.getWidth() / 2));
        reverbMixKnob_.setBounds(r2);

        reverbPredelayKnob_.setBounds(a.reduced(10, 0));
    }

    // 7. DELAY layout
    {
        auto a = delayPanel_.getContentArea();
        auto bottomCtrl = a.removeFromBottom(38);
        delayTypeLabel_.setBounds(bottomCtrl.removeFromTop(14));
        delayTypeBox_.setBounds(bottomCtrl.reduced(2, 1));

        const int rH = a.getHeight() / 4;
        delayMixKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        delayTimeKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        delayFeedbackKnob_.setBounds(a.removeFromTop(rH).reduced(6, 0));
        delayLowCutKnob_.setBounds(a.removeFromLeft(a.getWidth() / 2));
        delayHighCutKnob_.setBounds(a);
    }

    // 8. PRESENCE / STEREO layout
    {
        auto a = stereoPanel_.getContentArea();
        const int kH = static_cast<int>(a.getHeight() * 0.22f);
        stereoPresenceKnob_.setBounds(a.removeFromTop(kH));
        stereoWidthKnob_.setBounds(a.removeFromTop(kH));
        stereoPanKnob_.setBounds(a.removeFromTop(kH));
        stereoMeter_.setBounds(a.reduced(6, 4));
    }

    // 9. PROTECTION LIMITER layout
    {
        auto a = limiterPanel_.getContentArea();
        const int kH = static_cast<int>(a.getHeight() * 0.27f);
        limThreshKnob_.setBounds(a.removeFromTop(kH).reduced(4, 0));
        limCeilingKnob_.setBounds(a.removeFromTop(kH).reduced(4, 0));
        limOutputMeter_.setBounds(a.reduced(6, 4));
    }

    // Bottom Master Console bounds
    const int masterY = h - footerH - masterH - 6;
    const int leftBrandW = static_cast<int>(w * 0.20f);
    const int inOutW = static_cast<int>(w * 0.14f);
    const int rightCtrlW = static_cast<int>(w * 0.21f);
    const int centerWaveW = w - 24 - leftBrandW - inOutW * 2 - rightCtrlW - 32;

    int mx = 12 + leftBrandW + 8;

    masterInputMeter_.setBounds(mx + 8, masterY + 22, 48, masterH - 28);
    inGainKnob_.setBounds(mx + 62, masterY + 24, inOutW - 70, masterH - 28);
    mx += inOutW + 8;

    waveform_.setBounds(mx, masterY, centerWaveW, masterH);
    mx += centerWaveW + 8;

    outGainKnob_.setBounds(mx + 8, masterY + 24, inOutW - 70, masterH - 28);
    masterOutputMeter_.setBounds(mx + inOutW - 56, masterY + 22, 48, masterH - 28);
    mx += inOutW + 8;

    analogModeBtn_.setBounds(mx + 14, masterY + 34, 96, 24);
    globalBypassBtn_.setBounds(mx + 14, masterY + 76, 72, 28);
    resetBtn_.setBounds(mx + 92, masterY + 76, 66, 28);
}
