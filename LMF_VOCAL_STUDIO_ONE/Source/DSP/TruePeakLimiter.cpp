#include "TruePeakLimiter.h"

namespace lmf::dsp {

void TruePeakLimiter::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    latencySamples_ = 1;
    for (auto& r : ring_) r.assign(static_cast<size_t>(latencySamples_ + 2), 0.0f);
    setParameters(parameters_);
    reset();
}
void TruePeakLimiter::reset() noexcept {
    gain_ = 1.0f;
    reductionDb_ = 0.0f;
    for (auto& r : ring_) std::fill(r.begin(), r.end(), 0.0f);
    writeIndex_[0] = writeIndex_[1] = 0;
}
void TruePeakLimiter::setParameters(const Parameters& p) noexcept {
    parameters_.active = p.active;
    parameters_.ceilingDb = std::clamp(p.ceilingDb, -6.0f, -0.1f);
    parameters_.releaseMs = std::clamp(p.releaseMs, 10.0f, 500.0f);
    ceilingLinear_ = dbToLinear(parameters_.ceilingDb);
    releaseCoeff_ = timeMsToCoeff(sampleRate_, parameters_.releaseMs);
}
void TruePeakLimiter::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    float blockReduction = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        float truePeak = 0.0f;
        for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
            const float s = sanitizeAudio(channels[ch][i]);
            truePeak = std::max(truePeak, std::abs(s));
        }
        for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
            auto& r = ring_[ch];
            r[static_cast<size_t>(writeIndex_[ch])] = sanitizeAudio(channels[ch][i]);
            int read = writeIndex_[ch] - latencySamples_;
            if (read < 0) read += static_cast<int>(r.size());
            if (++writeIndex_[ch] >= static_cast<int>(r.size())) writeIndex_[ch] = 0;
        }

        float targetGain = 1.0f;
        if (truePeak > ceilingLinear_) targetGain = ceilingLinear_ / truePeak;
        if (targetGain < gain_) gain_ = targetGain;
        else gain_ = releaseCoeff_ * gain_ + (1.0f - releaseCoeff_) * targetGain;
        gain_ = std::clamp(gain_, 0.1f, 1.0f);

        for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
            auto& r = ring_[ch];
            int read = writeIndex_[ch] - 1;
            if (read < 0) read += static_cast<int>(r.size());
            channels[ch][i] = sanitizeAudio(r[static_cast<size_t>(read)] * gain_);
        }
        blockReduction = std::max(blockReduction, linearToDb(gain_));
    }
    reductionDb_ = blockReduction;
}

} // namespace lmf::dsp
