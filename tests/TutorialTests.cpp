#include <juce_core/juce_core.h>

#include "ui/tutorial/Guide.h"
#include "ui/tutorial/Tutorials.h"

namespace
{
using namespace tutorial;

struct FakeProbe final : Probe
{
    juce::String currentView = "rig";
    SoundState soundState;
    daw::ArrangementState state;
    Transport transportState;
    juce::StringArray shown;

    juce::String view() const override { return currentView; }
    const SoundState& sound() const override { return soundState; }
    const daw::ArrangementState& arrangement() const override { return state; }
    Transport transport() const override { return transportState; }
    bool isShowing(const juce::String& anchor) const override { return shown.contains(anchor); }
};

struct FakeAnchors final : AnchorResolver
{
    std::map<juce::String, juce::Rectangle<int>> where;
    std::optional<juce::Rectangle<int>> screenBounds(const juce::String& anchor) const override
    {
        const auto found = where.find(anchor);
        return found == where.end() ? std::nullopt : std::optional<juce::Rectangle<int>>(found->second);
    }
};

struct FakeActions final : ActionRunner
{
    juce::StringArray ran;
    std::function<void(const juce::String&)> effect;
    bool run(const juce::String& action) override
    {
        ran.add(action);
        if (effect)
            effect(action);
        return true;
    }
};

Goal goal(const juce::String& id, Condition done, bool optional = false)
{
    Goal result;
    result.id = id;
    result.title = id;
    result.done = std::move(done);
    result.optional = optional;
    return result;
}

Hint hint(const juce::String& anchor, Advance advance)
{
    Hint result;
    result.anchor = anchor;
    result.caption = "caption " + anchor;
    result.advance = advance;
    return result;
}
} // namespace

class TutorialTests final : public juce::UnitTest
{
public:
    TutorialTests() : juce::UnitTest("Tutorial", "Tutorial") {}

    void runTest() override
    {
        conditions();
        goals();
        walkthroughs();
        builtins();
    }

private:
    void conditions()
    {
        beginTest("Conditions remember where they began");
        FakeProbe probe;
        std::map<juce::String, int> events;
        const Context context(probe, events);

        auto amp = when::changed([](const Context& c) { return c.sound().ampId; });
        probe.soundState.ampId = "a";
        amp.start(context);
        expect(! amp.holds(context), "unchanged right after begin");
        probe.soundState.ampId = "b";
        expect(amp.holds(context), "a different amp counts");
        probe.soundState.ampId = "a";
        expect(! amp.holds(context), "back to the start value is no change");

        auto saved = when::event("sound.savedAs", 2);
        events["sound.savedAs"] = 3;
        saved.start(context);
        expect(! saved.holds(context), "events before begin do not count");
        events["sound.savedAs"] = 4;
        expect(! saved.holds(context));
        events["sound.savedAs"] = 5;
        expect(saved.holds(context), "two events after begin");

        auto rig = when::state([](const Context& c) { return c.view() == "rig"; });
        auto window = when::showing("jamtrack.generate");
        expect(when::any({ rig, window }).holds(context));
        expect(! when::all({ rig, window }).holds(context));
        probe.shown.add("jamtrack.generate");
        expect(when::all({ rig, window }).holds(context));
        expect(! when::all({}).holds(context), "an empty all() is never reached by accident");
        expect(! when::never().holds(context));

        expect(splitAction("open:block:drive") == std::pair<juce::String, juce::String>("open", "block:drive"));
        expect(splitAction("view") == std::pair<juce::String, juce::String>("view", ""));
        expect(splitAnchor("chain/drive") == std::pair<juce::String, juce::String>("chain", "drive"));
        expect(splitAnchor("menu:A/B") == std::pair<juce::String, juce::String>("menu:A/B", ""));
        expectEquals(menuItemOf("menu:Return-Spur"), juce::String("Return-Spur"));
        expect(menuItemOf("arrangement.record").isEmpty());
        expect(menuItemMatches(text("Return-Spur (Send-Effekt: Hall, Delay …)"), "Return-Spur"));
        expect(menuItemMatches("Audiospur mit Live-Rig (bearbeitet)\tStrg+T", "Audiospur mit Live-Rig (bearbeitet)"));
        expect(! menuItemMatches("Audiospur\tReturn-Spur", "Return-Spur"), "the shortcut text is not matched");
        expect(! menuItemMatches("Return-Spur", ""));
    }

    void goals()
    {
        beginTest("Goals are reached in any order and stay reached");
        FakeProbe probe;
        Guide guide;
        Tutorial tutorial;
        tutorial.goals.push_back(goal("view", when::state([](const Context& c) { return c.view() == "arrangement"; })));
        tutorial.goals.push_back(goal("drive", when::state([](const Context& c) { return ! c.sound().driveBypassed; })));
        tutorial.goals.push_back(goal("saved", when::event("sound.savedAs")));
        guide.start(tutorial, probe);
        expectEquals(guide.currentGoal(), 0);
        expect(! guide.tick(probe), "nothing reached yet");

        probe.soundState.driveBypassed = false; // the second goal first
        expect(guide.tick(probe));
        expect(guide.state(1) == Guide::GoalState::reached);
        expectEquals(guide.currentGoal(), 0, "the first goal is still the current one");
        probe.soundState.driveBypassed = true;  // an undo does not take it back
        guide.tick(probe);
        expect(guide.state(1) == Guide::GoalState::reached);

        probe.currentView = "arrangement";
        guide.tick(probe);
        expectEquals(guide.currentGoal(), 2, "the reached goal is passed by");
        expectEquals(guide.numReached(), 2);
        expect(! guide.isFinished());
        guide.post("sound.savedAs");
        guide.tick(probe);
        expect(guide.isFinished());
        expectEquals(guide.currentGoal(), -1);
        expectEquals(guide.lastReached(), 2);

        beginTest("Goals already reached at the start are ticked off at once");
        Guide early;
        probe.currentView = "arrangement";
        early.start(tutorial, probe);
        early.tick(probe);
        expect(early.state(0) == Guide::GoalState::reached);
        expectEquals(early.currentGoal(), 1);

        beginTest("Optional goals do not hold up the tutorial; skipping moves on");
        FakeProbe second;
        Tutorial optional;
        optional.goals.push_back(goal("extra", when::never(), true));
        optional.goals.push_back(goal("drive", when::state([](const Context& c) { return ! c.sound().driveBypassed; })));
        optional.goals.push_back(goal("last", when::never()));
        Guide guided;
        guided.start(optional, second);
        expectEquals(guided.currentGoal(), 0);
        second.soundState.driveBypassed = false;
        guided.tick(second);
        expect(guided.state(0) == Guide::GoalState::skipped, "an optional goal before a reached one is passed by");
        expectEquals(guided.currentGoal(), 2);
        guided.skipGoal();
        expect(guided.isFinished(), "a skipped goal counts as dealt with");

        beginTest("A goal that begins when current compares with that moment");
        FakeProbe third;
        Tutorial later;
        later.goals.push_back(goal("first", when::event("go")));
        auto tracks = goal("tracks", when::changed([](const Context& c) { return c.arrangement().tracks.size(); }));
        tracks.beginsWhenCurrent = true;
        later.goals.push_back(tracks);
        Guide sequence;
        sequence.start(later, third);
        third.state.tracks.push_back(daw::edit::makeTrack(third.state, "one"));
        sequence.tick(third);
        expect(sequence.state(1) == Guide::GoalState::open, "not checked before it is current");
        sequence.post("go");
        sequence.tick(third);
        expectEquals(sequence.currentGoal(), 1);
        sequence.tick(third);
        expect(sequence.state(1) == Guide::GoalState::open, "the track added earlier does not count");
        third.state.tracks.push_back(daw::edit::makeTrack(third.state, "two"));
        sequence.tick(third);
        expect(sequence.isFinished());

        beginTest("Tips are shown one at a time, per goal");
        Tutorial tipped;
        auto first = goal("a", when::event("a"));
        first.tips = { "one", "two" };
        tipped.goals.push_back(first);
        tipped.goals.push_back(goal("b", when::never()));
        Guide tipping;
        FakeProbe fourth;
        tipping.start(tipped, fourth);
        expect(tipping.hasMoreTips());
        expect(tipping.nextTip());
        expect(tipping.nextTip());
        expect(! tipping.nextTip());
        expectEquals(tipping.tipsShown(), 2);
        tipping.post("a");
        tipping.tick(fourth);
        expectEquals(tipping.tipsShown(), 0, "a new goal starts without tips");
        expect(! tipping.hasMoreTips());
    }

    void walkthroughs()
    {
        FakeProbe probe;
        std::map<juce::String, int> events;
        const Context context(probe, events);
        FakeAnchors anchors;
        FakeActions actions;

        beginTest("A walkthrough runs its actions, waits for the anchor and moves on with a click");
        auto add = hint("arrangement.addTrack", Advance::click);
        add.before = { "view:arrangement" };
        auto entry = hint("menu:Return-Spur", Advance::condition);
        entry.before = { "menu:addTrack" };
        entry.until = when::state([&](const Context&) { return probe.state.tracks.size() == 1; });
        actions.effect = [&](const juce::String& action)
        {
            if (action == "view:arrangement")
                probe.currentView = "arrangement";
        };
        Walkthrough walk;
        walk.start({ add, entry });
        expect(walk.isRunning());
        walk.tick(context, anchors, actions, 0.0);
        expect(actions.ran == juce::StringArray { "view:arrangement" });
        expect(walk.phase() == Walkthrough::Phase::waiting, "the button is not on screen yet");
        anchors.where["arrangement.addTrack"] = { 100, 100, 60, 24 };
        walk.tick(context, anchors, actions, 100.0);
        expect(walk.phase() == Walkthrough::Phase::showing);
        expect(walk.bounds() == std::optional<juce::Rectangle<int>>({ 100, 100, 60, 24 }));
        expect(! walk.clicked({ 10, 10 }), "a click elsewhere does nothing");
        expect(walk.clicked({ 110, 110 }));
        expectEquals(walk.index(), 0, "the click takes effect on the next tick");
        walk.tick(context, anchors, actions, 200.0);
        expectEquals(walk.index(), 1);
        expect(actions.ran == juce::StringArray { "view:arrangement", "menu:addTrack" });

        beginTest("An anchor that does not show is given up after the timeout");
        walk.tick(context, anchors, actions, 200.0 + Walkthrough::anchorTimeoutMs - 1.0);
        expect(walk.phase() == Walkthrough::Phase::waiting);
        walk.tick(context, anchors, actions, 200.0 + Walkthrough::anchorTimeoutMs);
        expect(walk.phase() == Walkthrough::Phase::showing);
        expect(walk.anchorMissing());
        expect(! walk.bounds().has_value());
        probe.state.tracks.push_back(daw::edit::makeTrack(probe.state, "Hall"));
        walk.tick(context, anchors, actions, 5000.0);
        expect(walk.phase() == Walkthrough::Phase::finished, "the condition moved it on, past the last hint");

        beginTest("Hints already done are left out; next and time move on");
        probe.currentView = "rig";
        auto done = hint("tabs/arrangement", Advance::click);
        done.skipIf = when::state([](const Context& c) { return c.view() == "rig"; });
        auto look = hint("jamtrack.style", Advance::next);
        auto wait = hint("jamtrack.scope", Advance::time);
        wait.holdMs = 1000;
        anchors.where["jamtrack.style"] = { 0, 0, 10, 10 };
        anchors.where["jamtrack.scope"] = { 0, 20, 10, 10 };
        Walkthrough second;
        second.start({ done, look, wait });
        second.tick(context, anchors, actions, 0.0);
        expectEquals(second.index(), 1, "the skipped hint is left out");
        expect(second.needsNextButton());
        second.tick(context, anchors, actions, 10000.0);
        expectEquals(second.index(), 1, "a next hint waits for the button");
        second.next();
        second.tick(context, anchors, actions, 10000.0);
        expectEquals(second.index(), 2);
        expect(! second.needsNextButton());
        second.tick(context, anchors, actions, 10999.0);
        expectEquals(second.index(), 2);
        second.tick(context, anchors, actions, 11000.0);
        expect(second.phase() == Walkthrough::Phase::finished);

        beginTest("The lit area follows its control; stop ends it");
        Walkthrough third;
        third.start({ hint("jamtrack.style", Advance::next) });
        third.tick(context, anchors, actions, 0.0);
        anchors.where["jamtrack.style"] = { 50, 50, 10, 10 };
        expect(third.tick(context, anchors, actions, 33.0));
        expect(third.bounds() == std::optional<juce::Rectangle<int>>({ 50, 50, 10, 10 }));
        third.stop();
        expect(! third.isRunning());
        expect(third.hint() == nullptr);
    }

    void builtins()
    {
        beginTest("Built-in tutorials are complete");
        juce::StringArray ids;
        for (const auto& tutorial : builtinTutorials())
        {
            expect(! ids.contains(tutorial.id), "unique tutorial id " + tutorial.id);
            ids.add(tutorial.id);
            expect(tutorial.title.isNotEmpty() && tutorial.intro.isNotEmpty() && tutorial.outro.isNotEmpty());
            expect(! tutorial.goals.empty());
            juce::StringArray goalIds;
            for (const auto& goal : tutorial.goals)
            {
                expect(! goalIds.contains(goal.id), "unique goal id " + goal.id);
                goalIds.add(goal.id);
                expect(goal.title.isNotEmpty() && goal.text.isNotEmpty(), goal.id);
                expect(static_cast<bool>(goal.done.test), "goal " + goal.id + " can be reached");
                expect(! goal.tips.empty(), "goal " + goal.id + " has tips");
                expect(! goal.walkthrough.empty(), "goal " + goal.id + " has a walkthrough");
                for (const auto& step : goal.walkthrough)
                {
                    expect(step.anchor.isNotEmpty() && step.caption.isNotEmpty(), goal.id);
                    expect(step.advance != Advance::condition || step.until.has_value(), goal.id + ": a condition to move on");
                }
            }
        }
        expect(findTutorial("tour").has_value());
        expect(! findTutorial("nothing").has_value());

        beginTest("The tour is reached with the app's state and events");
        FakeProbe probe;
        Guide guide;
        guide.start(tour(), probe);
        probe.currentView = "arrangement";
        probe.soundState.driveBypassed = false;
        guide.tick(probe);
        expectEquals(guide.currentGoal(), 2);
        guide.tick(probe);
        auto hall = daw::edit::makeTrack(probe.state, "Hall");
        hall.returnSlot = 0;
        probe.state.tracks.push_back(hall);
        guide.tick(probe);
        expectEquals(guide.currentGoal(), 3);
        probe.shown.add("jamtrack.generate");
        guide.post("window.opened:jamTrack");
        guide.tick(probe);
        expectEquals(guide.currentGoal(), 3, "still open while the window is");
        probe.shown.clear();
        guide.tick(probe);
        expect(guide.isFinished());
    }
};

static TutorialTests tutorialTests;
