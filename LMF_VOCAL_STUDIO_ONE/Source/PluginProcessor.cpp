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

    // Master & Global
    addBool("global_bypass", "Global Bypass", false);
    addFloat("in_gain", "Input Gain", -24.0f, 12.0f, 0.1f, 1.0f, 0.0f, "dB");
    addBool("analog_mode", "Analog Mode", true);

    // A. Noise Gate
    addBool("gate_active", "Gate Active", true);
    addFloat("gate_threshold", "Gate Threshold", -90.0f, 0.0f, 0.1f, 1.0f, -45.0f, "dB");
    addFloat("gate_attack", "Gate Attack", 0.1f, 100.0f, 0.1f, 0.4f, 1.0f, "ms");
    addFloat("gate_hold", "Gate Hold", 0.0f, 500.0f, 1.0f, 0.55f, 60.0f, "ms");
    addFloat("gate_release", "Gate Release", 10.0f, 1000.0f, 1.0f, 0.45f, 120.0f, "ms");
    addFloat("gate_range", "Gate Range", -100.0f, 0.0f, 0.1f, 1.0f, -80.0f, "dB");
    addChoice("gate_key_filter", "Gate Key Filter", { "Off", "80 Hz HPF", "120 Hz HPF", "Vocal Band" }, 0);

    // B. Noise Reduction
    addBool("nr_active", "NR Active", true);
    addFloat("nr_amount", "NR Amount", 0.0f, 100.0f, 0.5f, 1.0f, 50.0f, "%");
    addFloat("nr_threshold", "NR Threshold", -70.0f, 0.0f, 0.1f, 1.0f, -30.0f, "dB");
    addFloat("nr_attack", "NR Attack", 1.0f, 50.0f, 0.5f, 0.6f, 10.0f, "ms");
    addFloat("nr_release", "NR Release", 50.0f, 1000.0f, 1.0f, 0.5f, 200.0f, "ms");
    addChoice("nr_mode", "NR Mode", { "Gentle", "Standard", "Aggressive" }, 1);

    // C. Equalizer
    addBool("eq_active", "EQ Active", true);
    addFloat("eq_low", "EQ Low", -12.0f, 12.0f, 0.1f, 1.0f, -2.0f, "dB");
    addFloat("eq_mid", "EQ Mid", -12.0f, 12.0f, 0.1f, 1.0f, 0.0f, "dB");
    addFloat("eq_high", "EQ High", -12.0f, 12.0f, 0.1f, 1.0f, 3.0f, "dB");

    // D. Compressor
    addBool("comp_active", "Compressor Active", true);
    addFloat("comp_threshold", "Comp Threshold", -60.0f, 0.0f, 0.1f, 1.0f, -18.0f, "dB");
    addFloat("comp_ratio", "Comp Ratio", 1.0f, 20.0f, 0.1f, 0.55f, 3.0f, ":1");
    addFloat("comp_attack", "Comp Attack", 0.5f, 100.0f, 0.1f, 0.45f, 5.0f, "ms");
    addFloat("comp_release", "Comp Release", 10.0f, 1000.0f, 1.0f, 0.48f, 120.0f, "ms");
    addFloat("comp_knee", "Comp Knee", 0.0f, 100.0f, 1.0f, 1.0f, 75.0f, "%");
    addFloat("comp_makeup", "Comp Makeup", -12.0f, 24.0f, 0.1f, 1.0f, 2.0f, "dB");

    // E. De-Esser
    addBool("deess_active", "De-Esser Active", true);
    addFloat("deess_threshold", "De-Esser Threshold", -60.0f, 0.0f, 0.1f, 1.0f, -30.0f, "dB");
    addFloat("deess_freq", "De-Esser Freq", 1000.0f, 16000.0f, 10.0f, 0.5f, 4000.0f, "Hz");
    addFloat("deess_attack", "De-Esser Attack", 0.1f, 100.0f, 0.1f, 0.45f, 1.0f, "ms");
    addFloat("deess_release", "De-Esser Release", 10.0f, 1000.0f, 1.0f, 0.45f, 100.0f, "ms");
    addFloat("deess_amount", "De-Esser Amount", 0.0f, 100.0f, 0.5f, 1.0f, 60.0f, "%");

    // F. Reverb
    addBool("reverb_active", "Reverb Active", true);
    addFloat("reverb_mix", "Reverb Mix", 0.0f, 100.0f, 0.5f, 1.0f, 20.0f, "%");
    addFloat("reverb_predelay", "Reverb Pre-Delay", 0.0f, 200.0f, 1.0f, 0.7f, 20.0f, "ms");
    addFloat("reverb_decay", "Reverb Decay", 0.1f, 10.0f, 0.1f, 0.5f, 1.8f, "s");
    addFloat("reverb_tone", "Reverb Tone", 0.0f, 100.0f, 0.5f, 1.0f, 50.0f, "%");
    addChoice("reverb_type", "Reverb Type", { "Room", "Hall", "Plate" }, 1);

    // G. Delay
    addBool("delay_active", "Delay Active", true);
    addFloat("delay_mix", "Delay Mix", 0.0f, 100.0f, 0.5f, 1.0f, 20.0f, "%");
    addFloat("delay_time", "Delay Time", 10.0f, 1000.0f, 1.0f, 0.5f, 250.0f, "ms");
    addFloat("delay_feedback", "Delay Feedback", 0.0f, 85.0f, 0.5f, 1.0f, 30.0f, "%");
    addFloat("delay_lowcut", "Delay Low Cut", 20.0f, 2000.0f, 1.0f, 0.45f, 200.0f, "Hz");
    addFloat("delay_highcut", "Delay High Cut", 1000.0f, 20000.0f, 10.0f, 0.5f, 8000.0f, "Hz");
    addChoice("delay_type", "Delay Type", { "Mono", "Stereo", "Ping Pong" }, 2);

    // H. Stereo
    addBool("stereo_active", "Stereo Active", true);
    addFloat("stereo_width", "Stereo Width", 0.0f, 200.0f, 0.5f, 1.0f, 100.0f, "%");
    addFloat("stereo_pan", "Stereo Pan", -100.0f, 100.0f, 0.5f, 1.0f, 0.0f, "%");
    addFloat("stereo_presence", "Stereo Presence", 0.0f, 100.0f, 0.5f, 1.0f, 18.0f, "%");

    // I. Limiter / Output
    addBool("out_active", "Limiter Active", true);
    addFloat("out_lim_thresh", "Limiter Threshold", -12.0f, 0.0f, 0.1f, 1.0f, -0.5f, "dB");
    addFloat("out_lim_ceiling", "Limiter Ceiling", -6.0f, -0.1f, 0.1f, 1.0f, -0.1f, "dB");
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
    pEqLow_ = apvts_.getRawParameterValue("eq_low");
    pEqMid_ = apvts_.getRawParameterValue("eq_mid");
    pEqHigh_ = apvts_.getRawParameterValue("eq_high");

    pCompActive_ = apvts_.getRawParameterValue("comp_active");
    pCompThresh_ = apvts_.getRawParameterValue("comp_threshold");
    pCompRatio_ = apvts_.getRawParameterValue("comp_ratio");
    pCompAttack_ = apvts_.getRawParameterValue("comp_attack");
    pCompRelease_ = apvts_.getRawParameterValue("comp_release");
    pCompKnee_ = apvts_.getRawParameterValue("comp_knee");
    pCompMakeup_ = apvts_.getRawParameterValue("comp_makeup");

    pDeEssActive_ = apvts_.getRawParameterValue("deess_active");
    pDeEssThresh_ = apvts_.getRawParameterValue("deess_threshold");
    pDeEssFreq_ = apvts_.getRawParameterValue("deess_freq");
    pDeEssAttack_ = apvts_.getRawParameterValue("deess_attack");
    pDeEssRelease_ = apvts_.getRawParameterValue("deess_release");
    pDeEssAmount_ = apvts_.getRawParameterValue("deess_amount");

    pReverbActive_ = apvts_.getRawParameterValue("reverb_active");
    pReverbMix_ = apvts_.getRawParameterValue("reverb_mix");
    pReverbPredelay_ = apvts_.getRawParameterValue("reverb_predelay");
    pReverbDecay_ = apvts_.getRawParameterValue("reverb_decay");
    pReverbTone_ = apvts_.getRawParameterValue("reverb_tone");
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

void LMFVocalStudioOneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    const int safeBlockSize = std::max(16, samplesPerBlock);
    noiseGate_.prepare(sampleRate, safeBlockSize);
    noiseReduction_.prepare(sampleRate, safeBlockSize);
    equalizer_.prepare(sampleRate, safeBlockSize);
    compressor_.prepare(sampleRate, safeBlockSize);
    deEsser_.prepare(sampleRate, safeBlockSize);
    stereoProcessor_.prepare(sampleRate, safeBlockSize);
    delay_.prepare(sampleRate, safeBlockSize);
    reverb_.prepare(sampleRate, safeBlockSize);
    outputProcessor_.prepare(sampleRate, safeBlockSize);

    updateDSPParameters();
    setLatencySamples(0);
}

void LMFVocalStudioOneAudioProcessor::releaseResources() {
    noiseGate_.reset();
    noiseReduction_.reset();
    equalizer_.reset();
    compressor_.reset();
    deEsser_.reset();
    stereoProcessor_.reset();
    delay_.reset();
    reverb_.reset();
    outputProcessor_.reset();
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
        readFloatParam(pGateThresh_, -45.0f),
        readFloatParam(pGateAttack_, 1.0f),
        readFloatParam(pGateHold_, 60.0f),
        readFloatParam(pGateRelease_, 120.0f),
        readFloatParam(pGateRange_, -80.0f),
        static_cast<lmf::dsp::NoiseGate::KeyFilterMode>(std::clamp(readIntParam(pGateKeyFilter_, 0), 0, 3))
    });

    noiseReduction_.setParameters({
        readBoolParam(pNrActive_, true),
        readFloatParam(pNrAmount_, 50.0f),
        readFloatParam(pNrThresh_, -30.0f),
        readFloatParam(pNrAttack_, 10.0f),
        readFloatParam(pNrRelease_, 200.0f),
        static_cast<lmf::dsp::NoiseReduction::Mode>(std::clamp(readIntParam(pNrMode_, 1), 0, 2))
    });

    equalizer_.setParameters({
        readBoolParam(pEqActive_, true),
        readFloatParam(pEqLow_, -2.0f),
        readFloatParam(pEqMid_, 0.0f),
        readFloatParam(pEqHigh_, 3.0f)
    });

    compressor_.setParameters({
        readBoolParam(pCompActive_, true),
        readFloatParam(pCompThresh_, -18.0f),
        readFloatParam(pCompRatio_, 3.0f),
        readFloatParam(pCompAttack_, 5.0f),
        readFloatParam(pCompRelease_, 120.0f),
        readFloatParam(pCompKnee_, 75.0f),
        readFloatParam(pCompMakeup_, 2.0f)
    });

    deEsser_.setParameters({
        readBoolParam(pDeEssActive_, true),
        readFloatParam(pDeEssFreq_, 4000.0f),
        readFloatParam(pDeEssThresh_, -30.0f),
        readFloatParam(pDeEssAttack_, 1.0f),
        readFloatParam(pDeEssRelease_, 100.0f),
        readFloatParam(pDeEssAmount_, 60.0f)
    });

    reverb_.setParameters({
        readBoolParam(pReverbActive_, true),
        readFloatParam(pReverbMix_, 20.0f),
        readFloatParam(pReverbPredelay_, 20.0f),
        readFloatParam(pReverbDecay_, 1.8f),
        readFloatParam(pReverbTone_, 50.0f),
        static_cast<lmf::dsp::Reverb::Type>(std::clamp(readIntParam(pReverbType_, 1), 0, 2))
    });

    delay_.setParameters({
        readBoolParam(pDelayActive_, true),
        readFloatParam(pDelayMix_, 20.0f),
        readFloatParam(pDelayTime_, 250.0f),
        readFloatParam(pDelayFeedback_, 30.0f),
        readFloatParam(pDelayLowCut_, 200.0f),
        readFloatParam(pDelayHighCut_, 8000.0f),
        static_cast<lmf::dsp::Delay::Type>(std::clamp(readIntParam(pDelayType_, 2), 0, 2))
    });

    stereoProcessor_.setParameters({
        readBoolParam(pStereoActive_, true),
        readFloatParam(pStereoWidth_, 100.0f),
        readFloatParam(pStereoPan_, 0.0f),
        readFloatParam(pStereoPresence_, 18.0f)
    });

    const bool outLimActive = readBoolParam(pOutActive_, true);
    outputProcessor_.setParameters({
        outLimActive,
        readFloatParam(pInGain_, 0.0f),
        readFloatParam(pOutGain_, 0.0f),
        readBoolParam(pAnalogMode_, true),
        outLimActive,
        readFloatParam(pOutLimThresh_, -0.5f),
        readFloatParam(pOutLimCeiling_, -0.1f)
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
        compGainReductionDb_.store(0.0f, std::memory_order_relaxed);
        deEssReductionDb_.store(0.0f, std::memory_order_relaxed);
        nrReductionDb_.store(0.0f, std::memory_order_relaxed);
        limiterReductionDb_.store(0.0f, std::memory_order_relaxed);
        gateGainLinear_.store(1.0f, std::memory_order_relaxed);
        gateOpen_.store(true, std::memory_order_relaxed);
        if (std::max(inL, inR) >= 0.996f) {
            outputClipping_.store(true, std::memory_order_relaxed);
        }
        return;
    }

    updateDSPParameters();

    // Input Trim stage
    outputProcessor_.processInput(channelPtrs, activeChannels, numSamples);

    // Measure post-trim input peaks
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

    // Vocal Studio One DSP Chain (zero latency, zero allocation)
    noiseGate_.process(channelPtrs, activeChannels, numSamples);
    noiseReduction_.process(channelPtrs, activeChannels, numSamples);
    equalizer_.process(channelPtrs, activeChannels, numSamples);
    compressor_.process(channelPtrs, activeChannels, numSamples);
    deEsser_.process(channelPtrs, activeChannels, numSamples);
    reverb_.process(channelPtrs, activeChannels, numSamples);
    delay_.process(channelPtrs, activeChannels, numSamples);
    stereoProcessor_.process(channelPtrs, activeChannels, numSamples);
    outputProcessor_.process(channelPtrs, activeChannels, numSamples);

    // Output peaks & real-time waveform telemetry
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
            rootXml->getStringAttribute("presetName", "Vocal Natural"),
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
