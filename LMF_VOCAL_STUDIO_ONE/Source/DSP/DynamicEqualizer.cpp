#include "DynamicEqualizer.h"

namespace lmf::dsp {

void DynamicEqualizer::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    setParameters(parameters_);
    reset();
}

void DynamicEqualizer::reset() noexcept {
    envelopeDb_ = -100.0f;
    for (auto& detector : detectors_) detector.reset();
    for (auto& filter : filters_) filter.reset();
}

void DynamicEqualizer::setParameters(const Parameters& parameters) noexcept {
    parameters_.active = parameters.active;
    parameters_.frequencyHz = std::clamp(parameters.frequencyHz, 40.0f, 18000.0f);
    parameters_.thresholdDb = std::clamp(parameters.thresholdDb, -60.0f, 0.0f);
    parameters_.ratio = std::clamp(parameters.ratio, 1.0f, 20.0f);
    parameters_.attackMs = std::clamp(parameters.attackMs, 0.1f, 200.0f);
    parameters_.releaseMs = std::clamp(parameters.releaseMs, 10.0f, 2000.0f);
    parameters_.maxCutDb = std::clamp(parameters.maxCutDb, 0.0f, 18.0f);
    parameters_.q = std::clamp(parameters.q, 0.4f, 8.0f);
    attackCoeff_ = timeMsToCoeff(sampleRate_, parameters_.attackMs);
    releaseCoeff_ = timeMsToCoeff(sampleRate_, parameters_.releaseMs);

    const BiquadCoeffs detector = BiquadCoeffs::makeBandPass(sampleRate_, parameters_.frequencyHz, parameters_.q);
    for (auto& band : detectors_) band.setCoefficients(detector);
    const BiquadCoeffs filter = BiquadCoeffs::makePeak(sampleRate_, parameters_.frequencyHz, parameters_.q, 0.0f);
    for (auto& band : filters_) band.setCoefficients(filter);
}

void DynamicEqualizer::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || channels == nullptr || numChannels <= 0 || numSamples <= 0) return;

    for (int i = 0; i < numSamples; ++i) {
        float detectorPeak = 0.0f;
        for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
            detectorPeak = std::max(detectorPeak, std::abs(detectors_[ch].processSample(channels[ch][i])));
        }
        const float levelDb = linearToDb(detectorPeak);
        const float overshoot = levelDb - parameters_.thresholdDb;
        const float targetDb = overshoot > 0.0f
            ? -std::min(parameters_.maxCutDb, overshoot * (1.0f - 1.0f / parameters_.ratio))
            : 0.0f;
        const float coeff = targetDb < envelopeDb_ ? attackCoeff_ : releaseCoeff_;
        envelopeDb_ = coeff * envelopeDb_ + (1.0f - coeff) * targetDb;

        const float gainDb = flushDenormal(std::clamp(envelopeDb_, -parameters_.maxCutDb, 0.0f));
        const BiquadCoeffs gainCoeff = BiquadCoeffs::makePeak(sampleRate_, parameters_.frequencyHz, parameters_.q, gainDb);
        for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
            filters_[ch].setCoefficients(gainCoeff);
            channels[ch][i] = sanitizeAudio(filters_[ch].processSample(channels[ch][i]));
        }
    }
}

} // namespace lmf::dsp
