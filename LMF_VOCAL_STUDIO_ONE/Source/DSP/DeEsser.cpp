#include "DeEsser.h"

namespace lmf::dsp {

void DeEsser::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    lastFreqHz_ = -1.0f;
    setParameters(params_);
    reset();
}

void DeEsser::reset() noexcept {
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        sidechainBandpass_[ch].reset();
        attenuationBell_[ch].reset();
    }
    sidechainEnv_ = 0.0f;
    smoothedAttenDb_ = 0.0f;
    lastAppliedAttenDb_ = 0.0f;
    currentReductionDb_ = 0.0f;
    updateAttenuationFilter(0.0f);
}

void DeEsser::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.frequencyHz = std::clamp(params.frequencyHz, 1000.0f, 16000.0f);
    params_.thresholdDb = std::clamp(params.thresholdDb, -60.0f, 0.0f);
    params_.attackMs = std::clamp(params.attackMs, 0.1f, 100.0f);
    params_.releaseMs = std::clamp(params.releaseMs, 10.0f, 1000.0f);
    params_.amountPct = std::clamp(params.amountPct, 0.0f, 100.0f);

    envAttackCoeff_ = timeMsToCoeff(sampleRate_, params_.attackMs);
    envReleaseCoeff_ = timeMsToCoeff(sampleRate_, params_.releaseMs);

    if (std::abs(params_.frequencyHz - lastFreqHz_) > 1.0f) {
        updateSidechainFilter();
        lastFreqHz_ = params_.frequencyHz;
        updateAttenuationFilter(-smoothedAttenDb_);
    }
}

void DeEsser::updateSidechainFilter() noexcept {
    const auto bp = BiquadCoeffs::makeBandPass(sampleRate_, params_.frequencyHz, 1.8);
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        sidechainBandpass_[ch].setCoefficients(bp);
    }
}

void DeEsser::updateAttenuationFilter(float attenDb) noexcept {
    const auto bell = BiquadCoeffs::makePeak(sampleRate_, params_.frequencyHz, 1.5, attenDb);
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        attenuationBell_[ch].setCoefficients(bell);
    }
    lastAppliedAttenDb_ = attenDb;
}

void DeEsser::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active || params_.amountPct <= 0.01f) {
        smoothedAttenDb_ = 0.0f;
        currentReductionDb_ = 0.0f;
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);
    const float amountScale = params_.amountPct * 0.01f;
    const float maxCutDb = 18.0f * amountScale;

    float maxRedInBlock = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
        float scPeak = 0.0f;
        for (int ch = 0; ch < chCount; ++ch) {
            const float x = sanitizeAudio(channels[ch][i]);
            const float sc = sidechainBandpass_[ch].processSample(x);
            scPeak = std::max(scPeak, std::abs(sc));
        }

        const float envCoeff = (scPeak > sidechainEnv_) ? envAttackCoeff_ : envReleaseCoeff_;
        sidechainEnv_ = flushDenormal(envCoeff * sidechainEnv_ + (1.0f - envCoeff) * scPeak);

        const float scDb = linearToDb(sidechainEnv_);
        const float overshootDb = scDb - params_.thresholdDb;

        float targetAttenDb = 0.0f;
        if (overshootDb > 0.0f) {
            targetAttenDb = std::min(maxCutDb, overshootDb * (0.65f + 0.65f * amountScale));
        }

        const float smoothCoeff = (targetAttenDb > smoothedAttenDb_) ? envAttackCoeff_ : envReleaseCoeff_;
        smoothedAttenDb_ = flushDenormal(smoothCoeff * smoothedAttenDb_ + (1.0f - smoothCoeff) * targetAttenDb);

        if ((i & 7) == 0 && std::abs(-smoothedAttenDb_ - lastAppliedAttenDb_) > 0.04f) {
            updateAttenuationFilter(-smoothedAttenDb_);
        }

        for (int ch = 0; ch < chCount; ++ch) {
            channels[ch][i] = sanitizeAudio(attenuationBell_[ch].processSample(channels[ch][i]));
        }

        maxRedInBlock = std::max(maxRedInBlock, smoothedAttenDb_);
    }

    currentReductionDb_ = maxRedInBlock;
}

} // namespace lmf::dsp
