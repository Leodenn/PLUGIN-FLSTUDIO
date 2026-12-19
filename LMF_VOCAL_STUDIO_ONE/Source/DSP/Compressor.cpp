#include "Compressor.h"

namespace lmf::dsp {

void Compressor::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    makeupSmooth_.prepare(sampleRate_, 12.0f);
    lookaheadSamples_ = static_cast<int>(std::round(sampleRate_ * params_.lookaheadMs * 0.001f));
    lookaheadSamples_ = std::clamp(lookaheadSamples_, 0, static_cast<int>(std::round(sampleRate_ * 0.020f)));
    for (auto& buffer : lookaheadBuffers_) {
        buffer.assign(static_cast<size_t>(lookaheadSamples_ + 1), 0.0f);
    }
    lookaheadWriteIndices_[0] = 0;
    lookaheadWriteIndices_[1] = 0;
    setParameters(params_);
    makeupSmooth_.setCurrentAndTarget(dbToLinear(params_.makeupGainDb));
    reset();
}

void Compressor::reset() noexcept {
    envelopeDb_ = -96.0f;
    currentGrDb_ = 0.0f;
    makeupSmooth_.setCurrentAndTarget(dbToLinear(params_.makeupGainDb));
    for (auto& buffer : lookaheadBuffers_) {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
    }
    lookaheadWriteIndices_[0] = 0;
    lookaheadWriteIndices_[1] = 0;
}

void Compressor::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.thresholdDb = std::clamp(params.thresholdDb, -60.0f, 0.0f);
    params_.ratio = std::clamp(params.ratio, 1.0f, 20.0f);
    params_.attackMs = std::clamp(params.attackMs, 0.5f, 100.0f);
    params_.releaseMs = std::clamp(params.releaseMs, 10.0f, 1000.0f);
    params_.kneePct = std::clamp(params.kneePct, 0.0f, 100.0f);
    params_.makeupGainDb = std::clamp(params.makeupGainDb, -12.0f, 24.0f);
    params_.lookaheadMs = std::clamp(params.lookaheadMs, 0.0f, 20.0f);
    const int requested = static_cast<int>(std::round(sampleRate_ * params_.lookaheadMs * 0.001f));
    if (requested != lookaheadSamples_) {
        lookaheadSamples_ = std::clamp(requested, 0, static_cast<int>(std::round(sampleRate_ * 0.020f)));
        for (auto& buffer : lookaheadBuffers_) {
            buffer.assign(static_cast<size_t>(lookaheadSamples_ + 1), 0.0f);
        }
        lookaheadWriteIndices_[0] = 0;
        lookaheadWriteIndices_[1] = 0;
    }

    attackCoeff_ = timeMsToCoeff(sampleRate_, params_.attackMs);
    releaseCoeff_ = timeMsToCoeff(sampleRate_, params_.releaseMs);
    makeupSmooth_.setTarget(dbToLinear(params_.makeupGainDb));
}

float Compressor::computeGainReductionDb(float inputDb) const noexcept {
    // 0% -> 0.5 dB (Hard), 100% -> 10.0 dB (Soft)
    const float kneeWidthDb = 0.5f + (params_.kneePct * 0.01f) * 9.5f;
    const float halfKnee = kneeWidthDb * 0.5f;

    const float slope = 1.0f - (1.0f / std::max(1.0f, params_.ratio));
    const float overshoot = inputDb - params_.thresholdDb;

    if (overshoot <= -halfKnee) {
        return 0.0f;
    }
    if (overshoot >= halfKnee) {
        return overshoot * slope;
    }
    const float x = overshoot + halfKnee;
    return slope * (x * x) / (2.0f * kneeWidthDb);
}

void Compressor::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (!params_.active) {
        currentGrDb_ = 0.0f;
        envelopeDb_ = -96.0f;
        makeupSmooth_.setCurrentAndTarget(dbToLinear(params_.makeupGainDb));
        return;
    }

    float maxGrInBlock = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
        float peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch) {
            peak = std::max(peak, std::abs(sanitizeAudio(channels[ch][i])));
        }

        const float inputDb = linearToDb(peak);
        const float targetGrDb = computeGainReductionDb(inputDb);

        const float coeff = (targetGrDb > envelopeDb_) ? attackCoeff_ : releaseCoeff_;
        envelopeDb_ = flushDenormal(coeff * envelopeDb_ + (1.0f - coeff) * targetGrDb);
        const float grDb = std::max(0.0f, envelopeDb_);

        const float compGain = dbToLinear(-grDb);
        const float makeupGain = makeupSmooth_.getNext();
        const float totalGain = compGain * makeupGain;

        for (int ch = 0; ch < numChannels; ++ch) {
            const int length = static_cast<int>(lookaheadBuffers_[ch].size());
            if (length <= 1) {
                channels[ch][i] = sanitizeAudio(channels[ch][i]) * totalGain;
                continue;
            }
            auto& ring = lookaheadBuffers_[ch];
            ring[static_cast<size_t>(lookaheadWriteIndices_[ch])] = sanitizeAudio(channels[ch][i]);
            int readIndex = lookaheadWriteIndices_[ch] - lookaheadSamples_;
            if (readIndex < 0) readIndex += length;
            if (++lookaheadWriteIndices_[ch] >= length) lookaheadWriteIndices_[ch] = 0;
            channels[ch][i] = sanitizeAudio(ring[static_cast<size_t>(readIndex)]) * totalGain;
        }

        maxGrInBlock = std::max(maxGrInBlock, grDb);
    }

    currentGrDb_ = maxGrInBlock;
}

} // namespace lmf::dsp
