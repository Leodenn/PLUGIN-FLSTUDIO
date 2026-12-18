#include "PresetManager.h"

namespace lmf {

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvts)
    : apvts_(apvts) {
    buildFactoryPresets();
}

void PresetManager::buildFactoryPresets() {
    factoryPresets_.clear();

    auto makeBase = []() -> std::map<juce::String, float> {
        return {
            { "global_bypass", 0.0f }, { "in_gain", 0.0f }, { "analog_mode", 0.0f },
            { "gate_active", 1.0f }, { "gate_threshold", -48.0f }, { "gate_attack", 1.5f }, { "gate_hold", 65.0f }, { "gate_release", 130.0f }, { "gate_range", -70.0f }, { "gate_key_filter", 1.0f },
            { "nr_active", 1.0f }, { "nr_amount", 35.0f }, { "nr_threshold", -44.0f }, { "nr_attack", 8.0f }, { "nr_release", 180.0f }, { "nr_mode", 1.0f },
            { "eq_active", 1.0f },
            { "eq_hp_on", 1.0f }, { "eq_hp_freq", 80.0f }, { "eq_hp_q", 0.707f },
            { "eq_ls_on", 1.0f }, { "eq_ls_freq", 120.0f }, { "eq_ls_gain", -1.0f }, { "eq_ls_q", 0.707f },
            { "eq_lm_on", 1.0f }, { "eq_lm_freq", 320.0f }, { "eq_lm_gain", -1.5f }, { "eq_lm_q", 1.1f },
            { "eq_mid_on", 1.0f }, { "eq_mid_freq", 1600.0f }, { "eq_mid_gain", 1.0f }, { "eq_mid_q", 1.0f },
            { "eq_hm_on", 1.0f }, { "eq_hm_freq", 3800.0f }, { "eq_hm_gain", 2.0f }, { "eq_hm_q", 1.1f },
            { "eq_hs_on", 1.0f }, { "eq_hs_freq", 9500.0f }, { "eq_hs_gain", 2.0f }, { "eq_hs_q", 0.707f },
            { "comp_active", 1.0f }, { "comp_threshold", -18.0f }, { "comp_ratio", 3.5f }, { "comp_attack", 8.0f }, { "comp_release", 120.0f }, { "comp_knee", 70.0f }, { "comp_makeup", 2.0f },
            { "deess_active", 1.0f }, { "deess_threshold", -28.0f }, { "deess_freq", 6200.0f }, { "deess_attack", 0.8f }, { "deess_release", 85.0f }, { "deess_amount", 50.0f },
            { "reverb_active", 1.0f }, { "reverb_room_size", 52.0f }, { "reverb_decay", 1.6f }, { "reverb_damping", 45.0f }, { "reverb_mix", 16.0f }, { "reverb_predelay", 18.0f }, { "reverb_type", 2.0f },
            { "delay_active", 0.0f }, { "delay_mix", 12.0f }, { "delay_time", 260.0f }, { "delay_feedback", 22.0f }, { "delay_lowcut", 220.0f }, { "delay_highcut", 7000.0f }, { "delay_type", 1.0f },
            { "stereo_active", 1.0f }, { "stereo_width", 106.0f }, { "stereo_pan", 0.0f }, { "stereo_presence", 22.0f },
            { "out_active", 1.0f }, { "out_lim_thresh", -0.5f }, { "out_lim_ceiling", -0.2f }, { "out_gain", 0.0f }
        };
    };

    // 1. Clean Vocal
    {
        auto v = makeBase();
        factoryPresets_.push_back({ "Clean Vocal", "Studio", std::move(v) });
    }

    // 2. Warm Vocal
    {
        auto v = makeBase();
        v["analog_mode"] = 1.0f;
        v["eq_hp_freq"] = 65.0f;
        v["eq_ls_gain"] = 2.5f;
        v["eq_lm_gain"] = 0.5f;
        v["eq_mid_gain"] = -0.5f;
        v["eq_hm_gain"] = 1.0f;
        v["eq_hs_gain"] = -1.2f;
        v["comp_threshold"] = -16.0f;
        v["comp_ratio"] = 2.8f;
        v["comp_attack"] = 15.0f;
        v["comp_release"] = 160.0f;
        v["comp_knee"] = 85.0f;
        v["reverb_type"] = 1.0f;
        v["reverb_room_size"] = 60.0f;
        v["reverb_decay"] = 2.1f;
        v["reverb_damping"] = 62.0f;
        v["reverb_mix"] = 20.0f;
        v["stereo_presence"] = 15.0f;
        factoryPresets_.push_back({ "Warm Vocal", "Analog", std::move(v) });
    }

    // 3. Deep Voice
    {
        auto v = makeBase();
        v["analog_mode"] = 1.0f;
        v["eq_hp_freq"] = 50.0f;
        v["eq_ls_freq"] = 105.0f;
        v["eq_ls_gain"] = 3.8f;
        v["eq_lm_freq"] = 240.0f;
        v["eq_lm_gain"] = 1.5f;
        v["eq_mid_gain"] = -1.0f;
        v["eq_hm_gain"] = 2.2f;
        v["eq_hs_gain"] = 0.8f;
        v["comp_threshold"] = -19.0f;
        v["comp_ratio"] = 4.0f;
        v["comp_attack"] = 10.0f;
        v["comp_makeup"] = 2.5f;
        v["reverb_type"] = 0.0f;
        v["reverb_room_size"] = 42.0f;
        v["reverb_decay"] = 1.1f;
        v["reverb_mix"] = 12.0f;
        v["stereo_width"] = 102.0f;
        factoryPresets_.push_back({ "Deep Voice", "Character", std::move(v) });
    }

    // 4. Bright Vocal
    {
        auto v = makeBase();
        v["eq_hp_freq"] = 100.0f;
        v["eq_ls_gain"] = -2.2f;
        v["eq_lm_gain"] = -2.0f;
        v["eq_mid_gain"] = 1.8f;
        v["eq_hm_freq"] = 4200.0f;
        v["eq_hm_gain"] = 3.5f;
        v["eq_hs_freq"] = 8500.0f;
        v["eq_hs_gain"] = 4.2f;
        v["deess_threshold"] = -29.0f;
        v["deess_amount"] = 68.0f;
        v["reverb_type"] = 2.0f;
        v["reverb_damping"] = 28.0f;
        v["reverb_mix"] = 20.0f;
        v["stereo_presence"] = 48.0f;
        factoryPresets_.push_back({ "Bright Vocal", "Air & Sheen", std::move(v) });
    }

    // 5. Podcast
    {
        auto v = makeBase();
        v["gate_threshold"] = -42.0f;
        v["gate_hold"] = 95.0f;
        v["gate_key_filter"] = 3.0f;
        v["nr_active"] = 1.0f;
        v["nr_amount"] = 62.0f;
        v["nr_threshold"] = -38.0f;
        v["nr_mode"] = 2.0f;
        v["eq_hp_freq"] = 85.0f;
        v["eq_ls_gain"] = 1.5f;
        v["eq_lm_gain"] = -1.8f;
        v["eq_mid_gain"] = 2.2f;
        v["eq_hm_gain"] = 2.5f;
        v["eq_hs_gain"] = 1.0f;
        v["comp_threshold"] = -21.0f;
        v["comp_ratio"] = 5.2f;
        v["comp_attack"] = 6.0f;
        v["comp_release"] = 115.0f;
        v["comp_makeup"] = 3.8f;
        v["reverb_active"] = 0.0f;
        v["delay_active"] = 0.0f;
        v["stereo_width"] = 100.0f;
        v["stereo_presence"] = 24.0f;
        v["out_lim_thresh"] = -1.0f;
        v["out_lim_ceiling"] = -0.3f;
        factoryPresets_.push_back({ "Podcast", "Voiceover", std::move(v) });
    }

    // 6. Rap Vocal
    {
        auto v = makeBase();
        v["analog_mode"] = 1.0f;
        v["gate_threshold"] = -44.0f;
        v["gate_attack"] = 0.8f;
        v["gate_release"] = 85.0f;
        v["nr_active"] = 0.0f;
        v["eq_hp_freq"] = 95.0f;
        v["eq_ls_gain"] = -2.0f;
        v["eq_lm_gain"] = -2.5f;
        v["eq_mid_freq"] = 1900.0f;
        v["eq_mid_gain"] = 2.8f;
        v["eq_hm_freq"] = 3600.0f;
        v["eq_hm_gain"] = 3.5f;
        v["eq_hs_gain"] = 3.0f;
        v["comp_threshold"] = -22.0f;
        v["comp_ratio"] = 5.8f;
        v["comp_attack"] = 2.5f;
        v["comp_release"] = 75.0f;
        v["comp_knee"] = 40.0f;
        v["comp_makeup"] = 4.2f;
        v["deess_threshold"] = -30.0f;
        v["deess_amount"] = 65.0f;
        v["reverb_type"] = 0.0f;
        v["reverb_room_size"] = 35.0f;
        v["reverb_decay"] = 0.9f;
        v["reverb_mix"] = 10.0f;
        v["delay_active"] = 1.0f;
        v["delay_type"] = 2.0f;
        v["delay_time"] = 240.0f;
        v["delay_mix"] = 11.0f;
        v["stereo_width"] = 112.0f;
        v["stereo_presence"] = 42.0f;
        factoryPresets_.push_back({ "Rap Vocal", "Urban", std::move(v) });
    }

    // 7. Pop Vocal
    {
        auto v = makeBase();
        v["analog_mode"] = 1.0f;
        v["eq_hp_freq"] = 90.0f;
        v["eq_ls_gain"] = -1.5f;
        v["eq_lm_gain"] = -2.0f;
        v["eq_mid_gain"] = 2.0f;
        v["eq_hm_gain"] = 3.2f;
        v["eq_hs_gain"] = 3.8f;
        v["comp_threshold"] = -20.0f;
        v["comp_ratio"] = 4.5f;
        v["comp_attack"] = 4.5f;
        v["comp_release"] = 95.0f;
        v["comp_makeup"] = 3.5f;
        v["deess_threshold"] = -28.0f;
        v["deess_amount"] = 62.0f;
        v["reverb_type"] = 2.0f;
        v["reverb_room_size"] = 68.0f;
        v["reverb_decay"] = 2.2f;
        v["reverb_damping"] = 34.0f;
        v["reverb_mix"] = 22.0f;
        v["reverb_predelay"] = 24.0f;
        v["delay_active"] = 1.0f;
        v["delay_type"] = 2.0f;
        v["delay_time"] = 310.0f;
        v["delay_feedback"] = 26.0f;
        v["delay_mix"] = 15.0f;
        v["stereo_width"] = 124.0f;
        v["stereo_presence"] = 50.0f;
        factoryPresets_.push_back({ "Pop Vocal", "Modern", std::move(v) });
    }

    // 8. Studio Recording
    {
        auto v = makeBase();
        v["analog_mode"] = 1.0f;
        v["gate_threshold"] = -52.0f;
        v["nr_active"] = 1.0f;
        v["nr_amount"] = 28.0f;
        v["nr_mode"] = 0.0f;
        v["eq_hp_freq"] = 75.0f;
        v["eq_ls_gain"] = 0.5f;
        v["eq_lm_gain"] = -1.2f;
        v["eq_mid_gain"] = 1.2f;
        v["eq_hm_gain"] = 1.8f;
        v["eq_hs_gain"] = 2.2f;
        v["comp_threshold"] = -17.0f;
        v["comp_ratio"] = 3.2f;
        v["comp_attack"] = 10.0f;
        v["comp_release"] = 125.0f;
        v["comp_makeup"] = 2.0f;
        v["reverb_type"] = 1.0f;
        v["reverb_room_size"] = 58.0f;
        v["reverb_decay"] = 1.7f;
        v["reverb_mix"] = 15.0f;
        v["stereo_width"] = 108.0f;
        v["stereo_presence"] = 28.0f;
        factoryPresets_.push_back({ "Studio Recording", "Reference", std::move(v) });
    }
}

juce::StringArray PresetManager::getFactoryPresetNames() const {
    juce::StringArray names;
    for (const auto& preset : factoryPresets_) {
        names.add(preset.name);
    }
    return names;
}

void PresetManager::setParamValue(const juce::String& paramId, float plainValue) {
    if (auto* param = apvts_.getParameter(paramId)) {
        const float norm = param->convertTo0to1(plainValue);
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
    }
}

void PresetManager::applyFactoryPreset(int index) {
    if (index < 0 || index >= static_cast<int>(factoryPresets_.size())) {
        return;
    }

    const auto& preset = factoryPresets_[static_cast<size_t>(index)];
    for (const auto& [paramId, value] : preset.values) {
        setParamValue(paramId, value);
    }

    currentPresetName_ = preset.name;
    currentPresetIndex_ = index;
}

bool PresetManager::applyFactoryPresetByName(const juce::String& name) {
    for (int i = 0; i < static_cast<int>(factoryPresets_.size()); ++i) {
        if (factoryPresets_[static_cast<size_t>(i)].name == name) {
            applyFactoryPreset(i);
            return true;
        }
    }
    return false;
}

void PresetManager::restoreDefaults() {
    for (auto* param : apvts_.processor.getParameters()) {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param)) {
            ranged->beginChangeGesture();
            ranged->setValueNotifyingHost(ranged->getDefaultValue());
            ranged->endChangeGesture();
        }
    }
    currentPresetName_ = "Clean Vocal";
    currentPresetIndex_ = 0;
}

bool PresetManager::savePresetToFile(const juce::File& file) const {
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (!xml) {
        return false;
    }
    xml->setAttribute("presetName", file.getFileNameWithoutExtension());
    xml->setAttribute("pluginName", "LMF RECORD'S - Vocal Studio One");
    xml->setAttribute("formatVersion", 3);
    return xml->writeTo(file);
}

bool PresetManager::loadPresetFromFile(const juce::File& file) {
    if (!file.existsAsFile()) {
        return false;
    }
    auto xml = juce::XmlDocument::parse(file);
    if (!xml || !xml->hasTagName(apvts_.state.getType())) {
        return false;
    }
    auto tree = juce::ValueTree::fromXml(*xml);
    if (!tree.isValid()) {
        return false;
    }
    apvts_.replaceState(tree);
    currentPresetName_ = file.getFileNameWithoutExtension();
    currentPresetIndex_ = -1;
    return true;
}

juce::File PresetManager::getDefaultPresetDirectory() {
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("LMF RECORD'S")
                   .getChildFile("Vocal Studio One")
                   .getChildFile("Presets");
    if (!dir.exists()) {
        dir.createDirectory();
    }
    return dir;
}

} // namespace lmf
