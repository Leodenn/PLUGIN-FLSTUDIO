#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>

#include "DSP/NoiseGate.h"
#include "DSP/NoiseReduction.h"
#include "DSP/Equalizer.h"
#include "DSP/Compressor.h"
#include "DSP/DeEsser.h"
#include "DSP/StereoProcessor.h"
#include "DSP/Delay.h"
#include "DSP/Reverb.h"
#include "DSP/OutputProcessor.h"
#include "DSP/DynamicEqualizer.h"
#include "DSP/ProEffects.h"
#include "DSP/TruePeakLimiter.h"
#include "DSP/VocalCalibration.h"
#include "DSP/RNNoiseProcessor.h"
#include "Presets/PresetManager.h"

namespace lmf {

constexpr int kWaveformBarCount = 64;

struct MeterSnapshot {
    float inputPeakL = 0.0f;
    float inputPeakR = 0.0f;
    float outputPeakL = 0.0f;
    float outputPeakR = 0.0f;
    float gateGainLinear = 1.0f;
    float compGainReductionDb = 0.0f;
    float deEssReductionDb = 0.0f;
    float nrReductionDb = 0.0f;
    float limiterReductionDb = 0.0f;
    bool gateOpen = true;
    bool inputClipping = false;
    bool outputClipping = false;
    std::array<float, kWaveformBarCount> waveformBars{};
};

} // namespace lmf

class LMFVocalStudioOneAudioProcessor : public juce::AudioProcessor {
public:
    LMFVocalStudioOneAudioProcessor();
    ~LMFVocalStudioOneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts_; }
    lmf::PresetManager& getPresetManager() noexcept { return presetManager_; }

    void toggleAB();
    void copyActiveToOtherSlot();
    bool isSlotBActive() const noexcept { return activeSlotIsB_; }

    lmf::MeterSnapshot getMeterSnapshot() const noexcept;
    void resetClipIndicator() noexcept;

    // Builds an Equalizer::Parameters snapshot from current APVTS values (safe from UI thread)
    lmf::dsp::Equalizer::Parameters getCurrentEqParameters() const noexcept;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioProcessorValueTreeState apvts_;
    lmf::PresetManager presetManager_;

    juce::ValueTree stateA_;
    juce::ValueTree stateB_;
    bool activeSlotIsB_ = false;

    lmf::dsp::NoiseGate noiseGate_;
    lmf::dsp::NoiseReduction noiseReduction_;
    lmf::dsp::RNNoiseProcessor rnnoise_;
    lmf::dsp::Equalizer equalizer_;
    lmf::dsp::DynamicEqualizer dynamicEqualizer_;
    lmf::dsp::Compressor compressor_;
    lmf::dsp::DeEsser deEsser_;
    lmf::dsp::StereoProcessor stereoProcessor_;
    lmf::dsp::Delay delay_;
    lmf::dsp::Reverb reverb_;
    lmf::dsp::OutputProcessor outputProcessor_;
    lmf::dsp::Saturation saturation_;
    lmf::dsp::Exciter exciter_;
    lmf::dsp::Doubler doubler_;
    lmf::dsp::MicrophoneModel microphoneModel_;
    lmf::dsp::TruePeakLimiter truePeakLimiter_;
    lmf::dsp::VocalCalibration vocalCalibration_;

    // Cached atomic raw parameter pointers
    std::atomic<float>* pGlobalBypass_ = nullptr;
    std::atomic<float>* pInGain_ = nullptr;
    std::atomic<float>* pAnalogMode_ = nullptr;

    std::atomic<float>* pGateActive_ = nullptr;
    std::atomic<float>* pGateThresh_ = nullptr;
    std::atomic<float>* pGateAttack_ = nullptr;
    std::atomic<float>* pGateHold_ = nullptr;
    std::atomic<float>* pGateRelease_ = nullptr;
    std::atomic<float>* pGateRange_ = nullptr;
    std::atomic<float>* pGateKeyFilter_ = nullptr;

    std::atomic<float>* pNrActive_ = nullptr;
    std::atomic<float>* pNrAmount_ = nullptr;
    std::atomic<float>* pNrThresh_ = nullptr;
    std::atomic<float>* pNrAttack_ = nullptr;
    std::atomic<float>* pNrRelease_ = nullptr;
    std::atomic<float>* pNrMode_ = nullptr;

    // 6-band Equalizer
    std::atomic<float>* pEqActive_ = nullptr;
    std::atomic<float>* pEqHpOn_ = nullptr;
    std::atomic<float>* pEqHpFreq_ = nullptr;
    std::atomic<float>* pEqHpQ_ = nullptr;

    std::atomic<float>* pEqLsOn_ = nullptr;
    std::atomic<float>* pEqLsFreq_ = nullptr;
    std::atomic<float>* pEqLsGain_ = nullptr;
    std::atomic<float>* pEqLsQ_ = nullptr;

    std::atomic<float>* pEqLmOn_ = nullptr;
    std::atomic<float>* pEqLmFreq_ = nullptr;
    std::atomic<float>* pEqLmGain_ = nullptr;
    std::atomic<float>* pEqLmQ_ = nullptr;

    std::atomic<float>* pEqMidOn_ = nullptr;
    std::atomic<float>* pEqMidFreq_ = nullptr;
    std::atomic<float>* pEqMidGain_ = nullptr;
    std::atomic<float>* pEqMidQ_ = nullptr;

    std::atomic<float>* pEqHmOn_ = nullptr;
    std::atomic<float>* pEqHmFreq_ = nullptr;
    std::atomic<float>* pEqHmGain_ = nullptr;
    std::atomic<float>* pEqHmQ_ = nullptr;

    std::atomic<float>* pEqHsOn_ = nullptr;
    std::atomic<float>* pEqHsFreq_ = nullptr;
    std::atomic<float>* pEqHsGain_ = nullptr;
    std::atomic<float>* pEqHsQ_ = nullptr;

    std::atomic<float>* pCompActive_ = nullptr;
    std::atomic<float>* pCompThresh_ = nullptr;
    std::atomic<float>* pCompRatio_ = nullptr;
    std::atomic<float>* pCompAttack_ = nullptr;
    std::atomic<float>* pCompRelease_ = nullptr;
    std::atomic<float>* pCompKnee_ = nullptr;
    std::atomic<float>* pCompMakeup_ = nullptr;
    std::atomic<float>* pCompLookahead_ = nullptr;

    std::atomic<float>* pDynEqActive_ = nullptr;
    std::atomic<float>* pDynEqFreq_ = nullptr;
    std::atomic<float>* pDynEqThresh_ = nullptr;
    std::atomic<float>* pDynEqRatio_ = nullptr;
    std::atomic<float>* pDynEqAttack_ = nullptr;
    std::atomic<float>* pDynEqRelease_ = nullptr;
    std::atomic<float>* pDynEqCut_ = nullptr;
    std::atomic<float>* pDynEqQ_ = nullptr;

    std::atomic<float>* pSatActive_ = nullptr;
    std::atomic<float>* pSatDrive_ = nullptr;
    std::atomic<float>* pSatMix_ = nullptr;
    std::atomic<float>* pExciterActive_ = nullptr;
    std::atomic<float>* pExciterAmount_ = nullptr;
    std::atomic<float>* pExciterFreq_ = nullptr;
    std::atomic<float>* pDoublerActive_ = nullptr;
    std::atomic<float>* pDoublerAmount_ = nullptr;
    std::atomic<float>* pDoublerDelay_ = nullptr;
    std::atomic<float>* pDoublerMod_ = nullptr;
    std::atomic<float>* pDoublerWidth_ = nullptr;
    std::atomic<float>* pMicActive_ = nullptr;
    std::atomic<float>* pMicProfile_ = nullptr;
    std::atomic<float>* pMicAmount_ = nullptr;

    std::atomic<float>* pDeEssActive_ = nullptr;
    std::atomic<float>* pDeEssThresh_ = nullptr;
    std::atomic<float>* pDeEssFreq_ = nullptr;
    std::atomic<float>* pDeEssAttack_ = nullptr;
    std::atomic<float>* pDeEssRelease_ = nullptr;
    std::atomic<float>* pDeEssAmount_ = nullptr;

    std::atomic<float>* pReverbActive_ = nullptr;
    std::atomic<float>* pReverbRoomSize_ = nullptr;
    std::atomic<float>* pReverbDecay_ = nullptr;
    std::atomic<float>* pReverbDamping_ = nullptr;
    std::atomic<float>* pReverbMix_ = nullptr;
    std::atomic<float>* pReverbPredelay_ = nullptr;
    std::atomic<float>* pReverbType_ = nullptr;

    std::atomic<float>* pDelayActive_ = nullptr;
    std::atomic<float>* pDelayMix_ = nullptr;
    std::atomic<float>* pDelayTime_ = nullptr;
    std::atomic<float>* pDelayFeedback_ = nullptr;
    std::atomic<float>* pDelayLowCut_ = nullptr;
    std::atomic<float>* pDelayHighCut_ = nullptr;
    std::atomic<float>* pDelayType_ = nullptr;

    std::atomic<float>* pStereoActive_ = nullptr;
    std::atomic<float>* pStereoWidth_ = nullptr;
    std::atomic<float>* pStereoPan_ = nullptr;
    std::atomic<float>* pStereoPresence_ = nullptr;

    std::atomic<float>* pOutActive_ = nullptr;
    std::atomic<float>* pOutLimThresh_ = nullptr;
    std::atomic<float>* pOutLimCeiling_ = nullptr;
    std::atomic<float>* pOutGain_ = nullptr;

    std::atomic<float> inputPeakL_{ 0.0f };
    std::atomic<float> inputPeakR_{ 0.0f };
    std::atomic<float> outputPeakL_{ 0.0f };
    std::atomic<float> outputPeakR_{ 0.0f };
    std::atomic<float> gateGainLinear_{ 1.0f };
    std::atomic<float> compGainReductionDb_{ 0.0f };
    std::atomic<float> deEssReductionDb_{ 0.0f };
    std::atomic<float> nrReductionDb_{ 0.0f };
    std::atomic<float> limiterReductionDb_{ 0.0f };
    std::atomic<bool> gateOpen_{ true };
    std::atomic<bool> inputClipping_{ false };
    std::atomic<bool> outputClipping_{ false };

    std::array<std::atomic<float>, lmf::kWaveformBarCount> waveformBars_{};
    std::atomic<int> waveformWriteIdx_{ 0 };

    void cacheParameterPointers();
    void updateDSPParameters() noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LMFVocalStudioOneAudioProcessor)
};
