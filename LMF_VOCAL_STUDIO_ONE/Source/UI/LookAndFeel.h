#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace lmf::ui {

namespace Colors {
    // Clean, modern LIGHT Studio Palette
    inline const juce::Colour chassisLight     { 0xFFF1F4F8 }; // Main light studio canvas
    inline const juce::Colour chassisBottom    { 0xFFE6ECF3 }; // Subtle canvas gradient bottom
    inline const juce::Colour headerBar        { 0xFFFFFFFF }; // Crisp white header/footer
    inline const juce::Colour panelBg          { 0xFFFAFCFE }; // White-tinted card bottom
    inline const juce::Colour panelBgTop       { 0xFFFFFFFF }; // Pure white card top
    inline const juce::Colour recessedBg       { 0xFFEBEEF4 }; // Clean recessed display well
    inline const juce::Colour pillBg           { 0xFFF4F6FA }; // Value readout background
    inline const juce::Colour borderLight      { 0xFFD5DEE8 }; // Crisp hairline border
    inline const juce::Colour borderStrong     { 0xFFB8C4D4 }; // Highlighted border

    inline const juce::Colour textPrimary      { 0xFF181C24 }; // Soft dark slate
    inline const juce::Colour textSecondary    { 0xFF4B5565 }; // Medium slate
    inline const juce::Colour textMuted        { 0xFF8C97A8 }; // Muted cool gray

    // Brand Gold & Electric Blue Active Highlights
    inline const juce::Colour gold             { 0xFFC5963B }; // Signature LMF Gold
    inline const juce::Colour goldBright       { 0xFFDCA842 }; // Luminous Gold highlight
    inline const juce::Colour goldDark         { 0xFF946B1E }; // Deep gold text contrast

    inline const juce::Colour electricBlue     { 0xFF0070F3 }; // Active / Highlighted controls
    inline const juce::Colour electricBlueSoft { 0xFF3B8DF6 }; // Secondary blue accent

    // Module Header Accents (Clean studio coding: Electric Blue / Gold / Signal colors)
    inline const juce::Colour modGate          { 0xFF16A34A }; // Signal green
    inline const juce::Colour modNR            { 0xFF0070F3 }; // Electric blue
    inline const juce::Colour modEQ            { 0xFFC5963B }; // Gold
    inline const juce::Colour modComp          { 0xFF0070F3 }; // Electric blue
    inline const juce::Colour modDeEss         { 0xFF2563EB }; // Cobalt electric blue
    inline const juce::Colour modReverb        { 0xFF0284C7 }; // Azure blue
    inline const juce::Colour modDelay         { 0xFF0070F3 }; // Electric blue
    inline const juce::Colour modStereo        { 0xFF0EA5E9 }; // Sky electric blue
    inline const juce::Colour modLimiter       { 0xFFC5963B }; // Gold

    // Signal / Metering LEDs
    inline const juce::Colour ledGreen         { 0xFF16A34A }; // Normal signal
    inline const juce::Colour ledAmber         { 0xFFD97706 }; // Gain reduction / caution
    inline const juce::Colour ledRed           { 0xFFDC2626 }; // Clipping / Bypass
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
