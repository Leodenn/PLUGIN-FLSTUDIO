#include "Delay.h"

namespace lmf::dsp {

void Delay::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    bufferSize_ = static_cast<int>(std::ceil(sampleRate_ * (static_cast<double>(kMaxDelayMs) * 0.001))) + 8;

    for (auto& buf : buffers_) {
        buf.assign(static_cast<size_t>(bufferSize_), 0.0f);
    }

    delaySamplesSmooth_.prepare(sampleRate_, 35.0f);
    feedbackSmooth_.prepare(sampleRate_, 15.0f);
    mixSmooth_.prepare(sampleRate_, 15.0f);

    lastLowCutHz_ = -1.0f;
    lastHighCutHz_ = -1.0f;
    setParameters(params_);

    delaySamplesSmooth_.setCurrentAndTarget(static_cast<float>(sampleRate_ * params_.timeMs * 0.001));
    feedbackSmooth_.setCurrentAndTarget(params_.feedbackPct * 0.01f);
    mixSmooth_.setCurrentAndTarget(params_.mixPct * 0.01f);
    reset();
}

void Delay::reset() noexcept {
    for (auto& buf : buffers_) {
        std::fill(buf.begin(), buf.end(), 0.0f);
    }
    writePos_ = 0;
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        hpFilters_[ch].reset();
        lpFilters_[ch].reset();
    }
}

void Delay::updateFeedbackFilters() noexcept {
    const auto hp = BiquadCoeffs::makeHighPass(sampleRate_, params_.lowCutHz, 0.70710678);
    const auto lp = BiquadCoeffs::makeLowPass(sampleRate_, params_.highCutHz, 0.70710678);
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        hpFilters_[ch].setCoefficients(hp);
        lpFilters_[ch].setCoefficients(lp);
    }
    lastLowCutHz_ = params_.lowCutHz;
    lastHighCutHz_ = params_.highCutHz;
}

void Delay::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.mixPct = std::clamp(params.mixPct, 0.0f, 100.0f);
    params_.timeMs = std::clamp(params.timeMs, 10.0f, 1000.0f);
    params_.feedbackPct = std::clamp(params.feedbackPct, 0.0f, 85.0f);
    params_.lowCutHz = std::clamp(params.lowCutHz, 20.0f, 2000.0f);
    params_.highCutHz = std::clamp(params.highCutHz, 1000.0f, 20000.0f);
    params_.type = params.type;

    if (std::abs(params_.lowCutHz - lastLowCutHz_) > 0.5f || std::abs(params_.highCutHz - lastHighCutHz_) > 1.0f) {
        updateFeedbackFilters();
    }

    const float targetSamples = static_cast<float>(sampleRate_ * static_cast<double>(params_.timeMs) * 0.001);
    delaySamplesSmooth_.setTarget(std::clamp(targetSamples, 1.0f, static_cast<float>(std::max(2, bufferSize_ - 3))));
    feedbackSmooth_.setTarget(params_.feedbackPct * 0.01f);
    mixSmooth_.setTarget(params_.mixPct * 0.01f);
}

void Delay::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0 || bufferSize_ <= 4) {
        return;
    }

    if (!params_.active) {
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);

    for (int i = 0; i < numSamples; ++i) {
        const float delaySamples = delaySamplesSmooth_.getNext();
        const float fb = feedbackSmooth_.getNext();
        const float mix = mixSmooth_.getNext();

        const int intDelay = static_cast<int>(delaySamples);
        const float frac = delaySamples - static_cast<float>(intDelay);

        int idx0 = writePos_ - intDelay;
        if (idx0 < 0) idx0 += bufferSize_;
        int idx1 = idx0 - 1;
        if (idx1 < 0) idx1 += bufferSize_;

        if (chCount == 1) {
            auto& buf = buffers_[0];
            const float dry = sanitizeAudio(channels[0][i]);
            const float delayed = buf[static_cast<size_t>(idx0)]
                                + frac * (buf[static_cast<size_t>(idx1)] - buf[static_cast<size_t>(idx0)]);
            const float shaped = lpFilters_[0].processSample(hpFilters_[0].processSample(delayed));
            buf[static_cast<size_t>(writePos_)] = sanitizeAudio(dry + shaped * fb);
            channels[0][i] = sanitizeAudio(dry * (1.0f - mix) + delayed * mix);
        } else {
            const float dryL = sanitizeAudio(channels[0][i]);
            const float dryR = sanitizeAudio(channels[1][i]);

            const float delL = buffers_[0][static_cast<size_t>(idx0)]
                             + frac * (buffers_[0][static_cast<size_t>(idx1)] - buffers_[0][static_cast<size_t>(idx0)]);
            const float delR = buffers_[1][static_cast<size_t>(idx0)]
                             + frac * (buffers_[1][static_cast<size_t>(idx1)] - buffers_[1][static_cast<size_t>(idx0)]);

            const float filtL = lpFilters_[0].processSample(hpFilters_[0].processSample(delL));
            const float filtR = lpFilters_[1].processSample(hpFilters_[1].processSample(delR));

            if (params_.type == Type::Mono) {
                const float monoIn = 0.5f * (dryL + dryR);
                const float monoShaped = 0.5f * (filtL + filtR);
                const float writeVal = sanitizeAudio(monoIn + monoShaped * fb);
                buffers_[0][static_cast<size_t>(writePos_)] = writeVal;
                buffers_[1][static_cast<size_t>(writePos_)] = writeVal;
            } else if (params_.type == Type::PingPong) {
                const float monoFeed = 0.5f * (dryL + dryR);
                // Cross-coupled ping-pong feedback
                buffers_[0][static_cast<size_t>(writePos_)] = sanitizeAudio(monoFeed + filtR * fb);
                buffers_[1][static_cast<size_t>(writePos_)] = sanitizeAudio(filtL * fb);
            } else {
                // True stereo delay
                buffers_[0][static_cast<size_t>(writePos_)] = sanitizeAudio(dryL + filtL * fb);
                buffers_[1][static_cast<size_t>(writePos_)] = sanitizeAudio(dryR + filtR * fb);
            }

            channels[0][i] = sanitizeAudio(dryL * (1.0f - mix) + delL * mix);
            channels[1][i] = sanitizeAudio(dryR * (1.0f - mix) + delR * mix);
        }

        if (++writePos_ >= bufferSize_) {
            writePos_ = 0;
        }
    }
}

} // namespace lmf::dsp
