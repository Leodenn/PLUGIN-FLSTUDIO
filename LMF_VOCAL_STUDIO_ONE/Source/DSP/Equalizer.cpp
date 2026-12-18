#include "Equalizer.h"

namespace lmf::dsp {

BiquadCoeffs Equalizer::makeBandCoeffs(int bandIdx, double sampleRate, const BandParams& bp) noexcept {
    if (!bp.enabled) {
        return BiquadCoeffs::makeIdentity();
    }
    const double sr = std::max(8000.0, sampleRate);
    switch (bandIdx) {
        case HighPass:
            return BiquadCoeffs::makeHighPass(sr, std::clamp(bp.freqHz, 20.0f, 350.0f), std::clamp(bp.q, 0.4f, 2.0f));
        case LowShelf:
            return BiquadCoeffs::makeLowShelf(sr, std::clamp(bp.freqHz, 40.0f, 450.0f), std::clamp(bp.q, 0.4f, 2.5f), std::clamp(bp.gainDb, -12.0f, 12.0f));
        case LowMid:
            return BiquadCoeffs::makePeak(sr, std::clamp(bp.freqHz, 120.0f, 1200.0f), std::clamp(bp.q, 0.4f, 6.0f), std::clamp(bp.gainDb, -12.0f, 12.0f));
        case Mid:
            return BiquadCoeffs::makePeak(sr, std::clamp(bp.freqHz, 400.0f, 4500.0f), std::clamp(bp.q, 0.4f, 6.0f), std::clamp(bp.gainDb, -12.0f, 12.0f));
        case HighMid:
            return BiquadCoeffs::makePeak(sr, std::clamp(bp.freqHz, 1500.0f, 9000.0f), std::clamp(bp.q, 0.4f, 6.0f), std::clamp(bp.gainDb, -12.0f, 12.0f));
        case HighShelf:
            return BiquadCoeffs::makeHighShelf(sr, std::clamp(bp.freqHz, 4000.0f, 16000.0f), std::clamp(bp.q, 0.4f, 2.5f), std::clamp(bp.gainDb, -12.0f, 12.0f));
        default:
            return BiquadCoeffs::makeIdentity();
    }
}

void Equalizer::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    for (int b = 0; b < kNumBands; ++b) {
        gainSmooth_[static_cast<size_t>(b)].prepare(sampleRate_, 12.0f);
        gainSmooth_[static_cast<size_t>(b)].setCurrentAndTarget(params_.bands[static_cast<size_t>(b)].gainDb);
    }
    updateAllCoefficients(params_);
    reset();
}

void Equalizer::reset() noexcept {
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        for (int b = 0; b < kNumBands; ++b) {
            filters_[static_cast<size_t>(ch)][static_cast<size_t>(b)].reset();
        }
    }
}

void Equalizer::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;

    const float minFreqs[kNumBands] = { 20.0f,  40.0f,   120.0f,  400.0f,  1500.0f, 4000.0f };
    const float maxFreqs[kNumBands] = { 350.0f, 450.0f,  1200.0f, 4500.0f, 9000.0f, 16000.0f };

    for (int b = 0; b < kNumBands; ++b) {
        auto& dst = params_.bands[static_cast<size_t>(b)];
        const auto& src = params.bands[static_cast<size_t>(b)];
        dst.enabled = src.enabled;
        dst.freqHz = std::clamp(src.freqHz, minFreqs[b], maxFreqs[b]);
        dst.gainDb = std::clamp(src.gainDb, -12.0f, 12.0f);
        dst.q = std::clamp(src.q, 0.4f, 6.0f);

        gainSmooth_[static_cast<size_t>(b)].setTarget(dst.gainDb);

        const auto& prev = lastApplied_.bands[static_cast<size_t>(b)];
        if (dst.enabled != prev.enabled
            || std::abs(dst.freqHz - prev.freqHz) > 0.25f
            || std::abs(dst.q - prev.q) > 0.005f
            || std::abs(dst.gainDb - prev.gainDb) > 0.01f) {
            coeffsDirty_ = true;
        }
    }
}

void Equalizer::updateAllCoefficients(const Parameters& p) noexcept {
    for (int b = 0; b < kNumBands; ++b) {
        const auto coeffs = makeBandCoeffs(b, sampleRate_, p.bands[static_cast<size_t>(b)]);
        for (int ch = 0; ch < kMaxChannels; ++ch) {
            filters_[static_cast<size_t>(ch)][static_cast<size_t>(b)].setCoefficients(coeffs);
        }
    }
    lastApplied_ = p;
    coeffsDirty_ = false;
}

void Equalizer::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active) {
        for (int b = 0; b < kNumBands; ++b) {
            gainSmooth_[static_cast<size_t>(b)].setCurrentAndTarget(params_.bands[static_cast<size_t>(b)].gainDb);
        }
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);
    bool anySmoothing = false;
    for (int b = 0; b < kNumBands; ++b) {
        if (gainSmooth_[static_cast<size_t>(b)].isSmoothing()) {
            anySmoothing = true;
            break;
        }
    }

    if (!anySmoothing) {
        if (coeffsDirty_) {
            updateAllCoefficients(params_);
        }
        for (int ch = 0; ch < chCount; ++ch) {
            float* data = channels[ch];
            auto& chFilters = filters_[static_cast<size_t>(ch)];
            for (int i = 0; i < numSamples; ++i) {
                float s = data[i];
                for (int b = 0; b < kNumBands; ++b) {
                    if (params_.bands[static_cast<size_t>(b)].enabled) {
                        s = chFilters[static_cast<size_t>(b)].processSample(s);
                    }
                }
                data[i] = sanitizeAudio(s);
            }
        }
        return;
    }

    int offset = 0;
    while (offset < numSamples) {
        const int chunk = std::min(16, numSamples - offset);
        Parameters stepParams = params_;
        for (int b = 0; b < kNumBands; ++b) {
            float gDb = gainSmooth_[static_cast<size_t>(b)].getCurrent();
            for (int k = 0; k < chunk; ++k) {
                gDb = gainSmooth_[static_cast<size_t>(b)].getNext();
            }
            stepParams.bands[static_cast<size_t>(b)].gainDb = gDb;
        }
        updateAllCoefficients(stepParams);

        for (int ch = 0; ch < chCount; ++ch) {
            float* data = channels[ch];
            auto& chFilters = filters_[static_cast<size_t>(ch)];
            for (int i = offset; i < offset + chunk; ++i) {
                float s = data[i];
                for (int b = 0; b < kNumBands; ++b) {
                    if (stepParams.bands[static_cast<size_t>(b)].enabled) {
                        s = chFilters[static_cast<size_t>(b)].processSample(s);
                    }
                }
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
    double magSq = 1.0;
    for (int b = 0; b < kNumBands; ++b) {
        const auto& bp = params.bands[static_cast<size_t>(b)];
        if (bp.enabled) {
            const auto c = makeBandCoeffs(b, sr, bp);
            magSq *= c.getMagnitudeSquared(freqHz, sr);
        }
    }
    return static_cast<float>(10.0 * std::log10(std::max(magSq, 1.0e-12)));
}

} // namespace lmf::dsp
