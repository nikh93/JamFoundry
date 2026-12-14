#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Anchors.h"
#include "Guide.h"
#include "Spotlight.h"
#include "TutorialSidebar.h"
#include "UsageLog.h"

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
        std::function<juce::String()> projectIdentity;
        std::function<juce::String()> projectPath;
        std::function<RigExtras()> rigExtras;
        std::function<LibraryState()> library;
        // Catalog revision 3 (arrangement tutorials).
        std::function<double()> arrangementZoom;
        std::function<bool()> midiInput;
        // Catalog revision 6.
        std::function<int()> selectedClips;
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
    juce::String projectIdentity() const override { return sources.projectIdentity ? sources.projectIdentity() : juce::String(); }
    juce::String projectPath() const override { return sources.projectPath ? sources.projectPath() : juce::String(); }
    RigExtras rigExtras() const override { return sources.rigExtras ? sources.rigExtras() : RigExtras(); }
    LibraryState library() const override { return sources.library ? sources.library() : LibraryState(); }
    // Catalog revision 3 (arrangement tutorials).
    double arrangementZoom() const override { return sources.arrangementZoom ? sources.arrangementZoom() : 0.0; }
    bool midiInput() const override { return sources.midiInput && sources.midiInput(); }
    // Catalog revision 6.
    int selectedClips() const override { return sources.selectedClips ? sources.selectedClips() : 0; }

private:
    Sources sources;
};

/** Runs a tutorial in the app: the sidebar in the parent component, the
    guide checked ten times a second, tips, and the walkthrough with its
    spotlight. The parent places the sidebar with place() in its resized(). */
class TutorialHost final : private juce::Timer, private juce::MouseListener
{
public:
    TutorialHost(juce::Component& parent, const Probe&);
    ~TutorialHost() override;

    /** Starts the tutorial; `resume` is the run kept earlier: its goals count as reached and its
        skipped goals, added tracks and tips are back. `runPrepare`
        is false when the tutorial is only swapped for a changed file (hot reload): its prepare
        actions ran at the start and must not move the app's view again. */
    void start(Tutorial, const Progress& resume = {}, bool runPrepare = true);
    void stop();
    [[nodiscard]] bool isActive() const noexcept { return guide.isActive(); }
    /** True while the tutorial ends because "next tutorial" was pressed (onEnded runs then):
        the app asks about the next one instead of about leaving the practice. */
    [[nodiscard]] bool isEndingForNextTutorial() const noexcept { return endingForNext; }

    /** Places the sidebar at the right of the area (below the top bar) and
        returns what is left for the app: beside it when there is room for the
        app's minimum width, otherwise it floats over the app. */
    juce::Rectangle<int> place(juce::Rectangle<int> area);
    /** The sidebar appeared, folded or went: the parent lays out again. */
    std::function<void()> onLayoutChanged;
    /** Goals were reached or the tutorial finished: the progress to keep. */
    std::function<void(const Tutorial&, const Progress&)> onProgress;
    /** The tutorial ended (finished and closed, or stopped): e.g. to leave its practice project. */
    std::function<void(const Tutorial&, bool finished)> onEnded;
    /** "Tutorial neu beginnen" and "Zurück zum letzten Ziel" of the sidebar; the app asks and does it.
        canGoBack: whether the second has a checkpoint to go to (without it the button is not shown). */
    std::function<void()> onRestart, onGoBack;
    std::function<bool()> canGoBack;

    // What the app supplies --------------------------------------------------------
    /** Why the walkthrough must wait now (the first-run assistant is open …); empty: it need not. */
    std::function<juce::String()> blockedReason;
    /** Plays a DI recording through the live rig instead of the guitar, or (asIs) unchanged with the rig silent; false if it cannot. */
    std::function<bool(const juce::File&, bool asIs)> playInput;
    std::function<void()> stopInput;
    std::function<void(const juce::String& section)> openManual;
    /** Shows one of the tutorial's extras (an index into Tutorial::extras) in the file manager, or with -1
        their folder; the app copies them there first. False if it cannot (the sidebar says so). */
    std::function<bool(int extra)> showExtra;
    /** A link in a text was clicked: the app asks (it shows the address) and then opens the browser. */
    std::function<void(const juce::String& url)> openLink;
    /** The title of the tutorial to recommend after this one ({} for none), and starting it. */
    std::function<juce::String(const Tutorial&)> recommendNext;
    std::function<void(const Tutorial&)> onNextTutorial;
    void setUsageLog(UsageLog* log) noexcept { usage = log; }
    /** A note above the current goal for a few seconds ("Datei neu geladen"). */
    void showNotice(const juce::String&);

    // The sidebar's buttons (also for previews).
    void tip();
    void showMe();
    void skip();
    /** "Weiter" on a goal that ends with it; false if the current goal is not one. */
    bool confirm();
    void next();
    void stopWalkthrough();
    /** F3: shows the walkthrough, or stops the one running. */
    void toggleWalkthrough();
    /** F4: "Weiter" when the step has it. */
    bool nextIfOffered();
    void listen(int example);
    /** Mouse or keyboard input in the app now: the "Tipp" nudge counts from the last one. */
    void noteInput() noexcept { lastInput = now(); }
    /** One check now (it otherwise runs ten times a second). */
    void update();
    /** Whether the walkthrough waits for a dialog to close (and why). */
    [[nodiscard]] const juce::String& pauseReason() const noexcept { return paused; }

    /** The app's language: the names of the keys in the sidebar follow it. */
    void setKeyLanguage(const juce::String& language) { keyLanguage = language; }

    [[nodiscard]] const Guide& tutorialGuide() const noexcept { return guide; }
    [[nodiscard]] const Walkthrough& tutorialWalkthrough() const noexcept { return walkthrough; }
    [[nodiscard]] TutorialSidebar& sidebarComponent() noexcept { return sidebar; }
    [[nodiscard]] Spotlight& spotlightLayer() noexcept { return spotlight; }

    static constexpr int minimumAppWidth = 1020;

private:
    bool endingForNext = false;
    void timerCallback() override { pollInput(); update(); }
    void mouseDown(const juce::MouseEvent&) override { noteInput(); }
    void mouseUp(const juce::MouseEvent&) override { noteInput(); }
    void mouseMove(const juce::MouseEvent&) override { noteInput(); }
    void mouseDrag(const juce::MouseEvent&) override { noteInput(); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override { noteInput(); }
    /** Keys held down at this moment count as input (there is no global key listener). */
    void pollInput() noexcept;
    void refreshSidebar();
    /** The guide's progress with the open project's file. */
    [[nodiscard]] Progress currentProgress() const;
    void showCurrentStep();
    void log(const juce::String& event, int goal = -1, const juce::NamedValueSet& details = {});
    void goalChanged(int previous);
    void stopListening();
    [[nodiscard]] juce::String currentPauseReason() const;
    [[nodiscard]] const Nudge& nudgeFor(int goal) const;
    void mousePressed(juce::Point<int>);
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
    UsageLog* usage = nullptr;
    double startedAt = 0.0, goalSince = 0.0, lastActivity = 0.0, lastInput = 0.0;
    bool listeningToInput = false;
    int tipsThisGoal = 0;
    bool walkthroughThisGoal = false, nudgedTip = false, nudgedShowMe = false;
    int missedClicks = 0, missedStep = -1;
    juce::String notice, paused;
    double noticeUntil = 0.0;
    int seenLost = -1, seenSwitches = 0;
    int listening = -1;
    juce::String keyLanguage = "de";
    /** A picture, animation or poster for the sidebar, loaded once per file. */
    [[nodiscard]] const SidebarContent::Media& cachedMedia(const juce::File& file);
    void fillMedia(std::vector<SidebarContent::Media>&, const juce::File& image, const juce::String& alt, const Video&);
    std::map<juce::String, SidebarContent::Media> mediaCache;
};
} // namespace tutorial
