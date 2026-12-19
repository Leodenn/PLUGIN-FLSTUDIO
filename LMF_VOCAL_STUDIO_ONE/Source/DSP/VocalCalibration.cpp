#include "VocalCalibration.h"
#include "DSPUtils.h"

namespace lmf::dsp {

void VocalCalibration::reset() noexcept {
    result_ = {};
    sumSquares_ = 0.0;
    sumHighSquares_ = 0.0;
    peak_ = 0.0;
    sampleCount_ = 0;
}

void VocalCalibration::analyze(const float* const* channels, int numChannels, int numSamples, double sampleRate) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    double prev = 0.0;
    for (int i = 0; i < numSamples; ++i) {
        double mono = 0.0;
        for (int ch = 0; ch < numChannels; ++ch) mono += static_cast<double>(sanitizeAudio(channels[ch][i]));
        mono /= std::max(1, numChannels);
        const double x = sanitizeDouble(mono);
        sumSquares_ += x * x;
        peak_ = std::max(peak_, std::abs(x));
        const double high = x - prev;
        sumHighSquares_ += high * high;
        prev = x;
        ++sampleCount_;
    }

    if (sampleCount_ <= 0) return;
    const double rms = std::sqrt(sumSquares_ / static_cast<double>(sampleCount_));
    const double highRms = std::sqrt(sumHighSquares_ / static_cast<double>(sampleCount_));
    result_.rmsDb = linearToDb(static_cast<float>(rms));
    result_.peakDb = linearToDb(static_cast<float>(peak_));
    result_.highFrequencyRatio = static_cast<float>(highRms / std::max(rms, 1.0e-8));
    result_.noiseFloorDb = std::min(result_.rmsDb - 18.0f, -50.0f);
    result_.recommendedGateDb = std::clamp(result_.noiseFloorDb + 6.0f, -70.0f, -30.0f);
    result_.recommendedCompThresholdDb = std::clamp(result_.rmsDb - 6.0f, -36.0f, -12.0f);
    result_.recommendedDeEssDb = result_.highFrequencyRatio > 0.18f ? -24.0f : -32.0f;
    const float peakRoom = std::clamp(-1.0f - result_.peakDb, -24.0f, 12.0f);
    result_.recommendedInputGainDb = std::clamp(peakRoom, -12.0f, 12.0f);
}

} // namespace lmf::dsp
