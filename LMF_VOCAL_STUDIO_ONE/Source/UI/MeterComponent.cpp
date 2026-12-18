#include "MeterComponent.h"
#include "LookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace lmf::ui {

MeterComponent::MeterComponent(const juce::String& title, Mode mode, float minDb)
    : title_(title), mode_(mode), minDb_(minDb) {
    displayL_ = minDb_;
    displayR_ = minDb_;
    peakHoldL_ = minDb_;
    peakHoldR_ = minDb_;
}

float MeterComponent::linearToDbClamped(float lin) const noexcept {
    if (lin <= 1.0e-5f) {
        return minDb_;
    }
    return std::clamp(20.0f * std::log10(lin), minDb_, 3.0f);
}

float MeterComponent::dbToNorm(float db) const noexcept {
    return std::clamp((db - minDb_) / (0.0f - minDb_), 0.0f, 1.0f);
}

void MeterComponent::setStereoLevels(float leftLinear, float rightLinear, bool clipFlag) {
    if (mode_ != Mode::StereoLevel) {
        return;
    }

    const float targetL = linearToDbClamped(leftLinear);
    const float targetR = linearToDbClamped(rightLinear);
    const float prevL = displayL_;
    const float prevR = displayR_;
    const bool prevClip = clipping_;

    displayL_ = (targetL > displayL_) ? targetL : (displayL_ * 0.76f + targetL * 0.24f);
    displayR_ = (targetR > displayR_) ? targetR : (displayR_ * 0.76f + targetR * 0.24f);

    if (displayL_ >= peakHoldL_) {
        peakHoldL_ = displayL_;
        holdCounterL_ = 22;
    } else if (holdCounterL_ > 0) {
        --holdCounterL_;
    } else {
        peakHoldL_ = std::max(minDb_, peakHoldL_ - 0.8f);
    }

    if (displayR_ >= peakHoldR_) {
        peakHoldR_ = displayR_;
        holdCounterR_ = 22;
    } else if (holdCounterR_ > 0) {
        --holdCounterR_;
    } else {
        peakHoldR_ = std::max(minDb_, peakHoldR_ - 0.8f);
    }

    clipping_ = clipFlag;

    if (std::abs(displayL_ - prevL) > 0.15f || std::abs(displayR_ - prevR) > 0.15f || clipping_ != prevClip) {
        repaint();
    }
}

void MeterComponent::setGainReductionDb(float grDb) {
    if (mode_ != Mode::GainReduction) {
        return;
    }
    const float clamped = std::clamp(grDb, 0.0f, 24.0f);
    const float prev = displayGr_;
    displayGr_ = (clamped > displayGr_) ? clamped : (displayGr_ * 0.76f + clamped * 0.24f);
    if (std::abs(displayGr_ - prev) > 0.08f) {
        repaint();
    }
}

void MeterComponent::setGateLinear(float gainLinear) {
    if (mode_ != Mode::GateActivity) {
        return;
    }
    const float clamped = std::clamp(gainLinear, 0.0f, 1.0f);
    const float prev = displayGate_;
    displayGate_ = displayGate_ * 0.6f + clamped * 0.4f;
    if (std::abs(displayGate_ - prev) > 0.015f) {
        repaint();
    }
}

void MeterComponent::mouseDown(const juce::MouseEvent& /*event*/) {
    if (mode_ == Mode::StereoLevel && clipping_ && onClipClicked_) {
        clipping_ = false;
        onClipClicked_();
        repaint();
    }
}

void MeterComponent::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(Colors::recessedBg);
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(Colors::borderLight);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.0f);

    auto inner = bounds.reduced(4.0f, 4.0f);

    if (title_.isNotEmpty()) {
        g.setFont(StudioLookAndFeel::makeFont(8.0f, true));
        g.setColour(Colors::textSecondary);
        g.drawText(title_, inner.removeFromTop(10.0f), juce::Justification::centred, false);
        inner.removeFromTop(2.0f);
    }

    constexpr int kSegments = 16;

    if (mode_ == Mode::StereoLevel) {
        // Explicit Clipping Indicator LED at top of stereo meters (Red when clipped, click to reset)
        const auto clipRect = inner.removeFromTop(10.0f);
        g.setColour(clipping_ ? Colors::ledRed : Colors::borderStrong.withAlpha(0.35f));
        g.fillRoundedRectangle(clipRect.reduced(1.0f, 0.5f), 2.5f);
        g.setFont(StudioLookAndFeel::makeFont(7.0f, true));
        g.setColour(clipping_ ? juce::Colours::white : Colors::textMuted);
        g.drawText("CLIP", clipRect, juce::Justification::centred, false);
        inner.removeFromTop(2.5f);

        const auto scaleArea = inner.removeFromRight(17.0f);
        const float barW = std::max(4.0f, (inner.getWidth() - 3.0f) * 0.5f);
        const auto barL = inner.removeFromLeft(barW);
        inner.removeFromLeft(3.0f);
        const auto barR = inner.removeFromLeft(barW);

        g.setFont(StudioLookAndFeel::makeFont(7.2f, false));
        g.setColour(Colors::textSecondary);
        for (int idx = 0; idx < 5; ++idx) {
            const float norm = static_cast<float>(idx) / 4.0f;
            const int dbVal = static_cast<int>(std::round(minDb_ * norm));
            const float y = scaleArea.getY() + norm * (scaleArea.getHeight() - 8.0f);
            g.drawText(juce::String(dbVal), static_cast<int>(scaleArea.getX()), static_cast<int>(y),
                       static_cast<int>(scaleArea.getWidth()), 9, juce::Justification::right, false);
        }

        auto drawSegBar = [&](const juce::Rectangle<float>& bar, float db, float peakDb) {
            const float norm = dbToNorm(db);
            const float peakNorm = dbToNorm(peakDb);
            const int activeSegs = static_cast<int>(std::round(norm * kSegments));
            const int peakSeg = std::clamp(static_cast<int>(std::round(peakNorm * kSegments)) - 1, 0, kSegments - 1);
            const float segH = (bar.getHeight() - (kSegments - 1) * 1.5f) / static_cast<float>(kSegments);

            for (int s = 0; s < kSegments; ++s) {
                const float y = bar.getBottom() - static_cast<float>(s + 1) * segH - static_cast<float>(s) * 1.5f;
                const juce::Rectangle<float> segRect(bar.getX(), y, bar.getWidth(), std::max(1.5f, segH));

                const float ratio = static_cast<float>(s) / static_cast<float>(kSegments - 1);
                juce::Colour segCol = Colors::ledGreen;
                if (ratio > 0.85f) {
                    segCol = Colors::ledRed;
                } else if (ratio > 0.62f) {
                    segCol = Colors::ledAmber;
                }

                const bool lit = (s < activeSegs) || (peakNorm > 0.02f && s == peakSeg);
                g.setColour(lit ? segCol : segCol.withAlpha(0.18f));
                g.fillRoundedRectangle(segRect, 1.0f);
            }
        };

        drawSegBar(barL, displayL_, peakHoldL_);
        drawSegBar(barR, displayR_, peakHoldR_);
    } else if (mode_ == Mode::GainReduction) {
        const auto scaleArea = inner.removeFromRight(17.0f);
        g.setFont(StudioLookAndFeel::makeFont(7.2f, false));
        g.setColour(Colors::textSecondary);
        for (int idx = 0; idx < 5; ++idx) {
            const int dbVal = -idx * 6;
            const float y = scaleArea.getY() + (static_cast<float>(idx) / 4.0f) * (scaleArea.getHeight() - 8.0f);
            g.drawText(juce::String(dbVal), static_cast<int>(scaleArea.getX()), static_cast<int>(y),
                       static_cast<int>(scaleArea.getWidth()), 9, juce::Justification::right, false);
        }

        const auto bar = inner.reduced(2.0f, 0.0f);
        const float norm = std::clamp(displayGr_ / 24.0f, 0.0f, 1.0f);
        const int activeSegs = static_cast<int>(std::round(norm * kSegments));
        const float segH = (bar.getHeight() - (kSegments - 1) * 1.5f) / static_cast<float>(kSegments);

        for (int s = 0; s < kSegments; ++s) {
            const float y = bar.getY() + static_cast<float>(s) * (segH + 1.5f);
            const juce::Rectangle<float> segRect(bar.getX(), y, bar.getWidth(), std::max(1.5f, segH));
            const bool lit = (s < activeSegs);
            const auto col = (s > kSegments * 0.72f) ? Colors::ledRed : Colors::ledAmber;
            g.setColour(lit ? col : col.withAlpha(0.18f));
            g.fillRoundedRectangle(segRect, 1.0f);
        }
    } else {
        const auto bar = inner.reduced(3.0f, 2.0f);
        const int activeSegs = static_cast<int>(std::round(displayGate_ * kSegments));
        const float segH = (bar.getHeight() - (kSegments - 1) * 1.5f) / static_cast<float>(kSegments);

        for (int s = 0; s < kSegments; ++s) {
            const float y = bar.getBottom() - static_cast<float>(s + 1) * segH - static_cast<float>(s) * 1.5f;
            const juce::Rectangle<float> segRect(bar.getX(), y, bar.getWidth(), std::max(1.5f, segH));
            const bool lit = (s < activeSegs);
            g.setColour(lit ? Colors::ledGreen : Colors::ledGreen.withAlpha(0.18f));
            g.fillRoundedRectangle(segRect, 1.0f);
        }
    }
}

} // namespace lmf::ui
