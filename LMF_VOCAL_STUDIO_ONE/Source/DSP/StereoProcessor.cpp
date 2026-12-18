#include "StereoProcessor.h"

namespace lmf::dsp {

void StereoProcessor::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    widthSmooth_.prepare(sampleRate_, 15.0f);
    panSmooth_.prepare(sampleRate_, 15.0f);
    presenceSmooth_.prepare(sampleRate_, 15.0f);

    sideHighPass_.setCoefficients(BiquadCoeffs::makeHighPass(sampleRate_, 160.0, 0.70710678));

    lastPresencePct_ = -1.0f;
    setParameters(params_);
    widthSmooth_.setCurrentAndTarget(params_.widthPct * 0.01f);
    panSmooth_.setCurrentAndTarget(params_.panPct * 0.01f);
    presenceSmooth_.setCurrentAndTarget(params_.presencePct);
    updatePresenceFilters(params_.presencePct);
    reset();
}

void StereoProcessor::reset() noexcept {
    sideHighPass_.reset();
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        presenceFilter_[ch].reset();
        airFilter_[ch].reset();
    }
}

void StereoProcessor::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.widthPct = std::clamp(params.widthPct, 0.0f, 200.0f);
    params_.panPct = std::clamp(params.panPct, -100.0f, 100.0f);
    params_.presencePct = std::clamp(params.presencePct, 0.0f, 100.0f);

    widthSmooth_.setTarget(params_.widthPct * 0.01f);
    panSmooth_.setTarget(params_.panPct * 0.01f);
    presenceSmooth_.setTarget(params_.presencePct);
}

void StereoProcessor::updatePresenceFilters(float presencePct) noexcept {
    const float norm = std::clamp(presencePct * 0.01f, 0.0f, 1.0f);
    const auto pres = BiquadCoeffs::makePeak(sampleRate_, 4200.0, 0.95, 3.5 * norm);
    const auto air = BiquadCoeffs::makeHighShelf(sampleRate_, 11000.0, 0.7071, 2.5 * norm);

    for (int ch = 0; ch < kMaxChannels; ++ch) {
        presenceFilter_[ch].setCoefficients(pres);
        airFilter_[ch].setCoefficients(air);
    }
    lastPresencePct_ = presencePct;
}

void StereoProcessor::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active) {
        widthSmooth_.setCurrentAndTarget(params_.widthPct * 0.01f);
        panSmooth_.setCurrentAndTarget(params_.panPct * 0.01f);
        presenceSmooth_.setCurrentAndTarget(params_.presencePct);
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);

    for (int i = 0; i < numSamples; ++i) {
        const float w = widthSmooth_.getNext();
        const float pan = panSmooth_.getNext(); // -1..+1
        const float p = presenceSmooth_.getNext();

        if ((i & 15) == 0 && std::abs(p - lastPresencePct_) > 0.25f) {
            updatePresenceFilters(p);
        }

        if (chCount == 1) {
            float s = sanitizeAudio(channels[0][i]);
            s = presenceFilter_[0].processSample(s);
            s = airFilter_[0].processSample(s);
            channels[0][i] = sanitizeAudio(s);
        } else {
            float l = sanitizeAudio(channels[0][i]);
            float r = sanitizeAudio(channels[1][i]);

            l = airFilter_[0].processSample(presenceFilter_[0].processSample(l));
            r = airFilter_[1].processSample(presenceFilter_[1].processSample(r));

            const float mid = 0.5f * (l + r);
            const float side = 0.5f * (l - r);

            const float sideFiltered = sideHighPass_.processSample(side);
            const float sideMix = (w > 1.0f) ? sideFiltered : side;
            const float scaledSide = sideMix * w;

            float outL = mid + scaledSide;
            float outR = mid - scaledSide;

            // Stereo balance pan (-1=left, 0=center unity, +1=right)
            if (std::abs(pan) > 0.001f) {
                const float gainL = std::clamp(1.0f - std::max(0.0f, pan), 0.0f, 1.0f);
                const float gainR = std::clamp(1.0f + std::min(0.0f, pan), 0.0f, 1.0f);
                outL *= gainL;
                outR *= gainR;
            }

            channels[0][i] = sanitizeAudio(outL);
            channels[1][i] = sanitizeAudio(outR);
        }
    }
}

} // namespace lmf::dsp
