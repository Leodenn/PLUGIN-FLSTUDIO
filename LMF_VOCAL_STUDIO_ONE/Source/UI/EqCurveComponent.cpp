#include "EqCurveComponent.h"
#include "LookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace lmf::ui {

EqCurveComponent::EqCurveComponent() = default;

void EqCurveComponent::setTargetParameters(const lmf::dsp::Equalizer::Parameters& params,
                                           int selectedBand,
                                           double sampleRate) {
    target_ = params;
    const int clampedBand = std::clamp(selectedBand, 0, lmf::dsp::Equalizer::kNumBands - 1);
    if (clampedBand != selectedBand_) {
        selectedBand_ = clampedBand;
        repaint();
    }
    sampleRate_ = std::max(8000.0, sampleRate);
}

void EqCurveComponent::tickAnimation() {
    const float targetBlend = target_.active ? 1.0f : 0.0f;
    bool changed = std::abs(targetBlend - activeBlend_) > 0.02f;

    auto stepTowards = [](float& current, float target, float eps) -> bool {
        if (std::abs(target - current) <= eps) {
            if (current != target) {
                current = target;
                return true;
            }
            return false;
        }
        current += (target - current) * 0.35f;
        if (std::abs(target - current) <= eps) {
            current = target;
        }
        return true;
    };

    if (stepTowards(activeBlend_, targetBlend, 0.02f)) {
        changed = true;
    }

    for (size_t i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
        if (display_.bands[i].enabled != target_.bands[i].enabled) {
            display_.bands[i].enabled = target_.bands[i].enabled;
            changed = true;
        }
        if (stepTowards(display_.bands[i].freqHz, target_.bands[i].freqHz, 0.5f)) changed = true;
        if (stepTowards(display_.bands[i].gainDb, target_.bands[i].gainDb, 0.02f)) changed = true;
        if (stepTowards(display_.bands[i].q, target_.bands[i].q, 0.005f)) changed = true;
    }

    if (changed) {
        repaint();
    }
}

void EqCurveComponent::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(juce::Colour(0xFFF6F8FB));
    g.fillRoundedRectangle(bounds, 5.5f);
    g.setColour(Colors::borderLight);
    g.drawRoundedRectangle(bounds, 5.5f, 1.0f);

    const auto plot = bounds.reduced(8.0f, 14.0f).withTrimmedTop(2.0f);
    if (plot.getWidth() < 24.0f || plot.getHeight() < 20.0f) {
        return;
    }

    constexpr double minFreq = 20.0;
    constexpr double maxFreq = 20000.0;
    constexpr float minDb = -14.0f;
    constexpr float maxDb = 14.0f;

    auto freqToX = [&plot, minFreq, maxFreq](double f) -> float {
        const double norm = std::log(std::clamp(f, minFreq, maxFreq) / minFreq) / std::log(maxFreq / minFreq);
        return plot.getX() + static_cast<float>(norm) * plot.getWidth();
    };

    auto dbToY = [&plot, minDb, maxDb](float db) -> float {
        const float norm = (db - minDb) / (maxDb - minDb);
        return plot.getBottom() - std::clamp(norm, 0.0f, 1.0f) * plot.getHeight();
    };

    // Subtle studio grid
    g.setColour(Colors::borderLight.withAlpha(0.75f));
    for (double f : { 100.0, 1000.0, 10000.0 }) {
        g.drawVerticalLine(static_cast<int>(freqToX(f)), plot.getY(), plot.getBottom());
    }
    for (float db : { -6.0f, 6.0f }) {
        g.drawHorizontalLine(static_cast<int>(dbToY(db)), plot.getX(), plot.getRight());
    }
    const float zeroY = dbToY(0.0f);
    g.setColour(Colors::borderStrong);
    g.drawHorizontalLine(static_cast<int>(zeroY), plot.getX(), plot.getRight());

    // Header badge inside graph
    g.setFont(StudioLookAndFeel::makeFont(8.2f, true));
    g.setColour(Colors::textSecondary);
    g.drawText("6-BAND VOCAL EQ", static_cast<int>(bounds.getX()) + 7, static_cast<int>(bounds.getY()) + 3, 120, 11,
               juce::Justification::left, false);

    // Frequency labels at bottom
    g.setFont(StudioLookAndFeel::makeFont(7.8f, false));
    g.setColour(Colors::textSecondary);
    g.drawText("20", static_cast<int>(plot.getX()), static_cast<int>(bounds.getBottom()) - 12, 18, 10, juce::Justification::left);
    g.drawText("100", static_cast<int>(freqToX(100.0)) - 12, static_cast<int>(bounds.getBottom()) - 12, 24, 10, juce::Justification::centred);
    g.drawText("1k", static_cast<int>(freqToX(1000.0)) - 10, static_cast<int>(bounds.getBottom()) - 12, 20, 10, juce::Justification::centred);
    g.drawText("10k", static_cast<int>(freqToX(10000.0)) - 12, static_cast<int>(bounds.getBottom()) - 12, 24, 10, juce::Justification::centred);
    g.drawText("20k", static_cast<int>(plot.getRight()) - 22, static_cast<int>(bounds.getBottom()) - 12, 22, 10, juce::Justification::right);

    lmf::dsp::Equalizer::Parameters evalParams = display_;
    evalParams.active = true;
    for (size_t i = 0; i < lmf::dsp::Equalizer::kNumBands; ++i) {
        if (i != lmf::dsp::Equalizer::HighPass) {
            evalParams.bands[i].gainDb *= activeBlend_;
        } else {
            evalParams.bands[i].enabled = evalParams.bands[i].enabled && (activeBlend_ > 0.25f);
        }
    }

    juce::Path curve;
    juce::Path fillArea;

    constexpr int kSteps = 96;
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

    const auto lineCol = Colors::textMuted.interpolatedWith(Colors::gold, activeBlend_);
    g.setColour(lineCol.withAlpha(0.16f));
    g.fillPath(fillArea);

    g.setColour(lineCol.withAlpha(0.28f));
    g.strokePath(curve, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(lineCol);
    g.strokePath(curve, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Draw 6 band frequency markers (Electric Blue on selected band)
    for (int b = 0; b < lmf::dsp::Equalizer::kNumBands; ++b) {
        const auto& band = evalParams.bands[static_cast<size_t>(b)];
        const float nx = freqToX(band.freqHz);
        const float ny = (b == lmf::dsp::Equalizer::HighPass)
                             ? dbToY(lmf::dsp::Equalizer::computeResponseDb(band.freqHz, sampleRate_, evalParams))
                             : dbToY(band.enabled ? band.gainDb : 0.0f);

        const bool isSel = (b == selectedBand_);
        const auto dotCol = !band.enabled ? Colors::textMuted
                                          : (isSel ? Colors::electricBlue : Colors::goldDark);
        if (isSel) {
            g.setColour(dotCol.withAlpha(0.24f));
            g.fillEllipse(nx - 6.0f, ny - 6.0f, 12.0f, 12.0f);
        }
        g.setColour(dotCol);
        g.fillEllipse(nx - 3.0f, ny - 3.0f, 6.0f, 6.0f);
        g.setColour(juce::Colours::white);
        g.drawEllipse(nx - 3.0f, ny - 3.0f, 6.0f, 6.0f, 0.9f);
    }
}

} // namespace lmf::ui
