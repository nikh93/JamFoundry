#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace nam::ui
{
/** Controls for the Rubber Band live pitch shifter: on/off, semitones with
    quick buttons (octave down etc.), mix, formants and latency mode. */
class PitchShiftComponent final : public juce::Component, private juce::Timer
{
public:
    struct Settings
    {
        bool bypassed = true;
        float semitones = -12.0f;
        float mix = 1.0f;
        bool formantPreserved = false;
        bool highQuality = false;
        bool analogOctave = false; // only takes effect at exactly -12
    };

    PitchShiftComponent();
    void setSettings(const Settings&);
    /** Hides the own on/off switch where the block's LED in the signal chain switches. */
    void setPowerVisible(bool shouldShow) { power.setVisible(shouldShow); resized(); }
    [[nodiscard]] Settings settings() const noexcept { return current; }
    /** The sliders, e.g. for tutorials to point at. */
    [[nodiscard]] juce::Slider& semitoneSlider() noexcept { return semitones; }
    [[nodiscard]] juce::Slider& mixSlider() noexcept { return mix; }
    /** The quick choices −24 … +12 (their text is the interval, e.g. "+5"). */
    [[nodiscard]] const juce::OwnedArray<juce::TextButton>& quickButtons() const noexcept { return quick; }

    std::function<void(const Settings&)> onChange;
    /** Optional: returns the current processing delay in ms for the info line. */
    std::function<double()> latencyMs;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void publish();
    void refresh();

    Settings current;
    juce::ToggleButton power;
    juce::Slider semitones { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider mix { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Label semitoneLabel, mixLabel, info;
    juce::ToggleButton formant;
    juce::ComboBox mode;
    juce::OwnedArray<juce::TextButton> quick;
};
} // namespace nam::ui
