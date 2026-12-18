#include "EqCurveComponent.h"
#include "LookAndFeel.h"
#include <cmath>

namespace lmf::ui {

EqCurveComponent::EqCurveComponent() = default;

void EqCurveComponent::setTargetParameters(bool active, float lowDb, float midDb, float highDb, double sampleRate) {
    active_ = active;
    targetLow_ = lowDb;
    targetMid_ = midDb;
    targetHigh_ = highDb;
    sampleRate_ = std::max(8000.0, sampleRate);
}

void EqCurveComponent::tickAnimation() {
    const float targetBlend = active_ ? 1.0f : 0.0f;
    const bool changed = std::abs(targetLow_ - displayLow_) > 0.02f
                      || std::abs(targetMid_ - displayMid_) > 0.02f
                      || std::abs(targetHigh_ - displayHigh_) > 0.02f
                      || std::abs(targetBlend - activeBlend_) > 0.02f;

    if (!changed) {
        return;
    }

    auto stepTowards = [](float& current, float target) {
        current += (target - current) * 0.35f;
        if (std::abs(target - current) <= 0.02f) {
            current = target;
        }
    };

    stepTowards(displayLow_, targetLow_);
    stepTowards(displayMid_, targetMid_);
    stepTowards(displayHigh_, targetHigh_);
    stepTowards(activeBlend_, targetBlend);

    repaint();
}

void EqCurveComponent::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(Colors::recessedBg);
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(Colors::borderMetal);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

    const auto plot = bounds.reduced(8.0f, 14.0f).withTrimmedTop(2.0f);
    if (plot.getWidth() < 24.0f || plot.getHeight() < 20.0f) {
        return;
    }

    constexpr double minFreq = 20.0;
    constexpr double maxFreq = 20000.0;
    constexpr float minDb = -14.0f;
    constexpr float maxDb = 14.0f;

    auto freqToX = [&plot](double f) -> float {
        const double norm = std::log(f / minFreq) / std::log(maxFreq / minFreq);
        return plot.getX() + static_cast<float>(norm) * plot.getWidth();
    };

    auto dbToY = [&plot](float db) -> float {
        const float norm = (db - minDb) / (maxDb - minDb);
        return plot.getBottom() - std::clamp(norm, 0.0f, 1.0f) * plot.getHeight();
    };

    // Subtle dark grid
    g.setColour(Colors::borderMetal.withAlpha(0.45f));
    for (double f : { 100.0, 1000.0, 10000.0 }) {
        g.drawVerticalLine(static_cast<int>(freqToX(f)), plot.getY(), plot.getBottom());
    }
    for (float db : { -6.0f, 6.0f }) {
        g.drawHorizontalLine(static_cast<int>(dbToY(db)), plot.getX(), plot.getRight());
    }
    const float zeroY = dbToY(0.0f);
    g.setColour(Colors::borderHighlight.withAlpha(0.75f));
    g.drawHorizontalLine(static_cast<int>(zeroY), plot.getX(), plot.getRight());

    // Header label inside graph
    g.setFont(StudioLookAndFeel::makeFont(8.5f, false));
    g.setColour(Colors::textSecondary);
    g.drawText("EQUALIZER", static_cast<int>(bounds.getX()) + 7, static_cast<int>(bounds.getY()) + 3, 70, 11,
               juce::Justification::left, false);

    // Frequency labels at bottom
    g.setFont(StudioLookAndFeel::makeFont(8.0f, false));
    g.setColour(Colors::textSecondary);
    g.drawText("20", static_cast<int>(plot.getX()), static_cast<int>(bounds.getBottom()) - 12, 18, 10, juce::Justification::left);
    g.drawText("100", static_cast<int>(freqToX(100.0)) - 12, static_cast<int>(bounds.getBottom()) - 12, 24, 10, juce::Justification::centred);
    g.drawText("1k", static_cast<int>(freqToX(1000.0)) - 10, static_cast<int>(bounds.getBottom()) - 12, 20, 10, juce::Justification::centred);
    g.drawText("10k", static_cast<int>(freqToX(10000.0)) - 12, static_cast<int>(bounds.getBottom()) - 12, 24, 10, juce::Justification::centred);
    g.drawText("20k", static_cast<int>(plot.getRight()) - 22, static_cast<int>(bounds.getBottom()) - 12, 22, 10, juce::Justification::right);

    lmf::dsp::Equalizer::Parameters evalParams;
    evalParams.active = true;
    evalParams.lowDb = displayLow_ * activeBlend_;
    evalParams.midDb = displayMid_ * activeBlend_;
    evalParams.highDb = displayHigh_ * activeBlend_;

    juce::Path curve;
    juce::Path fillArea;

    constexpr int kSteps = 84;
    for (int i = 0; i <= kSteps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(kSteps);
        const double freq = minFreq * std::pow(maxFreq / minFreq, t);
        const float db = lmf::dsp::Equalizer::computeResponseDb(freq, sampleRate_, evalParams);
        const float x = plot.getX() + static_cast<float>(t) * plot.getWidth();
        const float y = dbToY(db);

        if (i == 0) {
            curve.startNewSubPath(x, y);
            fillArea.startNewSubPath(x, zeroY);
            fillArea.lineTo(x, y);
        } else {
            curve.lineTo(x, y);
            fillArea.lineTo(x, y);
        }
    }
    fillArea.lineTo(plot.getRight(), zeroY);
    fillArea.closeSubPath();

    const auto lineCol = Colors::textMuted.interpolatedWith(Colors::goldBright, activeBlend_);
    g.setColour(lineCol.withAlpha(0.18f));
    g.fillPath(fillArea);

    g.setColour(lineCol.withAlpha(0.35f));
    g.strokePath(curve, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(lineCol);
    g.strokePath(curve, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Highlighted EQ band nodes (Low, Mid, High)
    for (double nodeFreq : { lmf::dsp::Equalizer::kLowFreqHz,
                             lmf::dsp::Equalizer::kMidFreqHz,
                             lmf::dsp::Equalizer::kHighFreqHz }) {
        const float nx = freqToX(nodeFreq);
        const float ny = dbToY(lmf::dsp::Equalizer::computeResponseDb(nodeFreq, sampleRate_, evalParams));
        g.setColour(lineCol.withAlpha(0.35f));
        g.fillEllipse(nx - 5.0f, ny - 5.0f, 10.0f, 10.0f);
        g.setColour(lineCol);
        g.fillEllipse(nx - 2.8f, ny - 2.8f, 5.6f, 5.6f);
    }
}

} // namespace lmf::ui
