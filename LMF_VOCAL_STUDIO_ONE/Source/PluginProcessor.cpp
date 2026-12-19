#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace {
inline bool readBoolParam(const std::atomic<float>* ptr, bool fallback = false) noexcept {
    return ptr != nullptr ? (ptr->load(std::memory_order_relaxed) >= 0.5f) : fallback;
}

inline float readFloatParam(const std::atomic<float>* ptr, float fallback = 0.0f) noexcept {
    return ptr != nullptr ? ptr->load(std::memory_order_relaxed) : fallback;
}

inline int readIntParam(const std::atomic<float>* ptr, int fallback = 0) noexcept {
    return ptr != nullptr ? static_cast<int>(std::round(ptr->load(std::memory_order_relaxed))) : fallback;
}

inline void atomicStoreMax(std::atomic<float>& target, float value) noexcept {
    float prev = target.load(std::memory_order_relaxed);
    while (value > prev && !target.compare_exchange_weak(prev, value, std::memory_order_relaxed)) {}
}
} // namespace

LMFVocalStudioOneAudioProcessor::LMFVocalStudioOneAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "LMF_VOCAL_STUDIO_ONE_STATE", createParameterLayout()),
      presetManager_(apvts_) {
    cacheParameterPointers();
    for (auto& bar : waveformBars_) {
        bar.store(0.0f, std::memory_order_relaxed);
    }
    stateA_ = apvts_.copyState();
    stateB_ = apvts_.copyState();
    setLatencySamples(0);
}

juce::AudioProcessorValueTreeState::ParameterLayout LMFVocalStudioOneAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addBool = [&params](const juce::String& id, const juce::String& name, bool defVal) {
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, defVal));
    };

    auto addFloat = [&params](const juce::String& id, const juce::String& name,
                              float minVal, float maxVal, float step, float skew,
                              float defVal, const juce::String& label) {
        juce::NormalisableRange<float> range(minVal, maxVal, step, skew);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(id, 1), name, range, defVal,
            juce::AudioParameterFloatAttributes().withLabel(label)));
    };

    auto addChoice = [&params](const juce::String& id, const juce::String& name,
                               const juce::StringArray& choices, int defIndex) {
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(id, 1), name, choices, defIndex));
    };

    // Master & Input
    addBool("global_bypass", "Global Bypass", false);
    addFloat("in_gain", "Input Gain", -24.0f, 12.0f, 0.1f, 1.0f, 0.0f, "dB");
    addBool("analog_mode", "Analog Mode", false);

    // Gate
    addBool("gate_active", "Gate Active", true);
    addFloat("gate_threshold", "Gate Threshold", -90.0f, 0.0f, 0.1f, 1.0f, -48.0f, "dB");
    addFloat("gate_attack", "Gate Attack", 0.1f, 100.0f, 0.1f, 0.4f, 1.5f, "ms");
    addFloat("gate_hold", "Gate Hold", 0.0f, 500.0f, 1.0f, 0.55f, 65.0f, "ms");
    addFloat("gate_release", "Gate Release", 10.0f, 1000.0f, 1.0f, 0.45f, 130.0f, "ms");
    addFloat("gate_range", "Gate Range", -100.0f, 0.0f, 0.1f, 1.0f, -70.0f, "dB");
    addChoice("gate_key_filter", "Gate Key Filter", { "Off", "80 Hz HPF", "120 Hz HPF", "Vocal Band" }, 1);

    // Noise Reduction
    addBool("nr_active", "NR Active", true);
    addFloat("nr_amount", "NR Amount", 0.0f, 100.0f, 0.5f, 1.0f, 35.0f, "%");
    addFloat("nr_threshold", "NR Threshold", -70.0f, 0.0f, 0.1f, 1.0f, -44.0f, "dB");
    addFloat("nr_attack", "NR Attack", 1.0f, 50.0f, 0.5f, 0.6f, 8.0f, "ms");
    addFloat("nr_release", "NR Release", 50.0f, 1000.0f, 1.0f, 0.5f, 180.0f, "ms");
    addChoice("nr_mode", "NR Mode", { "Gentle", "Standard", "Aggressive" }, 1);

    // 6-Band Equalizer
    addBool("eq_active", "EQ Active", true);
    addBool("eq_hp_on", "EQ HPF On", true);
    addFloat("eq_hp_freq", "EQ HPF Freq", 20.0f, 300.0f, 1.0f, 0.55f, 80.0f, "Hz");
    addFloat("eq_hp_q", "EQ HPF Q", 0.5f, 1.5f, 0.01f, 1.0f, 0.71f, "Q");

    addBool("eq_ls_on", "EQ Low Shelf On", true);
    addFloat("eq_ls_freq", "EQ Low Shelf Freq", 40.0f, 400.0f, 1.0f, 0.55f, 120.0f, "Hz");
    addFloat("eq_ls_gain", "EQ Low Shelf Gain", -12.0f, 12.0f, 0.1f, 1.0f, -1.0f, "dB");
    addFloat("eq_ls_q", "EQ Low Shelf Q", 0.4f, 2.0f, 0.01f, 1.0f, 0.71f, "Q");

    addBool("eq_lm_on", "EQ Low Mid On", true);
    addFloat("eq_lm_freq", "EQ Low Mid Freq", 120.0f, 1000.0f, 1.0f, 0.55f, 320.0f, "Hz");
    addFloat("eq_lm_gain", "EQ Low Mid Gain", -12.0f, 12.0f, 0.1f, 1.0f, -1.5f, "dB");
    addFloat("eq_lm_q", "EQ Low Mid Q", 0.4f, 6.0f, 0.05f, 0.65f, 1.1f, "Q");

    addBool("eq_mid_on", "EQ Mid On", true);
    addFloat("eq_mid_freq", "EQ Mid Freq", 400.0f, 4000.0f, 1.0f, 0.55f, 1600.0f, "Hz");
    addFloat("eq_mid_gain", "EQ Mid Gain", -12.0f, 12.0f, 0.1f, 1.0f, 1.0f, "dB");
    addFloat("eq_mid_q", "EQ Mid Q", 0.4f, 6.0f, 0.05f, 0.65f, 1.0f, "Q");

    addBool("eq_hm_on", "EQ High Mid On", true);
    addFloat("eq_hm_freq", "EQ High Mid Freq", 1500.0f, 8000.0f, 5.0f, 0.6f, 3800.0f, "Hz");
    addFloat("eq_hm_gain", "EQ High Mid Gain", -12.0f, 12.0f, 0.1f, 1.0f, 2.0f, "dB");
    addFloat("eq_hm_q", "EQ High Mid Q", 0.4f, 6.0f, 0.05f, 0.65f, 1.1f, "Q");

    addBool("eq_hs_on", "EQ High Shelf On", true);
    addFloat("eq_hs_freq", "EQ High Shelf Freq", 4000.0f, 16000.0f, 10.0f, 0.65f, 9500.0f, "Hz");
    addFloat("eq_hs_gain", "EQ High Shelf Gain", -12.0f, 12.0f, 0.1f, 1.0f, 2.0f, "dB");
    addFloat("eq_hs_q", "EQ High Shelf Q", 0.4f, 2.0f, 0.01f, 1.0f, 0.71f, "Q");

    // Compressor
    addBool("comp_active", "Compressor Active", true);
    addFloat("comp_threshold", "Comp Threshold", -60.0f, 0.0f, 0.1f, 1.0f, -18.0f, "dB");
    addFloat("comp_ratio", "Comp Ratio", 1.0f, 20.0f, 0.1f, 0.55f, 3.5f, ":1");
    addFloat("comp_attack", "Comp Attack", 0.5f, 100.0f, 0.1f, 0.45f, 8.0f, "ms");
    addFloat("comp_release", "Comp Release", 10.0f, 1000.0f, 1.0f, 0.48f, 120.0f, "ms");
    addFloat("comp_knee", "Comp Knee", 0.0f, 100.0f, 1.0f, 1.0f, 70.0f, "%");
    addFloat("comp_makeup", "Comp Makeup", -12.0f, 24.0f, 0.1f, 1.0f, 2.0f, "dB");
    addFloat("comp_lookahead", "Comp Lookahead", 0.0f, 20.0f, 0.1f, 0.5f, 5.0f, "ms");

    // Dynamic EQ
    addBool("dyn_eq_active", "Dynamic EQ Active", false);
    addFloat("dyn_eq_freq", "Dynamic EQ Frequency", 40.0f, 18000.0f, 10.0f, 0.5f, 2500.0f, "Hz");
    addFloat("dyn_eq_threshold", "Dynamic EQ Threshold", -60.0f, 0.0f, 0.1f, 1.0f, -32.0f, "dB");
    addFloat("dyn_eq_ratio", "Dynamic EQ Ratio", 1.0f, 20.0f, 0.1f, 0.55f, 2.0f, ":1");
    addFloat("dyn_eq_attack", "Dynamic EQ Attack", 0.1f, 200.0f, 0.1f, 0.45f, 8.0f, "ms");
    addFloat("dyn_eq_release", "Dynamic EQ Release", 10.0f, 2000.0f, 1.0f, 0.45f, 120.0f, "ms");
    addFloat("dyn_eq_cut", "Dynamic EQ Max Cut", 0.0f, 18.0f, 0.1f, 1.0f, 6.0f, "dB");
    addFloat("dyn_eq_q", "Dynamic EQ Q", 0.4f, 8.0f, 0.05f, 0.65f, 1.2f, "Q");

    // Professional FX
    addBool("sat_active", "Saturation Active", false);
    addFloat("sat_drive", "Saturation Drive", 0.0f, 24.0f, 0.1f, 0.6f, 3.0f, "dB");
    addFloat("sat_mix", "Saturation Mix", 0.0f, 100.0f, 0.5f, 1.0f, 100.0f, "%");
    addBool("exciter_active", "Exciter Active", false);
    addFloat("exciter_amount", "Exciter Amount", 0.0f, 100.0f, 0.5f, 1.0f, 20.0f, "%");
    addFloat("exciter_freq", "Exciter Frequency", 1000.0f, 16000.0f, 10.0f, 0.5f, 3000.0f, "Hz");
    addBool("doubler_active", "Doubler Active", false);
    addFloat("doubler_amount", "Doubler Amount", 0.0f, 100.0f, 0.5f, 1.0f, 25.0f, "%");
    addFloat("doubler_delay", "Doubler Delay", 5.0f, 40.0f, 0.1f, 0.5f, 18.0f, "ms");
    addFloat("doubler_mod", "Doubler Modulation", 0.05f, 3.0f, 0.01f, 0.6f, 0.35f, "Hz");
    addFloat("doubler_width", "Doubler Width", 0.0f, 200.0f, 0.5f, 1.0f, 100.0f, "%");
    addBool("mic_active", "Microphone Model Active", false);
    addChoice("mic_profile", "Microphone Profile", { "Neutral", "Large Diaphragm", "Broadcast", "Ribbon", "Dynamic" }, 0);
    addFloat("mic_amount", "Microphone Model Amount", 0.0f, 100.0f, 0.5f, 1.0f, 50.0f, "%");

    // De-Esser
    addBool("deess_active", "De-Esser Active", true);
    addFloat("deess_threshold", "De-Esser Threshold", -60.0f, 0.0f, 0.1f, 1.0f, -28.0f, "dB");
    addFloat("deess_freq", "De-Esser Freq", 1000.0f, 16000.0f, 10.0f, 0.5f, 6200.0f, "Hz");
    addFloat("deess_attack", "De-Esser Attack", 0.1f, 100.0f, 0.1f, 0.45f, 0.8f, "ms");
    addFloat("deess_release", "De-Esser Release", 10.0f, 1000.0f, 1.0f, 0.45f, 85.0f, "ms");
    addFloat("deess_amount", "De-Esser Amount", 0.0f, 100.0f, 0.5f, 1.0f, 50.0f, "%");

    // Reverb
    addBool("reverb_active", "Reverb Active", true);
    addFloat("reverb_room_size", "Reverb Room Size", 0.0f, 100.0f, 0.5f, 1.0f, 52.0f, "%");
    addFloat("reverb_decay", "Reverb Decay", 0.1f, 10.0f, 0.1f, 0.5f, 1.6f, "s");
    addFloat("reverb_damping", "Reverb Damping", 0.0f, 100.0f, 0.5f, 1.0f, 45.0f, "%");
    addFloat("reverb_mix", "Reverb Wet/Dry", 0.0f, 100.0f, 0.5f, 1.0f, 16.0f, "%");
    addFloat("reverb_predelay", "Reverb Pre-Delay", 0.0f, 200.0f, 1.0f, 0.7f, 18.0f, "ms");
    addChoice("reverb_type", "Reverb Type", { "Room", "Hall", "Plate" }, 2);

    // Delay
    addBool("delay_active", "Delay Active", false);
    addFloat("delay_mix", "Delay Mix", 0.0f, 100.0f, 0.5f, 1.0f, 12.0f, "%");
    addFloat("delay_time", "Delay Time", 10.0f, 1000.0f, 1.0f, 0.5f, 260.0f, "ms");
    addFloat("delay_feedback", "Delay Feedback", 0.0f, 85.0f, 0.5f, 1.0f, 22.0f, "%");
    addFloat("delay_lowcut", "Delay Low Cut", 20.0f, 2000.0f, 1.0f, 0.45f, 220.0f, "Hz");
    addFloat("delay_highcut", "Delay High Cut", 1000.0f, 20000.0f, 10.0f, 0.5f, 7000.0f, "Hz");
    addChoice("delay_type", "Delay Type", { "Mono", "Stereo", "Ping Pong" }, 1);

    // Presence / Stereo
    addBool("stereo_active", "Stereo Active", true);
    addFloat("stereo_width", "Stereo Width", 0.0f, 200.0f, 0.5f, 1.0f, 106.0f, "%");
    addFloat("stereo_pan", "Stereo Pan", -100.0f, 100.0f, 0.5f, 1.0f, 0.0f, "%");
    addFloat("stereo_presence", "Vocal Presence", 0.0f, 100.0f, 0.5f, 1.0f, 22.0f, "%");

    // Output / Limiter
    addBool("out_active", "Output Limiter Active", true);
    addFloat("out_lim_thresh", "Limiter Threshold", -12.0f, 0.0f, 0.1f, 1.0f, -0.5f, "dB");
    addFloat("out_lim_ceiling", "Limiter Ceiling", -6.0f, -0.1f, 0.1f, 1.0f, -0.2f, "dB");
    addFloat("out_gain", "Output Gain", -24.0f, 12.0f, 0.1f, 1.0f, 0.0f, "dB");

    return { params.begin(), params.end() };
}

void LMFVocalStudioOneAudioProcessor::cacheParameterPointers() {
    pGlobalBypass_ = apvts_.getRawParameterValue("global_bypass");
    pInGain_ = apvts_.getRawParameterValue("in_gain");
    pAnalogMode_ = apvts_.getRawParameterValue("analog_mode");

    pGateActive_ = apvts_.getRawParameterValue("gate_active");
    pGateThresh_ = apvts_.getRawParameterValue("gate_threshold");
    pGateAttack_ = apvts_.getRawParameterValue("gate_attack");
    pGateHold_ = apvts_.getRawParameterValue("gate_hold");
    pGateRelease_ = apvts_.getRawParameterValue("gate_release");
    pGateRange_ = apvts_.getRawParameterValue("gate_range");
    pGateKeyFilter_ = apvts_.getRawParameterValue("gate_key_filter");

    pNrActive_ = apvts_.getRawParameterValue("nr_active");
    pNrAmount_ = apvts_.getRawParameterValue("nr_amount");
    pNrThresh_ = apvts_.getRawParameterValue("nr_threshold");
    pNrAttack_ = apvts_.getRawParameterValue("nr_attack");
    pNrRelease_ = apvts_.getRawParameterValue("nr_release");
    pNrMode_ = apvts_.getRawParameterValue("nr_mode");

    pEqActive_ = apvts_.getRawParameterValue("eq_active");
    pEqHpOn_ = apvts_.getRawParameterValue("eq_hp_on");
    pEqHpFreq_ = apvts_.getRawParameterValue("eq_hp_freq");
    pEqHpQ_ = apvts_.getRawParameterValue("eq_hp_q");

    pEqLsOn_ = apvts_.getRawParameterValue("eq_ls_on");
    pEqLsFreq_ = apvts_.getRawParameterValue("eq_ls_freq");
    pEqLsGain_ = apvts_.getRawParameterValue("eq_ls_gain");
    pEqLsQ_ = apvts_.getRawParameterValue("eq_ls_q");

    pEqLmOn_ = apvts_.getRawParameterValue("eq_lm_on");
    pEqLmFreq_ = apvts_.getRawParameterValue("eq_lm_freq");
    pEqLmGain_ = apvts_.getRawParameterValue("eq_lm_gain");
    pEqLmQ_ = apvts_.getRawParameterValue("eq_lm_q");

    pEqMidOn_ = apvts_.getRawParameterValue("eq_mid_on");
    pEqMidFreq_ = apvts_.getRawParameterValue("eq_mid_freq");
    pEqMidGain_ = apvts_.getRawParameterValue("eq_mid_gain");
    pEqMidQ_ = apvts_.getRawParameterValue("eq_mid_q");

    pEqHmOn_ = apvts_.getRawParameterValue("eq_hm_on");
    pEqHmFreq_ = apvts_.getRawParameterValue("eq_hm_freq");
    pEqHmGain_ = apvts_.getRawParameterValue("eq_hm_gain");
    pEqHmQ_ = apvts_.getRawParameterValue("eq_hm_q");

    pEqHsOn_ = apvts_.getRawParameterValue("eq_hs_on");
    pEqHsFreq_ = apvts_.getRawParameterValue("eq_hs_freq");
    pEqHsGain_ = apvts_.getRawParameterValue("eq_hs_gain");
    pEqHsQ_ = apvts_.getRawParameterValue("eq_hs_q");

    pCompActive_ = apvts_.getRawParameterValue("comp_active");
    pCompThresh_ = apvts_.getRawParameterValue("comp_threshold");
    pCompRatio_ = apvts_.getRawParameterValue("comp_ratio");
    pCompAttack_ = apvts_.getRawParameterValue("comp_attack");
    pCompRelease_ = apvts_.getRawParameterValue("comp_release");
    pCompKnee_ = apvts_.getRawParameterValue("comp_knee");
    pCompMakeup_ = apvts_.getRawParameterValue("comp_makeup");
    pCompLookahead_ = apvts_.getRawParameterValue("comp_lookahead");

    pDynEqActive_ = apvts_.getRawParameterValue("dyn_eq_active");
    pDynEqFreq_ = apvts_.getRawParameterValue("dyn_eq_freq");
    pDynEqThresh_ = apvts_.getRawParameterValue("dyn_eq_threshold");
    pDynEqRatio_ = apvts_.getRawParameterValue("dyn_eq_ratio");
    pDynEqAttack_ = apvts_.getRawParameterValue("dyn_eq_attack");
    pDynEqRelease_ = apvts_.getRawParameterValue("dyn_eq_release");
    pDynEqCut_ = apvts_.getRawParameterValue("dyn_eq_cut");
    pDynEqQ_ = apvts_.getRawParameterValue("dyn_eq_q");

    pSatActive_ = apvts_.getRawParameterValue("sat_active");
    pSatDrive_ = apvts_.getRawParameterValue("sat_drive");
    pSatMix_ = apvts_.getRawParameterValue("sat_mix");
    pExciterActive_ = apvts_.getRawParameterValue("exciter_active");
    pExciterAmount_ = apvts_.getRawParameterValue("exciter_amount");
    pExciterFreq_ = apvts_.getRawParameterValue("exciter_freq");
    pDoublerActive_ = apvts_.getRawParameterValue("doubler_active");
    pDoublerAmount_ = apvts_.getRawParameterValue("doubler_amount");
    pDoublerDelay_ = apvts_.getRawParameterValue("doubler_delay");
    pDoublerMod_ = apvts_.getRawParameterValue("doubler_mod");
    pDoublerWidth_ = apvts_.getRawParameterValue("doubler_width");
    pMicActive_ = apvts_.getRawParameterValue("mic_active");
    pMicProfile_ = apvts_.getRawParameterValue("mic_profile");
    pMicAmount_ = apvts_.getRawParameterValue("mic_amount");

    pDeEssActive_ = apvts_.getRawParameterValue("deess_active");
    pDeEssThresh_ = apvts_.getRawParameterValue("deess_threshold");
    pDeEssFreq_ = apvts_.getRawParameterValue("deess_freq");
    pDeEssAttack_ = apvts_.getRawParameterValue("deess_attack");
    pDeEssRelease_ = apvts_.getRawParameterValue("deess_release");
    pDeEssAmount_ = apvts_.getRawParameterValue("deess_amount");

    pReverbActive_ = apvts_.getRawParameterValue("reverb_active");
    pReverbRoomSize_ = apvts_.getRawParameterValue("reverb_room_size");
    pReverbDecay_ = apvts_.getRawParameterValue("reverb_decay");
    pReverbDamping_ = apvts_.getRawParameterValue("reverb_damping");
    pReverbMix_ = apvts_.getRawParameterValue("reverb_mix");
    pReverbPredelay_ = apvts_.getRawParameterValue("reverb_predelay");
    pReverbType_ = apvts_.getRawParameterValue("reverb_type");

    pDelayActive_ = apvts_.getRawParameterValue("delay_active");
    pDelayMix_ = apvts_.getRawParameterValue("delay_mix");
    pDelayTime_ = apvts_.getRawParameterValue("delay_time");
    pDelayFeedback_ = apvts_.getRawParameterValue("delay_feedback");
    pDelayLowCut_ = apvts_.getRawParameterValue("delay_lowcut");
    pDelayHighCut_ = apvts_.getRawParameterValue("delay_highcut");
    pDelayType_ = apvts_.getRawParameterValue("delay_type");

    pStereoActive_ = apvts_.getRawParameterValue("stereo_active");
    pStereoWidth_ = apvts_.getRawParameterValue("stereo_width");
    pStereoPan_ = apvts_.getRawParameterValue("stereo_pan");
    pStereoPresence_ = apvts_.getRawParameterValue("stereo_presence");

    pOutActive_ = apvts_.getRawParameterValue("out_active");
    pOutLimThresh_ = apvts_.getRawParameterValue("out_lim_thresh");
    pOutLimCeiling_ = apvts_.getRawParameterValue("out_lim_ceiling");
    pOutGain_ = apvts_.getRawParameterValue("out_gain");
}

lmf::dsp::Equalizer::Parameters LMFVocalStudioOneAudioProcessor::getCurrentEqParameters() const noexcept {
    lmf::dsp::Equalizer::Parameters eqParams;
    eqParams.active = readBoolParam(pEqActive_, true);
    eqParams.bands[lmf::dsp::Equalizer::HighPass]  = { readBoolParam(pEqHpOn_, true),  readFloatParam(pEqHpFreq_, 80.0f),    0.0f,                             readFloatParam(pEqHpQ_, 0.71f) };
    eqParams.bands[lmf::dsp::Equalizer::LowShelf]  = { readBoolParam(pEqLsOn_, true),  readFloatParam(pEqLsFreq_, 120.0f),  readFloatParam(pEqLsGain_, -1.0f), readFloatParam(pEqLsQ_, 0.71f) };
    eqParams.bands[lmf::dsp::Equalizer::LowMid]    = { readBoolParam(pEqLmOn_, true),  readFloatParam(pEqLmFreq_, 320.0f),  readFloatParam(pEqLmGain_, -1.5f), readFloatParam(pEqLmQ_, 1.1f) };
    eqParams.bands[lmf::dsp::Equalizer::Mid]       = { readBoolParam(pEqMidOn_, true), readFloatParam(pEqMidFreq_, 1600.0f),readFloatParam(pEqMidGain_, 1.0f), readFloatParam(pEqMidQ_, 1.0f) };
    eqParams.bands[lmf::dsp::Equalizer::HighMid]   = { readBoolParam(pEqHmOn_, true),  readFloatParam(pEqHmFreq_, 3800.0f), readFloatParam(pEqHmGain_, 2.0f), readFloatParam(pEqHmQ_, 1.1f) };
    eqParams.bands[lmf::dsp::Equalizer::HighShelf] = { readBoolParam(pEqHsOn_, true),  readFloatParam(pEqHsFreq_, 9500.0f), readFloatParam(pEqHsGain_, 2.0f), readFloatParam(pEqHsQ_, 0.71f) };
    return eqParams;
}

void LMFVocalStudioOneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    const int safeBlockSize = std::max(16, samplesPerBlock);
    noiseGate_.prepare(sampleRate, safeBlockSize);
    noiseReduction_.prepare(sampleRate, safeBlockSize);
    rnnoise_.prepare(sampleRate, safeBlockSize);
    equalizer_.prepare(sampleRate, safeBlockSize);
    dynamicEqualizer_.prepare(sampleRate, safeBlockSize);
    compressor_.prepare(sampleRate, safeBlockSize);
    deEsser_.prepare(sampleRate, safeBlockSize);
    stereoProcessor_.prepare(sampleRate, safeBlockSize);
    delay_.prepare(sampleRate, safeBlockSize);
    reverb_.prepare(sampleRate, safeBlockSize);
    outputProcessor_.prepare(sampleRate, safeBlockSize);
    saturation_.prepare(sampleRate, safeBlockSize);
    exciter_.prepare(sampleRate, safeBlockSize);
    doubler_.prepare(sampleRate, safeBlockSize);
    microphoneModel_.prepare(sampleRate, safeBlockSize);
    truePeakLimiter_.prepare(sampleRate, safeBlockSize);

    updateDSPParameters();
    setLatencySamples(compressor_.getLatencySamples() + truePeakLimiter_.getLatencySamples());
}

void LMFVocalStudioOneAudioProcessor::releaseResources() {
    noiseGate_.reset();
    noiseReduction_.reset();
    rnnoise_.reset();
    equalizer_.reset();
    dynamicEqualizer_.reset();
    compressor_.reset();
    deEsser_.reset();
    stereoProcessor_.reset();
    delay_.reset();
    reverb_.reset();
    outputProcessor_.reset();
    saturation_.reset();
    exciter_.reset();
    doubler_.reset();
    microphoneModel_.reset();
    truePeakLimiter_.reset();
}

bool LMFVocalStudioOneAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo()) {
        return false;
    }
    if (mainIn == mainOut) {
        return true;
    }
    if (mainIn == juce::AudioChannelSet::mono() && mainOut == juce::AudioChannelSet::stereo()) {
        return true;
    }
    return false;
}

void LMFVocalStudioOneAudioProcessor::updateDSPParameters() noexcept {
    noiseGate_.setParameters({
        readBoolParam(pGateActive_, true),
        readFloatParam(pGateThresh_, -48.0f),
        readFloatParam(pGateAttack_, 1.5f),
        readFloatParam(pGateHold_, 65.0f),
        readFloatParam(pGateRelease_, 130.0f),
        readFloatParam(pGateRange_, -70.0f),
        static_cast<lmf::dsp::NoiseGate::KeyFilterMode>(std::clamp(readIntParam(pGateKeyFilter_, 1), 0, 3))
    });

    noiseReduction_.setParameters({
        readBoolParam(pNrActive_, true),
        readFloatParam(pNrAmount_, 35.0f),
        readFloatParam(pNrThresh_, -44.0f),
        readFloatParam(pNrAttack_, 8.0f),
        readFloatParam(pNrRelease_, 180.0f),
        static_cast<lmf::dsp::NoiseReduction::Mode>(std::clamp(readIntParam(pNrMode_, 1), 0, 2))
    });
    rnnoise_.setParameters({
        readBoolParam(pNrActive_, true),
        readFloatParam(pNrAmount_, 35.0f)
    });

    equalizer_.setParameters(getCurrentEqParameters());

    dynamicEqualizer_.setParameters({
        readBoolParam(pDynEqActive_, false),
        readFloatParam(pDynEqFreq_, 2500.0f),
        readFloatParam(pDynEqThresh_, -32.0f),
        readFloatParam(pDynEqRatio_, 2.0f),
        readFloatParam(pDynEqAttack_, 8.0f),
        readFloatParam(pDynEqRelease_, 120.0f),
        readFloatParam(pDynEqCut_, 6.0f),
        readFloatParam(pDynEqQ_, 1.2f)
    });

    compressor_.setParameters({
        readBoolParam(pCompActive_, true),
        readFloatParam(pCompThresh_, -18.0f),
        readFloatParam(pCompRatio_, 3.5f),
        readFloatParam(pCompAttack_, 8.0f),
        readFloatParam(pCompRelease_, 120.0f),
        readFloatParam(pCompKnee_, 70.0f),
        readFloatParam(pCompMakeup_, 2.0f),
        readFloatParam(pCompLookahead_, 5.0f)
    });
    setLatencySamples(compressor_.getLatencySamples() + truePeakLimiter_.getLatencySamples());

    deEsser_.setParameters({
        readBoolParam(pDeEssActive_, true),
        readFloatParam(pDeEssFreq_, 6200.0f),
        readFloatParam(pDeEssThresh_, -28.0f),
        readFloatParam(pDeEssAttack_, 0.8f),
        readFloatParam(pDeEssRelease_, 85.0f),
        readFloatParam(pDeEssAmount_, 50.0f)
    });

    reverb_.setParameters({
        readBoolParam(pReverbActive_, true),
        readFloatParam(pReverbRoomSize_, 52.0f),
        readFloatParam(pReverbDecay_, 1.6f),
        readFloatParam(pReverbDamping_, 45.0f),
        readFloatParam(pReverbMix_, 16.0f),
        readFloatParam(pReverbPredelay_, 18.0f),
        static_cast<lmf::dsp::Reverb::Type>(std::clamp(readIntParam(pReverbType_, 2), 0, 2))
    });

    delay_.setParameters({
        readBoolParam(pDelayActive_, false),
        readFloatParam(pDelayMix_, 12.0f),
        readFloatParam(pDelayTime_, 260.0f),
        readFloatParam(pDelayFeedback_, 22.0f),
        readFloatParam(pDelayLowCut_, 220.0f),
        readFloatParam(pDelayHighCut_, 7000.0f),
        static_cast<lmf::dsp::Delay::Type>(std::clamp(readIntParam(pDelayType_, 1), 0, 2))
    });

    stereoProcessor_.setParameters({
        readBoolParam(pStereoActive_, true),
        readFloatParam(pStereoWidth_, 106.0f),
        readFloatParam(pStereoPan_, 0.0f),
        readFloatParam(pStereoPresence_, 22.0f)
    });

    saturation_.setParameters({
        readBoolParam(pSatActive_, false),
        readFloatParam(pSatDrive_, 3.0f),
        readFloatParam(pSatMix_, 100.0f),
        4
    });
    exciter_.setParameters({
        readBoolParam(pExciterActive_, false),
        readFloatParam(pExciterAmount_, 20.0f),
        readFloatParam(pExciterFreq_, 3000.0f)
    });
    doubler_.setParameters({
        readBoolParam(pDoublerActive_, false),
        readFloatParam(pDoublerAmount_, 25.0f),
        readFloatParam(pDoublerDelay_, 18.0f),
        readFloatParam(pDoublerMod_, 0.35f),
        readFloatParam(pDoublerWidth_, 100.0f)
    });
    microphoneModel_.setParameters({
        readBoolParam(pMicActive_, false),
        static_cast<lmf::dsp::MicrophoneModel::Profile>(std::clamp(readIntParam(pMicProfile_, 0), 0, 4)),
        readFloatParam(pMicAmount_, 50.0f)
    });

    const bool outLimActive = readBoolParam(pOutActive_, true);
    truePeakLimiter_.setParameters({
        outLimActive,
        readFloatParam(pOutLimCeiling_, -0.2f),
        80.0f
    });

    outputProcessor_.setParameters({
        outLimActive,
        readFloatParam(pInGain_, 0.0f),
        readFloatParam(pOutGain_, 0.0f),
        readBoolParam(pAnalogMode_, false),
        false,
        readFloatParam(pOutLimThresh_, -0.5f),
        readFloatParam(pOutLimCeiling_, -0.2f)
    });
}

void LMFVocalStudioOneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/) {
    juce::ScopedNoDenormals noDenormals;

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0 || totalOut <= 0) {
        return;
    }

    if (totalIn == 1 && totalOut == 2) {
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
    } else {
        for (int ch = totalIn; ch < totalOut; ++ch) {
            buffer.clear(ch, 0, numSamples);
        }
    }

    const int activeChannels = std::min(totalOut, 2);
    float* const* channelPtrs = buffer.getArrayOfWritePointers();

    if (readBoolParam(pGlobalBypass_, false)) {
        float inL = 0.0f;
        float inR = 0.0f;
        for (int i = 0; i < numSamples; ++i) {
            inL = std::max(inL, std::abs(lmf::dsp::sanitizeAudio(channelPtrs[0][i])));
            inR = (activeChannels > 1)
                    ? std::max(inR, std::abs(lmf::dsp::sanitizeAudio(channelPtrs[1][i])))
                    : inL;
        }
        atomicStoreMax(inputPeakL_, inL);
        atomicStoreMax(inputPeakR_, inR);
        atomicStoreMax(outputPeakL_, inL);
        atomicStoreMax(outputPeakR_, inR);
        if (std::max(inL, inR) >= 0.996f) {
            inputClipping_.store(true, std::memory_order_relaxed);
            outputClipping_.store(true, std::memory_order_relaxed);
        }
        compGainReductionDb_.store(0.0f, std::memory_order_relaxed);
        deEssReductionDb_.store(0.0f, std::memory_order_relaxed);
        nrReductionDb_.store(0.0f, std::memory_order_relaxed);
        limiterReductionDb_.store(0.0f, std::memory_order_relaxed);
        gateGainLinear_.store(1.0f, std::memory_order_relaxed);
        gateOpen_.store(true, std::memory_order_relaxed);
        return;
    }

    updateDSPParameters();

    // Input Trim stage
    outputProcessor_.processInput(channelPtrs, activeChannels, numSamples);

    vocalCalibration_.analyze(channelPtrs, activeChannels, numSamples, getSampleRate());

    // Measure post-trim input peaks & input clipping
    float inL = 0.0f;
    float inR = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        inL = std::max(inL, std::abs(lmf::dsp::sanitizeAudio(channelPtrs[0][i])));
        inR = (activeChannels > 1)
                ? std::max(inR, std::abs(lmf::dsp::sanitizeAudio(channelPtrs[1][i])))
                : inL;
    }
    atomicStoreMax(inputPeakL_, inL);
    atomicStoreMax(inputPeakR_, inR);
    if (std::max(inL, inR) >= 0.996f) {
        inputClipping_.store(true, std::memory_order_relaxed);
    }

    // Vocal Studio One DSP Chain (zero latency, zero allocation)
    microphoneModel_.process(channelPtrs, activeChannels, numSamples);
    noiseGate_.process(channelPtrs, activeChannels, numSamples);
    rnnoise_.process(channelPtrs, activeChannels, numSamples);
    equalizer_.process(channelPtrs, activeChannels, numSamples);
    dynamicEqualizer_.process(channelPtrs, activeChannels, numSamples);
    compressor_.process(channelPtrs, activeChannels, numSamples);
    deEsser_.process(channelPtrs, activeChannels, numSamples);
    saturation_.process(channelPtrs, activeChannels, numSamples);
    exciter_.process(channelPtrs, activeChannels, numSamples);
    stereoProcessor_.process(channelPtrs, activeChannels, numSamples);
    delay_.process(channelPtrs, activeChannels, numSamples);
    reverb_.process(channelPtrs, activeChannels, numSamples);
    doubler_.process(channelPtrs, activeChannels, numSamples);
    outputProcessor_.process(channelPtrs, activeChannels, numSamples);
    truePeakLimiter_.process(channelPtrs, activeChannels, numSamples);

    float outL = 0.0f;
    float outR = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        outL = std::max(outL, std::abs(lmf::dsp::sanitizeAudio(channelPtrs[0][i])));
        outR = (activeChannels > 1)
                 ? std::max(outR, std::abs(lmf::dsp::sanitizeAudio(channelPtrs[1][i])))
                 : outL;
    }

    atomicStoreMax(outputPeakL_, outL);
    atomicStoreMax(outputPeakR_, outR);

    const int wIdx = waveformWriteIdx_.fetch_add(1, std::memory_order_relaxed) & (lmf::kWaveformBarCount - 1);
    waveformBars_[static_cast<size_t>(wIdx)].store(std::clamp(std::max(outL, outR), 0.0f, 1.0f),
                                                   std::memory_order_relaxed);

    gateGainLinear_.store(noiseGate_.getCurrentGainLinear(), std::memory_order_relaxed);
    gateOpen_.store(noiseGate_.isGateOpen(), std::memory_order_relaxed);
    compGainReductionDb_.store(compressor_.getGainReductionDb(), std::memory_order_relaxed);
    deEssReductionDb_.store(deEsser_.getReductionDb(), std::memory_order_relaxed);
    nrReductionDb_.store(noiseReduction_.getAverageReductionDb(), std::memory_order_relaxed);
    limiterReductionDb_.store(outputProcessor_.getLimiterReductionDb(), std::memory_order_relaxed);

    if (outputProcessor_.isClipping() || std::max(outL, outR) >= 0.996f) {
        outputClipping_.store(true, std::memory_order_relaxed);
    }
}

lmf::MeterSnapshot LMFVocalStudioOneAudioProcessor::getMeterSnapshot() const noexcept {
    lmf::MeterSnapshot snap;
    snap.inputPeakL = inputPeakL_.load(std::memory_order_relaxed);
    snap.inputPeakR = inputPeakR_.load(std::memory_order_relaxed);
    snap.outputPeakL = outputPeakL_.load(std::memory_order_relaxed);
    snap.outputPeakR = outputPeakR_.load(std::memory_order_relaxed);
    snap.gateGainLinear = gateGainLinear_.load(std::memory_order_relaxed);
    snap.compGainReductionDb = compGainReductionDb_.load(std::memory_order_relaxed);
    snap.deEssReductionDb = deEssReductionDb_.load(std::memory_order_relaxed);
    snap.nrReductionDb = nrReductionDb_.load(std::memory_order_relaxed);
    snap.limiterReductionDb = limiterReductionDb_.load(std::memory_order_relaxed);
    snap.gateOpen = gateOpen_.load(std::memory_order_relaxed);
    snap.inputClipping = inputClipping_.load(std::memory_order_relaxed);
    snap.outputClipping = outputClipping_.load(std::memory_order_relaxed);

    const int head = waveformWriteIdx_.load(std::memory_order_relaxed);
    for (int i = 0; i < lmf::kWaveformBarCount; ++i) {
        const int idx = (head + i) & (lmf::kWaveformBarCount - 1);
        snap.waveformBars[static_cast<size_t>(i)] = waveformBars_[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
    }

    const_cast<std::atomic<float>&>(inputPeakL_).store(snap.inputPeakL * 0.72f, std::memory_order_relaxed);
    const_cast<std::atomic<float>&>(inputPeakR_).store(snap.inputPeakR * 0.72f, std::memory_order_relaxed);
    const_cast<std::atomic<float>&>(outputPeakL_).store(snap.outputPeakL * 0.72f, std::memory_order_relaxed);
    const_cast<std::atomic<float>&>(outputPeakR_).store(snap.outputPeakR * 0.72f, std::memory_order_relaxed);
    return snap;
}

void LMFVocalStudioOneAudioProcessor::resetClipIndicator() noexcept {
    inputClipping_.store(false, std::memory_order_relaxed);
    outputClipping_.store(false, std::memory_order_relaxed);
}

void LMFVocalStudioOneAudioProcessor::toggleAB() {
    if (activeSlotIsB_) {
        stateB_ = apvts_.copyState();
        activeSlotIsB_ = false;
        if (stateA_.isValid()) {
            apvts_.replaceState(stateA_);
        }
    } else {
        stateA_ = apvts_.copyState();
        activeSlotIsB_ = true;
        if (stateB_.isValid()) {
            apvts_.replaceState(stateB_);
        }
    }
}

void LMFVocalStudioOneAudioProcessor::copyActiveToOtherSlot() {
    auto copy = apvts_.copyState();
    if (activeSlotIsB_) {
        stateA_ = copy;
    } else {
        stateB_ = copy;
    }
}

int LMFVocalStudioOneAudioProcessor::getNumPrograms() {
    return static_cast<int>(presetManager_.getFactoryPresets().size());
}

int LMFVocalStudioOneAudioProcessor::getCurrentProgram() {
    return std::max(0, presetManager_.getCurrentPresetIndex());
}

void LMFVocalStudioOneAudioProcessor::setCurrentProgram(int index) {
    presetManager_.applyFactoryPreset(index);
}

const juce::String LMFVocalStudioOneAudioProcessor::getProgramName(int index) {
    const auto& presets = presetManager_.getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size())) {
        return presets[static_cast<size_t>(index)].name;
    }
    return {};
}

void LMFVocalStudioOneAudioProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/) {
}

void LMFVocalStudioOneAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto rootXml = std::make_unique<juce::XmlElement>("LMFVocalStudioOneWrapper");
    rootXml->setAttribute("activeSlot", activeSlotIsB_ ? "B" : "A");
    rootXml->setAttribute("presetName", presetManager_.getCurrentPresetName());
    rootXml->setAttribute("presetIndex", presetManager_.getCurrentPresetIndex());

    if (auto mainXml = apvts_.copyState().createXml()) {
        mainXml->setTagName("ActiveState");
        rootXml->addChildElement(mainXml.release());
    }

    auto slotATree = activeSlotIsB_ ? stateA_ : apvts_.copyState();
    if (auto xmlA = slotATree.createXml()) {
        xmlA->setTagName("SlotA");
        rootXml->addChildElement(xmlA.release());
    }

    auto slotBTree = activeSlotIsB_ ? apvts_.copyState() : stateB_;
    if (auto xmlB = slotBTree.createXml()) {
        xmlB->setTagName("SlotB");
        rootXml->addChildElement(xmlB.release());
    }

    copyXmlToBinary(*rootXml, destData);
}

void LMFVocalStudioOneAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> rootXml(getXmlFromBinary(data, sizeInBytes));
    if (!rootXml) {
        return;
    }

    if (rootXml->hasTagName("LMFVocalStudioOneWrapper")) {
        activeSlotIsB_ = (rootXml->getStringAttribute("activeSlot", "A") == "B");
        presetManager_.setCurrentPresetName(
            rootXml->getStringAttribute("presetName", "Clean Vocal"),
            rootXml->getIntAttribute("presetIndex", 0));

        if (auto* activeEl = rootXml->getChildByName("ActiveState")) {
            activeEl->setTagName(apvts_.state.getType().toString());
            auto tree = juce::ValueTree::fromXml(*activeEl);
            if (tree.isValid()) {
                apvts_.replaceState(tree);
            }
        }
        if (auto* xmlA = rootXml->getChildByName("SlotA")) {
            xmlA->setTagName(apvts_.state.getType().toString());
            auto treeA = juce::ValueTree::fromXml(*xmlA);
            if (treeA.isValid()) {
                stateA_ = treeA;
            }
        }
        if (auto* xmlB = rootXml->getChildByName("SlotB")) {
            xmlB->setTagName(apvts_.state.getType().toString());
            auto treeB = juce::ValueTree::fromXml(*xmlB);
            if (treeB.isValid()) {
                stateB_ = treeB;
            }
        }
    } else if (rootXml->hasTagName(apvts_.state.getType())) {
        auto tree = juce::ValueTree::fromXml(*rootXml);
        if (tree.isValid()) {
            apvts_.replaceState(tree);
            stateA_ = tree;
            stateB_ = tree;
        }
    }
}

juce::AudioProcessorEditor* LMFVocalStudioOneAudioProcessor::createEditor() {
    return new LMFVocalStudioOneAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new LMFVocalStudioOneAudioProcessor();
}
