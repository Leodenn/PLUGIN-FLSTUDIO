#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <vector>

namespace lmf {

struct FactoryPreset {
    juce::String name;
    juce::String category;
    std::map<juce::String, float> values;
};

class PresetManager {
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvts);

    const std::vector<FactoryPreset>& getFactoryPresets() const noexcept { return factoryPresets_; }
    juce::StringArray getFactoryPresetNames() const;

    void applyFactoryPreset(int index);
    bool applyFactoryPresetByName(const juce::String& name);
    void restoreDefaults();

    bool savePresetToFile(const juce::File& file) const;
    bool loadPresetFromFile(const juce::File& file);

    juce::String getCurrentPresetName() const noexcept { return currentPresetName_; }
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex_; }
    void setCurrentPresetName(const juce::String& name, int index = -1) noexcept {
        currentPresetName_ = name;
        currentPresetIndex_ = index;
    }

    static juce::File getDefaultPresetDirectory();

private:
    juce::AudioProcessorValueTreeState& apvts_;
    std::vector<FactoryPreset> factoryPresets_;
    juce::String currentPresetName_ { "Vocal Natural" };
    int currentPresetIndex_ = 0;

    void buildFactoryPresets();
    void setParamValue(const juce::String& paramId, float plainValue);
};

} // namespace lmf
