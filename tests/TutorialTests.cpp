#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include "ui/shortcuts/KeyNames.h"
#include "ui/tutorial/Checkpoints.h"
#include "ui/tutorial/Guide.h"
#include "ui/tutorial/TutorialFormat.h"
#include "ui/tutorial/TutorialManager.h"
#include "ui/tutorial/TutorialPackage.h"
#include "ui/tutorial/UsageLog.h"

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
    juce::String project = "a.tonproj";
    double zoom = 0.0;

    juce::String view() const override { return currentView; }
    int selectedTrack() const override { return selected; }
    bool audioInput() const override { return input; }
    const SoundState& sound() const override { return soundState; }
    const daw::ArrangementState& arrangement() const override { return state; }
    Transport transport() const override { return transportState; }
    bool isShowing(const juce::String& anchor) const override { return shown.contains(anchor); }
    juce::String projectIdentity() const override { return project; }
    RigExtras rigState;
    LibraryState libraryState;
    RigExtras rigExtras() const override { return rigState; }
    LibraryState library() const override { return libraryState; }
    double arrangementZoom() const override { return zoom; }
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
        recovery();
        format();
        extendedFormat();
        files();
        manager();
        managerOrder();
        packages();
        bundles();
        updates();
        startStates();
        authorsAndDetails();
        languages();
        limits();
        legacyProgress();
        resuming();
        checkpoints();
        extras();
        arrangementCatalog();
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

        beginTest("A goal's requirements are checked when it is up, not only at the start");
        {
            FakeProbe app;
            app.input = true;
            Tutorial tutorial;
            tutorial.goals.push_back(goal("first", when::never()));
            auto needy = goal("needy", when::never());
            needy.needs.push_back({ when::state([](const Context& c) { return c.app.audioInput(); }), "Kein Eingang" });
            tutorial.goals.push_back(std::move(needy));
            tutorial.goals.push_back(goal("last", when::never()));
            Guide guide;
            guide.start(tutorial, app);
            expect(guide.state(1) == Guide::GoalState::open, "met at the start");
            app.input = false;   // the interface is gone while the user works on the first goal
            guide.tick(app);
            expectEquals(guide.currentGoal(), 0);
            guide.skipGoal();
            guide.tick(app);
            expect(guide.state(1) == Guide::GoalState::skipped, "skipped when its turn comes");
            expectEquals(guide.currentGoal(), 2);
            expect(guide.skippedIds() == juce::StringArray { "needy", "first" } || guide.skippedIds() == juce::StringArray { "first", "needy" });
            expect(guide.progress().skipped.size() == 2, "the progress names the skipped required goals");
        }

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
        return R"({"format":1,"catalog":1,"author":{"id":"x","name":"Autor"},"id":"t","description":"D","minutes":5,"difficulty":"beginner","version":1,"keepsProgressFrom":1,"language":"de","title":"T","chapter":"C","order":1,"intro":"I","outro":"O",)"
               R"("offer":"never","practice":{"project":{"from":"current"},"sound":{"from":"current"}},)"
               R"("nudge":{"tipAfterSeconds":30,"showMeAfterSeconds":60,"missedClicks":3},)"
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

    void expectProblemIn(const juce::String& json, const LoadOptions& options, const juce::String& code, const juce::String& path)
    {
        const auto loaded = parseTutorial(json, Catalog::instance(), options);
        juce::StringArray found;
        for (const auto& d : loaded.diagnostics)
            found.add(d.code + "@" + d.path);
        expect(! loaded.ok() && has(loaded, code, path), "expected " + code + "@" + path + ", got " + found.joinIntoString(", "));
    }

    void recovery()
    {
        beginTest("A reached goal whose result is gone is open again (lostIf)");
        {
            FakeProbe app;
            Tutorial tutorial;
            auto made = goal("made", when::changed([](const Context& c) { return c.arrangement().tracks.size(); }));
            made.remember.push_back({ "neu", [] { TrackSelection s; s.by = TrackSelection::By::added; return s; }() });
            made.lostIf = when::state([](const Context& c)
            {
                TrackSelection s;
                s.by = TrackSelection::By::remembered;
                s.name = "neu";
                return c.track(s) == nullptr;
            });
            tutorial.goals.push_back(std::move(made));
            tutorial.goals.push_back(goal("later", when::never()));
            Guide guide;
            guide.start(tutorial, app);
            app.state.tracks.push_back(daw::edit::makeTrack(app.state, "Neu"));
            guide.tick(app);
            expect(guide.state(0) == Guide::GoalState::reached);
            expectEquals(guide.currentGoal(), 1);
            app.state.tracks.pop_back();
            guide.tick(app);
            expect(guide.state(0) == Guide::GoalState::open, "the track went: the goal is open again");
            expectEquals(guide.lastLost(), 0);
            expectEquals(guide.currentGoal(), 0);
            expect(guide.tutorialMemory().remembered.count("neu") == 0, "its remembered track is forgotten");
            expect(! guide.progress().reached.contains("made"));
            app.state.tracks.push_back(daw::edit::makeTrack(app.state, "Wieder"));
            guide.tick(app);
            expect(guide.state(0) == Guide::GoalState::reached, "made again: reached again");
        }

        beginTest("Another project: memory is cleared and open goals measure from there");
        {
            FakeProbe app;
            app.state.tracks.push_back(daw::edit::makeTrack(app.state, "Alt"));
            Tutorial tutorial;
            tutorial.goals.push_back(goal("more", when::changed([](const Context& c) { return c.arrangement().tracks.size(); })));
            Guide guide;
            guide.start(tutorial, app);
            // Another project with two tracks: that is not "a track more" made by the user.
            app.project = "b.tonproj";
            app.state.tracks.push_back(daw::edit::makeTrack(app.state, "B1"));
            guide.tick(app);
            expectEquals(guide.projectSwitches(), 1);
            expect(guide.state(0) == Guide::GoalState::open, "the switch itself reaches nothing");
            TrackSelection added;
            added.by = TrackSelection::By::added;
            expect(guide.context(app).track(added) == nullptr, "the new project's tracks are not added ones");
            app.state.tracks.push_back(daw::edit::makeTrack(app.state, "B2"));
            guide.tick(app);
            expect(guide.state(0) == Guide::GoalState::reached);
        }

        beginTest("The usage log keeps one JSON object per line and drops old ones");
        {
            const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialLog.jsonl");
            file.deleteFile();
            UsageLog log(file, 2000);
            log.write("rundgang", 1, "start");
            log.write("rundgang", 1, "tip", "drive", { { "number", 1 } });
            auto entries = log.entries();
            expectEquals(entries.size(), 2);
            expectEquals(entries[1].getProperty("goal", {}).toString(), juce::String("drive"));
            expectEquals(static_cast<int>(entries[1].getProperty("number", 0)), 1);
            for (int index = 0; index < 60; ++index)
                log.write("rundgang", 1, "tip", "drive", { { "number", index } });
            expect(file.getSize() <= 2000 + 200, "the log stays near its limit");
            entries = log.entries();
            expect(! entries.isEmpty() && static_cast<int>(entries.getLast().getProperty("number", -1)) == 59, "the newest lines stay");
            file.deleteFile();
        }
    }

    void extendedFormat()
    {
        const auto never = juce::String(R"({"type":"never"})");
        const auto plain = tutorialJson(goalJson("a", never));

        beginTest("Practice, nudges, recommendations and catalog revisions are read exactly");
        {
            const auto newer = plain.replace(R"("catalog":1)", R"("catalog":99)").replace(R"("title":"T",)", R"("colour":1,)");
            const auto loaded = parseTutorial(newer);
            expect(! loaded.ok());
            expect(loaded.diagnostics.size() == 1 && loaded.diagnostics.front().code == "catalogTooNew",
                   "a file for a newer catalog reports only that");
            expectProblem(plain.replace(R"("keepsProgressFrom":1)", R"("keepsProgressFrom":2)"), "invalidValue", "/keepsProgressFrom");
            expectProblem(plain.replace(R"("missedClicks":3)", R"("missedClicks":0)"), "invalidValue", "/nudge/missedClicks");
            expectProblem(plain.replace(R"("showMeAfterSeconds":60)", R"("showMeAfterSeconds":30)"), "invalidValue", "/nudge/showMeAfterSeconds");
            expectProblem(plain.replace(R"("offer":"never")", R"("offer":"always")"), "invalidValue", "/offer");
            expectProblem(plain.replace(R"("offer":"never",)", ""), "missingField", "/offer");
            expectProblem(plain.replace(R"({"from":"current"},"sound")", R"({"from":"current","file":"x.tonproj"},"sound")"), "unknownField", "/practice/project/file");
            expectProblem(plain.replace(R"({"from":"current"},"sound")", R"({"from":"file","file":"../x.tonproj"},"sound")"), "invalidValue", "/practice/project/file");
            expectProblem(plain.replace(R"({"from":"current"},"sound")", R"({"from":"file","file":"x.wav"},"sound")"), "invalidValue", "/practice/project/file");
            expectProblem(tutorialJson(goalJson("a", never), R"("after":["t"],)"), "invalidValue", "/after/0");
            expectProblem(tutorialJson(goalJson("a", never), R"("after":["y.x","y.x"],)"), "duplicateId", "/after/1");

            const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialMedia");
            folder.deleteRecursively();
            folder.getChildFile("uebung/uebung.tonproj").create();
            folder.getChildFile("uebung/uebung.tonproj").replaceWithText(R"(<JamFoundryProject version="1"/>)");
            folder.getChildFile("riff.wav").create();
            LoadOptions options;
            options.folder = folder;
            options.manualSections = { "Loop", "Export" };
            const auto withPractice = tutorialJson(goalJson("a", never,
                R"(,"keys":[{"key":"T","ctrl":true,"shift":false,"alt":false},{"key":"space","ctrl":false,"shift":false,"alt":false}])"
                R"(,"listen":[{"label":"Riff","file":"riff.wav","play":"throughRig"}],"manual":{"section":"Loop"})"
                R"(,"nudge":{"tipAfterSeconds":10,"showMeAfterSeconds":20,"missedClicks":2})"
                R"(,"solution":[{"do":"click","anchor":{"id":"arrangement.play"}},{"do":"key","key":{"key":"tab","ctrl":false,"shift":false,"alt":false}},)"
                R"({"do":"type","anchor":{"id":"arrangement.tempo"},"text":"90","enter":true},{"do":"post","event":{"id":"sound.ab"}},)"
                R"({"do":"action","action":{"id":"view","view":"rig"}},{"do":"playInput","file":"riff.wav","ms":1000},{"do":"wait","ms":200}])"),
                R"("after":["x.rundgang"],)")
                .replace(R"("offer":"never")", R"("offer":"afterSetup")")
                .replace(R"({"from":"current"},"sound":{"from":"current"})", R"({"from":"file","file":"uebung/uebung.tonproj"},"sound":{"from":"cleanEffects"})");
            const auto loaded2 = parseTutorial(withPractice, Catalog::instance(), options);
            expect(loaded2.ok());
            if (loaded2.ok())
            {
                const auto& t = *loaded2.tutorial;
                expect(t.practice.project == Practice::Project::file && t.practice.projectFile == folder.getChildFile("uebung/uebung.tonproj"));
                expect(t.practice.sound == Practice::Sound::cleanEffects && t.practice.changesSomething());
                expect(t.offerAfterSetup && t.after == juce::StringArray { "x.rundgang" });
                expectEquals(t.nudge.tipAfterSeconds, 30);
                const auto& g = t.goals.front();
                expect(g.nudge.has_value() && g.nudge->missedClicks == 2);
                nam::ui::keys::setPlatformForTesting(nam::ui::keys::Platform::pc);
                expect(g.keys.size() == 2 && g.keys[0].caps() == juce::StringArray { "Strg", "T" } && g.keys[1].caps() == juce::StringArray { "Leertaste" });
                expect(g.keys[0].toKeyPress() == juce::KeyPress('T', juce::ModifierKeys::commandModifier, 0));
                nam::ui::keys::setPlatformForTesting(std::nullopt);
                expect(g.listen.size() == 1 && g.listen[0].file == folder.getChildFile("riff.wav") && ! g.listen[0].asIs);
                expectEquals(g.manualSection, juce::String("Loop"));
                expectEquals(static_cast<int>(g.solution.size()), 7);
                expect(g.solution[2].kind == SolutionStep::Kind::type && g.solution[2].text == "90" && g.solution[2].enter);
                expectEquals(g.solution[3].event, juce::String("sound.ab"));
                expectEquals(g.solution[4].action, juce::String("view:rig"));
                expect(! has(loaded2, "noSolution"));
            }
            expectProblemIn(withPractice.replace("uebung/uebung.tonproj", "fehlt.tonproj"), options, "mediaNotFound", "/practice/project/file");
            {
                // An unknown section is only a warning; the button is left out.
                const auto unknown = parseTutorial(withPractice.replace(R"("section":"Loop")", R"("section":"Gibt es nicht")"), Catalog::instance(), options);
                expect(unknown.ok() && has(unknown, "unknownManualSection", "/goals/0/manual/section"), "unknown section: a warning");
                if (unknown.ok())
                    expect(unknown.tutorial->goals.front().manualSection.isEmpty(), "and no button");
                // An id resolves to the heading.
                auto withIds = options;
                withIds.manualIds.set("loop-id", "Loop");
                const auto byId = parseTutorial(withPractice.replace(R"("section":"Loop")", R"("section":"loop-id")"), Catalog::instance(), withIds);
                expect(byId.ok() && ! has(byId, "unknownManualSection") && byId.tutorial->goals.front().manualSection == "Loop", "an id names its section");
            }
            expectProblemIn(withPractice.replace(R"({"key":"T","ctrl")", R"({"key":"t","ctrl")"), options, "invalidValue", "/goals/0/keys/0/key");
            expectProblemIn(withPractice.replace(R"({"do":"wait","ms":200})", R"({"do":"dance"})"), options, "invalidValue", "/goals/0/solution/6/do");
            expectProblemIn(withPractice.replace(R"({"do":"click","anchor":{"id":"arrangement.play"}})", R"({"do":"click"})"), options, "missingField", "/goals/0/solution/0/anchor");
            expectProblemIn(withPractice.replace(R"("enter":true)", R"("enter":true,"slow":true)"), options, "unknownField", "/goals/0/solution/2/slow");
            folder.deleteRecursively();

            expect(has(parseTutorial(plain), "noSolution", "/goals/0"), "a goal without a solution is a warning");
        }

        beginTest("lostIf may use the goal's own remembered tracks, nothing later");
        {
            const auto own = tutorialJson(goalJson("a", never, R"(,"remember":[{"name":"x","track":{"by":"added"}}])"
                R"(,"lostIf":{"type":"compare","query":{"id":"track.exists","track":{"by":"remembered","name":"x"}},"op":"eq","value":false})"));
            expect(parseTutorial(own).ok());
            expectProblem(tutorialJson(goalJson("a", never, R"(,"lostIf":{"type":"compare","query":{"id":"track.exists","track":{"by":"remembered","name":"y"}},"op":"eq","value":false})")),
                          "unknownMemory", "/goals/0/lostIf/query/track/name");
        }

        beginTest("Translations cover every text and nothing else");
        {
            const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialTexts");
            folder.deleteRecursively();
            folder.createDirectory();
            const auto file = folder.getChildFile("t.tutorial.json");
            file.replaceWithText(tutorialJson(goalJson("a", never, R"(,"steps":[{"say":"Sag","advance":{"on":"next"}}])")));
            juce::var root;
            juce::JSON::parse(file.loadFileAsString(), root);
            const auto pointers = textPointers(root);
            expect(pointers.contains("/title") && pointers.contains("/goals/0/tips/0") && pointers.contains("/goals/0/steps/0/say") && ! pointers.contains("/id"),
                   pointers.joinIntoString(" "));
            juce::DynamicObject::Ptr entries(new juce::DynamicObject());
            for (const auto& pointer : pointers)
                entries->setProperty(pointer, "EN " + pointer);
            juce::DynamicObject::Ptr translation(new juce::DynamicObject());
            translation->setProperty("format", 1);
            translation->setProperty("translates", "x.t");
            translation->setProperty("version", 1);
            translation->setProperty("language", "en");
            translation->setProperty("texts", juce::var(entries.get()));
            const auto texts = translationFile(file, "en");
            expectEquals(texts.getFileName(), juce::String("t.en.texts.json"));
            texts.replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            const auto english = loadTutorial(file, Catalog::instance(), "en");
            expect(english.ok());
            if (english.ok())
            {
                expectEquals(english.tutorial->title, juce::String("EN /title"));
                expectEquals(english.tutorial->goals[0].walkthrough[0].caption, juce::String("EN /goals/0/steps/0/say"));
                expectEquals(english.tutorial->language, juce::String("en"));
            }
            expect(loadTutorial(file).tutorial->title == "T", "the file's own language needs no translation");
            entries->removeProperty("/title");
            entries->setProperty("/id", "x");
            texts.replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            const auto broken = loadTutorial(file, Catalog::instance(), "en");
            expect(! broken.ok() && has(broken, "missingTranslation", "/texts/~1title") && has(broken, "unknownTranslation", "/texts/~1id"));
            translation->setProperty("version", 2);
            texts.replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            expect(has(loadTutorial(file, Catalog::instance(), "en"), "translationOutdated", "/version"));
            expect(has(loadTutorial(file, Catalog::instance(), "fr"), "missingTranslation", ""));
            folder.deleteRecursively();
        }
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
            expectEquals(loaded.tutorial->id, juce::String("x.t"));
            expectEquals(loaded.tutorial->localId, juce::String("t"));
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
                expect(juce::StringArray { "view", "open", "close", "menu", "zoom" }.contains(splitAction(action).first), spec.id + ": " + action);
        }
        for (const auto& spec : catalog.queries())
        {
            expect(static_cast<bool>(spec.read), spec.id);
            expect(spec.type != ValueType::choice || ! spec.choices.isEmpty(), spec.id);
        }

        beginTest("Revision 3: rig, plugins and library are read from the state");
        {
            FakeProbe app;
            const std::map<juce::String, int> none;
            const Context context(app, none);
            const auto read = [&](const juce::String& id, std::map<juce::String, juce::String> keys = {})
            {
                Selection selection;
                selection.values = std::move(keys);
                return catalog.query(id)->read(context, selection);
            };
            const auto eqBefore = read("rig.block.settings", { { "block", "ampEq" } });
            app.soundState.bassDb = 3.0f;
            expect(read("rig.block.settings", { { "block", "ampEq" } }) != eqBefore, "the amp's EQ changed");
            expect(read("rig.block.settings", { { "block", "drive" } }) == juce::var(blockSettings(app.soundState, "drive")));
            expect(read("rig.block.settings", { { "block", "drive" } }).toString().isNotEmpty());
            app.soundState.driveBypassed = false;
            expect(blockSettings(app.soundState, "drive") == read("rig.block.settings", { { "block", "drive" } }).toString(), "the switch is not a setting");

            expect(read("rig.plugin.position", { { "name", "Ton Tuner" } }) == juce::var("none"));
            chain::Node tuner;
            tuner.kind = "vst3";
            tuner.name = "Ton Tuner";
            app.soundState.layout.add(tuner, -1);
            expect(read("rig.plugin.position", { { "name", "Ton Tuner" } }) == juce::var("beside"));
            chain::Node hall = tuner;
            hall.name = "Hall";
            app.soundState.layout.add(hall, static_cast<int>(app.soundState.layout.serial.size()));
            expect(read("rig.plugin.position", { { "name", "Hall" } }) == juce::var("afterAmp"));
            app.soundState.layout.moveTo(app.soundState.layout.serial.back().id, 0);
            expect(read("rig.plugin.position", { { "name", "Hall" } }) == juce::var("beforeAmp"));
            expect(static_cast<int>(read("rig.plugins", { { "kind", "all" } })) == 2);
            expect(static_cast<int>(read("rig.plugins", { { "kind", "instrument" } })) == 0, "no description: not an instrument");

            app.rigState.knownPlugins = 7;
            app.rigState.openPluginWindows.add("Ton Tuner");
            expect(static_cast<int>(read("plugins.count")) == 7);
            expect(static_cast<bool>(read("rig.plugin.open", { { "name", "Ton Tuner" } })) && ! static_cast<bool>(read("rig.plugin.open", { { "name", "Hall" } })));
            app.libraryState.irs = { 4, 1, "v30" };
            app.libraryState.active = "irs";
            expect(static_cast<int>(read("library.count", { { "list", "irs" } })) == 4 && static_cast<int>(read("library.count", { { "list", "models" } })) == 0);
            expect(static_cast<int>(read("library.shown", { { "list", "irs" } })) == 1 && read("library.search", { { "list", "irs" } }) == juce::var("v30"));
            expect(read("library.active") == juce::var("irs"));

            // Keyed events: the runtime form names the key's value.
            Selection drive;
            drive.values["block"] = "drive";
            expect(Catalog::runtimeEvent(*catalog.event("rig.blockParameter"), drive) == "rig.blockParameter:drive");
            expect(catalog.event("rig.parameter")->keys.empty(), "the old event keeps working without a key");
            expect(Catalog::runtimeAction(*catalog.action("openPluginManager"), {}) == "open:pluginManager");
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

        setHandbook(juce::File(JAMFOUNDRY_RESOURCES_DIR).getSiblingFile("docs").getChildFile("Arrangement.md"));
        expect(handbookSections().contains("Jam-Track erstellen"), "the handbook's headings are read");
        {
            const auto section = handbookSection("Jam-Track erstellen");
            expect(section.startsWith("### Jam-Track erstellen") || section.startsWith("## Jam-Track erstellen"), section.substring(0, 60));
            expect(section.length() > 100 && ! section.fromFirstOccurrenceOf("\n", false, false).contains("\n## "), "one section up to the next");
            expect(handbookSection("Gibt es nicht").isEmpty());
        }
        beginTest("The shipped tutorials are valid and complete");
        const auto folder = juce::File(JAMFOUNDRY_RESOURCES_DIR).getChildFile("tutorials");
        const auto shipped = folder.findChildFiles(juce::File::findFiles, true, juce::String("*") + fileSuffix);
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
        beginTest("The manager lists the folders' files; a second file with the same full id does not replace the first");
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
            expectEquals(static_cast<int>(entries.size()), 5);
            expectEquals(entries[0].id, juce::String("x.b"), "sorted by order");
            expectEquals(entries[0].title, juce::String("Erstes"), "a broken file does not replace a valid one");
            expectEquals(manager.find("x.b")->title, juce::String("Erstes"));
            expectEquals(entries[1].title, juce::String("Alt"), "the shipped file stays: a second folder does not replace it");
            expect(! entries[2].valid() && ! entries[3].valid() && ! entries[4].valid(), "broken files come last");
            expect(std::any_of(entries.begin(), entries.end(), [](const TutorialManager::Entry& e)
                               { return e.title == "Neu" && std::any_of(e.diagnostics.begin(), e.diagnostics.end(), [](const Diagnostic& d) { return d.code == "duplicateTutorial"; }); }),
                   "the second file with the same full id is listed as broken");
            expect(manager.find("x.c") == nullptr, "only *.tutorial.json");
            expect(manager.load("x.a").ok());
            expect(! manager.load("x.zzz").ok());

            const auto other = root.getChildFile("extra.tutorial.json");
            other.replaceWithText(make("x", "Von Hand", 5));
            const auto& added = manager.addFile(other);
            expect(added.valid() && added.openedByHand);
            manager.rescan();
            expect(manager.find("x.x") != nullptr, "files opened by hand stay after a rescan");
            const auto replacing = root.getChildFile("ersatz.tutorial.json");
            replacing.replaceWithText(make("a", "Von Hand ersetzt", 2));
            manager.addFile(replacing);
            expectEquals(manager.find("x.a")->title, juce::String("Von Hand ersetzt"), "a file opened for the session replaces one with the same id");
            expect(std::any_of(manager.find("x.a")->diagnostics.begin(), manager.find("x.a")->diagnostics.end(), [](const Diagnostic& d) { return d.code == "replacesTutorial"; }));

            beginTest("Progress is kept per tutorial");
            expect(manager.status("x.a") == TutorialManager::Status::fresh);
            manager.saveProgress("x.a", 1, { { "g" }, { { "hall", trackId } }, false });
        }
        {
            TutorialManager manager(progressFile);
            expect(manager.status("x.a") == TutorialManager::Status::begun);
            const auto saved = manager.savedProgress("x.a");
            expect(saved.reached == juce::StringArray { "g" } && ! saved.finished);
            expect(saved.remembered.size() == 1 && saved.remembered.at("hall") == trackId, "remembered tracks are kept");
            manager.saveProgress("x.a", 1, { { "g" }, {}, true });
            expect(manager.status("x.a") == TutorialManager::Status::finished);
            manager.resetProgress("x.a");
            expect(manager.status("x.a") == TutorialManager::Status::fresh);
        }

        beginTest("Finished once stays: a new run, a lost goal and a reset of the run keep it");
        {
            TutorialManager manager(progressFile);
            manager.setFolders({ shipped, user });
            manager.saveProgress("x.a", 1, { { "g" }, {}, true });
            const auto done = manager.completion("x.a");
            expect(done.has_value() && done->version == 1 && done->when.toMilliseconds() > 0, "with a date");
            expect(manager.savedProgress("x.a").reached.isEmpty(), "a finished tutorial has no run to go on");
            manager.saveProgress("x.a", 1, { { "g" }, {}, false });   // a new run, or a goal lost again
            expect(manager.status("x.a") == TutorialManager::Status::finished, "the mark stays beside the run");
            expect(manager.savedProgress("x.a").reached == juce::StringArray { "g" });
            expect(manager.completion("x.a")->when == done->when, "the first date is kept");
            manager.resetRun("x.a");
            expect(manager.savedProgress("x.a").reached.isEmpty() && manager.status("x.a") == TutorialManager::Status::finished);
            manager.saveProgress("b", 1, { { "g" }, {}, false });
            manager.resetRun("b");
            expect(manager.status("b") == TutorialManager::Status::fresh && ! manager.completion("b").has_value());
            manager.resetProgress("x.a");
            expect(manager.status("x.a") == TutorialManager::Status::fresh && ! manager.completion("x.a").has_value(), "a full reset drops the mark");
        }

        beginTest("The progress file has a format; unreadable ones are put aside and write errors are logged");
        {
            const auto file = root.getChildFile("progress-format/p.json");
            const auto aside = file.getSiblingFile("tutorial-progress.broken.json");
            file.getParentDirectory().createDirectory();
            juce::StringArray warnings;
            const auto warn = [&](const juce::String& line) { warnings.add(line); };
            {
                TutorialManager manager(file, warn);
                manager.saveProgress("x.a", 1, { { "g" }, {}, false });
            }
            const auto written = juce::JSON::parse(file);
            expectEquals(static_cast<int>(written.getProperty("format", 0)), TutorialManager::progressFormat);
            expect(warnings.isEmpty() && ! aside.exists());

            file.replaceWithText("{ not json");
            {
                TutorialManager manager(file, warn);
                expect(manager.status("x.a") == TutorialManager::Status::fresh);
                expect(! file.exists() && aside.loadFileAsString() == "{ not json", "the broken file is kept, not overwritten");
                expectEquals(warnings.size(), 1);
                manager.saveProgress("x.a", 1, { { "g" }, {}, false });
            }
            expect(aside.loadFileAsString() == "{ not json" && file.existsAsFile(), "the new file is written beside it");

            file.replaceWithText(R"({"format":99,"tutorials":{}})");
            TutorialManager newer(file, warn);
            expect(aside.loadFileAsString().contains("99") && ! file.exists(), "a newer format is not read and not lost");

            // Before the format field: ids at the top; a finished one becomes a completion.
            file.replaceWithText(R"({"a":{"version":1,"reached":["g"],"remembered":{},"finished":false},"b":{"version":1,"reached":["g"],"remembered":{},"finished":true}})");
            {
                TutorialManager manager(file, warn);
                expect(manager.savedProgress("jamfoundry.a").reached == juce::StringArray { "g" } && manager.status("jamfoundry.a") == TutorialManager::Status::begun);
                expect(manager.status("jamfoundry.b") == TutorialManager::Status::finished && manager.completion("jamfoundry.b").has_value());
                expectEquals(static_cast<int>(juce::JSON::parse(file).getProperty("format", 0)), TutorialManager::progressFormat, "rewritten at once");
            }

            // A write that fails is logged, not silent.
            const auto blocked = root.getChildFile("progress-blocked");
            blocked.replaceWithText("a file where the folder should be");
            warnings.clear();
            TutorialManager failing(blocked.getChildFile("p.json"), warn);
            failing.saveProgress("x.a", 1, { { "g" }, {}, false });
            expectEquals(warnings.size(), 1);
            expect(warnings[0].contains("could not be written"));
        }

        beginTest("Order between tutorials, offers, newer versions and hot reload");
        {
            const auto folder = root.getChildFile("order");
            folder.createDirectory();
            const auto withExtra = [&](const juce::String& id, const juce::String& title, int order, const juce::String& extra)
            {
                return make(id, title, order).replace(R"("goals":[)", extra + R"("goals":[)");
            };
            folder.getChildFile("eins.tutorial.json").replaceWithText(make("eins", "Eins", 1).replace(R"("offer":"never")", R"("offer":"afterSetup")"));
            folder.getChildFile("zwei.tutorial.json").replaceWithText(withExtra("zwei", "Zwei", 2, R"("after":["x.eins"],)"));
            folder.getChildFile("drei.tutorial.json").replaceWithText(withExtra("drei", "Drei", 3, R"("after":["x.eins","x.zwei","x.fehlt"],)")
                                                                          .replace(R"("offer":"never")", R"("offer":"afterSetup")"));
            folder.getChildFile("neu.tutorial.json").replaceWithText(make("neu", "Neu", 4).replace(R"("catalog":1)", R"("catalog":99)"));
            TutorialManager manager(root.getChildFile("order.json"));
            manager.setFolders({ folder });
            const auto has = [&](const juce::String& id, const juce::String& code)
            {
                const auto* entry = manager.find(id);
                return entry != nullptr && std::any_of(entry->diagnostics.begin(), entry->diagnostics.end(), [&](const Diagnostic& d) { return d.code == code; });
            };
            expect(has("x.drei", "unknownTutorial"), "an unknown id in after is a warning");
            expect(has("x.drei", "duplicateOffer"), "a second offer after setup is a warning");
            expect(manager.find("x.drei")->valid(), "warnings only");
            expect(manager.find("x.neu") != nullptr && manager.find("x.neu")->catalogTooNew && ! manager.find("x.neu")->valid());

            expectEquals(manager.offerAfterSetup(), juce::String("x.eins"));
            expectEquals(manager.recommendedAfter("x.eins"), juce::String("x.zwei"), "drei still needs zwei");
            expect(manager.missingBefore("x.drei") == juce::StringArray { "x.eins", "x.zwei" }, "ids, not titles");
            manager.saveProgress("x.eins", 1, { {}, {}, true });
            expectEquals(manager.offerAfterSetup(), juce::String(), "only a fresh tutorial is offered");
            manager.saveProgress("x.zwei", 1, { {}, {}, true });
            expectEquals(manager.recommendedAfter("x.zwei"), juce::String("x.drei"));
            expect(manager.missingBefore("x.drei").isEmpty());

            // The folders are not watched: only files opened for this session are.
            expect(! manager.watchesFiles() && manager.poll().isEmpty());
            folder.getChildFile("eins.tutorial.json").setLastModificationTime(juce::Time::getCurrentTime() + juce::RelativeTime::seconds(3));
            expect(manager.poll().isEmpty(), "a change in a folder file is not seen by polling");
            manager.addFile(folder.getChildFile("zwei.tutorial.json"));
            expect(manager.watchesFiles());
            manager.saveProgress("x.zwei", 1, { { "g" }, {}, false });
            folder.getChildFile("zwei.tutorial.json").replaceWithText(withExtra("zwei", "Zwei", 2, R"("after":["x.eins"],)")
                                                                          .replace(R"("version":1,"keepsProgressFrom":1)", R"("version":2,"keepsProgressFrom":2)"));
            folder.getChildFile("zwei.tutorial.json").setLastModificationTime(juce::Time::getCurrentTime() + juce::RelativeTime::seconds(5));
            expect(manager.poll() == juce::StringArray { "x.zwei" }, "the changed file is reported");
            expect(manager.poll().isEmpty(), "and only once");
            expectEquals(manager.find("x.zwei")->version, 2);
            expect(manager.status("x.zwei") == TutorialManager::Status::fresh && manager.savedProgress("x.zwei").reached.isEmpty(),
                   "progress of a version before keepsProgressFrom is dropped");

            manager.saveProgress("x.eins", 1, { {}, {}, false });
            folder.getChildFile("eins.en.texts.json").replaceWithText(R"({"format":1,"translates":"x.eins","version":1,"language":"en","texts":{)"
                                                                      R"("/title":"One","/description":"D","/author/name":"A","/chapter":"C","/intro":"I","/outro":"O","/goals/0/title":"G","/goals/0/text":"X","/goals/0/tips/0":"t"}})");
            manager.setLanguage("en");
            expectEquals(manager.find("x.eins")->title, juce::String("One"), "translated where a translation exists");
            expectEquals(manager.find("x.zwei")->title, juce::String("Zwei"), "its own language elsewhere");
            expect(manager.load("x.eins").ok() && manager.load("x.eins").tutorial->language == "en");
        }
        root.deleteRecursively();
    }

    void authorsAndDetails()
    {
        const auto never = juce::String(R"({"type":"never"})");
        const auto base = tutorialJson(goalJson("a", never));

        beginTest("The author, the description, the duration and the level are required; the full id is author.id");
        {
            const auto loaded = parseTutorial(base);
            expect(loaded.ok());
            if (loaded.ok())
            {
                const auto& t = *loaded.tutorial;
                expectEquals(t.id, juce::String("x.t"));
                expectEquals(t.author.id, juce::String("x"));
                expectEquals(t.author.name, juce::String("Autor"));
                expectEquals(t.description, juce::String("D"));
                expectEquals(t.minutes, 5);
                expectEquals(t.difficulty, juce::String("beginner"));
            }
            expectProblem(base.replace(R"("author":{"id":"x","name":"Autor"},)", ""), "missingField", "/author");
            expectProblem(base.replace(R"("name":"Autor")", R"("nom":"Autor")"), "unknownField", "/author/nom");
            expectProblem(base.replace(R"("id":"x","name")", R"("id":"x.y","name")"), "invalidValue", "/author/id");
            expectProblem(base.replace(R"("description":"D",)", ""), "missingField", "/description");
            expectProblem(base.replace(R"("minutes":5,)", ""), "missingField", "/minutes");
            expectProblem(base.replace(R"("minutes":5)", R"("minutes":0)"), "invalidValue", "/minutes");
            expectProblem(base.replace(R"("minutes":5)", R"("minutes":601)"), "invalidValue", "/minutes");
            expectProblem(base.replace(R"("difficulty":"beginner")", R"("difficulty":"expert")"), "invalidValue", "/difficulty");
            expectProblem(base.replace(R"("difficulty":"beginner",)", ""), "missingField", "/difficulty");
        }

        beginTest("after names full ids");
        {
            expect(parseTutorial(tutorialJson(goalJson("a", never), R"("after":["jamfoundry.rundgang"],)")).ok());
            expectProblem(tutorialJson(goalJson("a", never), R"("after":["rundgang"],)"), "invalidValue", "/after/0");
            expectProblem(tutorialJson(goalJson("a", never), R"("after":["x.t"],)"), "invalidValue", "/after/0");
        }

        beginTest("The author \"jamfoundry\" is reserved for shipped tutorials");
        {
            const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryReservedAuthor");
            root.deleteRecursively();
            const auto shipped = root.getChildFile("shipped"), user = root.getChildFile("user"), second = root.getChildFile("second");
            shipped.createDirectory();
            user.getChildFile("fremd").createDirectory();
            second.createDirectory();
            const auto own = base.replace(R"("id":"x","name")", R"("id":"jamfoundry","name")").replace(R"("id":"t")", R"("id":"rundgang")");
            const auto file = root.getChildFile("rundgang.tutorial.json");
            file.replaceWithText(own);
            const auto package = readPackage(file, root.getChildFile("scratch"));
            expect(! package.ok() && hasCode(package, "reservedAuthor"), "an import is refused");
            expect(installPackage(package, user).failed());

            shipped.getChildFile("rundgang.tutorial.json").replaceWithText(own);
            user.getChildFile("fremd/rundgang.tutorial.json").replaceWithText(own.replace(R"("title":"T")", R"("title":"Gefaelscht")"));
            TutorialManager manager(root.getChildFile("progress.json"));
            manager.setFolders({ shipped, user });
            expectEquals(manager.find("jamfoundry.rundgang")->title, juce::String("T"), "the shipped one stays");
            expect(std::any_of(manager.entries().begin(), manager.entries().end(), [](const TutorialManager::Entry& e)
                               { return std::any_of(e.diagnostics.begin(), e.diagnostics.end(), [](const Diagnostic& d) { return d.code == "reservedAuthor"; }); }));

            // Two imports with the same full id: the first stays and the second is listed as broken.
            const auto copy = base.replace(R"("title":"T")", R"("title":"Kopie")");
            user.getChildFile("fremd/t.tutorial.json").replaceWithText(base);
            second.getChildFile("t.tutorial.json").replaceWithText(copy);
            manager.setFolders({ shipped, user, second });
            expectEquals(manager.find("x.t")->title, juce::String("T"));
            expect(std::any_of(manager.entries().begin(), manager.entries().end(), [](const TutorialManager::Entry& e)
                               { return std::any_of(e.diagnostics.begin(), e.diagnostics.end(), [](const Diagnostic& d) { return d.code == "duplicateTutorial"; }); }));
            // Only a file opened for this session replaces one.
            const auto& added = manager.addFile(second.getChildFile("t.tutorial.json"));
            expect(added.valid() && added.openedByHand);
            expectEquals(manager.find("x.t")->title, juce::String("Kopie"));
            root.deleteRecursively();
        }

        beginTest("description and author.name are translatable texts");
        {
            juce::var root;
            juce::JSON::parse(base, root);
            const auto pointers = textPointers(root);
            expect(pointers.contains("/description") && pointers.contains("/author/name") && ! pointers.contains("/author/id"), pointers.joinIntoString(" "));
        }
    }

    void languages()
    {
        const auto never = juce::String(R"({"type":"never"})");
        beginTest("language is any language tag");
        {
            for (const auto* tag : { "de", "en", "pt-BR", "zh-Hant-TW", "fil" })
                expect(parseTutorial(tutorialJson(goalJson("a", never)).replace(R"("language":"de")", juce::String(R"("language":")") + tag + "\"")).ok(), tag);
            for (const auto* tag : { "d", "de_DE", "german", "en-", "" })
                expectProblem(tutorialJson(goalJson("a", never)).replace(R"("language":"de")", juce::String(R"("language":")") + tag + "\""), tag[0] == 0 ? "emptyText" : "invalidValue", "/language");
        }

        beginTest("The version in the app's language is chosen; otherwise the file's own language");
        {
            const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialLanguages");
            folder.deleteRecursively();
            folder.createDirectory();
            const auto file = folder.getChildFile("t.tutorial.json");
            file.replaceWithText(tutorialJson(goalJson("a", never)).replace(R"("language":"de")", R"("language":"en")"));
            juce::var root;
            juce::JSON::parse(file.loadFileAsString(), root);
            juce::DynamicObject::Ptr entries(new juce::DynamicObject());
            for (const auto& pointer : textPointers(root))
                entries->setProperty(pointer, "DE " + pointer);
            juce::DynamicObject::Ptr translation(new juce::DynamicObject());
            translation->setProperty("format", 1);
            translation->setProperty("translates", "x.t");
            translation->setProperty("version", 1);
            translation->setProperty("language", "de");
            translation->setProperty("texts", juce::var(entries.get()));
            translationFile(file, "de").replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            expectEquals(loadTutorialForApp(file, Catalog::instance(), "de").tutorial->title, juce::String("DE /title"));
            expectEquals(loadTutorialForApp(file, Catalog::instance(), "de").tutorial->author.name, juce::String("DE /author/name"));
            expectEquals(loadTutorialForApp(file, Catalog::instance(), "en").tutorial->title, juce::String("T"));
            expectEquals(loadTutorialForApp(file, Catalog::instance(), "fr").tutorial->title, juce::String("T"), "no translation: the file's own language");
            TutorialManager manager(folder.getChildFile("progress.json"));
            manager.setFolders({ folder });
            expectEquals(manager.find("x.t")->title, juce::String("DE /title"), "the manager starts in German");
            manager.setLanguage("pt-BR");
            expectEquals(manager.find("x.t")->title, juce::String("T"));
            folder.deleteRecursively();
        }

        beginTest("The key names of the sidebar follow the app's language");
        {
            KeyCombo combo;
            combo.key = "space";
            combo.ctrl = combo.shift = true;
            nam::ui::keys::setPlatformForTesting(nam::ui::keys::Platform::pc);
            expect(combo.caps() == juce::StringArray { "Strg", "Umschalt", "Leertaste" });
            expect(combo.caps("en") == juce::StringArray { "Ctrl", "Shift", "Space" });
            expect(combo.caps("de-AT") == juce::StringArray { "Strg", "Umschalt", "Leertaste" });

            nam::ui::keys::setPlatformForTesting(nam::ui::keys::Platform::mac);
            const auto mac = combo.caps();
            expect(mac.size() == 3 && mac[0] == juce::String(juce::CharPointer_UTF8("\xe2\x87\xa7"))
                   && mac[1] == juce::String(juce::CharPointer_UTF8("\xe2\x8c\x98")) && mac[2] == "Leertaste",
                   mac.joinIntoString("|"));
            nam::ui::keys::setPlatformForTesting(std::nullopt);
        }
    }

    void limits()
    {
        const auto never = juce::String(R"({"type":"never"})");
        beginTest("Limits of the content are invalidValue");
        {
            const auto goalsOf = [&](int count)
            {
                juce::String goals;
                for (int index = 0; index < count; ++index)
                    goals << (index > 0 ? "," : "") << goalJson("g" + juce::String(index), never);
                return goals;
            };
            expectProblem(tutorialJson(goalsOf(101)), "invalidValue", "/goals");
            expect(parseTutorial(tutorialJson(goalsOf(100))).ok(), "100 goals are fine");

            juce::String tips, steps;
            for (int index = 0; index < 21; ++index)
                tips << (index > 0 ? "," : "") << R"("t")";
            for (int index = 0; index < 51; ++index)
                steps << (index > 0 ? "," : "") << R"({"say":"s","advance":{"on":"next"}})";
            const auto many = [&](const juce::String& more) { return tutorialJson(goalJson("a", never).replace(R"("tips":["t"])", more)); };
            expectProblem(many(R"("tips":[)" + tips + "]"), "invalidValue", "/goals/0/tips");
            expectProblem(many(R"("tips":["t"],"steps":[)" + steps + "]"), "invalidValue", "/goals/0/steps");
            expect(parseTutorial(many(R"("tips":[)" + tips.upToLastOccurrenceOf(",", false, false) + "]")).ok());
            expectProblem(tutorialJson(goalJson("a", never)).replace(R"("intro":"I")", R"("intro":")" + juce::String::repeatedString("x", 4001) + "\""), "invalidValue", "/intro");
            expect(parseTutorial(tutorialJson(goalJson("a", never)).replace(R"("intro":"I")", R"("intro":")" + juce::String::repeatedString("x", 4000) + "\"")).ok());
            expectProblem(tutorialJson(goalJson("a", never)).replace(R"("tips":["t"])", R"("tips":[")" + juce::String::repeatedString("x", 4001) + R"("])"), "invalidValue", "/goals/0/tips/0");
        }

        beginTest("Pictures are limited to 4096 x 4096 pixels and 10 MB");
        {
            const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialLimits");
            folder.deleteRecursively();
            folder.createDirectory();
            const auto write = [&](const juce::String& name, int width, int height)
            {
                juce::PNGImageFormat png;
                juce::FileOutputStream out(folder.getChildFile(name));
                png.writeImageToStream(juce::Image(juce::Image::RGB, width, height, true), out);
            };
            write("ok.png", 64, 64);
            write("breit.png", 4097, 1);
            folder.getChildFile("schwer.png").replaceWithText(juce::String::repeatedString("x", 10 * 1024 * 1024 + 1));
            LoadOptions options;
            options.folder = folder;
            const auto withImage = [&](const juce::String& name)
            {
                return tutorialJson(goalJson("a", never, R"(,"image":{"file":")" + name + R"(","alt":"Bild"})"));
            };
            expect(parseTutorial(withImage("ok.png"), Catalog::instance(), options).ok());
            expectProblemIn(withImage("breit.png"), options, "invalidValue", "/goals/0/image/file");
            expectProblemIn(withImage("schwer.png"), options, "invalidValue", "/goals/0/image/file");
            folder.deleteRecursively();
        }
    }

    void resuming()
    {
        beginTest("A run keeps its whole state: skipped goals, added tracks, current goal, tips and project");
        FakeProbe probe;
        Tutorial tutorial;
        tutorial.goals.push_back(goal("a", when::never()));
        tutorial.goals.push_back(goal("b", when::never()));
        auto third = goal("c", when::never());
        third.tips = { "eins", "zwei" };
        tutorial.goals.push_back(third);
        Guide before;
        before.start(tutorial, probe);
        before.skipGoal();                                       // a
        probe.state.tracks.push_back(daw::edit::makeTrack(probe.state, "neu"));
        before.tick(probe);
        before.skipGoal();                                       // b
        before.tick(probe);
        before.nextTip();
        auto kept = before.progress();
        kept.projectPath = "/projekte/mein.tonproj";
        expect(kept.skipped == juce::StringArray { "a", "b" });
        expectEquals(static_cast<int>(kept.added.size()), 1);
        expectEquals(kept.currentGoal, juce::String("c"));
        expectEquals(kept.tips, 1);

        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryResumeTests");
        root.deleteRecursively();
        const auto file = root.getChildFile("progress.json");
        {
            TutorialManager manager(file);
            manager.saveProgress("x.a", 1, kept);
        }
        TutorialManager again(file);
        const auto read = again.savedProgress("x.a");
        expect(read == kept, "everything comes back from the file");
        expectEquals(read.projectPath, juce::String("/projekte/mein.tonproj"));

        Guide after;
        after.start(tutorial, probe, read);
        expect(after.state(0) == Guide::GoalState::skipped && after.state(1) == Guide::GoalState::skipped);
        expectEquals(after.currentGoal(), 2);
        expectEquals(after.tipsShown(), 1, "the tips shown stay shown");
        expectEquals(static_cast<int>(after.tutorialMemory().added.size()), 1, "the added tracks are known again");
        expect(after.tutorialMemory().added == kept.added);
        expect(after.progress().skipped == kept.skipped);

        Guide elsewhere;
        auto other = read;
        other.currentGoal = "a";   // not the goal it ends up at: no tips
        elsewhere.start(tutorial, probe, other);
        expectEquals(elsewhere.tipsShown(), 0);

        beginTest("Measurements begin anew when the run goes on");
        Tutorial measuring;
        measuring.goals.push_back(goal("done", when::never()));
        measuring.goals.push_back(goal("tracks", when::changed([](const Context& c) { return c.arrangement().tracks.size(); })));
        measuring.goals.push_back(goal("event", when::event("sound.savedAs")));
        FakeProbe app;
        Guide first;
        first.start(measuring, app);
        first.post("sound.savedAs");   // counted in the first run only
        app.state.tracks.push_back(daw::edit::makeTrack(app.state, "eins"));
        Progress resume;
        resume.reached.add("done");
        Guide second;
        second.start(measuring, app, resume);   // the app closed and opened again with one track
        second.tick(app);
        expect(second.state(1) == Guide::GoalState::open, "the track that was there before does not count");
        expect(second.state(2) == Guide::GoalState::open, "the event of the first run does not count");
        app.state.tracks.push_back(daw::edit::makeTrack(app.state, "zwei"));
        second.post("sound.savedAs");
        second.tick(app);
        expect(second.state(1) == Guide::GoalState::reached && second.state(2) == Guide::GoalState::reached, "both count from the resume on");

        beginTest("The tutorial to offer at the next start is the one running when the app closed");
        const auto folder = root.getChildFile("tutorials");
        folder.createDirectory();
        folder.getChildFile("a.tutorial.json").replaceWithText(tutorialJson(goalJson("g", R"({"type":"never"})")));
        TutorialManager manager(root.getChildFile("offers.json"));
        manager.setFolders({ folder });
        expectEquals(manager.resumeOffer(), juce::String(), "nothing running, nothing to offer");
        manager.setResumeOffer("x.t");
        expectEquals(manager.resumeOffer(), juce::String(), "a tutorial without a run has nothing to go on with");
        manager.saveProgress("x.t", 1, { { "g" }, {}, false });
        expectEquals(manager.resumeOffer(), juce::String("x.t"));
        {
            TutorialManager restarted(root.getChildFile("offers.json"));
            restarted.setFolders({ folder });
            expectEquals(restarted.resumeOffer(), juce::String("x.t"), "it survives the restart");
            restarted.clearResumeOffer("x.other");
            expectEquals(restarted.resumeOffer(), juce::String("x.t"), "only the named tutorial takes it back");
            restarted.clearResumeOffer("x.t");
        }
        {
            TutorialManager restarted(root.getChildFile("offers.json"));
            restarted.setFolders({ folder });
            expectEquals(restarted.resumeOffer(), juce::String(), "taken back");
            expect(restarted.status("x.t") == TutorialManager::Status::begun, "the run stays (the menu keeps \"begonnen\")");
            restarted.setResumeOffer("x.t");
            restarted.saveProgress("x.t", 1, { { "g" }, {}, true });
            expectEquals(restarted.resumeOffer(), juce::String(), "finishing takes it back");
            restarted.saveProgress("x.t", 1, { { "g" }, {}, false });
            restarted.setResumeOffer("x.t");
            restarted.resetRun("x.t");
            expectEquals(restarted.resumeOffer(), juce::String(), "so does beginning anew");
        }
        root.deleteRecursively();
    }

    static void writeSilentWav(const juce::File& file)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        juce::WavAudioFormat format;
        std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
        auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions {}.withSampleRate(48000.0).withNumChannels(1).withBitsPerSample(16));
        juce::AudioBuffer<float> buffer(1, 480);
        buffer.clear();
        if (writer != nullptr)
            writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    }

    void extras()
    {
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialExtras");
        root.deleteRecursively();
        const auto source = root.getChildFile("quelle");
        source.getChildFile("beigaben").createDirectory();
        source.getChildFile("beigaben/clean.nam").replaceWithText(R"({"version":"0.5.4","architecture":"WaveNet","config":{},"weights":[0.1]})");
        writeSilentWav(source.getChildFile("beigaben/box.wav"));
        writeSilentWav(source.getChildFile("song/box.wav"));
        source.getChildFile("beigaben/kaputt.nam").replaceWithText("kein JSON");
        source.getChildFile("beigaben/kaputt.wav").replaceWithText("kein WAV");
        const auto never = juce::String(R"({"type":"never"})");
        const auto withExtras = [&](const juce::String& extrasJson, const juce::String& goalMore = R"(,"extras":["beigaben/clean.nam"])")
        {
            return tutorialJson(goalJson("a", never, goalMore), R"("extras":)" + extrasJson + ",").replace(R"("catalog":1)", R"("catalog":3)");
        };
        const auto both = juce::String(R"([{"file":"beigaben/clean.nam","label":"Ein Amp"},{"file":"beigaben/box.wav","label":"Eine Box"}])");
        LoadOptions options;
        options.folder = source;

        beginTest("Extras: files the user imports himself, named by goals and shown by an action");
        {
            const auto json = withExtras(both, R"(,"extras":["beigaben/box.wav","beigaben/clean.nam"])")
                                  .replace(R"("goals":[)", R"("prepare":[{"id":"showExtras"}],"goals":[)");
            const auto loaded = parseTutorial(json, Catalog::instance(), options);
            juce::StringArray found;
            for (const auto& d : loaded.diagnostics)
                found.add(d.code + "@" + d.path);
            expect(loaded.ok(), found.joinIntoString(", "));
            if (loaded.ok())
            {
                const auto& t = *loaded.tutorial;
                expect(t.extras.size() == 2 && t.extras[0].file == source.getChildFile("beigaben/clean.nam") && t.extras[1].label == "Eine Box");
                expect(t.goals[0].extras == std::vector<int> { 1, 0 }, "a goal names extras in its own order");
                expect(t.prepare == std::vector<juce::String> { "show:extras" });
            }
            expect(parseTutorial(withExtras(both, {})).ok(), "a goal need not name any; without a folder files are not checked");
        }

        beginTest("Extras: a solution drops one on a control, as the user drags it from its folder");
        {
            const auto dropping = [&](const juce::String& extra)
            {
                return withExtras(both, R"(,"solution":[{"do":"drop","extra":")" + extra + R"(","anchor":{"id":"library.list","list":"models"}}])");
            };
            const auto loaded = parseTutorial(dropping("beigaben/box.wav"), Catalog::instance(), options);
            expect(loaded.ok());
            if (loaded.ok())
            {
                const auto& step = loaded.tutorial->goals[0].solution[0];
                expect(step.kind == SolutionStep::Kind::drop && step.extra == 1 && step.anchor.id == "library.list"
                       && step.anchor.selection.value("list") == "models");
            }
            expectProblemIn(dropping("box.wav"), options, "unknownExtra", "/goals/0/solution/0/extra");
            expectProblemIn(withExtras(both, R"(,"solution":[{"do":"drop","extra":"beigaben/box.wav"}])"), options, "missingField", "/goals/0/solution/0/anchor");
        }

        beginTest("Extras: every problem with its code and place");
        {
            const auto problem = [&](const juce::String& json, const juce::String& code, const juce::String& path) { expectProblemIn(json, options, code, path); };
            problem(withExtras(both).replace(R"("catalog":3)", R"("catalog":2)"), "invalidValue", "/extras");
            problem(withExtras(both).replace(R"("catalog":3)", R"("catalog":2)"), "invalidValue", "/goals/0/extras");
            problem(withExtras(both, R"(,"extras":["beigaben/fehlt.nam"])"), "unknownExtra", "/goals/0/extras/0");
            problem(withExtras(both, R"(,"extras":["clean.nam"])"), "unknownExtra", "/goals/0/extras/0");
            problem(withExtras(both, R"(,"extras":["beigaben/box.wav","beigaben/box.wav"])"), "duplicateId", "/goals/0/extras/1");
            problem(withExtras(both, R"(,"extras":[1])"), "wrongType", "/goals/0/extras/0");
            problem(withExtras(both, R"(,"extras":[])"), "emptyList", "/goals/0/extras");
            problem(withExtras("[]", {}), "emptyList", "/extras");
            problem(withExtras(R"([{"file":"beigaben/song.mp3","label":"Lied"}])", {}), "invalidValue", "/extras/0/file");
            problem(withExtras(R"([{"file":"../clean.nam","label":"Amp"}])", {}), "invalidValue", "/extras/0/file");
            problem(withExtras(R"([{"file":"beigaben/fehlt.nam","label":"Amp"}])", {}), "mediaNotFound", "/extras/0/file");
            problem(withExtras(R"([{"file":"beigaben/clean.nam"}])", {}), "missingField", "/extras/0/label");
            problem(withExtras(R"([{"file":"beigaben/clean.nam","label":" "}])", {}), "emptyText", "/extras/0/label");
            problem(withExtras(R"([{"file":"beigaben/clean.nam","label":"Amp","alt":"x"}])", {}), "unknownField", "/extras/0/alt");
            problem(withExtras(R"(["beigaben/clean.nam"])", {}), "wrongType", "/extras/0");
            problem(withExtras(R"([{"file":"beigaben/box.wav","label":"Box"},{"file":"song/box.wav","label":"Noch eine"}])", {}), "duplicateId", "/extras/1/file");
            problem(withExtras(R"([{"file":"beigaben/kaputt.nam","label":"Amp"}])", {}), "invalidMedia", "/extras/0/file");
            problem(withExtras(R"([{"file":"beigaben/kaputt.wav","label":"Box"}])", {}), "invalidMedia", "/extras/0/file");
            problem(tutorialJson(goalJson("a", never), R"("prepare":[{"id":"showExtras"}],)").replace(R"("catalog":1)", R"("catalog":3)"),
                    "invalidValue", "/prepare/0/id");
            problem(withExtras(both, R"(,"steps":[{"say":"s","advance":{"on":"next"},"before":[{"id":"showExtras","folder":"x"}]}])"),
                    "unknownField", "/goals/0/steps/0/before/0/folder");
            juce::String many = "[";
            for (int index = 0; index < 21; ++index)
                many << (index > 0 ? "," : "") << R"({"file":"x)" << index << R"(.nam","label":"L"})";
            expectProblem(withExtras(many + "]", {}), "invalidValue", "/extras");
        }

        beginTest("Extras: labels are translated, files are not");
        {
            const auto pointers = textPointers(juce::JSON::parse(withExtras(both)));
            expect(pointers.contains("/extras/0/label") && pointers.contains("/extras/1/label"), pointers.joinIntoString(" "));
            expect(! pointers.contains("/extras/0/file") && ! pointers.contains("/goals/0/extras/0"), "paths are no texts");
            const auto file = source.getChildFile("b.tutorial.json");
            file.replaceWithText(withExtras(both));
            juce::DynamicObject::Ptr texts(new juce::DynamicObject());
            for (const auto& pointer : pointers)
                texts->setProperty(pointer, "EN " + pointer);
            juce::DynamicObject::Ptr translation(new juce::DynamicObject());
            translation->setProperty("format", 1);
            translation->setProperty("translates", "x.t");
            translation->setProperty("version", 1);
            translation->setProperty("language", "en");
            translation->setProperty("texts", juce::var(texts.get()));
            translationFile(file, "en").replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            const auto english = loadTutorial(file, Catalog::instance(), "en");
            expect(english.ok() && english.tutorial->extras[1].label == "EN /extras/1/label"
                   && english.tutorial->extras[1].file == source.getChildFile("beigaben/box.wav"));
            texts->removeProperty("/extras/0/label");
            translationFile(file, "en").replaceWithText(juce::JSON::toString(juce::var(translation.get())));
            expect(has(loadTutorial(file, Catalog::instance(), "en"), "missingTranslation", "/texts/~1extras~10~1label"));
            file.deleteFile();
            translationFile(file, "en").deleteFile();
        }

        beginTest("Extras: a package takes them along; the app copies them into one folder");
        {
            const auto file = source.getChildFile("b.tutorial.json");
            file.replaceWithText(withExtras(both));
            const auto scratch = root.getChildFile("scratch");
            const auto bare = readPackage(file, scratch);
            expect(bare.ok() && bare.files.contains("beigaben/clean.nam") && bare.files.contains("beigaben/box.wav") && ! bare.files.contains("song/box.wav"),
                   bare.files.joinIntoString(", "));
            const auto archive = root.getChildFile("b.tutorial.zip");
            expect(writePackage(bare, archive).wasOk());
            const auto packed = readPackage(archive, scratch);
            expect(packed.ok() && ! hasCode(packed, "unusedFile"), "extras are no unused files");
            const auto user = root.getChildFile("user");
            expect(installPackage(packed, user).wasOk());
            expect(user.getChildFile("x.t/beigaben/clean.nam").existsAsFile() && user.getChildFile("x.t/beigaben/box.wav").existsAsFile());

            const auto loaded = parseTutorial(withExtras(both), Catalog::instance(), options);
            const auto shown = root.getChildFile("Tutorial-Dateien/x.t");
            juce::Array<juce::File> provided;
            expect(provideExtras(*loaded.tutorial, shown, &provided).wasOk());
            expect(provided.size() == 2 && provided[0] == shown.getChildFile("clean.nam") && provided[1] == shown.getChildFile("box.wav"),
                   "flat, by file name, in the order of extras");
            expect(provided[0].hasIdenticalContentTo(source.getChildFile("beigaben/clean.nam")));
            provided[1].deleteFile();
            shown.getChildFile("clean.nam").replaceWithText("changed by the user");
            expect(provideExtras(*loaded.tutorial, shown).wasOk() && provided[1].existsAsFile(), "a deleted file comes back");
            expect(provided[0].hasIdenticalContentTo(source.getChildFile("beigaben/clean.nam")), "a changed one is copied anew");
            Tutorial none;
            const auto untouched = root.getChildFile("leer");
            expect(provideExtras(none, untouched).wasOk() && ! untouched.exists(), "no extras: no folder");
            file.deleteFile();
        }
        root.deleteRecursively();
    }

    /** Catalog revision 3: the queries and events of the arrangement tutorials (A1-A9). */
    void arrangementCatalog()
    {
        const auto& catalog = Catalog::instance();
        const std::map<juce::String, int> none;
        const auto read = [&](const FakeProbe& app, const juce::String& id, Selection selection = {})
        {
            const auto* spec = catalog.query(id);
            expect(spec != nullptr, id);
            return spec != nullptr ? spec->read(Context(app, none), selection) : juce::var();
        };
        const auto named = [](const juce::String& key, const juce::String& value)
        {
            Selection selection;
            selection.values[key] = value;
            return selection;
        };
        const auto onTrack = [](int index, std::map<juce::String, juce::String> values = {})
        {
            Selection selection;
            TrackSelection track;
            track.by = TrackSelection::By::index;
            track.index = index;
            selection.track = track;
            selection.values = std::move(values);
            return selection;
        };

        beginTest("Arrangement catalog: song parts, the loop over a part and the export range");
        {
            FakeProbe app;
            app.state.bpm = 96.0;
            const auto bar = static_cast<juce::int64>(app.state.sampleRate * 60.0 / 96.0 * 4.0);
            expect(read(app, "transport.loopBars").isVoid(), "no loop, no length");
            expect(read(app, "section.exists", named("name", "Refrain")) == juce::var(false));
            daw::ChordSection intro, refrain;
            intro.name = "Intro";
            intro.bars = 4;
            intro.text = "G | D | Em | C";
            refrain.name = "Refrain";
            refrain.firstBar = 12;
            refrain.bars = 8;
            refrain.level = 0.85f;
            app.state.chordSections = { intro, refrain };
            expect(read(app, "section.exists", named("name", " refrain ")) == juce::var(true), "names are compared trimmed, case ignored");
            expect(read(app, "section.chords", named("name", "Intro")).toString() == "G | D | Em | C");
            expectEquals(static_cast<double>(read(app, "section.level", named("name", "Intro"))), 0.5, "no level: the middle");
            expectWithinAbsoluteError(static_cast<double>(read(app, "section.level", named("name", "Refrain"))), 0.85, 0.001);
            expect(read(app, "section.bars", named("name", "Bridge")).isVoid());
            app.state.loopStart = 12 * bar;
            app.state.loopEnd = 20 * bar;
            app.state.loopEnabled = true;
            expect(read(app, "transport.loopSection").toString() == "Refrain");
            expectWithinAbsoluteError(static_cast<double>(read(app, "transport.loopBars")), 8.0, 0.001);
            expectWithinAbsoluteError(static_cast<double>(read(app, "transport.loopStart")), 13.0, 0.001, "bars count from 1");
            app.state.loopEnabled = false;
            expect(read(app, "transport.loopSection").toString().isEmpty(), "a loop that is off covers nothing");
            expect(read(app, "export.scope").toString() == "song");
            app.state.exportStart = app.state.loopStart;
            app.state.exportEnd = app.state.loopEnd;
            expect(read(app, "export.scope").toString() == "loop");
            app.state.exportEnd += bar;
            expect(read(app, "export.scope").toString() == "custom");
        }

        beginTest("Arrangement catalog: takes, fades, clips and the zoom of a track");
        {
            FakeProbe app;
            auto track = daw::edit::makeTrack(app.state, "Gitarre");
            daw::Clip first, second, plain;
            first.length = second.length = plain.length = 48000;
            first.takes = second.takes = { 0.0, 48000.0, 96000.0 };
            second.activeTake = 2;
            second.fadeOut = 2400;
            plain.fadeIn = 144;
            track.clips = { first, second, plain };
            app.state.tracks.push_back(track);
            expect(read(app, "track.activeTakes", onTrack(1)).toString() == "1,3");
            expectEquals(static_cast<int>(read(app, "track.takeVariety", onTrack(1))), 2);
            expectWithinAbsoluteError(static_cast<double>(read(app, "track.longestFade", onTrack(1))), 50.0, 0.01);
            expectEquals(static_cast<int>(read(app, "clips.count", named("kind", "audio"))), 3);
            expectEquals(static_cast<int>(read(app, "clips.count", named("kind", "midi"))), 0);
            expect(read(app, "track.activeTakes", onTrack(2)).isVoid(), "no such track");
            app.zoom = 120.0;
            expectEquals(static_cast<double>(read(app, "arrangement.zoom")), 120.0);
        }

        beginTest("Arrangement catalog: transport switches and events of revision 3");
        {
            FakeProbe app;
            expect(read(app, "transport.metronome") == juce::var(false));
            app.transportState.metronome = app.transportState.countIn = app.transportState.loopRecording = true;
            expect(read(app, "transport.metronome") == juce::var(true));
            expect(read(app, "transport.countIn") == juce::var(true));
            expect(read(app, "transport.loopRecording") == juce::var(true));
            for (const auto* event : { "transport.started", "transport.stopped", "loop.counted", "clip.edited", "track.solo",
                                       "pianoRoll.quantized", "project.saved", "project.savedAs", "import.done" })
                expect(catalog.event(event) != nullptr, event);
            for (const auto* anchor : { "loopBar.count", "chords.bar", "chords.section", "track.clip", "track.take", "progression.section",
                                        "trackfx.block", "drumarr.section", "pianoroll.quantize", "organ.drawbars", "menu.section.loud" })
                expect(catalog.anchor(anchor) != nullptr, anchor);
            expect(catalog.anchor("chords.section")->examples.contains("Refrain"), "text-keyed anchors bring examples for the audit");
            expect(catalog.anchor("track.instrument")->trackKinds == juce::StringArray { "midi" });
        }
    }

    void checkpoints()
    {
        beginTest("Checkpoints: one per goal, back goes one goal further each press, down to the start");
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryCheckpointTests");
        root.deleteRecursively();
        const auto folder = root.getChildFile("checkpoints");
        const auto progressWith = [](const juce::StringArray& reached)
        {
            Progress progress;
            progress.reached = reached;
            progress.currentGoal = "next";
            progress.tips = 2;
            return progress;
        };
        {
            Checkpoints points(folder);
            expect(! points.canGoBack(), "nothing yet");
            expect(! points.stepBack().has_value());
            points.folderFor(Checkpoints::startGoal).createDirectory();
            points.push(Checkpoints::startGoal, progressWith({}));
            points.folderFor("a").createDirectory();
            points.folderFor("a").getChildFile("Uebung.tonproj").replaceWithText("a");
            points.push("a", progressWith({ "a" }));
            points.push("b", progressWith({ "a", "b" }));
            expectEquals(static_cast<int>(points.entries().size()), 3);
            expect(points.canGoBack());
        }
        Checkpoints points(folder);
        expectEquals(static_cast<int>(points.entries().size()), 3, "they survive closing the app");
        expect(points.entries()[2].progress == progressWith({ "a", "b" }), "with the state of the run");
        expect(folder.getChildFile("a").getChildFile("Uebung.tonproj").existsAsFile());

        auto step = points.stepBack();
        expect(step.has_value() && step->goal == "b", "the first press: the state when the last goal was reached");
        expectEquals(static_cast<int>(points.entries().size()), 3, "nothing is dropped yet");
        step = points.stepBack();
        expect(step.has_value() && step->goal == "a" && step->progress.reached == juce::StringArray { "a" }, "the second: one goal further back");
        expect(! folder.getChildFile("b").exists(), "the newer checkpoint is gone");
        expect(points.peekBack().has_value() && points.peekBack()->goal == Checkpoints::startGoal);
        step = points.stepBack();
        expect(step.has_value() && step->goal == Checkpoints::startGoal && step->progress.reached.isEmpty(), "down to the start");
        expect(! points.canGoBack() && ! points.stepBack().has_value(), "and no further");

        points.push("a", progressWith({ "a" }));
        expect(points.canGoBack(), "a goal reached after going back makes a new checkpoint");
        expectEquals(static_cast<int>(points.entries().size()), 2);
        points.stepBack();
        expect(points.stepBack().has_value() == true && ! points.canGoBack());
        points.clear();
        expect(! folder.exists() && points.entries().empty(), "clearing removes the files");
        expect(Checkpoints(folder).entries().empty());
        root.deleteRecursively();
    }

    void legacyProgress()
    {
        beginTest("Progress saved before authors existed is rewritten to jamfoundry.<id> on the first read");
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryLegacyProgress");
        folder.deleteRecursively();
        folder.createDirectory();
        const auto file = folder.getChildFile("progress.json");
        file.replaceWithText(R"({"rundgang":{"version":1,"reached":["arrangement"],"remembered":{},"finished":false},"x.t":{"version":1,"reached":[],"remembered":{},"finished":true}})");
        {
            TutorialManager manager(file);
            expect(manager.status("jamfoundry.rundgang") == TutorialManager::Status::begun);
            expect(manager.savedProgress("jamfoundry.rundgang").reached == juce::StringArray { "arrangement" });
            expect(manager.status("x.t") == TutorialManager::Status::finished, "keys with an author stay");
            expect(manager.status("rundgang") == TutorialManager::Status::fresh);
        }
        const auto rewritten = file.loadFileAsString();
        expect(rewritten.contains("jamfoundry.rundgang") && ! rewritten.contains("\"rundgang\""), "the file itself was rewritten");
        folder.deleteRecursively();
    }

    void managerOrder()
    {
        beginTest("after cycles are warned about; finishing with skipped goals counts as finished");
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("jf-tut-cycle");
        root.deleteRecursively();
        const auto folder = root.getChildFile("cycle");
        folder.createDirectory();
        const auto make = [](const juce::String& id, const juce::String& after)
        {
            return tutorialJson(goalJson("g", R"({"type":"never"})"), "\"after\":[" + after + "],")
                .replace(R"("id":"t")", R"("id":")" + id + "\"").replace(R"("title":"T")", R"("title":")" + id + "\"");
        };
        folder.getChildFile("a.tutorial.json").replaceWithText(make("a", R"("x.b")"));
        folder.getChildFile("b.tutorial.json").replaceWithText(make("b", R"("x.a")"));
        folder.getChildFile("c.tutorial.json").replaceWithText(make("c", R"("x.b")"));
        TutorialManager manager(root.getChildFile("progress.json"));
        manager.setFolders({ folder });
        const auto hasCycle = [&](const juce::String& id)
        {
            const auto* entry = manager.find(id);
            return entry != nullptr && std::any_of(entry->diagnostics.begin(), entry->diagnostics.end(), [](const Diagnostic& d) { return d.code == "afterCycle"; });
        };
        expect(hasCycle("x.a") && hasCycle("x.b"), "both ends of a loop");
        expect(! hasCycle("x.c"), "one that only leads into a loop is no part of it");
        expect(manager.find("x.a")->valid(), "a warning only");

        manager.saveProgress("x.a", 1, { { "g" }, {}, true, {} });
        expect(! manager.completion("x.a")->withSkipped());
        expect(manager.status("x.a") == TutorialManager::Status::finished);
        manager.saveProgress("x.b", 1, { { "x" }, {}, true, { "g" } });
        expect(manager.status("x.b") == TutorialManager::Status::finished, "also with skipped goals");
        expect(manager.completion("x.b")->withSkipped() && manager.completion("x.b")->skipped == juce::StringArray { "g" });
        expect(manager.missingBefore("x.c").isEmpty(), "so the next one is not held back");
        expectEquals(manager.recommendedAfter("x.b"), juce::String("x.c"));
        TutorialManager again(root.getChildFile("progress.json"));
        again.setFolders({ folder });
        expect(again.completion("x.b")->skipped == juce::StringArray { "g" }, "kept in the file");
        root.deleteRecursively();
    }

    static void writeZip(const juce::File& zip, const std::vector<std::pair<juce::String, juce::String>>& entries)
    {
        juce::ZipFile::Builder builder;
        for (const auto& [name, content] : entries)
            builder.addEntry(new juce::MemoryInputStream(content.toRawUTF8(), content.getNumBytesAsUTF8(), true), 9, name, juce::Time::getCurrentTime());
        zip.deleteFile();
        juce::FileOutputStream out(zip);
        builder.writeToStream(out, nullptr);
    }

    static bool hasCode(const Package& package, const juce::String& code)
    {
        return std::any_of(package.diagnostics.begin(), package.diagnostics.end(), [&](const Diagnostic& d) { return d.code == code; });
    }

    void packages()
    {
        beginTest("A package holds the tutorial, its translations and every file it names");
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialPackageTests");
        root.deleteRecursively();
        const auto source = root.getChildFile("quelle"), user = root.getChildFile("user"), scratch = root.getChildFile("scratch");
        source.createDirectory();
        const auto json = tutorialJson(goalJson("g", R"({"type":"never"})",
                                                R"(,"image":{"file":"bilder/schritt.png","alt":"Bild"},"listen":[{"label":"Hören","file":"audio/di.wav","play":"asIs"}])"))
                              .replace(R"("id":"t")", R"("id":"paket")")
                              .replace(R"("practice":{"project":{"from":"current"},"sound":{"from":"current"}})",
                                       R"("practice":{"project":{"from":"file","file":"uebung/song.tonproj"},"sound":{"from":"file","file":"uebung/sound.json"}})");
        const auto tutorialFile = source.getChildFile("paket.tutorial.json");
        tutorialFile.replaceWithText(json);
        for (const auto* name : { "bilder/schritt.png", "audio/di.wav", "uebung/song.tonproj", "uebung/sound.json", "uebung/Audio/take.wav", "notizen.txt" })
        {
            source.getChildFile(name).getParentDirectory().createDirectory();
            source.getChildFile(name).replaceWithText(name);
        }
        source.getChildFile("uebung/song.tonproj").replaceWithText(R"(<JamFoundryProject version="1"><Track name="G"><Clip file="Audio/take.wav" relative="1"/></Track></JamFoundryProject>)");
        {
            // A translation with every text of the file.
            auto* texts = new juce::DynamicObject();
            for (const auto& pointer : textPointers(juce::JSON::parse(json)))
                texts->setProperty(pointer, "en");
            auto* translation = new juce::DynamicObject();
            translation->setProperty("format", 1);
            translation->setProperty("translates", "x.paket");
            translation->setProperty("version", 1);
            translation->setProperty("language", "en");
            translation->setProperty("texts", juce::var(texts));
            source.getChildFile("paket.en.texts.json").replaceWithText(juce::JSON::toString(juce::var(translation)));
        }
        const juce::StringArray expected { "paket.tutorial.json", "paket.en.texts.json", "uebung/song.tonproj", "uebung/Audio/take.wav",
                                           "uebung/sound.json", "bilder/schritt.png", "audio/di.wav" };

        auto bare = readPackage(tutorialFile, scratch);
        expect(bare.ok(), bare.diagnostics.empty() ? juce::String() : bare.diagnostics.front().message);
        expectEquals(bare.id, juce::String("x.paket"));
        auto files = bare.files, wanted = expected;
        files.sort(false);
        wanted.sort(false);
        expect(files == wanted, "named files, the practice project's Audio folder and the translation: " + bare.files.joinIntoString(", "));
        expect(! hasCode(bare, "unusedFile"), "a file beside a tutorial file is simply not taken");

        beginTest("Packed, unpacked and installed it is the same tutorial");
        const auto archive = root.getChildFile("out").getChildFile("paket.tutorial.zip");
        expect(writePackage(bare, archive).wasOk());
        {
            juce::ZipFile zip(archive);
            juce::StringArray names;
            for (int index = 0; index < zip.getNumEntries(); ++index)
                names.add(zip.getEntry(index)->filename);
            names.sort(false);
            expect(names == wanted, names.joinIntoString(", "));
        }
        auto packed = readPackage(archive, scratch);
        expect(packed.ok() && packed.files.size() == expected.size());
        user.getChildFile("x.paket").createDirectory();
        user.getChildFile("x.paket/alt.txt").replaceWithText("old");
        expect(installPackage(packed, user).wasOk());
        expect(user.getChildFile("x.paket/paket.tutorial.json").existsAsFile() && user.getChildFile("x.paket/uebung/Audio/take.wav").existsAsFile());
        expect(! user.getChildFile("x.paket/alt.txt").exists(), "an installed tutorial is replaced as a whole");
        expect(! user.getChildFile("x.paket/notizen.txt").exists());
        {
            TutorialManager manager(root.getChildFile("progress.json"));
            manager.setFolders({ user });
            const auto* entry = manager.find("x.paket");
            expect(entry != nullptr && entry->valid(), "the manager finds it one folder down");
            expect(entry != nullptr && isRemovable(entry->file, user));
            const auto loaded = manager.load("x.paket");
            expect(loaded.ok() && loaded.tutorial->goals[0].image == user.getChildFile("x.paket/bilder/schritt.png"), "its files are its own copies");
            manager.setLanguage("en");
            expectEquals(manager.find("x.paket")->title, juce::String("en"), "with its translation");

            expect(removeInstalled(entry->file, user).wasOk());
            manager.rescan();
            expect(manager.find("x.paket") == nullptr && ! user.getChildFile("x.paket").exists());
        }

        beginTest("Archives as people make them: one folder inside, archiver files, extra files");
        {
            std::vector<std::pair<juce::String, juce::String>> entries;
            for (const auto& name : expected)
                entries.push_back({ "Paket/" + name, source.getChildFile(name).loadFileAsString() });
            entries.push_back({ "Paket/notizen.txt", "x" });
            entries.push_back({ "Paket/.DS_Store", "x" });
            entries.push_back({ "__MACOSX/Paket/._paket.tutorial.json", "x" });
            const auto zip = root.getChildFile("ordner.tutorial.zip");
            writeZip(zip, entries);
            const auto package = readPackage(zip, scratch);
            expect(package.ok(), package.diagnostics.empty() ? juce::String() : package.diagnostics.front().message);
            expect(hasCode(package, "unusedFile"), "an extra file is a warning");
            juce::StringArray seen;
            for (const auto& diagnostic : package.diagnostics)
                seen.add(diagnostic.code + " " + diagnostic.path);
            expect(seen.size() == 2 && seen.contains("unusedFile notizen.txt"), "archiver files are ignored (noSolution is the file's own): " + seen.joinIntoString("; "));
            expect(! package.files.contains("notizen.txt"));
        }

        beginTest("Unsafe or unclear archives are refused before anything is copied");
        {
            const auto refused = [&](const std::vector<std::pair<juce::String, juce::String>>& entries, const juce::String& code, const juce::String& why)
            {
                const auto zip = root.getChildFile("schlecht.tutorial.zip");
                writeZip(zip, entries);
                const auto package = readPackage(zip, scratch);
                expect(! package.ok() && hasCode(package, code), why);
                expect(installPackage(package, user).failed());
            };
            refused({ { "paket.tutorial.json", json }, { "../boese.png", "x" } }, "packageInvalid", "a path out of the package");
            refused({ { "/abs.png", "x" }, { "paket.tutorial.json", json } }, "packageInvalid", "an absolute path");
            refused({ { "a.tutorial.json", json }, { "b.tutorial.json", json } }, "packageInvalid", "two tutorials");
            refused({ { "unten/paket.tutorial.json", json }, { "x.png", "x" } }, "packageInvalid", "no tutorial at the top");
            refused({ { "paket.tutorial.json", json } }, "mediaNotFound", "a named file is missing");
            const auto notZip = root.getChildFile("text.tutorial.zip");
            notZip.replaceWithText("kein zip");
            expect(hasCode(readPackage(notZip, scratch), "packageInvalid"), "not an archive");
            expect(hasCode(readPackage(root.getChildFile("fehlt.tutorial.zip"), scratch), "fileNotFound"));
            expect(hasCode(readPackage(source.getChildFile("notizen.txt"), scratch), "packageInvalid"), "neither a tutorial nor a package");
            expect(! user.getChildFile("x.paket").exists(), "nothing was installed");
        }

        beginTest("A file put straight into the user folder is removed with its translations");
        {
            user.createDirectory();
            const auto loose = user.getChildFile("lose.tutorial.json");
            loose.replaceWithText(tutorialJson(goalJson("g", R"({"type":"never"})")));
            user.getChildFile("lose.en.texts.json").replaceWithText("{}");
            expect(isRemovable(loose, user) && ! isRemovable(source.getChildFile("paket.tutorial.json"), user));
            expect(removeInstalled(loose, user).wasOk());
            expect(! loose.exists() && ! user.getChildFile("lose.en.texts.json").exists());
            expect(removeInstalled(tutorialFile, user).failed() && tutorialFile.existsAsFile(), "only imported tutorials");
        }
        root.deleteRecursively();
    }

    static juce::String bundleJson(const juce::String& id, const juce::String& extra = {}, int version = 1)
    {
        return tutorialJson(goalJson("g", R"({"type":"never"})"), extra).replace(R"("id":"t")", R"("id":")" + id + "\"")
                   .replace(R"("title":"T")", R"("title":")" + id + "\"").replace(R"("version":1)", R"("version":)" + juce::String(version));
    }

    void bundles()
    {
        beginTest("A package may hold several tutorials, one folder each, with an optional package.json");
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialBundles");
        root.deleteRecursively();
        const auto user = root.getChildFile("user"), scratch = root.getChildFile("scratch");
        user.createDirectory();
        const auto packageJson = juce::String(R"({"format":1,"title":"Kurs","description":"Zwei Tutorials"})");
        const auto zip = root.getChildFile("kurs.tutorial.zip");
        // b names a (after) and a picture; both live in the same package.
        writeZip(zip, { { "package.json", packageJson },
                        { "a/a.tutorial.json", bundleJson("a") },
                        { "b/b.tutorial.json", bundleJson("b", R"("after":["x.a"],)").replace(R"("tips":["t"])", R"("tips":["t"],"image":{"file":"bild.png","alt":"B"})")},
                        { "b/bild.png", "png" } });
        auto set = readPackages(zip, scratch);
        expect(set.ok(), set.diagnostics.empty() ? juce::String() : set.diagnostics.front().message);
        expect(set.bundle && set.tutorials.size() == 2 && set.title == "Kurs" && set.description == "Zwei Tutorials");
        if (set.tutorials.size() == 2)
            expect(set.tutorials[0].id == "x.a" && set.tutorials[1].id == "x.b" && set.tutorials[1].files.contains("bild.png"));

        // After installing, `after` inside the package is known to the manager (no unknownTutorial).
        const auto plan = importPlan(set, [](const juce::String&) -> std::optional<int> { return std::nullopt; });
        expect(plan.size() == 2 && ! plan[0].replaces && ! plan[1].replaces);
        expect(installPackages(set, user).wasOk());
        expect(user.getChildFile("x.a/a.tutorial.json").existsAsFile() && user.getChildFile("x.b/bild.png").existsAsFile());
        {
            TutorialManager manager(root.getChildFile("progress.json"));
            manager.setFolders({ user });
            const auto* b = manager.find("x.b");
            expect(b != nullptr && b->valid());
            expect(b != nullptr && std::none_of(b->diagnostics.begin(), b->diagnostics.end(), [](const Diagnostic& d) { return d.code == "unknownTutorial"; }),
                   "after names a tutorial of the same package");
        }

        beginTest("Videos, posters, step pictures and GIFs of several tutorials are packed and checked");
        {
            const unsigned char gif[] = { 'G','I','F','8','9','a', 1,0,1,0, 0x80,0,0, 0,0,0, 0xff,0xff,0xff, 0x21,0xf9,4,1,0,0,0,0, 0x2c,0,0,0,0,1,0,1,0,0, 2,2,0x44,1,0, 0x3b };
            const auto media = root.getChildFile("medien.tutorial.zip");
            const auto rich = bundleJson("m").replace(R"("tips":["t"])", R"("tips":["t"],"image":{"file":"anim.gif","alt":"G"},"video":{"file":"film.mp4","alt":"V","poster":"poster.png"})"
                                                      R"(,"steps":[{"say":"S","advance":{"on":"next"},"image":{"file":"schritt.png","alt":"S"}}])");
            auto writeBytes = [&](const juce::File& zipFile, bool withPoster)
            {
                juce::ZipFile::Builder builder;
                const auto add = [&](const juce::String& name, const juce::MemoryBlock& block)
                { builder.addEntry(new juce::MemoryInputStream(block.getData(), block.getSize(), true), 9, name, juce::Time::getCurrentTime()); };
                const auto text = [&](const juce::String& name, const juce::String& content) { add(name, juce::MemoryBlock(content.toRawUTF8(), content.getNumBytesAsUTF8())); };
                text("m/m.tutorial.json", rich);
                text("n/n.tutorial.json", bundleJson("n"));
                add("m/anim.gif", juce::MemoryBlock(gif, sizeof(gif)));
                text("m/film.mp4", "mp4");
                if (withPoster)
                    text("m/poster.png", "png");
                text("m/schritt.png", "png");
                zipFile.deleteFile();
                juce::FileOutputStream out(zipFile);
                builder.writeToStream(out, nullptr);
            };
            writeBytes(media, true);
            const auto read = readPackages(media, scratch);
            expect(read.ok(), read.diagnostics.empty() ? juce::String() : read.diagnostics.front().message);
            if (read.tutorials.size() == 2)
            {
                const auto& files = read.tutorials[0].files;
                expect(files.contains("anim.gif") && files.contains("film.mp4") && files.contains("poster.png") && files.contains("schritt.png"), "every named media file is in the package");
            }
            const auto target = root.getChildFile("media-user");
            target.createDirectory();
            expect(installPackages(read, target).wasOk());
            expect(target.getChildFile("x.m/poster.png").existsAsFile() && target.getChildFile("x.m/schritt.png").existsAsFile() && target.getChildFile("x.m/anim.gif").existsAsFile());
            // A missing poster is found when the package is read.
            const auto broken = root.getChildFile("ohne-poster.tutorial.zip");
            writeBytes(broken, false);
            const auto bad = readPackages(broken, scratch);
            expect(! bad.ok(), "a named poster that is not in the package is refused");
        }

        beginTest("A package with one bad tutorial imports nothing; findings are per tutorial");
        {
            const auto bad = root.getChildFile("schlecht.tutorial.zip");
            writeZip(bad, { { "c/c.tutorial.json", bundleJson("c") }, { "d/d.tutorial.json", bundleJson("d").replace(R"("minutes":5)", R"("minutes":0)") } });
            const auto both = readPackages(bad, scratch);
            expect(! both.ok() && both.tutorials.size() == 2);
            expect(both.tutorials[0].ok() && ! both.tutorials[1].ok() && hasCode(both.tutorials[1], "invalidValue"), "the finding belongs to d");
            expect(installPackages(both, user).failed());
            expect(! user.getChildFile("x.c").exists() && ! user.getChildFile("x.d").exists(), "not even the good one is copied");

            const auto reserved = root.getChildFile("reserviert.tutorial.zip");
            writeZip(reserved, { { "c/c.tutorial.json", bundleJson("c") },
                                 { "r/r.tutorial.json", bundleJson("r").replace(R"("id":"x","name")", R"("id":"jamfoundry","name")") } });
            const auto res = readPackages(reserved, scratch);
            expect(! res.ok() && hasCode(res.tutorials[1], "reservedAuthor") && ! hasCode(res.tutorials[0], "reservedAuthor"), "reservedAuthor per tutorial");

            const auto twice = root.getChildFile("doppelt.tutorial.zip");
            writeZip(twice, { { "c/c.tutorial.json", bundleJson("c") }, { "d/d.tutorial.json", bundleJson("c") } });
            const auto dup = readPackages(twice, scratch);
            expect(! dup.ok() && std::any_of(dup.diagnostics.begin(), dup.diagnostics.end(), [](const Diagnostic& d) { return d.code == "duplicateId"; }), "one id twice");

            const auto noFile = root.getChildFile("ohne.tutorial.zip");
            writeZip(noFile, { { "c/c.tutorial.json", bundleJson("c") }, { "leer/notiz.txt", "x" } });
            expect(! readPackages(noFile, scratch).ok(), "a folder without a tutorial file");

            const auto badJson = root.getChildFile("pj.tutorial.zip");
            writeZip(badJson, { { "package.json", R"({"format":1})" }, { "c/c.tutorial.json", bundleJson("c") } });
            expect(! readPackages(badJson, scratch).ok(), "package.json needs a title");
        }

        beginTest("The question tells what is new and what is replaced, with versions; a swap is all or nothing");
        {
            const auto newer = root.getChildFile("neuer.tutorial.zip");
            writeZip(newer, { { "a/a.tutorial.json", bundleJson("a", {}, 3) }, { "e/e.tutorial.json", bundleJson("e") } });
            const auto update = readPackages(newer, scratch);
            expect(update.ok());
            const auto replaced = importPlan(update, [](const juce::String& id) -> std::optional<int> { return id == "x.a" ? std::optional<int>(1) : std::nullopt; });
            expect(replaced.size() == 2 && replaced[0].replaces && replaced[0].replacedVersion == 1 && replaced[0].version == 3 && ! replaced[1].replaces);
            user.getChildFile("x.a/alt.txt").replaceWithText("old");
            expect(installPackages(update, user).wasOk());
            expect(! user.getChildFile("x.a/alt.txt").exists() && user.getChildFile("x.e").isDirectory());
            expect(user.findChildFiles(juce::File::findFilesAndDirectories, false, ".*").isEmpty(), "no staging or backup folders are left");
        }

        beginTest("--tutorial-pack: several files or a folder make one package; limits count per package");
        {
            const auto folder = root.getChildFile("quelle");
            folder.getChildFile("p").createDirectory();
            folder.getChildFile("p/p.tutorial.json").replaceWithText(bundleJson("p"));
            folder.getChildFile("q").createDirectory();
            folder.getChildFile("q/q.tutorial.json").replaceWithText(bundleJson("q"));
            folder.getChildFile("package.json").replaceWithText(packageJson);
            const auto fromFolder = readPackages(folder, scratch);
            expect(fromFolder.ok() && fromFolder.tutorials.size() == 2 && fromFolder.title == "Kurs", "a folder");
            const auto packed = root.getChildFile("out/kurs.tutorial.zip");
            expect(writePackages(fromFolder, packed).wasOk());
            const auto again = readPackages(packed, scratch);
            expect(again.ok() && again.tutorials.size() == 2 && again.bundle && again.title == "Kurs", "packed and read again");
            const auto files = readPackages(juce::Array<juce::File> { folder.getChildFile("q/q.tutorial.json"), folder.getChildFile("p/p.tutorial.json") }, scratch);
            expect(files.ok() && files.tutorials.size() == 2 && files.title.isEmpty(), "several files");
            const auto packedFiles = root.getChildFile("out/lose.tutorial.zip");
            expect(writePackages(files, packedFiles).wasOk() && readPackages(packedFiles, scratch).tutorials.size() == 2);
            const auto report = packageSetReport(packed, again);
            expect(report.getProperty("tutorials", {}).size() == 2 && static_cast<bool>(report.getProperty("valid", false)), "a report per tutorial");

            // One tutorial still packs the old way: the file at the top, named by its id.
            const auto single = readPackages(folder.getChildFile("q/q.tutorial.json"), scratch);
            const auto singleZip = root.getChildFile("out/x.q.tutorial.zip");
            expect(writePackages(single, singleZip).wasOk());
            juce::ZipFile zipFile(singleZip);
            expect(zipFile.getNumEntries() == 1 && zipFile.getEntry(0)->filename == "q.tutorial.json");
        }
        root.deleteRecursively();
    }

    void updates()
    {
        beginTest("A copy that is older than another with the same id warns (olderVersion)");
        {
            const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryTutorialOlder");
            root.deleteRecursively();
            const auto first = root.getChildFile("first"), second = root.getChildFile("second");
            first.createDirectory();
            second.createDirectory();
            first.getChildFile("a.tutorial.json").replaceWithText(bundleJson("a", {}, 3));
            second.getChildFile("a.tutorial.json").replaceWithText(bundleJson("a", {}, 1));
            TutorialManager manager(root.getChildFile("progress.json"));
            manager.setFolders({ first });
            const auto hasOlder = [&manager]
            {
                const auto* entry = manager.find("x.a");
                return entry != nullptr && std::any_of(entry->diagnostics.begin(), entry->diagnostics.end(), [](const Diagnostic& d) { return d.code == "olderVersion"; });
            };
            expect(! hasOlder());
            const auto& added = manager.addFile(second.getChildFile("a.tutorial.json"));
            expect(added.valid() && hasOlder(), "opened for the session, older than the one it replaces");
            TutorialManager other(root.getChildFile("progress2.json"));
            other.setFolders({ second, first });
            const auto* kept = other.find("x.a");
            expect(kept != nullptr && kept->version == 1 && std::any_of(kept->diagnostics.begin(), kept->diagnostics.end(), [](const Diagnostic& d) { return d.code == "olderVersion"; }),
                   "the first folder's copy stays, and says a newer one lies elsewhere");
            root.deleteRecursively();
        }

        beginTest("Handbook sections have fixed ids that manual may name");
        {
            const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryHandbookIds.md");
            file.replaceWithText("# Titel\n\n## Loop <!-- id: loop -->\nText\n### Tiefer <!-- id: tiefer -->\nmehr\n## Ohne Id\nEnde\n");
            const auto before = handbook();
            setHandbook(file);
            expect(handbookSections() == juce::StringArray({ "Loop", "Tiefer", "Ohne Id" }), "headings without the comment");
            expectEquals(handbookHeading("tiefer"), juce::String("Tiefer"));
            expectEquals(handbookHeading("Loop"), juce::String("Loop"), "a heading still works");
            expect(handbookHeading("gibt-es-nicht").isEmpty());
            expect(handbookSection("loop").startsWith("## Loop\nText") && handbookSection("loop").contains("### Tiefer") && ! handbookSection("loop").contains("Ohne Id"));
            expect(! handbookSection("tiefer").contains("<!--") && handbookSection("tiefer").endsWith("mehr"));
            setHandbook(before);
            file.deleteFile();

            // The shipped handbook: every heading has a unique id, and every shipped tutorial names sections by id.
            setHandbook(juce::File(JAMFOUNDRY_RESOURCES_DIR).getSiblingFile("docs").getChildFile("Arrangement.md"));
            expect(handbookIds().size() == handbookSections().size(), "every ## and ### heading has a unique id");
            const auto ids = handbookIds();
            for (const auto& key : ids.getAllKeys())
                expect(key.containsOnly("abcdefghijklmnopqrstuvwxyz0123456789-"), key);
            const auto rundgang = loadTutorial(juce::File(JAMFOUNDRY_RESOURCES_DIR).getChildFile("tutorials/rundgang.tutorial.json"));
            expect(rundgang.ok() && ! has(rundgang, "unknownManualSection"));
        }

        beginTest("Catalog entries are never removed or changed, only added (earlier revisions are kept)");
        {
            const auto folder = juce::File(JAMFOUNDRY_RESOURCES_DIR).getSiblingFile("tests").getChildFile("catalog-revisions");
            const auto describe = [](const std::vector<KeySpec>& keys)
            {
                juce::StringArray parts;
                for (const auto& key : keys)
                    parts.add(key.name + ":" + juce::String(static_cast<int>(key.kind)) + ":" + key.choices.joinIntoString(","));
                return parts.joinIntoString(";");
            };
            juce::StringArray now;
            const auto& catalog = Catalog::instance();
            for (const auto& a : catalog.anchors()) now.add("anchor|" + a.id + "||" + describe(a.keys));
            for (const auto& q : catalog.queries()) now.add("query|" + q.id + "|" + juce::String(static_cast<int>(q.type)) + ":" + q.choices.joinIntoString(",") + "|" + describe(q.keys));
            for (const auto& a : catalog.actions()) now.add("action|" + a.id + "||" + describe(a.keys));
            for (const auto& e : catalog.events()) now.add("event|" + e.id + "||" + describe(e.keys));
            // To write the file of a new revision: run the tests with JAMFOUNDRY_WRITE_CATALOG_REVISION=<file>.
            if (const auto target = juce::SystemStats::getEnvironmentVariable("JAMFOUNDRY_WRITE_CATALOG_REVISION", {}); target.isNotEmpty())
                juce::File(target).replaceWithText(now.joinIntoString("\n") + "\n");
            // The compatible form of a line: every choice of the old entry must still be there.
            const auto compatible = [](const juce::String& old, const juce::String& current)
            {
                if (old == current)
                    return true;
                const auto o = juce::StringArray::fromTokens(old, "|", ""), c = juce::StringArray::fromTokens(current, "|", "");
                if (o.size() != c.size() || o[0] != c[0] || o[1] != c[1])
                    return false;
                const auto subset = [](const juce::String& before, const juce::String& after)
                {
                    const auto b = juce::StringArray::fromTokens(before, ",;:", "");
                    const auto a = juce::StringArray::fromTokens(after, ",;:", "");
                    return std::all_of(b.begin(), b.end(), [&a](const juce::String& item) { return a.contains(item); });
                };
                return subset(o[2], c[2]) && subset(o[3], c[3]);
            };
            for (int revision = 1; revision <= Catalog::revision; ++revision)
            {
                const auto file = folder.getChildFile("revision-" + juce::String(revision) + ".txt");
                expect(file.existsAsFile(), "a snapshot of catalog revision " + juce::String(revision) + " is kept: tests/catalog-revisions/");
                juce::StringArray lines;
                lines.addLines(file.loadFileAsString());
                lines.removeEmptyStrings();
                expect(! lines.isEmpty());
                for (const auto& line : lines)
                {
                    const auto key = line.upToFirstOccurrenceOf("|", false, false) + "|" + line.fromFirstOccurrenceOf("|", false, false).upToFirstOccurrenceOf("|", false, false) + "|";
                    const auto match = std::find_if(now.begin(), now.end(), [&key](const juce::String& entry) { return entry.startsWith(key); });
                    expect(match != now.end(), "revision " + juce::String(revision) + " entry was removed: " + key);
                    if (match != now.end())
                        expect(compatible(line, *match), "revision " + juce::String(revision) + " entry was changed: " + line + " -> " + *match);
                }
            }
        }
    }

    void startStates()
    {
        beginTest("A practice project must stand on its own; its sound can be the start sound");
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryStartStates");
        folder.deleteRecursively();
        folder.getChildFile("start/Audio").createDirectory();
        folder.getChildFile("start/Audio/take.wav").replaceWithText("x");
        const auto writeProject = [&](const juce::String& clips, bool withSound)
        {
            juce::String xml = "<JamFoundryProject version=\"1\"><Track id=\"" + juce::Uuid().toString() + "\" name=\"G\">" + clips + "</Track>";
            if (withSound)
                xml << "<Session><Sound><SoundState/></Sound></Session>";
            xml << "</JamFoundryProject>";
            folder.getChildFile("start/start.tonproj").replaceWithText(xml);
        };
        const auto withPractice = [](const juce::String& sound, int catalog)
        {
            return tutorialJson(goalJson("g", R"({"type":"never"})"))
                .replace(R"("catalog":1)", R"("catalog":)" + juce::String(catalog))
                .replace(R"("practice":{"project":{"from":"current"},"sound":{"from":"current"}})",
                         R"("practice":{"project":{"from":"file","file":"start/start.tonproj"},"sound":{"from":")" + sound + R"("}})");
        };
        LoadOptions options;
        options.folder = folder;
        const auto inside = juce::String(R"(<Clip file="Audio/take.wav" relative="1"/>)");

        writeProject(inside, true);
        auto loaded = parseTutorial(withPractice("project", 2), Catalog::instance(), options);
        expect(loaded.ok(), loaded.diagnostics.empty() ? juce::String() : loaded.diagnostics.front().message);
        expect(loaded.ok() && loaded.tutorial->practice.sound == Practice::Sound::project);
        expect(parseTutorial(withPractice("current", 1), Catalog::instance(), options).ok(), "catalog 1 files stay valid");

        expectProblemIn(withPractice("project", 1), options, "invalidValue", "/practice/sound/from");
        expectProblemIn(withPractice("project", 2).replace(R"({"from":"file","file":"start/start.tonproj"})", R"({"from":"blank"})"),
                        options, "invalidValue", "/practice/sound/from");
        writeProject(inside, false);
        expectProblemIn(withPractice("project", 2), options, "projectWithoutSound", "/practice/project/file");
        expect(parseTutorial(withPractice("current", 2), Catalog::instance(), options).ok(), "without its sound only when the sound is the project's");
        writeProject(R"(<Clip file="/somewhere/riff.wav" relative="0"/>)", true);
        expectProblemIn(withPractice("project", 2), options, "projectNotSelfContained", "/practice/project/file");
        writeProject(R"(<Clip file="Audio/fehlt.wav" relative="1"/>)", true);
        expectProblemIn(withPractice("project", 2), options, "mediaNotFound", "/practice/project/file");
        writeProject(R"(<Clip pattern="0"/><Clip><Notes/></Clip>)", true);
        expect(parseTutorial(withPractice("project", 2), Catalog::instance(), options).ok(), "pattern and MIDI clips have no files");
        folder.getChildFile("start/start.tonproj").replaceWithText("<Etwas/>");
        expectProblemIn(withPractice("project", 2), options, "invalidValue", "/practice/project/file");
        folder.deleteRecursively();
    }
};

static TutorialTests tutorialTests;
