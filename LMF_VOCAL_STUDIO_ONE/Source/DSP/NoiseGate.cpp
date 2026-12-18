#include "NoiseGate.h"

namespace lmf::dsp {

void NoiseGate::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    envAttackCoeff_ = timeMsToCoeff(sampleRate_, 0.5f);
    envReleaseCoeff_ = timeMsToCoeff(sampleRate_, 25.0f);
    updateKeyFilters();
    setParameters(params_);
    reset();
}

void NoiseGate::reset() noexcept {
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        keyHpf_[ch].reset();
        keyLpf_[ch].reset();
    }
    state_ = State::Closed;
    currentGain_ = params_.active ? rangeLin_ : 1.0f;
    envelope_ = 0.0f;
    holdCounterSamples_ = 0;
    gateOpen_ = !params_.active;
}

void NoiseGate::updateKeyFilters() noexcept {
    const double hpfFreq = (params_.keyFilter == KeyFilterMode::HighPass120Hz) ? 120.0
                         : (params_.keyFilter == KeyFilterMode::VocalBand)    ? 200.0
                                                                              : 80.0;
    const auto hp = BiquadCoeffs::makeHighPass(sampleRate_, hpfFreq, 0.70710678);
    const auto lp = BiquadCoeffs::makeLowPass(sampleRate_, 4200.0, 0.70710678);
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        keyHpf_[ch].setCoefficients(hp);
        keyLpf_[ch].setCoefficients(lp);
    }
    lastKeyFilter_ = params_.keyFilter;
}

void NoiseGate::setParameters(const Parameters& params) noexcept {
    params_ = params;
    params_.thresholdDb = std::clamp(params_.thresholdDb, -90.0f, 0.0f);
    params_.attackMs = std::clamp(params_.attackMs, 0.1f, 100.0f);
    params_.holdMs = std::clamp(params_.holdMs, 0.0f, 500.0f);
    params_.releaseMs = std::clamp(params_.releaseMs, 10.0f, 1000.0f);
    params_.rangeDb = std::clamp(params_.rangeDb, -100.0f, 0.0f);

    if (params_.keyFilter != lastKeyFilter_) {
        updateKeyFilters();
    }

    openThreshLin_ = dbToLinear(params_.thresholdDb);
    closeThreshLin_ = dbToLinear(params_.thresholdDb - 2.5f);
    rangeLin_ = (params_.rangeDb <= -99.5f) ? 0.0f : dbToLinear(params_.rangeDb);

    attackCoeff_ = timeMsToCoeff(sampleRate_, params_.attackMs);
    releaseCoeff_ = timeMsToCoeff(sampleRate_, params_.releaseMs);
    holdSamplesTotal_ = std::max(0, static_cast<int>(std::round(sampleRate_ * static_cast<double>(params_.holdMs) * 0.001)));
}

void NoiseGate::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active) {
        gateOpen_ = true;
        currentGain_ = 1.0f;
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);

    for (int i = 0; i < numSamples; ++i) {
        float peak = 0.0f;
        for (int ch = 0; ch < chCount; ++ch) {
            float sc = sanitizeAudio(channels[ch][i]);
            if (params_.keyFilter != KeyFilterMode::Off) {
                sc = keyHpf_[static_cast<size_t>(ch)].processSample(sc);
                if (params_.keyFilter == KeyFilterMode::VocalBand) {
                    sc = keyLpf_[static_cast<size_t>(ch)].processSample(sc);
                }
            }
            peak = std::max(peak, std::abs(sc));
        }

        const float envCoeff = (peak > envelope_) ? envAttackCoeff_ : envReleaseCoeff_;
        envelope_ = flushDenormal(envCoeff * envelope_ + (1.0f - envCoeff) * peak);

        switch (state_) {
            case State::Closed:
                if (envelope_ >= openThreshLin_) {
                    state_ = State::Opening;
                    gateOpen_ = true;
                }
                break;

            case State::Opening:
                if (envelope_ < closeThreshLin_) {
                    state_ = State::Hold;
                    holdCounterSamples_ = holdSamplesTotal_;
                } else if (currentGain_ >= 0.999f) {
                    currentGain_ = 1.0f;
                    state_ = State::Hold;
                    holdCounterSamples_ = holdSamplesTotal_;
                }
                break;

            case State::Hold:
                if (envelope_ >= openThreshLin_) {
                    holdCounterSamples_ = holdSamplesTotal_;
                    gateOpen_ = true;
                } else if (holdCounterSamples_ > 0) {
                    --holdCounterSamples_;
                } else {
                    state_ = State::Closing;
                    gateOpen_ = false;
                }
                break;

            case State::Closing:
                if (envelope_ >= openThreshLin_) {
                    state_ = State::Opening;
                    gateOpen_ = true;
                } else if (currentGain_ <= rangeLin_ + 1.0e-5f) {
                    currentGain_ = rangeLin_;
                    state_ = State::Closed;
                }
                break;
        }

        const float targetGain = (state_ == State::Opening || state_ == State::Hold) ? 1.0f : rangeLin_;
        const float coeff = (targetGain > currentGain_) ? attackCoeff_ : releaseCoeff_;
        currentGain_ = flushDenormal(coeff * currentGain_ + (1.0f - coeff) * targetGain);
        currentGain_ = std::clamp(currentGain_, rangeLin_, 1.0f);

        for (int ch = 0; ch < chCount; ++ch) {
            channels[ch][i] = sanitizeAudio(channels[ch][i]) * currentGain_;
        }
    }
}

} // namespace lmf::dsp
