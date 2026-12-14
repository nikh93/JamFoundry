#pragma once

#include "audio/plugins/RecommendedPlugins.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace nam::ui
{
/** The bar below the top bar when recommended plugins are missing:
    "Plugins installieren" opens the makers' download pages, then "Neu suchen"
    looks for them; "Später" hides the bar until the next start. */
class PluginOfferBar final : public juce::Component
{
public:
    PluginOfferBar();

    /** Shows the bar for these plugins, or hides it when the list is empty. */
    void offer(std::vector<recommended::Plugin> plugins);
    /** "Neu suchen" pressed: finds out whether they are there now (calls offer() again). */
    std::function<void(std::function<void()> done)> rescan;
    /** The bar appeared or went away: the window lays itself out again. */
    std::function<void()> onVisibilityChange;

    static constexpr int height = 40;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void install();
    void later();
    void update();

    std::vector<recommended::Plugin> plugins;
    bool waitingForInstall = false, searching = false;
    juce::Label message;
    juce::TextButton installButton, searchButton, laterButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginOfferBar)
};
} // namespace nam::ui
