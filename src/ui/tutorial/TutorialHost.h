#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Anchors.h"
#include "Guide.h"
#include "Spotlight.h"
#include "TutorialSidebar.h"

namespace tutorial
{
/** The app's state for tutorials, read through functions the app supplies. */
class AppProbe final : public Probe
{
public:
    struct Sources
    {
        std::function<juce::String()> view;
        std::function<const SoundState&()> sound;
        std::function<const daw::ArrangementState&()> arrangement;
        std::function<Transport()> transport;
        std::function<int()> selectedTrack;
        std::function<bool()> audioInput;
        std::function<bool(const juce::String&)> hasPlugin;
    };
    explicit AppProbe(Sources sourceFunctions) : sources(std::move(sourceFunctions)) {}

    juce::String view() const override { return sources.view(); }
    const SoundState& sound() const override { return sources.sound(); }
    const daw::ArrangementState& arrangement() const override { return sources.arrangement(); }
    Transport transport() const override { return sources.transport(); }
    bool isShowing(const juce::String& anchor) const override { return anchors().isShowing(anchor); }
    int selectedTrack() const override { return sources.selectedTrack ? sources.selectedTrack() : -1; }
    bool audioInput() const override { return sources.audioInput && sources.audioInput(); }
    bool hasPlugin(const juce::String& name) const override { return sources.hasPlugin && sources.hasPlugin(name); }

private:
    Sources sources;
};

/** Runs a tutorial in the app: the sidebar in the parent component, the
    guide checked ten times a second, tips, and the walkthrough with its
    spotlight. The parent places the sidebar with place() in its resized(). */
class TutorialHost final : private juce::Timer
{
public:
    TutorialHost(juce::Component& parent, const Probe&);
    ~TutorialHost() override;

    /** Starts the tutorial; goals in `alreadyReached` (earlier progress) count as reached. */
    void start(Tutorial, const Progress& resume = {});
    void stop();
    [[nodiscard]] bool isActive() const noexcept { return guide.isActive(); }

    /** Places the sidebar at the right of the area (below the top bar) and
        returns what is left for the app: beside it when there is room for the
        app's minimum width, otherwise it floats over the app. */
    juce::Rectangle<int> place(juce::Rectangle<int> area);
    /** The sidebar appeared, folded or went: the parent lays out again. */
    std::function<void()> onLayoutChanged;
    /** Goals were reached or the tutorial finished: the progress to keep. */
    std::function<void(const Tutorial&, const Progress&)> onProgress;

    // The sidebar's buttons (also for previews).
    void tip();
    void showMe();
    void skip();
    void next();
    void stopWalkthrough();
    /** One check now (it otherwise runs ten times a second). */
    void update();

    [[nodiscard]] const Guide& tutorialGuide() const noexcept { return guide; }
    [[nodiscard]] const Walkthrough& tutorialWalkthrough() const noexcept { return walkthrough; }
    [[nodiscard]] TutorialSidebar& sidebarComponent() noexcept { return sidebar; }
    [[nodiscard]] Spotlight& spotlightLayer() noexcept { return spotlight; }

    static constexpr int minimumAppWidth = 1020;

private:
    void timerCallback() override { update(); }
    void refreshSidebar();
    void showCurrentStep();
    [[nodiscard]] static double now() { return juce::Time::getMillisecondCounterHiRes(); }

    juce::Component& parent;
    const Probe& probe;
    Guide guide;
    Walkthrough walkthrough;
    int walkthroughGoal = -1;
    TutorialSidebar sidebar;
    Spotlight spotlight;
    juce::String litAnchor, litCaption;
    bool litNext = false;
    int confirmedGoal = -1;        // reached a moment ago: shown in its row
    double confirmedAt = 0.0;
    int shownGoal = -1;
    Progress saved;
};
} // namespace tutorial
