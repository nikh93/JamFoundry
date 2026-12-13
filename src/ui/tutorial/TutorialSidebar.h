#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "GifDecoder.h"
#include "RichText.h"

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
        juce::String note;         // the goal's "reached" text (with marks), under its title
    };
    /** A picture, an animation or a video's poster under a text. */
    struct Media
    {
        juce::Image image;                              // the picture; an animation's first frame; a video's poster
        std::shared_ptr<const GifAnimation> animation;  // set: played in a loop
        juce::String alt;
        juce::File video;                               // set: the poster has a play button that opens this file
        bool operator==(const Media& other) const { return image == other.image && animation == other.animation && alt == other.alt && video == other.video; }
    };

    juce::String title, intro;
    std::vector<GoalRow> goals;
    int reached = 0;
    // The current goal.
    juce::String goalText;
    std::vector<juce::StringArray> keys;   // key caps per combination ("Strg", "T")
    std::vector<Media> media;              // of the goal: its image, then its video
    bool confirmable = false;              // the goal ends with "Weiter"
    juce::StringArray listen;              // labels of the examples to listen to
    int listening = -1;                    // the one playing
    juce::String manualSection;
    juce::StringArray extras, extraFiles;  // labels and file names of the goal's extras (a button each)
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
    std::vector<Media> stepMedia;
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

    std::function<void()> onTip, onShowMe, onSkip, onNext, onStop, onClose, onRestart, onGoBack, onFoldChanged, onManual, onNextTutorial, onConfirm;
    /** A link in a text was clicked (the address; the app asks before it opens it). */
    std::function<void(const juce::String&)> onLink;
    /** The poster of a video was clicked. */
    std::function<void(const juce::File&)> onVideo;
    std::function<void(int)> onListen;   // the example's index; again while it plays: stop
    std::function<void(int)> onExtra;    // the index among the goal's extras: show it in the file manager

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    [[nodiscard]] bool animationsPaused() const noexcept { return animationPaused; }
    /** The same as the pause button. */
    void setAnimationsPaused(bool);

private:
    struct Block
    {
        juce::Rectangle<float> area;
        RichText rich;
    };
    struct MediaSlot
    {
        juce::Rectangle<int> area;
        const SidebarContent::Media* media = nullptr;
    };
    struct AnimationClock final : juce::Timer
    {
        std::function<void()> tick;
        void timerCallback() override { tick(); }
    };
    void timerCallback() override;
    void layoutContent();
    /** `marked`: the text has marks (bold, links …); otherwise it is shown as it is. */
    Block paragraph(const juce::String&, float height, juce::Colour, int x, int& y, int width, bool bold = false, bool marked = false);
    /** The media of a card from y on: pictures, animations and posters, each with its alt text. */
    void mediaBlock(const std::vector<SidebarContent::Media>&, int x, int& y, int width);
    void updateAnimationClock();
    void advanceAnimations();
    /** Key caps in a row from x; returns the row's height. */
    int keyRow(const std::vector<juce::StringArray>&, int x, int y, int width);
    [[nodiscard]] int px(float value) const { return juce::roundToInt(value * scale); }

    SidebarContent shown;
    bool folded = false, floating = false;
    float scale = 1.0f;
    juce::TextButton tipButton, showButton, skipButton, nextButton, stopButton, closeButton, foldButton, doneButton, manualButton, nextTutorialButton,
        confirmButton, pauseButton, restartButton, backButton;
    juce::OwnedArray<juce::TextButton> listenButtons, extraButtons;
    /** A row of buttons from y (wrapping), one per text; y moves below it. */
    void buttonRow(juce::OwnedArray<juce::TextButton>&, const juce::StringArray& texts, int x, int& y, int width, int height);
    // Painted layout.
    juce::Rectangle<int> header, goalCard, stepCard, outroCard, noticeCard;
    std::vector<MediaSlot> slots;
    AnimationClock animationClock;
    bool animationPaused = false;
    double animationMs = 0.0, lastClockMs = 0.0;
    int shownFrameSum = -1;
    struct Cap { juce::Rectangle<float> area; juce::String text; };
    std::vector<Cap> caps;
    float pulse = 0.0f;
    std::vector<Block> texts;
    std::vector<std::pair<juce::Rectangle<float>, SidebarContent::GoalState>> marks;
    std::vector<juce::Rectangle<int>> tipCards;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TutorialSidebar)
};
} // namespace tutorial
