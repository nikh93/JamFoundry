#pragma once

#include "TutorialModel.h"

namespace tutorial
{
/** Runs a tutorial: which goals are reached, which one is current, the tips
    shown for it. Goals stay reached once they are (an undo does not take them
    back), and a goal is checked from the start of the tutorial on, so what the
    user already did is ticked off at once. No components: tick() is called
    from a timer with the app's state. */
class Guide
{
public:
    enum class GoalState { open, reached, skipped };

    /** Starts a tutorial. With the progress of an earlier session, its goals
        count as reached and its remembered tracks are known again; goals whose
        needs are not met are skipped. */
    void start(Tutorial, const Probe&, const Progress& resume = {});
    /** Reached goals and remembered tracks now. */
    [[nodiscard]] Progress progress() const;
    void stop();
    [[nodiscard]] bool isActive() const noexcept { return active; }
    [[nodiscard]] const Tutorial& tutorial() const noexcept { return current; }

    /** Records an event ("sound.savedAs"); conditions count them per goal. */
    void post(const juce::String& event);

    /** Checks the goals; true if a goal was reached (or the current one changed). */
    bool tick(const Probe&);

    /** The goal the sidebar describes; -1 when the tutorial is finished. */
    [[nodiscard]] int currentGoal() const noexcept;
    [[nodiscard]] GoalState state(int goal) const;
    [[nodiscard]] int numGoals() const noexcept { return static_cast<int>(current.goals.size()); }
    [[nodiscard]] int numReached() const noexcept;
    /** Every required goal is reached or skipped. */
    [[nodiscard]] bool isFinished() const noexcept;
    /** The last goal that was reached by tick() (for the confirmation), -1 if none yet. */
    [[nodiscard]] int lastReached() const noexcept { return lastReachedGoal; }
    /** The last goal that was lost again (its lostIf held), -1 if none. */
    [[nodiscard]] int lastLost() const noexcept { return lastLostGoal; }
    /** How often another project was opened during the tutorial. */
    [[nodiscard]] int projectSwitches() const noexcept { return switches; }

    /** Leaves the current goal open and moves on. */
    void skipGoal();
    /** "Weiter" on a goal that is confirmed by the user: it is reached. False if the current goal is not one. */
    bool confirmGoal(const Probe&);

    /** Tips of the current goal shown so far. */
    [[nodiscard]] int tipsShown() const noexcept { return tips; }
    [[nodiscard]] bool hasMoreTips() const;
    /** Shows the next tip; false when there are none left. */
    bool nextTip();

    /** The ids of the goals reached so far (the progress to keep). */
    [[nodiscard]] juce::StringArray reachedIds() const;
    /** The ids of the required goals that are skipped now. */
    [[nodiscard]] juce::StringArray skippedIds() const;
    /** Tracks added and remembered during the tutorial. */
    [[nodiscard]] const Memory& tutorialMemory() const noexcept { return memory; }

    /** What conditions see: the app, the events posted during the tutorial and its memory. */
    [[nodiscard]] Context context(const Probe& probe) const { return { probe, totals, &memory }; }

private:
    void begin(int goal, const Probe&);
    void reach(int goal, const Probe&);
    void updateCurrent(const Probe&);
    void remember(int goal, const Probe&);
    void lose(int goal, const Probe&);
    void projectSwitched(const Probe&);

    Tutorial current;
    bool active = false;
    std::vector<GoalState> states;
    std::vector<bool> begun;
    std::vector<bool> needsChecked;   // the goal's requirements were checked since it was last open
    std::map<juce::String, int> totals;
    Memory memory;
    int currentIndex = -1;
    int tips = 0;
    int lastReachedGoal = -1;
    int lastLostGoal = -1;
    juce::String project;
    int switches = 0;
};

/** A walkthrough ("Zeig es mir") of one goal: its hints one after another.
    Before a hint it runs the hint's actions (open a view, a window, a menu),
    then waits until the hint's anchor shows (windows open asynchronously) -
    at most anchorTimeoutMs; an anchor that does not show leaves the caption in
    the sidebar alone. Hints whose skipIf already holds are left out. */
class Walkthrough
{
public:
    static constexpr double anchorTimeoutMs = 3000.0;

    enum class Phase { idle, waiting, showing, finished };

    void start(std::vector<Hint>);
    void stop();
    [[nodiscard]] Phase phase() const noexcept { return currentPhase; }
    [[nodiscard]] bool isRunning() const noexcept { return currentPhase == Phase::waiting || currentPhase == Phase::showing; }

    /** Moves on as far as the state allows; true if what is shown changed. */
    bool tick(const Context&, const AnchorResolver&, ActionRunner&, double nowMs);
    /** A mouse press anywhere (screen coordinates): advances a click hint whose anchor it hits. */
    bool clicked(juce::Point<int> screenPosition);
    /** "Weiter". */
    void next();

    [[nodiscard]] const Hint* hint() const;
    /** The current hint's anchor as Anchors knows it ("track.arm/<uuid>"); empty without one. */
    [[nodiscard]] const juce::String& anchor() const noexcept { return anchorName; }
    [[nodiscard]] int index() const noexcept { return position; }
    [[nodiscard]] int count() const noexcept { return static_cast<int>(hints.size()); }
    /** Where the current hint's anchor is; empty while waiting or when it did not show. */
    [[nodiscard]] std::optional<juce::Rectangle<int>> bounds() const { return anchorBounds; }
    /** The anchor did not show in time: the caption is in the sidebar only. */
    [[nodiscard]] bool anchorMissing() const noexcept { return missing; }
    /** The current hint needs "Weiter" (its own choice, or its anchor is missing). */
    [[nodiscard]] bool needsNextButton() const;

private:
    void advance();

    std::vector<Hint> hints;
    Phase currentPhase = Phase::idle;
    int position = 0;
    bool entering = false;
    bool moveOn = false;
    bool missing = false;
    double startedAt = 0.0, shownAt = 0.0;
    std::optional<juce::Rectangle<int>> anchorBounds;
    juce::String anchorName;
};
} // namespace tutorial
