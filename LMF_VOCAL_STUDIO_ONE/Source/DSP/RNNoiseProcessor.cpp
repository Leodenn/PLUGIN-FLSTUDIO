#include "RNNoiseProcessor.h"
#include <cstdlib>

namespace lmf::dsp {

RNNoiseProcessor::~RNNoiseProcessor() noexcept {
    for (auto*& state : states_) {
        if (state != nullptr) {
            rnnoise_destroy(state);
            state = nullptr;
        }
    }
}

void RNNoiseProcessor::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    reset();
}
void RNNoiseProcessor::reset() noexcept {
    if (states_[0] == nullptr) states_[0] = rnnoise_create(nullptr);
    if (states_[1] == nullptr) states_[1] = rnnoise_create(nullptr);
    inputFrame_.fill(0.0f);
    outputFrame_.fill(0.0f);
    phase_[0] = phase_[1] = 0.0;
}
void RNNoiseProcessor::setParameters(const Parameters& p) noexcept {
    parameters_.active = p.active;
    parameters_.amountPct = std::clamp(p.amountPct, 0.0f, 100.0f);
}
void RNNoiseProcessor::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    const int frameSize = rnnoise_get_frame_size();
    if (frameSize <= 0 || frameSize > static_cast<int>(inputFrame_.size())) return;

    const float wet = parameters_.amountPct * 0.01f;
    for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
        int outIndex = 0;
        while (outIndex < numSamples) {
            phase_[ch] = static_cast<double>(outIndex) * 48000.0 / sampleRate_;
            for (int n = 0; n < frameSize; ++n) {
                const double sourcePos = phase_[ch];
                int index = static_cast<int>(sourcePos);
                const double frac = sourcePos - static_cast<double>(index);
                if (index >= numSamples) index = numSamples - 1;
                const int next = std::min(index + 1, numSamples - 1);
                const float a = sanitizeAudio(channels[ch][index]);
                const float b = sanitizeAudio(channels[ch][next]);
                inputFrame_[static_cast<size_t>(n)] = a + static_cast<float>(frac) * (b - a);
                phase_[ch] += 48000.0 / sampleRate_;
            }
            rnnoise_process_frame(states_[ch], outputFrame_.data(), inputFrame_.data());
            for (int n = 0; n < frameSize && outIndex < numSamples; ++n) {
                const float dry = sanitizeAudio(channels[ch][outIndex]);
                channels[ch][outIndex] = sanitizeAudio(dry * (1.0f - wet) + sanitizeAudio(outputFrame_[static_cast<size_t>(n)]) * wet);
                ++outIndex;
            }
        }
    }
}

} // namespace lmf::dsp
