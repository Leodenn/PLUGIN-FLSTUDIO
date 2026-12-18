#include "OutputProcessor.h"

namespace lmf::dsp {

void OutputProcessor::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    inputGainSmooth_.prepare(sampleRate_, 12.0f);
    outputGainSmooth_.prepare(sampleRate_, 12.0f);

    envAttackCoeff_ = timeMsToCoeff(sampleRate_, 0.04f);
    envReleaseCoeff_ = timeMsToCoeff(sampleRate_, 65.0f);

    setParameters(params_);
    inputGainSmooth_.setCurrentAndTarget(dbToLinear(params_.inputGainDb));
    outputGainSmooth_.setCurrentAndTarget(dbToLinear(params_.outputGainDb));
    reset();
}

void OutputProcessor::reset() noexcept {
    limiterEnv_ = threshLin_;
    currentLimiterGrDb_ = 0.0f;
    lastPeakLinear_ = 0.0f;
    clipping_ = false;
    inputGainSmooth_.setCurrentAndTarget(dbToLinear(params_.inputGainDb));
    outputGainSmooth_.setCurrentAndTarget(dbToLinear(params_.outputGainDb));
}

void OutputProcessor::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.inputGainDb = std::clamp(params.inputGainDb, -24.0f, 12.0f);
    params_.outputGainDb = std::clamp(params.outputGainDb, -24.0f, 12.0f);
    params_.analogMode = params.analogMode;
    params_.limiterEnabled = params.limiterEnabled;
    params_.limiterThresholdDb = std::clamp(params.limiterThresholdDb, -12.0f, 0.0f);
    params_.limiterCeilingDb = std::clamp(params.limiterCeilingDb, -6.0f, -0.1f);

    threshLin_ = dbToLinear(params_.limiterThresholdDb);
    ceilingLin_ = dbToLinear(params_.limiterCeilingDb);

    inputGainSmooth_.setTarget(dbToLinear(params_.inputGainDb));
    outputGainSmooth_.setTarget(dbToLinear(params_.outputGainDb));
}

void OutputProcessor::processInput(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }
    for (int i = 0; i < numSamples; ++i) {
        const float g = inputGainSmooth_.getNext();
        for (int ch = 0; ch < numChannels; ++ch) {
            channels[ch][i] = sanitizeAudio(channels[ch][i]) * g;
        }
    }
}

void OutputProcessor::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    float maxGrDb = 0.0f;
    float maxOutPeak = 0.0f;

    // Drive factor so lowering Threshold pushes into limiting & ceiling caps peak
    const float driveGain = (params_.active && params_.limiterEnabled)
                          ? (ceilingLin_ / std::max(0.1f, threshLin_))
                          : 1.0f;

    for (int i = 0; i < numSamples; ++i) {
        const float outGain = outputGainSmooth_.getNext();

        float samplePeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch) {
            float s = sanitizeAudio(channels[ch][i]) * outGain;

            // Gentle analog transformer/tube warmth when Analog Mode is active
            if (params_.analogMode) {
                const float driven = s * 1.12f;
                const float warm = std::tanh(driven) / 1.12f;
                s = 0.72f * s + 0.28f * warm;
            }

            if (params_.active && params_.limiterEnabled) {
                s *= driveGain;
            }

            channels[ch][i] = s;
            samplePeak = std::max(samplePeak, std::abs(s));
        }

        if (params_.active && params_.limiterEnabled) {
            const float targetEnv = std::max(ceilingLin_, samplePeak);
            const float coeff = (targetEnv > limiterEnv_) ? envAttackCoeff_ : envReleaseCoeff_;
            limiterEnv_ = flushDenormal(coeff * limiterEnv_ + (1.0f - coeff) * targetEnv);
            limiterEnv_ = std::max(ceilingLin_, limiterEnv_);

            const float limGain = ceilingLin_ / limiterEnv_;
            const float grDb = std::max(0.0f, -linearToDb(limGain));
            maxGrDb = std::max(maxGrDb, grDb);

            for (int ch = 0; ch < numChannels; ++ch) {
                float s = channels[ch][i] * limGain;
                if (std::abs(s) > ceilingLin_) {
                    const float sign = (s >= 0.0f) ? 1.0f : -1.0f;
                    const float excess = std::abs(s) - ceilingLin_;
                    const float headroom = std::max(0.002f, 0.996f - ceilingLin_);
                    s = sign * (ceilingLin_ + headroom * std::tanh(excess / headroom));
                }
                channels[ch][i] = sanitizeAudio(s);
                maxOutPeak = std::max(maxOutPeak, std::abs(channels[ch][i]));
            }
        } else {
            maxOutPeak = std::max(maxOutPeak, samplePeak);
        }
    }

    currentLimiterGrDb_ = maxGrDb;
    lastPeakLinear_ = maxOutPeak;
    clipping_ = (maxOutPeak >= 0.996f);
}

} // namespace lmf::dsp
