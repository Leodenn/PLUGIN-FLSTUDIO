#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/ModulePanel.h"
#include "UI/KnobComponent.h"
#include "UI/MeterComponent.h"
#include "UI/EqCurveComponent.h"
#include "UI/WaveformComponent.h"

class LMFVocalStudioOneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer {
public:
    explicit LMFVocalStudioOneAudioProcessorEditor(LMFVocalStudioOneAudioProcessor& processor);
    ~LMFVocalStudioOneAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct EqBandControlSet {
        juce::TextButton onBtn { "ON" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
        std::unique_ptr<lmf::ui::KnobComponent> freqKnob;
        std::unique_ptr<lmf::ui::KnobComponent> gainKnob;
        std::unique_ptr<lmf::ui::KnobComponent> qKnob;
    };

    void timerCallback() override;
    void syncModuleEnableStates();
    void selectEqBand(int bandIdx);
    void updateBypassAppearance();
    void updateAnalogAppearance();
    void updateABButtonLabel();

    LMFVocalStudioOneAudioProcessor& audioProcessor_;
    lmf::ui::StudioLookAndFeel lookAndFeel_;

    // Header bar controls
    juce::TextButton prevPresetBtn_ { "<" };
    juce::TextButton nextPresetBtn_ { ">" };
    juce::ComboBox presetBox_;
    juce::TextButton abButton_ { "A / B" };
    juce::TextButton copyAbButton_ { "Copy" };
    juce::TextButton savePresetBtn_ { "Save" };
    juce::TextButton loadPresetBtn_ { "Load" };
    juce::TextButton settingsDefaultBtn_ { "Default" };
    std::unique_ptr<juce::FileChooser> fileChooser_;

    // 9 Vertical Channel Strip Module Panels
    lmf::ui::ModulePanel gatePanel_;
    lmf::ui::ModulePanel nrPanel_;
    lmf::ui::ModulePanel eqPanel_;
    lmf::ui::ModulePanel compPanel_;
    lmf::ui::ModulePanel deessPanel_;
    lmf::ui::ModulePanel reverbPanel_;
    lmf::ui::ModulePanel delayPanel_;
    lmf::ui::ModulePanel stereoPanel_;
    lmf::ui::ModulePanel limiterPanel_;

    // A. Gate
    lmf::ui::KnobComponent gateThreshKnob_;
    lmf::ui::KnobComponent gateAttackKnob_;
    lmf::ui::KnobComponent gateHoldKnob_;
    lmf::ui::KnobComponent gateReleaseKnob_;
    lmf::ui::KnobComponent gateRangeKnob_;
    lmf::ui::MeterComponent gateMeter_ { "", lmf::ui::MeterComponent::Mode::GateActivity };
    juce::Label gateKeyLabel_;
    juce::ComboBox gateKeyFilterBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> gateKeyAtt_;

    // B. Noise Reduction
    lmf::ui::KnobComponent nrAmountKnob_;
    lmf::ui::KnobComponent nrThreshKnob_;
    lmf::ui::KnobComponent nrAttackKnob_;
    lmf::ui::KnobComponent nrReleaseKnob_;
    juce::Label nrModeLabel_;
    juce::ComboBox nrModeBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> nrModeAtt_;

    // C. 6-Band Equalizer
    lmf::ui::EqCurveComponent eqCurve_;
    std::array<juce::TextButton, lmf::dsp::Equalizer::kNumBands> eqBandTabBtns_;
    std::array<EqBandControlSet, lmf::dsp::Equalizer::kNumBands> eqBandSets_;
    int selectedEqBand_ = 3; // Mid selected by default

    // D. Compressor
    lmf::ui::KnobComponent compThreshKnob_;
    lmf::ui::KnobComponent compRatioKnob_;
    lmf::ui::KnobComponent compAttackKnob_;
    lmf::ui::KnobComponent compReleaseKnob_;
    lmf::ui::KnobComponent compKneeKnob_;
    lmf::ui::KnobComponent compMakeupKnob_;
    lmf::ui::KnobComponent compLookaheadKnob_;
    lmf::ui::MeterComponent compGrMeter_ { "GR", lmf::ui::MeterComponent::Mode::GainReduction };

    // E. De-Esser
    lmf::ui::KnobComponent deessThreshKnob_;
    lmf::ui::KnobComponent deessFreqKnob_;
    lmf::ui::KnobComponent deessAttackKnob_;
    lmf::ui::KnobComponent deessReleaseKnob_;
    lmf::ui::KnobComponent deessAmountKnob_;

    // F. Reverb
    lmf::ui::KnobComponent reverbRoomSizeKnob_;
    lmf::ui::KnobComponent reverbDecayKnob_;
    lmf::ui::KnobComponent reverbDampingKnob_;
    lmf::ui::KnobComponent reverbMixKnob_;
    lmf::ui::KnobComponent reverbPredelayKnob_;
    juce::Label reverbTypeLabel_;
    juce::ComboBox reverbTypeBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> reverbTypeAtt_;

    // G. Delay
    lmf::ui::KnobComponent delayMixKnob_;
    lmf::ui::KnobComponent delayTimeKnob_;
    lmf::ui::KnobComponent delayFeedbackKnob_;
    lmf::ui::KnobComponent delayLowCutKnob_;
    lmf::ui::KnobComponent delayHighCutKnob_;
    juce::Label delayTypeLabel_;
    juce::ComboBox delayTypeBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> delayTypeAtt_;

    // H. Presence / Stereo
    lmf::ui::KnobComponent stereoPresenceKnob_;
    lmf::ui::KnobComponent stereoWidthKnob_;
    lmf::ui::KnobComponent stereoPanKnob_;
    lmf::ui::MeterComponent stereoMeter_ { "L/R", lmf::ui::MeterComponent::Mode::StereoLevel, -36.0f };
    lmf::ui::KnobComponent satDriveKnob_;
    lmf::ui::KnobComponent satMixKnob_;
    lmf::ui::KnobComponent exciterAmountKnob_;
    lmf::ui::KnobComponent doublerAmountKnob_;
    lmf::ui::KnobComponent micAmountKnob_;
    juce::ComboBox micProfileBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> micProfileAtt_;

    // I. Output / Protection Limiter
    lmf::ui::KnobComponent limThreshKnob_;
    lmf::ui::KnobComponent limCeilingKnob_;
    lmf::ui::MeterComponent limOutputMeter_ { "OUT", lmf::ui::MeterComponent::Mode::StereoLevel, -36.0f };

    // Bottom Master Console
    lmf::ui::MeterComponent masterInputMeter_  { "IN", lmf::ui::MeterComponent::Mode::StereoLevel, -48.0f };
    lmf::ui::KnobComponent inGainKnob_;
    lmf::ui::WaveformComponent waveform_;
    lmf::ui::KnobComponent outGainKnob_;
    lmf::ui::MeterComponent masterOutputMeter_ { "OUT", lmf::ui::MeterComponent::Mode::StereoLevel, -48.0f };

    juce::TextButton analogModeBtn_ { "OFF" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> analogModeAtt_;
    juce::TextButton globalBypassBtn_ { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> globalBypassAtt_;
    juce::TextButton resetBtn_ { "RESET" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LMFVocalStudioOneAudioProcessorEditor)
};
