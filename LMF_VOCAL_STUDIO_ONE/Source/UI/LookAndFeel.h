#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace lmf::ui {

namespace Colors {
    inline const juce::Colour chassisDark      { 0xFF0C0E13 };
    inline const juce::Colour headerBar        { 0xFF12151C };
    inline const juce::Colour panelBg          { 0xFF141820 };
    inline const juce::Colour panelBgTop       { 0xFF1A1F29 };
    inline const juce::Colour recessedBg       { 0xFF0A0C10 };
    inline const juce::Colour borderMetal      { 0xFF282E3B };
    inline const juce::Colour borderHighlight  { 0xFF3A4254 };

    inline const juce::Colour textPrimary      { 0xFFF1F5F9 };
    inline const juce::Colour textSecondary    { 0xFF9AA3B2 };
    inline const juce::Colour textMuted        { 0xFF5D6678 };

    inline const juce::Colour gold             { 0xFFE5AE3A };
    inline const juce::Colour goldBright       { 0xFFF7CA63 };
    inline const juce::Colour goldDark         { 0xFF9E7222 };

    // 9 Module signature accent colors
    inline const juce::Colour modGate          { 0xFF2CE56B };
    inline const juce::Colour modNR            { 0xFF1BC7F5 };
    inline const juce::Colour modEQ            { 0xFFE5AE3A };
    inline const juce::Colour modComp          { 0xFFF03D45 };
    inline const juce::Colour modDeEss         { 0xFFA855F7 };
    inline const juce::Colour modReverb        { 0xFF28B8F0 };
    inline const juce::Colour modDelay         { 0xFFEC4899 };
    inline const juce::Colour modStereo        { 0xFF38BDF8 };
    inline const juce::Colour modLimiter       { 0xFFF59E0B };

    inline const juce::Colour ledGreen         { 0xFF22E565 };
    inline const juce::Colour ledAmber         { 0xFFF5B727 };
    inline const juce::Colour ledRed           { 0xFFEF4444 };
}

class StudioLookAndFeel : public juce::LookAndFeel_V4 {
public:
    StudioLookAndFeel();

    static juce::Font makeFont(float size, bool bold = false, bool italic = false);
    static void drawCrownLogo(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour col);

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getLabelFont(juce::Label& label) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
};

} // namespace lmf::ui
