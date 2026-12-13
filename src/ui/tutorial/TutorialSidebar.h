#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace tutorial
{
/** What the sidebar shows; the host fills it from the guide and the walkthrough. */
struct SidebarContent
{
    enum class GoalState { open, current, reached, skipped };
    struct GoalRow
    {
        juce::String title;
        GoalState state = GoalState::open;
        bool optional = false;
        bool justReached = false;  // reached a moment ago: confirmed in its row
    };

    juce::String title, intro;
    std::vector<GoalRow> goals;
    int reached = 0;
    // The current goal.
    juce::String goalText;
    std::vector<juce::StringArray> keys;   // key caps per combination ("Strg", "T")
    juce::Image image;
    juce::String imageText;
    juce::StringArray listen;              // labels of the examples to listen to
    int listening = -1;                    // the one playing
    juce::String manualSection;
    juce::StringArray tips;
    bool moreTips = false;
    bool canShow = false;          // it has a walkthrough
    bool nudgeTip = false, nudgeShowMe = false; // help offers itself
    /** A note above the current goal: a goal lost again, another project, a pause, a reload. */
    juce::String notice;
    bool paused = false;           // a dialog is open: the walkthrough waits
    // A running walkthrough.
    bool showing = false;
    int step = 0, steps = 0;
    juce::String stepCaption;
    std::vector<juce::StringArray> stepKeys;
    bool stepNeedsNext = false;
    bool stepOffScreen = false;    // its control is not on screen: the caption is only here
    bool finished = false;
    /** "Tutorial neu beginnen" is offered; "Zurück zum letzten Ziel" only where a checkpoint exists. */
    bool canRestart = false, canGoBack = false;
    juce::String outro;
    juce::StringArray skipped;     // finished: the titles of the required goals left out
    juce::String nextTutorial;     // finished: the title of the one recommended next

    bool operator==(const SidebarContent&) const;
};

/** The tutorial's panel at the right edge: the task, the goals with their
    state, the current goal with "Tipp", "Zeig es mir" and "Überspringen",
    and the steps of a running walkthrough. Never takes the keyboard focus, so
    the app's keys keep working. Folds to a narrow strip. */
class TutorialSidebar final : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseWidth = 340, foldedWidth = 36;

    TutorialSidebar();

    void setContent(const SidebarContent&);
    [[nodiscard]] const SidebarContent& content() const noexcept { return shown; }
    void setFolded(bool);
    [[nodiscard]] bool isFolded() const noexcept { return folded; }
    /** Over the app instead of beside it (narrow windows): drawn with a shadow. */
    void setFloating(bool);
    /** Larger text (1 = normal): the sidebar grows with it. */
    void setTextScale(float);
    [[nodiscard]] float textScale() const noexcept { return scale; }
    [[nodiscard]] int preferredWidth() const noexcept { return juce::roundToInt(static_cast<float>(baseWidth) * scale); }

    std::function<void()> onTip, onShowMe, onSkip, onNext, onStop, onClose, onRestart, onGoBack, onFoldChanged, onManual, onNextTutorial;
    std::function<void(int)> onListen;   // the example's index; again while it plays: stop

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    struct Block
    {
        juce::Rectangle<float> area;
        juce::TextLayout layout;
    };
    void timerCallback() override;
    void layoutContent();
    Block paragraph(const juce::String&, float height, juce::Colour, int x, int& y, int width, bool bold = false);
    /** Key caps in a row from x; returns the row's height. */
    int keyRow(const std::vector<juce::StringArray>&, int x, int y, int width);
    [[nodiscard]] int px(float value) const { return juce::roundToInt(value * scale); }

    SidebarContent shown;
    bool folded = false, floating = false;
    float scale = 1.0f;
    juce::TextButton tipButton, showButton, skipButton, nextButton, stopButton, closeButton, foldButton, doneButton, manualButton, nextTutorialButton, restartButton, backButton;
    juce::OwnedArray<juce::TextButton> listenButtons;
    // Painted layout.
    juce::Rectangle<int> header, goalCard, stepCard, outroCard, noticeCard, imageArea;
    struct Cap { juce::Rectangle<float> area; juce::String text; };
    std::vector<Cap> caps;
    float pulse = 0.0f;
    std::vector<Block> texts;
    std::vector<std::pair<juce::Rectangle<float>, SidebarContent::GoalState>> marks;
    std::vector<juce::Rectangle<int>> tipCards;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TutorialSidebar)
};
} // namespace tutorial
