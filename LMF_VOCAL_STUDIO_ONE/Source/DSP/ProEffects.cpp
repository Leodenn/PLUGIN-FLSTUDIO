#include "ProEffects.h"

namespace lmf::dsp {

void Saturation::prepare(double sampleRate, int maxBlockSize) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    for (auto& buffer : work_) buffer.assign(static_cast<size_t>(std::max(4096, maxBlockSize * 4)), 0.0f);
}
void Saturation::reset() noexcept { for (auto& b : work_) std::fill(b.begin(), b.end(), 0.0f); }
void Saturation::setParameters(const Parameters& p) noexcept {
    parameters_.active = p.active;
    parameters_.driveDb = std::clamp(p.driveDb, 0.0f, 24.0f);
    parameters_.mixPct = std::clamp(p.mixPct, 0.0f, 100.0f);
    parameters_.oversampling = p.oversampling >= 4 ? 4 : 2;
}
void Saturation::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    const int factor = parameters_.oversampling;
    const float drive = dbToLinear(parameters_.driveDb);
    const float wet = parameters_.mixPct * 0.01f;
    for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            const float dry = sanitizeAudio(channels[ch][i]);
            float y = dry;
            for (int up = 0; up < factor; ++up) {
                y = std::tanh(y * drive);
            }
            y = y / std::max(dbToLinear(parameters_.driveDb * 0.15f), 1.0f);
            channels[ch][i] = sanitizeAudio(dry * (1.0f - wet) + y * wet);
        }
    }
}

void Exciter::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    setParameters(parameters_);
}
void Exciter::reset() noexcept { for (auto& f : highPass_) f.reset(); }
void Exciter::setParameters(const Parameters& p) noexcept {
    parameters_.amountPct = std::clamp(p.amountPct, 0.0f, 100.0f);
    parameters_.frequencyHz = std::clamp(p.frequencyHz, 1000.0f, 16000.0f);
    parameters_.active = p.active;
    const BiquadCoeffs c = BiquadCoeffs::makeHighPass(sampleRate_, parameters_.frequencyHz);
    for (auto& f : highPass_) f.setCoefficients(c);
}
void Exciter::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    const float amount = parameters_.amountPct * 0.01f;
    for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            const float dry = sanitizeAudio(channels[ch][i]);
            const float high = highPass_[ch].processSample(dry);
            channels[ch][i] = sanitizeAudio(dry + amount * (std::tanh(high * 2.0f) - high * 0.25f));
        }
    }
}

void Doubler::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    for (auto& b : delay_) b.assign(static_cast<size_t>(std::max(256, static_cast<int>(sampleRate_ * 0.060))), 0.0f);
    reset();
}
void Doubler::reset() noexcept { for (auto& b : delay_) std::fill(b.begin(), b.end(), 0.0f); writeIndex_[0]=writeIndex_[1]=0; phase_[0]=phase_[1]=0.0; }
void Doubler::setParameters(const Parameters& p) noexcept {
    parameters_.active = p.active;
    parameters_.amountPct = std::clamp(p.amountPct, 0.0f, 100.0f);
    parameters_.delayMs = std::clamp(p.delayMs, 5.0f, 40.0f);
    parameters_.modulationHz = std::clamp(p.modulationHz, 0.05f, 3.0f);
    parameters_.widthPct = std::clamp(p.widthPct, 0.0f, 200.0f);
}
void Doubler::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || numChannels < 2 || channels == nullptr || numSamples <= 0) return;
    const float wet = parameters_.amountPct * 0.01f;
    const float width = parameters_.widthPct * 0.01f;
    for (int i = 0; i < numSamples; ++i) {
        for (int ch = 0; ch < 2; ++ch) {
            auto& b = delay_[ch];
            const int length = static_cast<int>(b.size());
            b[static_cast<size_t>(writeIndex_[ch])] = sanitizeAudio(channels[ch][i]);
            const double otherPhase = ch == 0 ? phase_[ch] : phase_[ch] + kPiD;
            const double mod = std::sin(otherPhase);
            const float baseDelay = parameters_.delayMs * 0.001f * static_cast<float>(sampleRate_);
            const float variable = baseDelay + static_cast<float>(mod * sampleRate_ * 0.002);
            int read = writeIndex_[ch] - static_cast<int>(variable);
            if (read < 0) read += length;
            read %= length;
            const float copy = b[static_cast<size_t>(read)];
            channels[ch][i] = sanitizeAudio(channels[ch][i] * (1.0f - wet) + copy * wet * width);
            if (++writeIndex_[ch] >= length) writeIndex_[ch] = 0;
            phase_[ch] += kTwoPiD * parameters_.modulationHz / sampleRate_;
            if (phase_[ch] > kTwoPiD) phase_[ch] -= kTwoPiD;
        }
    }
}

void MicrophoneModel::prepare(double sampleRate, int /*maxBlockSize*/) noexcept {
    sampleRate_ = std::max(8000.0, sampleRate);
    setParameters(parameters_);
    reset();
}
void MicrophoneModel::reset() noexcept { for (auto& ch : filters_) for (auto& f : ch) f.reset(); }
void MicrophoneModel::setParameters(const Parameters& p) noexcept {
    parameters_.profile = p.profile;
    parameters_.amountPct = std::clamp(p.amountPct, 0.0f, 100.0f);
    parameters_.active = p.active;
    for (int ch = 0; ch < 2; ++ch) {
        if (parameters_.profile == Profile::LargeDiaphragm) {
            filters_[ch][0].setCoefficients(BiquadCoeffs::makePeak(sampleRate_, 180.0, 0.7, 1.5));
            filters_[ch][1].setCoefficients(BiquadCoeffs::makePeak(sampleRate_, 3200.0, 1.0, 1.2));
            filters_[ch][2].setCoefficients(BiquadCoeffs::makeHighShelf(sampleRate_, 9000.0, 0.707, 1.0));
        } else if (parameters_.profile == Profile::Broadcast) {
            filters_[ch][0].setCoefficients(BiquadCoeffs::makeHighPass(sampleRate_, 100.0, 0.707));
            filters_[ch][1].setCoefficients(BiquadCoeffs::makePeak(sampleRate_, 220.0, 1.0, 2.0));
            filters_[ch][2].setCoefficients(BiquadCoeffs::makePeak(sampleRate_, 2800.0, 1.2, -1.5));
        } else if (parameters_.profile == Profile::Ribbon) {
            filters_[ch][0].setCoefficients(BiquadCoeffs::makeHighPass(sampleRate_, 70.0, 0.707));
            filters_[ch][1].setCoefficients(BiquadCoeffs::makePeak(sampleRate_, 900.0, 1.0, -1.0));
            filters_[ch][2].setCoefficients(BiquadCoeffs::makeHighShelf(sampleRate_, 6000.0, 0.707, -2.0));
        } else if (parameters_.profile == Profile::Dynamic) {
            filters_[ch][0].setCoefficients(BiquadCoeffs::makeHighPass(sampleRate_, 50.0, 0.707));
            filters_[ch][1].setCoefficients(BiquadCoeffs::makePeak(sampleRate_, 1200.0, 1.0, 1.8));
            filters_[ch][2].setCoefficients(BiquadCoeffs::makeHighShelf(sampleRate_, 5000.0, 0.707, -1.0));
        } else {
            filters_[ch][0].setCoefficients(BiquadCoeffs::makeIdentity());
            filters_[ch][1].setCoefficients(BiquadCoeffs::makeIdentity());
            filters_[ch][2].setCoefficients(BiquadCoeffs::makeIdentity());
        }
    }
}
void MicrophoneModel::process(float* const* channels, int numChannels, int numSamples) noexcept {
    if (!parameters_.active || channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    const float wet = parameters_.amountPct * 0.01f;
    for (int ch = 0; ch < std::min(numChannels, 2); ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            const float dry = sanitizeAudio(channels[ch][i]);
            float modeled = dry;
            for (auto& f : filters_[ch]) modeled = sanitizeAudio(f.processSample(modeled));
            channels[ch][i] = sanitizeAudio(dry * (1.0f - wet) + modeled * wet);
        }
    }
}

} // namespace lmf::dsp
