#pragma once

#include "DSPUtils.h"
#include <array>

extern "C" {
typedef struct DenoiseState DenoiseState;
typedef struct RNNModel RNNModel;
DenoiseState* rnnoise_create(RNNModel*);
void rnnoise_destroy(DenoiseState*);
int rnnoise_get_frame_size(void);
float rnnoise_process_frame(DenoiseState*, float*, const float*);
}

namespace lmf::dsp {

class RNNoiseProcessor {
public:
    ~RNNoiseProcessor() noexcept;
    struct Parameters { bool active = false; float amountPct = 50.0f; };
    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& p) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;
private:
    double sampleRate_ = 48000.0;
    Parameters parameters_;
    DenoiseState* states_[2] = { nullptr, nullptr };
    std::array<float, 480> inputFrame_{};
    std::array<float, 480> outputFrame_{};
    double phase_[2] = { 0.0, 0.0 };
};

} // namespace lmf::dsp
