#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "DSP/Equalizer.h"

namespace lmf::ui {

class EqCurveComponent : public juce::Component {
public:
    EqCurveComponent();

    void setTargetParameters(const lmf::dsp::Equalizer::Parameters& params,
                             int selectedBand,
                             double sampleRate);
    void tickAnimation();

    void paint(juce::Graphics& g) override;

private:
    lmf::dsp::Equalizer::Parameters target_;
    lmf::dsp::Equalizer::Parameters display_;
    int selectedBand_ = 3;
    float activeBlend_ = 1.0f;
    double sampleRate_ = 48000.0;
};

} // namespace lmf::ui
