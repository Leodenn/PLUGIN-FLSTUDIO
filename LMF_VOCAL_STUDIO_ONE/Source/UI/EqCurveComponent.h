#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "DSP/Equalizer.h"

namespace lmf::ui {

class EqCurveComponent : public juce::Component {
public:
    EqCurveComponent();

    void setTargetParameters(bool active, float lowDb, float midDb, float highDb, double sampleRate);
    void tickAnimation();

    void paint(juce::Graphics& g) override;

private:
    bool active_ = true;
    float targetLow_ = -2.0f;
    float targetMid_ = 0.0f;
    float targetHigh_ = 3.0f;

    float displayLow_ = -2.0f;
    float displayMid_ = 0.0f;
    float displayHigh_ = 3.0f;
    float activeBlend_ = 1.0f;
    double sampleRate_ = 48000.0;
};

} // namespace lmf::ui
