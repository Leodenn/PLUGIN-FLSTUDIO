#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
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
    void timerCallback() override;
    void syncModuleEnableStates();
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
    juce::TextButton savePresetBtn_ { "Save" };
    juce::TextButton loadPresetBtn_ { "Load" };
    juce::TextButton settingsDefaultBtn_ { "Def" };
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

    // C. Equalizer
    lmf::ui::EqCurveComponent eqCurve_;
    lmf::ui::KnobComponent eqLowKnob_;
    lmf::ui::KnobComponent eqMidKnob_;
    lmf::ui::KnobComponent eqHighKnob_;

    // D. Compressor
    lmf::ui::KnobComponent compThreshKnob_;
    lmf::ui::KnobComponent compRatioKnob_;
    lmf::ui::KnobComponent compAttackKnob_;
    lmf::ui::KnobComponent compReleaseKnob_;
    lmf::ui::KnobComponent compKneeKnob_;
    lmf::ui::KnobComponent compMakeupKnob_;
    lmf::ui::MeterComponent compGrMeter_ { "GR", lmf::ui::MeterComponent::Mode::GainReduction };

    // E. De-Esser
    lmf::ui::KnobComponent deessThreshKnob_;
    lmf::ui::KnobComponent deessFreqKnob_;
    lmf::ui::KnobComponent deessAttackKnob_;
    lmf::ui::KnobComponent deessReleaseKnob_;
    lmf::ui::KnobComponent deessAmountKnob_;

    // F. Reverb
    lmf::ui::KnobComponent reverbMixKnob_;
    lmf::ui::KnobComponent reverbPredelayKnob_;
    lmf::ui::KnobComponent reverbDecayKnob_;
    lmf::ui::KnobComponent reverbToneKnob_;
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

    // H. Stereo
    lmf::ui::KnobComponent stereoWidthKnob_;
    lmf::ui::KnobComponent stereoPanKnob_;
    lmf::ui::KnobComponent stereoPresenceKnob_;
    lmf::ui::MeterComponent stereoMeter_ { "dB", lmf::ui::MeterComponent::Mode::StereoLevel, -36.0f };

    // I. Limiter
    lmf::ui::KnobComponent limThreshKnob_;
    lmf::ui::KnobComponent limCeilingKnob_;
    lmf::ui::MeterComponent limOutputMeter_ { "OUTPUT", lmf::ui::MeterComponent::Mode::StereoLevel, -36.0f };

    // Bottom Master Console
    lmf::ui::MeterComponent masterInputMeter_  { "", lmf::ui::MeterComponent::Mode::StereoLevel, -48.0f };
    lmf::ui::KnobComponent inGainKnob_;
    lmf::ui::WaveformComponent waveform_;
    lmf::ui::KnobComponent outGainKnob_;
    lmf::ui::MeterComponent masterOutputMeter_ { "", lmf::ui::MeterComponent::Mode::StereoLevel, -48.0f };

    juce::TextButton analogModeBtn_ { "ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> analogModeAtt_;
    juce::TextButton globalBypassBtn_ { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> globalBypassAtt_;
    juce::TextButton resetBtn_ { "RESET" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LMFVocalStudioOneAudioProcessorEditor)
};
