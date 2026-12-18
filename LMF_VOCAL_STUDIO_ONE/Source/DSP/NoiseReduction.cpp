#include "NoiseReduction.h"

namespace lmf::dsp {

void NoiseReduction::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    updateFilterCoefficients();

    envAttackCoeff_[0] = timeMsToCoeff(sampleRate_, 5.0f);
    envReleaseCoeff_[0] = timeMsToCoeff(sampleRate_, 75.0f);
    envAttackCoeff_[1] = timeMsToCoeff(sampleRate_, 2.5f);
    envReleaseCoeff_[1] = timeMsToCoeff(sampleRate_, 55.0f);
    envAttackCoeff_[2] = timeMsToCoeff(sampleRate_, 1.0f);
    envReleaseCoeff_[2] = timeMsToCoeff(sampleRate_, 40.0f);

    setParameters(params_);
    reset();
}

void NoiseReduction::updateFilterCoefficients() noexcept {
    const double qButterworth = 0.7071067811865475;
    const auto lp1 = BiquadCoeffs::makeLowPass(sampleRate_, 260.0, qButterworth);
    const auto hp1 = BiquadCoeffs::makeHighPass(sampleRate_, 260.0, qButterworth);
    const auto lp2 = BiquadCoeffs::makeLowPass(sampleRate_, 3400.0, qButterworth);
    const auto hp2 = BiquadCoeffs::makeHighPass(sampleRate_, 3400.0, qButterworth);

    for (auto& f : filters_) {
        f.lp1A.setCoefficients(lp1);
        f.lp1B.setCoefficients(lp1);
        f.hp1A.setCoefficients(hp1);
        f.hp1B.setCoefficients(hp1);
        f.lp2A.setCoefficients(lp2);
        f.lp2B.setCoefficients(lp2);
        f.hp2A.setCoefficients(hp2);
        f.hp2B.setCoefficients(hp2);
    }
}

void NoiseReduction::updateBallistics() noexcept {
    bandAttackCoeff_[0] = timeMsToCoeff(sampleRate_, params_.attackMs * 1.25f);
    bandAttackCoeff_[1] = timeMsToCoeff(sampleRate_, params_.attackMs);
    bandAttackCoeff_[2] = timeMsToCoeff(sampleRate_, std::max(0.5f, params_.attackMs * 0.7f));

    bandReleaseCoeff_[0] = timeMsToCoeff(sampleRate_, params_.releaseMs * 1.15f);
    bandReleaseCoeff_[1] = timeMsToCoeff(sampleRate_, params_.releaseMs);
    bandReleaseCoeff_[2] = timeMsToCoeff(sampleRate_, std::max(20.0f, params_.releaseMs * 0.75f));
}

void NoiseReduction::reset() noexcept {
    for (auto& f : filters_) {
        f.lp1A.reset();
        f.lp1B.reset();
        f.hp1A.reset();
        f.hp1B.reset();
        f.lp2A.reset();
        f.lp2B.reset();
        f.hp2A.reset();
        f.hp2B.reset();
    }
    bandEnv_.fill(0.0f);
    bandGain_.fill(1.0f);
    avgReductionDb_ = 0.0f;
}

void NoiseReduction::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.amountPct = std::clamp(params.amountPct, 0.0f, 100.0f);
    params_.thresholdDb = std::clamp(params.thresholdDb, -70.0f, 0.0f);
    params_.attackMs = std::clamp(params.attackMs, 1.0f, 50.0f);
    params_.releaseMs = std::clamp(params.releaseMs, 50.0f, 1000.0f);
    params_.mode = params.mode;
    updateBallistics();
}

void NoiseReduction::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active || params_.amountPct <= 0.01f) {
        bandGain_.fill(1.0f);
        avgReductionDb_ = 0.0f;
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);
    const float amountScale = params_.amountPct * 0.01f;

    float modeMaxRedDb = 16.0f;
    float transitionDb = 12.0f;
    if (params_.mode == Mode::Gentle) {
        modeMaxRedDb = 10.0f;
        transitionDb = 16.0f;
    } else if (params_.mode == Mode::Aggressive) {
        modeMaxRedDb = 24.0f;
        transitionDb = 8.0f;
    }

    const float maxRedDb = modeMaxRedDb * amountScale;
    const float minBandGain = dbToLinear(-maxRedDb);

    const std::array<float, kNumBands> bandThreshDb = {
        params_.thresholdDb + 2.0f,
        params_.thresholdDb,
        params_.thresholdDb + 3.0f
    };

    float gainSumBlock = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
        float lowCh[kMaxChannels]{};
        float midCh[kMaxChannels]{};
        float highCh[kMaxChannels]{};
        float bandPeak[kNumBands]{};

        for (int ch = 0; ch < chCount; ++ch) {
            const float x = sanitizeAudio(channels[ch][i]);
            auto& f = filters_[static_cast<size_t>(ch)];

            const float lowRaw = f.lp1B.processSample(f.lp1A.processSample(x));
            const float upper = f.hp1B.processSample(f.hp1A.processSample(x));
            const float midRaw = f.lp2B.processSample(f.lp2A.processSample(upper));
            const float highRaw = f.hp2B.processSample(f.hp2A.processSample(upper));

            lowCh[ch] = lowRaw;
            midCh[ch] = midRaw;
            highCh[ch] = highRaw;

            bandPeak[0] = std::max(bandPeak[0], std::abs(lowRaw));
            bandPeak[1] = std::max(bandPeak[1], std::abs(midRaw));
            bandPeak[2] = std::max(bandPeak[2], std::abs(highRaw));
        }

        for (int b = 0; b < kNumBands; ++b) {
            const float ec = (bandPeak[b] > bandEnv_[b]) ? envAttackCoeff_[b] : envReleaseCoeff_[b];
            bandEnv_[b] = flushDenormal(ec * bandEnv_[b] + (1.0f - ec) * bandPeak[b]);

            const float levelDb = linearToDb(bandEnv_[b]);
            const float thresh = bandThreshDb[b];
            float targetGain = 1.0f;

            if (levelDb < thresh) {
                const float belowDb = thresh - levelDb;
                const float ratio = std::clamp(belowDb / transitionDb, 0.0f, 1.0f);
                const float attenDb = maxRedDb * (ratio * ratio);
                targetGain = std::clamp(dbToLinear(-attenDb), minBandGain, 1.0f);
            }

            const float gc = (targetGain > bandGain_[b]) ? bandAttackCoeff_[b] : bandReleaseCoeff_[b];
            bandGain_[b] = flushDenormal(gc * bandGain_[b] + (1.0f - gc) * targetGain);
        }

        for (int ch = 0; ch < chCount; ++ch) {
            const float out = lowCh[ch] * bandGain_[0]
                            + midCh[ch] * bandGain_[1]
                            + highCh[ch] * bandGain_[2];
            channels[ch][i] = sanitizeAudio(out);
        }

        gainSumBlock += (bandGain_[0] + bandGain_[1] + bandGain_[2]) / 3.0f;
    }

    const float avgLinear = gainSumBlock / static_cast<float>(numSamples);
    avgReductionDb_ = std::max(0.0f, -linearToDb(std::max(avgLinear, kMinLinear)));
}

} // namespace lmf::dsp
