#include "WaveformComponent.h"
#include "LookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace lmf::ui {

WaveformComponent::WaveformComponent() {
    displayBars_.fill(0.04f);
}

void WaveformComponent::updateWaveform(const std::array<float, lmf::kWaveformBarCount>& bars, bool bypassed) {
    bool changed = (bypassed != bypassed_);
    bypassed_ = bypassed;

    for (size_t i = 0; i < displayBars_.size(); ++i) {
        const float target = std::clamp(bars[i], 0.03f, 1.0f);
        const float next = (target > displayBars_[i])
                             ? (displayBars_[i] * 0.35f + target * 0.65f)
                             : (displayBars_[i] * 0.80f + target * 0.20f);
        if (std::abs(next - displayBars_[i]) > 0.005f) {
            changed = true;
        }
        displayBars_[i] = next;
    }

    if (changed) {
        repaint();
    }
}

void WaveformComponent::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);

    g.setColour(Colors::recessedBg);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(Colors::borderMetal);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    // Subtle warm center glow
    juce::ColourGradient centerGlow(Colors::gold.withAlpha(0.10f), bounds.getCentre(),
                                    juce::Colours::transparentBlack, bounds.getTopLeft(), true);
    g.setGradientFill(centerGlow);
    g.fillRoundedRectangle(bounds.reduced(1.0f), 5.0f);

    // Centered LMF RECORD'S crown + label at top of waveform display
    const float crownW = 24.0f;
    const float crownH = 16.0f;
    StudioLookAndFeel::drawCrownLogo(g, juce::Rectangle<float>(bounds.getCentreX() - crownW * 0.5f,
                                                              bounds.getY() + 7.0f, crownW, crownH),
                                     Colors::gold);

    g.setFont(StudioLookAndFeel::makeFont(9.5f, true));
    g.setColour(Colors::goldBright);
    g.drawText("LMF RECORD'S", static_cast<int>(bounds.getX()), static_cast<int>(bounds.getY()) + 24,
               getWidth(), 12, juce::Justification::centred, false);

    // Symmetrical vertical gold waveform bars
    const auto plot = bounds.reduced(12.0f, 8.0f).withTrimmedTop(28.0f);
    const float centerY = plot.getCentreY() + 4.0f;
    const float maxHalfH = plot.getHeight() * 0.48f;
    const int count = static_cast<int>(displayBars_.size());
    const float pitch = plot.getWidth() / static_cast<float>(count);
    const float barW = std::max(1.5f, pitch * 0.52f);

    // Center baseline
    g.setColour(Colors::gold.withAlpha(0.28f));
    g.drawHorizontalLine(static_cast<int>(centerY), plot.getX(), plot.getRight());

    const auto barCol = bypassed_ ? Colors::textMuted : Colors::goldBright;

    for (int i = 0; i < count; ++i) {
        const float amp = std::pow(displayBars_[static_cast<size_t>(i)], 0.72f);
        const float halfH = std::max(2.0f, amp * maxHalfH);
        const float bx = plot.getX() + static_cast<float>(i) * pitch + (pitch - barW) * 0.5f;

        g.setColour(barCol.withAlpha(0.22f));
        g.fillRoundedRectangle(bx - 0.5f, centerY - halfH - 1.0f, barW + 1.0f, (halfH + 1.0f) * 2.0f, 1.0f);

        g.setColour(barCol);
        g.fillRoundedRectangle(bx, centerY - halfH, barW, halfH * 2.0f, 1.0f);
    }
}

} // namespace lmf::ui
