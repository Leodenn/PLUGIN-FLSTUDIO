#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "PluginProcessor.h"

namespace lmf::ui {

class WaveformComponent : public juce::Component {
public:
    WaveformComponent();

    void updateWaveform(const std::array<float, lmf::kWaveformBarCount>& bars, bool bypassed);
    void paint(juce::Graphics& g) override;

private:
    std::array<float, lmf::kWaveformBarCount> displayBars_{};
    bool bypassed_ = false;
};

} // namespace lmf::ui
