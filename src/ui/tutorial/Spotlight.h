#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Anchors.h"

namespace tutorial
{
/** Lights up one anchor: a soft veil over its window with a hole around the
    control, a pulsing amber ring and a caption beside it. The layer goes into
    the window the control is in (the main window or any other), lets every
    mouse click through to the app and follows the control when it moves. A
    menu anchor lights its entry in the menu instead. It also reports every
    mouse press in the app (for walkthrough steps that move on with a click). */
class Spotlight final : private juce::Timer, private juce::MouseListener
{
public:
    Spotlight();
    ~Spotlight() override;

    /** Lights the anchor with the caption; empty anchor: nothing lights up. */
    void show(const juce::String& anchor, const juce::String& caption, bool nextButton);
    void hide();
    [[nodiscard]] bool isShown() const noexcept { return anchor.isNotEmpty(); }
    /** Presses beside the lit control: the ring grows to catch the eye. */
    void setInsisting(bool shouldInsist) { insisting = shouldInsist; }
    /** Places the layer now (it otherwise follows 30 times a second). */
    void refresh();

    /** Screen area the veil leaves alone (the tutorial sidebar). */
    std::function<std::optional<juce::Rectangle<int>>()> keepClear;
    std::function<void()> onNext, onStop;
    /** Every mouse press in the app, in screen coordinates, while something is lit. */
    std::function<void(juce::Point<int>)> onMousePress;

    class Layer;

private:
    void timerCallback() override { refresh(); }
    void mouseDown(const juce::MouseEvent&) override;
    void removeLayer();

    juce::String anchor, caption;
    bool next = false, insisting = false;
    std::unique_ptr<Layer> layer;
    juce::Component::SafePointer<juce::Component> layerParent;
    bool listening = false;

    JUCE_DECLARE_NON_COPYABLE(Spotlight)
};
} // namespace tutorial
