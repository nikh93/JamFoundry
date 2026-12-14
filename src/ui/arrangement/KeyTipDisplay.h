#pragma once

#include <optional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "daw/Harmony.h"

namespace nam::ui
{
/** The key of the song at the play position, in the toolbar above the tracks,
    with the minor pentatonic that has the same notes and the fret of its root
    on the low E string ("D Dorisch · A-Moll-Pentatonik im 5. Bund"). While the
    song plays into a part in another key it shows the new one and lights up
    three times. A click opens the chord progression editor. */
class KeyTipDisplay final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    KeyTipDisplay();

    /** Called from the view's timer. True if the key changed during playback (it then flashes). */
    bool show(std::optional<daw::harmony::Key>, bool playing);
    [[nodiscard]] bool isFlashing() const noexcept { return flashStart > 0.0; }
    /** The text as shown, for automation and tests. */
    [[nodiscard]] juce::String shownText() const;

    std::function<void()> onClick;

    static constexpr double flashMs = 1500.0; // three times on and off
    static constexpr int flashes = 3;

    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    [[nodiscard]] float glow() const;

    std::optional<daw::harmony::Key> key;
    bool known = false; // show() was called once
    double flashStart = 0.0;
};
} // namespace nam::ui
