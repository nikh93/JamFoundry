#include <juce_core/juce_core.h>

#include "ui/tutorial/Guide.h"
#include "ui/tutorial/TutorialFormat.h"
#include "ui/tutorial/TutorialManager.h"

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
    int selected = -1;
    bool input = false;

    juce::String view() const override { return currentView; }
    int selectedTrack() const override { return selected; }
    bool audioInput() const override { return input; }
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
        references();
        format();
        files();
        manager();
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
        expect(splitAnchor("chain.block/drive") == std::pair<juce::String, juce::String>("chain.block", "drive"));
        expect(splitAnchor("arrangement.record") == std::pair<juce::String, juce::String>("arrangement.record", ""));
        expect(menuItemMatches(text("Return-Spur (Send-Effekt: Hall, Delay …)"), "Return-Spur"));
        expect(menuItemMatches("Speichern\tStrg+S", "Speichern", true));
        expect(! menuItemMatches(text("Speichern unter …\tStrg+Umschalt+S"), "Speichern", true), "exact entries do not match longer ones");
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

    static juce::String tutorialJson(const juce::String& goals, const juce::String& extra = {})
    {
        return R"({"format":1,"id":"t","version":1,"language":"de","title":"T","chapter":"C","order":1,"intro":"I","outro":"O",)"
             + extra + R"("goals":[)" + goals + "]}";
    }

    static juce::String goalJson(const juce::String& id, const juce::String& done, const juce::String& more = {})
    {
        return R"({"id":")" + id + R"(","title":"G","text":"X","optional":false,"baseline":"tutorialStart","tips":["t"],"done":)" + done + more + "}";
    }

    static bool has(const Loaded& loaded, const juce::String& code, const juce::String& path = {})
    {
        return std::any_of(loaded.diagnostics.begin(), loaded.diagnostics.end(),
                           [&](const Diagnostic& d) { return d.code == code && (path.isEmpty() || d.path == path); });
    }

    void expectProblem(const juce::String& json, const juce::String& code, const juce::String& path)
    {
        const auto loaded = parseTutorial(json);
        expect(! loaded.ok(), code + " makes the file invalid");
        juce::StringArray found;
        for (const auto& d : loaded.diagnostics)
            found.add(d.code + "@" + d.path);
        expect(has(loaded, code, path), "expected " + code + "@" + path + ", got " + found.joinIntoString(", "));
    }

    void references()
    {
        beginTest("Track selections and concrete anchors");
        FakeProbe probe;
        auto audio = daw::edit::makeTrack(probe.state, "Gitarre");
        auto drum = daw::edit::makeTrack(probe.state, "Drums");
        drum.drums = true;
        auto midi = daw::edit::makeTrack(probe.state, "Keys");
        midi.midi = true;
        auto hall = daw::edit::makeTrack(probe.state, "Hall");
        hall.returnSlot = 0;
        probe.state.tracks = { audio, drum, midi, hall };
        Memory memory;
        memory.observe(probe.state, true);
        const std::map<juce::String, int> none;
        const Context context(probe, none, &memory);
        const auto pick = [&](TrackSelection selection) { const auto* t = context.track(selection); return t != nullptr ? t->name : juce::String("-"); };
        TrackSelection selection;
        selection.by = TrackSelection::By::index;
        selection.index = 2;
        expectEquals(pick(selection), juce::String("Drums"));
        selection.index = 9;
        expectEquals(pick(selection), juce::String("-"));
        selection.by = TrackSelection::By::firstOfKind;
        selection.kind = "midi";
        expectEquals(pick(selection), juce::String("Keys"));
        selection.by = TrackSelection::By::returnSlot;
        selection.slot = 0;
        expectEquals(pick(selection), juce::String("Hall"));
        selection.by = TrackSelection::By::selected;
        expectEquals(pick(selection), juce::String("-"), "nothing selected");
        probe.selected = 0;
        expectEquals(pick(selection), juce::String("Gitarre"));
        selection.by = TrackSelection::By::added;
        expectEquals(pick(selection), juce::String("-"), "tracks of the start are not added ones");
        auto second = daw::edit::makeTrack(probe.state, "Zweite");
        probe.state.tracks.push_back(second);
        memory.observe(probe.state, false);
        expectEquals(pick(selection), juce::String("Zweite"));
        memory.remembered["meine"] = audio.id;
        selection.by = TrackSelection::By::remembered;
        selection.name = "meine";
        expectEquals(pick(selection), juce::String("Gitarre"));

        AnchorRef arm("track.arm");
        arm.selection.track = selection;
        expectEquals(context.concreteAnchor(arm), "track.arm/" + audio.id.toString());
        arm.selection.track->name = "unbekannt";
        expectEquals(context.concreteAnchor(arm), juce::String("track.arm/-"));
        AnchorRef block("chain.block");
        block.selection.values["block"] = "drive";
        expectEquals(context.concreteAnchor(block), juce::String("chain.block/drive"));
        expectEquals(context.concreteAnchor(AnchorRef("arrangement.play")), juce::String("arrangement.play"));

        beginTest("Goals remember tracks, keep earlier progress and skip goals they cannot do");
        FakeProbe app;
        Tutorial tutorial;
        auto made = goal("made", when::changed([](const Context& c) { return c.arrangement().tracks.size(); }));
        made.remember.push_back({ "neu", [] { TrackSelection s; s.by = TrackSelection::By::added; return s; }() });
        tutorial.goals.push_back(goal("done-before", when::never()));
        tutorial.goals.push_back(std::move(made));
        auto plugin = goal("plugin", when::never());
        plugin.needs.push_back({ when::state([](const Context& c) { return c.app.hasPlugin("Ton Tuner"); }), "Ton Tuner fehlt" });
        tutorial.goals.push_back(std::move(plugin));
        tutorial.goals.push_back(goal("last", when::never()));
        Guide guide;
        guide.start(tutorial, app, { { "done-before" }, {}, false });
        expect(guide.state(0) == Guide::GoalState::reached, "progress of an earlier session");
        expect(guide.state(2) == Guide::GoalState::skipped, "a goal whose needs are not met");
        expectEquals(guide.currentGoal(), 1);
        app.state.tracks.push_back(daw::edit::makeTrack(app.state, "Neu"));
        guide.tick(app);
        expectEquals(guide.currentGoal(), 3);
        const auto remembered = guide.tutorialMemory().remembered.find("neu");
        expect(remembered != guide.tutorialMemory().remembered.end() && remembered->second == app.state.tracks.back().id);
        expect(guide.reachedIds() == juce::StringArray { "done-before", "made" });

        Guide resumed;
        resumed.start(tutorial, app, guide.progress());
        expect(resumed.state(1) == Guide::GoalState::reached);
        expect(resumed.tutorialMemory().remembered.count("neu") == 1
                   && resumed.tutorialMemory().remembered.at("neu") == app.state.tracks.back().id,
               "a resumed tutorial knows its remembered tracks again");

        beginTest("A step's route runs only when its anchor is not on screen; goalDone waits for the goal");
        FakeAnchors anchors;
        FakeActions actions;
        const Context plain(app, none);
        Hint routed = hint("jamtrack.style", Advance::goalDone);
        routed.route = { "view:arrangement", "open:jamTrack" };
        Walkthrough walk;
        walk.start({ routed });
        walk.tick(plain, anchors, actions, 0.0);
        expect(actions.ran == juce::StringArray { "view:arrangement", "open:jamTrack" });
        anchors.where["jamtrack.style"] = { 0, 0, 10, 10 };
        walk.tick(plain, anchors, actions, 100.0);
        expectEquals(walk.anchor(), juce::String("jamtrack.style"));
        walk.tick(plain, anchors, actions, 100000.0);
        expect(walk.isRunning() && walk.index() == 0, "goalDone never moves on by itself");
        actions.ran.clear();
        Walkthrough again;
        again.start({ routed });
        again.tick(plain, anchors, actions, 0.0);
        expect(actions.ran.isEmpty(), "the window is open already: nothing is opened again");
    }

    void format()
    {
        beginTest("A minimal file is read");
        {
            const auto loaded = parseTutorial(tutorialJson(goalJson("a", R"({"type":"never"})")));
            expect(loaded.ok());
            expectEquals(loaded.errors(), 0);
            expectEquals(loaded.tutorial->id, juce::String("t"));
            expectEquals(loaded.tutorial->chapter, juce::String("C"));
            expectEquals(static_cast<int>(loaded.tutorial->goals.size()), 1);
        }

        beginTest("Every problem is reported with its code and place");
        const auto never = juce::String(R"({"type":"never"})");
        expectProblem("{", "invalidJson", "");
        expectProblem(tutorialJson(goalJson("a", never)).replace(R"("format":1)", R"("format":2)"), "unsupportedFormat", "/format");
        expectProblem(tutorialJson(goalJson("a", never)).replace(R"("title":"T",)", ""), "missingField", "/title");
        expectProblem(tutorialJson(goalJson("a", never), R"("colour":1,)"), "unknownField", "/colour");
        expectProblem(tutorialJson(goalJson("a", never)).replace(R"("version":1)", R"("version":"1")"), "wrongType", "/version");
        expectProblem(tutorialJson(goalJson("a", never)).replace(R"("id":"t")", R"("id":"Bad Id")"), "invalidValue", "/id");
        expectProblem(tutorialJson(goalJson("a", never)).replace(R"("tips":["t"])", R"("tips":[])"), "emptyList", "/goals/0/tips");
        expectProblem(tutorialJson(goalJson("a", never), R"("order":2,)"), "duplicateKey", "/order");
        expectProblem(tutorialJson(goalJson("a", never) + "," + goalJson("a", never)), "duplicateId", "/goals/1/id");
        const auto step = [&](const juce::String& stepJson) { return tutorialJson(goalJson("a", never, R"(,"steps":[)" + stepJson + "]")); };
        expectProblem(step(R"({"anchor":{"id":"nowhere"},"say":"s","advance":{"on":"click"}})"), "unknownAnchor", "/goals/0/steps/0/anchor/id");
        expectProblem(step(R"({"anchor":{"id":"chain.block"},"say":"s","advance":{"on":"click"}})"), "missingKey", "/goals/0/steps/0/anchor/block");
        expectProblem(step(R"({"anchor":{"id":"chain.block","block":"fuzz"},"say":"s","advance":{"on":"click"}})"), "invalidValue", "/goals/0/steps/0/anchor/block");
        expectProblem(step(R"({"anchor":{"id":"arrangement.play","track":{"by":"selected"}},"say":"s","advance":{"on":"click"}})"), "unknownField", "/goals/0/steps/0/anchor/track");
        expectProblem(step(R"({"say":"s","advance":{"on":"click"}})"), "clickWithoutAnchor", "/goals/0/steps/0/advance/on");
        expectProblem(step(R"({"say":"s","advance":{"on":"time","ms":5}})"), "invalidValue", "/goals/0/steps/0/advance/ms");
        expectProblem(step(R"({"say":"s","advance":{"on":"next","ms":500}})"), "unknownField", "/goals/0/steps/0/advance/ms");
        expectProblem(step(R"({"say":"s","advance":{"on":"next"},"before":[{"id":"fly"}]})"), "unknownAction", "/goals/0/steps/0/before/0/id");
        expectProblem(step(R"({"anchor":{"id":"track.arm","track":{"by":"remembered","name":"x"}},"say":"s","advance":{"on":"click"}})"),
                      "unknownMemory", "/goals/0/steps/0/anchor/track/name");
        expectProblem(step(R"({"anchor":{"id":"track.arm","track":{"by":"index"}},"say":"s","advance":{"on":"click"}})"),
                      "missingField", "/goals/0/steps/0/anchor/track/index");
        const auto done = [&](const juce::String& condition) { return tutorialJson(goalJson("a", condition)); };
        expectProblem(done(R"({"type":"compare","query":{"id":"rig.block.on","block":"drive"},"op":"gt","value":true})"), "operatorNotAllowed", "/goals/0/done/op");
        expectProblem(done(R"({"type":"compare","query":{"id":"rig.block.on","block":"drive"},"op":"eq","value":"yes"})"), "valueTypeMismatch", "/goals/0/done/value");
        expectProblem(done(R"({"type":"compare","query":{"id":"view"},"op":"eq","value":"studio"})"), "invalidValue", "/goals/0/done/value");
        expectProblem(done(R"({"type":"compare","query":{"id":"mood"},"op":"eq","value":1})"), "unknownQuery", "/goals/0/done/query/id");
        expectProblem(done(R"({"type":"increased","query":{"id":"transport.playing"},"atLeast":1})"), "queryNotNumeric", "/goals/0/done/query/id");
        expectProblem(done(R"({"type":"increased","query":{"id":"chords.count"},"atLeast":0})"), "invalidValue", "/goals/0/done/atLeast");
        expectProblem(done(R"({"type":"all","of":[{"type":"never"}]})"), "tooFewItems", "/goals/0/done/of");
        expectProblem(done(R"({"type":"event","event":{"id":"party"},"count":1})"), "unknownEvent", "/goals/0/done/event/id");
        expectProblem(done(R"({"type":"event","event":{"id":"sound.ab"}})"), "missingField", "/goals/0/done/count");
        expectProblem(done(R"({"type":"maybe"})"), "invalidValue", "/goals/0/done/type");
        expectProblem(tutorialJson(goalJson("a", never, R"(,"remember":[{"name":"x","track":{"by":"added"}},{"name":"x","track":{"by":"added"}}])")),
                      "duplicateId", "/goals/0/remember/1/name");

        beginTest("A goal without help is a warning only");
        {
            const auto loaded = parseTutorial(tutorialJson(goalJson("a", never).replace(R"("tips":["t"],)", "")));
            expect(loaded.ok());
            expect(has(loaded, "noHelp", "/goals/0"));
        }

        beginTest("Files become runnable tutorials: routes, actions, events, comparisons");
        const auto json = tutorialJson(
            goalJson("view", R"({"type":"compare","query":{"id":"view"},"op":"eq","value":"arrangement"})",
                     R"(,"steps":[{"anchor":{"id":"jamtrack.style"},"say":"s","advance":{"on":"next"},"before":[{"id":"openBlock","block":"drive"}]}])")
            + "," + goalJson("hall", R"({"type":"increased","query":{"id":"tracks.count","kind":"return"},"atLeast":2})")
            + "," + goalJson("window", R"({"type":"all","of":[{"type":"event","event":{"id":"window.opened","window":"jamTrack"},"count":1},)"
                                       R"({"type":"not","condition":{"type":"showing","anchor":{"id":"jamtrack.generate"}}}]})")
            + "," + goalJson("armed", R"({"type":"any","of":[{"type":"compare","query":{"id":"track.armed","track":{"by":"index","index":5}},"op":"eq","value":true},)"
                                      R"({"type":"compare","query":{"id":"track.armed","track":{"by":"index","index":5}},"op":"ne","value":true}]})"),
            R"("prepare":[{"id":"view","view":"rig"}],"requires":[{"check":{"type":"compare","query":{"id":"system.audioInput"},"op":"eq","value":true},"reason":"Kein Eingang"}],)");
        auto loaded = parseTutorial(json);
        expect(loaded.ok());
        if (! loaded.ok())
            return;
        auto& built = *loaded.tutorial;
        expect(built.prepare == std::vector<juce::String> { "view:rig" });
        const auto& styleStep = built.goals[0].walkthrough[0];
        expect(styleStep.route == std::vector<juce::String> { "view:arrangement", "open:jamTrack" }, "the route comes from the catalog");
        expect(styleStep.before == std::vector<juce::String> { "open:block:drive" });
        FakeProbe app;
        const std::map<juce::String, int> none;
        expect(unmetRequirements(built.needs, Context(app, none)) == juce::StringArray { "Kein Eingang" });
        app.input = true;
        expect(unmetRequirements(built.needs, Context(app, none)).isEmpty());
        Guide guide;
        guide.start(built, app);
        app.currentView = "arrangement";
        guide.tick(app);
        expectEquals(guide.currentGoal(), 1);
        auto returnTrack = daw::edit::makeTrack(app.state, "A");
        returnTrack.returnSlot = 0;
        app.state.tracks.push_back(returnTrack);
        guide.tick(app);
        expectEquals(guide.currentGoal(), 1, "atLeast 2: one is not enough");
        auto other = daw::edit::makeTrack(app.state, "B");
        other.returnSlot = 1;
        app.state.tracks.push_back(other);
        guide.tick(app);
        expectEquals(guide.currentGoal(), 2);
        app.shown.add("jamtrack.generate");
        guide.post("window.opened:jamTrack");
        guide.tick(app);
        expectEquals(guide.currentGoal(), 2, "the window is still open");
        app.shown.clear();
        guide.tick(app);
        expectEquals(guide.currentGoal(), 3);
        guide.tick(app);
        expectEquals(guide.currentGoal(), 3, "a track that does not exist is neither armed nor not armed");
    }

    void files()
    {
        beginTest("The catalog is consistent");
        const auto& catalog = Catalog::instance();
        juce::StringArray ids;
        for (const auto& spec : catalog.anchors())
        {
            expect(! ids.contains(spec.id), "unique anchor " + spec.id);
            ids.add(spec.id);
            expect(spec.keys.size() <= 1, spec.id);
            expect(spec.description.isNotEmpty() && spec.place.isNotEmpty(), spec.id);
            for (const auto& action : spec.route)
                expect(juce::StringArray { "view", "open", "close", "menu" }.contains(splitAction(action).first), spec.id + ": " + action);
        }
        for (const auto& spec : catalog.queries())
        {
            expect(static_cast<bool>(spec.read), spec.id);
            expect(spec.type != ValueType::choice || ! spec.choices.isEmpty(), spec.id);
        }

        beginTest("Schema and reference name every catalog entry");
        const auto schemaText = tutorialSchema();
        const auto schema = juce::JSON::parse(schemaText);
        expect(schema.getProperty("$defs", {}).getDynamicObject() != nullptr);
        const auto reference = tutorialReference();
        for (const auto& spec : catalog.anchors())
            expect(schemaText.contains("\"" + spec.id + "\"") && reference.contains("`" + spec.id + "`"), spec.id);
        for (const auto& spec : catalog.queries())
            expect(schemaText.contains("\"" + spec.id + "\"") && reference.contains("`" + spec.id + "`"), spec.id);

        beginTest("docs/ holds the current schema and reference");
        {
            const auto docs = juce::File(JAMFOUNDRY_RESOURCES_DIR).getSiblingFile("docs");
            const auto normalized = [](const juce::String& s) { return s.replace("\r\n", "\n").trimEnd(); };
            expect(normalized(docs.getChildFile("tutorial-1.schema.json").loadFileAsString()) == normalized(schemaText),
                   "docs/tutorial-1.schema.json is stale: regenerate with --tutorial-schema=docs");
            expect(normalized(docs.getChildFile("Tutorial-Katalog.md").loadFileAsString()) == normalized(reference),
                   "docs/Tutorial-Katalog.md is stale: regenerate with --tutorial-schema=docs");
        }

        beginTest("The shipped tutorials are valid and complete");
        const auto folder = juce::File(JAMFOUNDRY_RESOURCES_DIR).getChildFile("tutorials");
        const auto shipped = folder.findChildFiles(juce::File::findFiles, false, juce::String("*") + fileSuffix);
        expect(! shipped.isEmpty());
        for (const auto& file : shipped)
        {
            const auto loaded = loadTutorial(file);
            for (const auto& d : loaded.diagnostics)
                expect(false, file.getFileName() + ": " + d.code + " " + d.path + " " + d.message);
            if (! loaded.ok())
                continue;
            for (const auto& goal : loaded.tutorial->goals)
            {
                expect(! goal.tips.empty(), goal.id + " has tips");
                expect(! goal.walkthrough.empty(), goal.id + " has a walkthrough");
            }
        }

        beginTest("The Rundgang is reached with the app's state and events");
        auto rundgang = loadTutorial(folder.getChildFile("rundgang.tutorial.json"));
        expect(rundgang.ok());
        if (! rundgang.ok())
            return;
        FakeProbe probe;
        Guide guide;
        guide.start(*rundgang.tutorial, probe);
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
        expect(guide.tutorialMemory().remembered.count("hall") == 1, "the new return track is remembered");
        probe.shown.add("jamtrack.generate");
        guide.post("window.opened:jamTrack");
        guide.tick(probe);
        expectEquals(guide.currentGoal(), 3, "still open while the window is");
        probe.shown.clear();
        guide.tick(probe);
        expect(guide.isFinished());
    }

    void manager()
    {
        beginTest("The manager lists the folders' files; the user's replace shipped ones");
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialTests");
        root.deleteRecursively();
        const auto shipped = root.getChildFile("shipped"), user = root.getChildFile("user");
        const juce::Uuid trackId;
        shipped.createDirectory();
        user.createDirectory();
        const auto make = [&](const juce::String& id, const juce::String& title, int order)
        {
            return tutorialJson(goalJson("g", R"({"type":"never"})")).replace(R"("id":"t")", R"("id":")" + id + "\"")
                       .replace(R"("title":"T")", R"("title":")" + title + "\"").replace(R"("order":1)", R"("order":)" + juce::String(order));
        };
        shipped.getChildFile("a.tutorial.json").replaceWithText(make("a", "Alt", 2));
        shipped.getChildFile("b.tutorial.json").replaceWithText(make("b", "Erstes", 1));
        shipped.getChildFile("kaputt.tutorial.json").replaceWithText("{ \"id\": \"k\" }");
        shipped.getChildFile("anders.json").replaceWithText(make("c", "Nicht dabei", 0));
        user.getChildFile("a.tutorial.json").replaceWithText(make("a", "Neu", 2));
        user.getChildFile("b.tutorial.json").replaceWithText(make("b", "Kaputt", 1).replace(R"("version":1)", R"("version":0)"));
        const auto progressFile = root.getChildFile("progress.json");
        {
            TutorialManager manager(progressFile);
            manager.setFolders({ shipped, user });
            const auto& entries = manager.entries();
            expectEquals(static_cast<int>(entries.size()), 4);
            expectEquals(entries[0].id, juce::String("b"), "sorted by order");
            expectEquals(entries[0].title, juce::String("Erstes"), "a broken file does not replace a valid one");
            expectEquals(manager.find("b")->title, juce::String("Erstes"));
            expectEquals(entries[1].title, juce::String("Neu"), "the user's file replaces the shipped one");
            expect(std::any_of(entries[1].diagnostics.begin(), entries[1].diagnostics.end(), [](const Diagnostic& d) { return d.code == "replacesTutorial"; }));
            expect(! entries[2].valid() && ! entries[3].valid(), "broken files come last");
            expect(manager.find("c") == nullptr, "only *.tutorial.json");
            expect(manager.load("a").ok());
            expect(! manager.load("zzz").ok());

            const auto other = root.getChildFile("extra.tutorial.json");
            other.replaceWithText(make("x", "Von Hand", 5));
            const auto& added = manager.addFile(other);
            expect(added.valid() && added.openedByHand);
            manager.rescan();
            expect(manager.find("x") != nullptr, "files opened by hand stay after a rescan");

            beginTest("Progress is kept per tutorial");
            expect(manager.status("a") == TutorialManager::Status::fresh);
            manager.saveProgress("a", 1, { { "g" }, { { "hall", trackId } }, false });
        }
        {
            TutorialManager manager(progressFile);
            expect(manager.status("a") == TutorialManager::Status::begun);
            const auto saved = manager.savedProgress("a");
            expect(saved.reached == juce::StringArray { "g" } && ! saved.finished);
            expect(saved.remembered.size() == 1 && saved.remembered.at("hall") == trackId, "remembered tracks are kept");
            manager.saveProgress("a", 1, { { "g" }, {}, true });
            expect(manager.status("a") == TutorialManager::Status::finished);
            manager.resetProgress("a");
            expect(manager.status("a") == TutorialManager::Status::fresh);
        }
        root.deleteRecursively();
    }
};

static TutorialTests tutorialTests;
