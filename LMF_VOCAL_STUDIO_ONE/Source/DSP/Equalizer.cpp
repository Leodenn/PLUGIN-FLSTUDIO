#include "Equalizer.h"

namespace lmf::dsp {

void Equalizer::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    lowSmooth_.prepare(sampleRate_, 12.0f);
    midSmooth_.prepare(sampleRate_, 12.0f);
    highSmooth_.prepare(sampleRate_, 12.0f);

    lowSmooth_.setCurrentAndTarget(params_.lowDb);
    midSmooth_.setCurrentAndTarget(params_.midDb);
    highSmooth_.setCurrentAndTarget(params_.highDb);

    updateFilterCoefficients(params_.lowDb, params_.midDb, params_.highDb);
    reset();
}

void Equalizer::reset() noexcept {
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        lowFilters_[ch].reset();
        midFilters_[ch].reset();
        highFilters_[ch].reset();
    }
}

void Equalizer::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.lowDb = std::clamp(params.lowDb, -12.0f, 12.0f);
    params_.midDb = std::clamp(params.midDb, -12.0f, 12.0f);
    params_.highDb = std::clamp(params.highDb, -12.0f, 12.0f);

    lowSmooth_.setTarget(params_.lowDb);
    midSmooth_.setTarget(params_.midDb);
    highSmooth_.setTarget(params_.highDb);
}

void Equalizer::updateFilterCoefficients(float lowDb, float midDb, float highDb) noexcept {
    const auto cLow = BiquadCoeffs::makeLowShelf(sampleRate_, kLowFreqHz, kLowQ, lowDb);
    const auto cMid = BiquadCoeffs::makePeak(sampleRate_, kMidFreqHz, kMidQ, midDb);
    const auto cHigh = BiquadCoeffs::makeHighShelf(sampleRate_, kHighFreqHz, kHighQ, highDb);

    for (int ch = 0; ch < kMaxChannels; ++ch) {
        lowFilters_[ch].setCoefficients(cLow);
        midFilters_[ch].setCoefficients(cMid);
        highFilters_[ch].setCoefficients(cHigh);
    }
}

void Equalizer::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active) {
        lowSmooth_.setCurrentAndTarget(params_.lowDb);
        midSmooth_.setCurrentAndTarget(params_.midDb);
        highSmooth_.setCurrentAndTarget(params_.highDb);
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);
    const bool anySmoothing = lowSmooth_.isSmoothing() || midSmooth_.isSmoothing() || highSmooth_.isSmoothing();

    if (!anySmoothing) {
        for (int ch = 0; ch < chCount; ++ch) {
            float* data = channels[ch];
            for (int i = 0; i < numSamples; ++i) {
                float s = lowFilters_[ch].processSample(data[i]);
                s = midFilters_[ch].processSample(s);
                s = highFilters_[ch].processSample(s);
                data[i] = sanitizeAudio(s);
            }
        }
        return;
    }

    // Update coefficients smoothly in sub-blocks of 16 samples to keep CPU low and avoid zipper noise
    int offset = 0;
    while (offset < numSamples) {
        const int chunk = std::min(16, numSamples - offset);
        float lDb = lowSmooth_.getCurrent();
        float mDb = midSmooth_.getCurrent();
        float hDb = highSmooth_.getCurrent();
        for (int k = 0; k < chunk; ++k) {
            lDb = lowSmooth_.getNext();
            mDb = midSmooth_.getNext();
            hDb = highSmooth_.getNext();
        }
        updateFilterCoefficients(lDb, mDb, hDb);

        for (int ch = 0; ch < chCount; ++ch) {
            float* data = channels[ch];
            for (int i = offset; i < offset + chunk; ++i) {
                float s = lowFilters_[ch].processSample(data[i]);
                s = midFilters_[ch].processSample(s);
                s = highFilters_[ch].processSample(s);
                data[i] = sanitizeAudio(s);
            }
        }
        offset += chunk;
    }
}

float Equalizer::computeResponseDb(double freqHz, double sampleRate, const Parameters& params) noexcept {
    if (!params.active) {
        return 0.0f;
    }
    const double sr = std::max(8000.0, sampleRate);
    const auto cLow = BiquadCoeffs::makeLowShelf(sr, kLowFreqHz, kLowQ, std::clamp(params.lowDb, -12.0f, 12.0f));
    const auto cMid = BiquadCoeffs::makePeak(sr, kMidFreqHz, kMidQ, std::clamp(params.midDb, -12.0f, 12.0f));
    const auto cHigh = BiquadCoeffs::makeHighShelf(sr, kHighFreqHz, kHighQ, std::clamp(params.highDb, -12.0f, 12.0f));

    const double magSq = cLow.getMagnitudeSquared(freqHz, sr)
                       * cMid.getMagnitudeSquared(freqHz, sr)
                       * cHigh.getMagnitudeSquared(freqHz, sr);
    return static_cast<float>(10.0 * std::log10(std::max(magSq, 1.0e-12)));
}

} // namespace lmf::dsp
