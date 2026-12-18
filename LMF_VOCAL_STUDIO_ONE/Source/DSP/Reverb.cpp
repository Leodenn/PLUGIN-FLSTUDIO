#include "Reverb.h"

namespace lmf::dsp {

namespace {
constexpr std::array<int, 8> kCombLengths44k = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
constexpr std::array<int, 4> kAllpassLengths44k = { 556, 441, 341, 225 };
constexpr int kStereoSpread44k = 23;
constexpr float kMaxPredelayMs = 210.0f;
} // namespace

void Reverb::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    const double srScale = sampleRate_ / 44100.0;

    for (int ch = 0; ch < kMaxChannels; ++ch) {
        const int spread = (ch == 1) ? static_cast<int>(std::round(kStereoSpread44k * srScale)) : 0;
        for (int c = 0; c < kNumCombs; ++c) {
            const int baseLen = std::max(32, static_cast<int>(std::round(kCombLengths44k[static_cast<size_t>(c)] * srScale)) + spread);
            baseCombLengths_[static_cast<size_t>(ch)][static_cast<size_t>(c)] = baseLen;
            // Preallocate up to 1.4x base length for Room Size 100%
            const int maxLen = static_cast<int>(std::ceil(baseLen * 1.42)) + 4;
            combs_[static_cast<size_t>(ch)][static_cast<size_t>(c)].allocate(maxLen);
        }
        for (int a = 0; a < kNumAllpasses; ++a) {
            const int len = std::max(16, static_cast<int>(std::round(kAllpassLengths44k[static_cast<size_t>(a)] * srScale)) + spread);
            allpasses_[static_cast<size_t>(ch)][static_cast<size_t>(a)].allocate(len);
        }
    }

    predelaySize_ = static_cast<int>(std::ceil(sampleRate_ * (kMaxPredelayMs * 0.001))) + 8;
    for (auto& buf : predelayBuffers_) {
        buf.assign(static_cast<size_t>(predelaySize_), 0.0f);
    }

    const auto hp = BiquadCoeffs::makeHighPass(sampleRate_, 160.0, 0.70710678);
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        inputHighPass_[ch].setCoefficients(hp);
    }

    mixSmooth_.prepare(sampleRate_, 18.0f);
    feedbackSmooth_.prepare(sampleRate_, 25.0f);
    dampSmooth_.prepare(sampleRate_, 25.0f);
    predelaySamplesSmooth_.prepare(sampleRate_, 25.0f);
    wetGainSmooth_.prepare(sampleRate_, 20.0f);

    setParameters(params_);
    mixSmooth_.setCurrentAndTarget(mixSmooth_.getTarget());
    feedbackSmooth_.setCurrentAndTarget(feedbackSmooth_.getTarget());
    dampSmooth_.setCurrentAndTarget(dampSmooth_.getTarget());
    predelaySamplesSmooth_.setCurrentAndTarget(predelaySamplesSmooth_.getTarget());
    wetGainSmooth_.setCurrentAndTarget(wetGainSmooth_.getTarget());

    reset();
}

void Reverb::reset() noexcept {
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        for (auto& c : combs_[static_cast<size_t>(ch)]) c.reset();
        for (auto& a : allpasses_[static_cast<size_t>(ch)]) a.reset();
        std::fill(predelayBuffers_[static_cast<size_t>(ch)].begin(),
                  predelayBuffers_[static_cast<size_t>(ch)].end(), 0.0f);
        inputHighPass_[ch].reset();
    }
    predelayWritePos_ = 0;
}

void Reverb::setParameters(const Parameters& params) noexcept {
    params_.active = params.active;
    params_.roomSizePct = std::clamp(params.roomSizePct, 0.0f, 100.0f);
    params_.decaySec = std::clamp(params.decaySec, 0.1f, 10.0f);
    params_.dampingPct = std::clamp(params.dampingPct, 0.0f, 100.0f);
    params_.mixPct = std::clamp(params.mixPct, 0.0f, 100.0f);
    params_.predelayMs = std::clamp(params.predelayMs, 0.0f, 200.0f);
    params_.type = params.type;

    updateCharacterTargets();
}

void Reverb::updateCharacterTargets() noexcept {
    // Scale comb delay lengths between 0.55x (tight room) and 1.38x (large space) with zero reallocation
    const float sizeScale = 0.55f + (params_.roomSizePct * 0.01f) * 0.83f;
    for (int ch = 0; ch < kMaxChannels; ++ch) {
        for (int c = 0; c < kNumCombs; ++c) {
            const int base = baseCombLengths_[static_cast<size_t>(ch)][static_cast<size_t>(c)];
            if (base > 0) {
                combs_[static_cast<size_t>(ch)][static_cast<size_t>(c)].setActiveLength(
                    static_cast<int>(std::round(static_cast<float>(base) * sizeScale)));
            }
        }
    }

    const float normDecay = std::clamp((std::log10(params_.decaySec) - std::log10(0.1f))
                                           / (std::log10(10.0f) - std::log10(0.1f)),
                                       0.0f, 1.0f);

    float typeFeedbackBias = 0.0f;
    float typeDampBias = 0.0f;
    float typeGain = 0.036f;

    switch (params_.type) {
        case Type::Room:
            typeFeedbackBias = -0.05f;
            typeDampBias = 0.06f;
            typeGain = 0.034f;
            break;
        case Type::Hall:
            typeFeedbackBias = 0.02f;
            typeDampBias = 0.02f;
            typeGain = 0.038f;
            break;
        case Type::Plate:
            typeFeedbackBias = 0.0f;
            typeDampBias = -0.12f;
            typeGain = 0.042f;
            break;
    }

    const float targetFeedback = std::clamp(0.42f + normDecay * 0.48f + typeFeedbackBias, 0.35f, 0.92f);

    // Damping 0% -> low damping (bright), 100% -> high damping (dark/warm)
    const float dampNorm = params_.dampingPct * 0.01f;
    const float targetDamp = std::clamp(0.06f + dampNorm * 0.64f + typeDampBias, 0.04f, 0.74f);

    const float targetPredelaySamples = std::clamp(
        static_cast<float>(sampleRate_ * static_cast<double>(params_.predelayMs) * 0.001),
        0.0f,
        static_cast<float>(std::max(1, predelaySize_ - 2)));

    feedbackSmooth_.setTarget(targetFeedback);
    dampSmooth_.setTarget(targetDamp);
    predelaySamplesSmooth_.setTarget(targetPredelaySamples);
    wetGainSmooth_.setTarget(typeGain);
    mixSmooth_.setTarget(params_.mixPct * 0.01f);
}

void Reverb::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0 || predelaySize_ <= 2) {
        return;
    }

    if (!params_.active) {
        return;
    }

    const int chCount = std::min(numChannels, kMaxChannels);

    for (int i = 0; i < numSamples; ++i) {
        const float mix = mixSmooth_.getNext();
        const float fb = feedbackSmooth_.getNext();
        const float damp1 = dampSmooth_.getNext();
        const float damp2 = 1.0f - damp1;
        const int predelayInt = static_cast<int>(predelaySamplesSmooth_.getNext());
        const float wetScale = wetGainSmooth_.getNext();

        int readPos = predelayWritePos_ - predelayInt;
        if (readPos < 0) {
            readPos += predelaySize_;
        }

        if (chCount == 1) {
            const float dry = sanitizeAudio(channels[0][i]);
            const float hpIn = inputHighPass_[0].processSample(dry);
            predelayBuffers_[0][static_cast<size_t>(predelayWritePos_)] = hpIn;
            const float revIn = predelayBuffers_[0][static_cast<size_t>(readPos)];

            float sum = 0.0f;
            for (int c = 0; c < kNumCombs; ++c) {
                sum += combs_[0][static_cast<size_t>(c)].process(revIn, fb, damp1, damp2);
            }
            for (int a = 0; a < kNumAllpasses; ++a) {
                sum = allpasses_[0][static_cast<size_t>(a)].process(sum);
            }

            const float wet = sum * wetScale;
            channels[0][i] = sanitizeAudio(dry * (1.0f - mix) + wet * mix);
        } else {
            const float dryL = sanitizeAudio(channels[0][i]);
            const float dryR = sanitizeAudio(channels[1][i]);

            const float hpL = inputHighPass_[0].processSample(dryL);
            const float hpR = inputHighPass_[1].processSample(dryR);

            const float monoFeed = 0.5f * (hpL + hpR);
            predelayBuffers_[0][static_cast<size_t>(predelayWritePos_)] = 0.7f * monoFeed + 0.3f * hpL;
            predelayBuffers_[1][static_cast<size_t>(predelayWritePos_)] = 0.7f * monoFeed + 0.3f * hpR;

            const float inL = predelayBuffers_[0][static_cast<size_t>(readPos)];
            const float inR = predelayBuffers_[1][static_cast<size_t>(readPos)];

            float sumL = 0.0f;
            float sumR = 0.0f;
            for (int c = 0; c < kNumCombs; ++c) {
                sumL += combs_[0][static_cast<size_t>(c)].process(inL, fb, damp1, damp2);
                sumR += combs_[1][static_cast<size_t>(c)].process(inR, fb, damp1, damp2);
            }
            for (int a = 0; a < kNumAllpasses; ++a) {
                sumL = allpasses_[0][static_cast<size_t>(a)].process(sumL);
                sumR = allpasses_[1][static_cast<size_t>(a)].process(sumR);
            }

            const float wetL = sumL * wetScale;
            const float wetR = sumR * wetScale;

            channels[0][i] = sanitizeAudio(dryL * (1.0f - mix) + wetL * mix);
            channels[1][i] = sanitizeAudio(dryR * (1.0f - mix) + wetR * mix);
        }

        if (++predelayWritePos_ >= predelaySize_) {
            predelayWritePos_ = 0;
        }
    }
}

} // namespace lmf::dsp
