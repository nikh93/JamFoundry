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
    juce::StringArray tips;
    bool moreTips = false;
    bool canShow = false;          // it has a walkthrough
    // A running walkthrough.
    bool showing = false;
    int step = 0, steps = 0;
    juce::String stepCaption;
    bool stepNeedsNext = false;
    bool stepOffScreen = false;    // its control is not on screen: the caption is only here
    bool finished = false;
    juce::String outro;

    bool operator==(const SidebarContent&) const;
};

/** The tutorial's panel at the right edge: the task, the goals with their
    state, the current goal with "Tipp", "Zeig es mir" and "Überspringen",
    and the steps of a running walkthrough. Never takes the keyboard focus, so
    the app's keys keep working. Folds to a narrow strip. */
class TutorialSidebar final : public juce::Component
{
public:
    static constexpr int width = 340, foldedWidth = 36;

    TutorialSidebar();

    void setContent(const SidebarContent&);
    [[nodiscard]] const SidebarContent& content() const noexcept { return shown; }
    void setFolded(bool);
    [[nodiscard]] bool isFolded() const noexcept { return folded; }
    /** Over the app instead of beside it (narrow windows): drawn with a shadow. */
    void setFloating(bool);

    std::function<void()> onTip, onShowMe, onSkip, onNext, onStop, onClose, onFoldChanged;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    struct Block
    {
        juce::Rectangle<float> area;
        juce::TextLayout layout;
    };
    void layoutContent();
    Block paragraph(const juce::String&, float height, juce::Colour, int x, int& y, int width, bool bold = false);

    SidebarContent shown;
    bool folded = false, floating = false;
    juce::TextButton tipButton, showButton, skipButton, nextButton, stopButton, closeButton, foldButton, doneButton;
    // Painted layout.
    juce::Rectangle<int> header, goalCard, stepCard, outroCard;
    std::vector<Block> texts;
    std::vector<std::pair<juce::Rectangle<float>, SidebarContent::GoalState>> marks;
    std::vector<juce::Rectangle<int>> tipCards;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TutorialSidebar)
};
} // namespace tutorial
