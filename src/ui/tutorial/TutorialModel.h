#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "daw/Arrangement.h"
#include "presets/PresetManager.h"

/** Interactive tutorials: a tutorial is a list of goals the user reaches in
    the app. A goal is recognised from the app's state (and from events such
    as "sound saved"); when the user is stuck it offers tips and a walkthrough
    in which the controls involved light up one after another, with the views,
    windows and menus they live in opened on the way.

    This header is free of components: tutorials, goals and conditions are
    plain data and functions, evaluated against a Probe (the app's state) so
    that they can be tested without a window. See docs/Tutorial.md. */
namespace tutorial
{
/** German UI text from a UTF-8 literal (as daw::text / uiText). */
inline juce::String text(const char* utf8Text) { return juce::String(juce::CharPointer_UTF8(utf8Text)); }

/** Transport and project, as far as tutorials read them. */
struct Transport
{
    bool playing = false;
    bool recording = false;
    bool freeRecording = false; // the first loop of an empty project is being recorded
    juce::int64 position = 0;   // samples
    bool hasProjectFile = false;
    bool unsaved = false;
    // Catalog revision 3 (arrangement tutorials).
    bool metronome = false;
    bool countIn = false;
    bool loopRecording = false; // recording in the loop: every pass becomes a take
};

/** The live rig beyond its sound, as far as tutorials read it. */
struct RigExtras
{
    int knownPlugins = 0;                // VST3 plugins the plugin search knows
    juce::StringArray openPluginWindows; // names of the chain's plugins whose window is open
    int ownSounds = 0;                   // sounds in the user's list
};

/** One list of the library (NAM models or IRs). */
struct LibraryList
{
    int count = 0;       // entries
    int shown = 0;       // entries the search lets through
    juce::String search; // the search text
};

/** The library view: both lists and the one the action buttons act on ("models" or "irs"). */
struct LibraryState
{
    LibraryList models, irs;
    juce::String active { "models" };
};

/** Read-only view of the app. The app implements it; tests fake it. */
class Probe
{
public:
    virtual ~Probe() = default;
    /** "rig", "arrangement" or "library". */
    [[nodiscard]] virtual juce::String view() const = 0;
    [[nodiscard]] virtual const SoundState& sound() const = 0;
    [[nodiscard]] virtual const daw::ArrangementState& arrangement() const = 0;
    [[nodiscard]] virtual Transport transport() const = 0;
    /** Whether an anchor (a control, a window's control) is on screen; the
        name as Anchors knows it ("chain.block/drive", "track.arm/<uuid>"). */
    [[nodiscard]] virtual bool isShowing(const juce::String& anchor) const = 0;
    /** The track selected in the arrangement; -1 if none. */
    [[nodiscard]] virtual int selectedTrack() const { return -1; }
    /** An audio device is open and delivers input. */
    [[nodiscard]] virtual bool audioInput() const { return false; }
    /** A VST3 plugin of this name is known to the plugin catalog. */
    [[nodiscard]] virtual bool hasPlugin(const juce::String&) const { return false; }
    /** Changes when another project is opened or a new one begun, not when the
        same project is saved under another name. */
    [[nodiscard]] virtual juce::String projectIdentity() const { return {}; }
    /** The open project's file, stable across restarts (the identity above is not); empty if it has none. */
    [[nodiscard]] virtual juce::String projectPath() const { return {}; }
    /** Plugins known and open, own sounds. */
    [[nodiscard]] virtual RigExtras rigExtras() const { return {}; }
    /** The NAM and IR lists of the library. */
    [[nodiscard]] virtual LibraryState library() const { return {}; }

    // Catalog revision 3 (arrangement tutorials) -------------------------------
    /** The zoom of the arrangement's timeline in pixels per second; 0 if unknown. */
    [[nodiscard]] virtual double arrangementZoom() const { return 0.0; }
    /** A MIDI input device (a keyboard) is connected. */
    [[nodiscard]] virtual bool midiInput() const { return false; }

    // Catalog revision 6 ---------------------------------------------------------
    /** How many clips are selected in the arrangement. */
    [[nodiscard]] virtual int selectedClips() const { return 0; }
};

/** What a running tutorial keeps about the project: the tracks that were added
    while it runs (in the order they appeared) and tracks it remembers by name. */
struct Memory
{
    std::vector<juce::Uuid> known;     // tracks seen so far
    std::vector<juce::Uuid> added;     // tracks that appeared after the start, oldest first
    std::map<juce::String, juce::Uuid> remembered;

    /** Notes the tracks of the state: new ones go to `added` (not on the first call). */
    void observe(const daw::ArrangementState&, bool initial);
};

/** What is kept of a tutorial run between sessions: the goals reached, the
    tracks remembered by name, and whether it was finished; then the rest of
    the run's state. Measurements (changed, increased, decreased, event) are
    not kept: they begin anew when the run goes on. */
struct Progress
{
    juce::StringArray reached;
    std::map<juce::String, juce::Uuid> remembered;
    bool finished = false;
    /** The required goals that are skipped (by the user, or because their requirements
        were not met): a finished tutorial with some is "finished with skipped goals". */
    juce::StringArray skipped;
    /** The tracks that appeared during the run, oldest first (the selection "added"). */
    std::vector<juce::Uuid> added;
    /** The current goal (empty when none is open) and the tips shown for it. */
    juce::String currentGoal;
    int tips = 0;
    /** The project file the run belongs to; empty if it had none. */
    juce::String projectPath;

    bool operator==(const Progress&) const = default;
};

/** Which track a reference means. */
struct TrackSelection
{
    enum class By { index, selected, firstOfKind, returnSlot, added, remembered };
    By by = By::selected;
    int index = 1;           // index: 1 = top track
    juce::String kind;       // firstOfKind: "audio", "drum", "midi"
    int slot = 0;            // returnSlot: 0 = A ... 3 = D
    juce::String name;       // remembered
};

/** A selection of one control of many, or one value of a query or action:
    the track, and the other keys by name ("block" -> "drive"). */
struct Selection
{
    std::optional<TrackSelection> track;
    std::map<juce::String, juce::String> values;
    [[nodiscard]] juce::String value(const juce::String& key) const
    {
        const auto found = values.find(key);
        return found == values.end() ? juce::String() : found->second;
    }
};

/** A control a tutorial points at: a catalog id and, for controls that exist
    more than once, which one. The name Anchors knows is made from it while the
    tutorial runs (concreteAnchor), because "the selected track" changes. */
struct AnchorRef
{
    AnchorRef() = default;
    AnchorRef(juce::String anchorId) : id(std::move(anchorId)) {}
    AnchorRef(const char* anchorId) : id(anchorId) {}
    juce::String id;
    Selection selection;
    [[nodiscard]] bool isEmpty() const noexcept { return id.isEmpty(); }
};

/** What a condition sees: the app, and how often each event was posted since
    the tutorial started (when::event counts from its own begin()). */
class Context
{
public:
    Context(const Probe& appState, const std::map<juce::String, int>& eventsSinceBegin, const Memory* tutorialMemory = nullptr)
        : app(appState), counts(eventsSinceBegin), memory(tutorialMemory) {}

    [[nodiscard]] juce::String view() const { return app.view(); }
    [[nodiscard]] const SoundState& sound() const { return app.sound(); }
    [[nodiscard]] const daw::ArrangementState& arrangement() const { return app.arrangement(); }
    [[nodiscard]] Transport transport() const { return app.transport(); }
    [[nodiscard]] bool isShowing(const juce::String& anchor) const { return app.isShowing(anchor); }
    /** How often an event was posted since the tutorial started. */
    [[nodiscard]] int events(const juce::String& id) const
    {
        const auto found = counts.find(id);
        return found == counts.end() ? 0 : found->second;
    }

    /** The track a selection means right now; nullptr if there is none. */
    [[nodiscard]] const daw::Track* track(const TrackSelection&) const;
    /** The name Anchors knows for a reference: "id", "id/value" or "id/<track uuid>";
        "id/-" when its track does not exist (it then never shows). */
    [[nodiscard]] juce::String concreteAnchor(const AnchorRef&) const;
    [[nodiscard]] bool isShowing(const AnchorRef& anchor) const { return app.isShowing(concreteAnchor(anchor)); }

    const Probe& app;

private:
    const std::map<juce::String, int>& counts;
    const Memory* memory = nullptr;
};

/** A check against the app. begin() is called once when the goal (or the
    walkthrough step) begins and may remember values, so that test() can tell
    whether something changed since. */
struct Condition
{
    std::function<void(const Context&)> begin;
    std::function<bool(const Context&)> test;

    void start(const Context& context) const { if (begin) begin(context); }
    [[nodiscard]] bool holds(const Context& context) const { return test && test(context); }
};

/** Building blocks for conditions. */
namespace when
{
/** True while the function returns true. */
Condition state(std::function<bool(const Context&)> check);
/** True once the event was posted `times` times since begin() (the goal's or the step's start). */
Condition event(const juce::String& id, int times = 1);
/** True while the anchor is on screen (e.g. a window is open). */
Condition showing(const AnchorRef& anchor);
Condition all(std::vector<Condition>);
Condition any(std::vector<Condition>);
/** True while the condition does not hold. */
Condition negate(Condition);
/** Never true: the goal is only left with "Weiter" (or skipped). */
Condition never();

/** True when the selected value differs from its value when the goal began. */
template <typename Select>
Condition changed(Select select)
{
    using Value = std::decay_t<decltype(select(std::declval<const Context&>()))>;
    auto start = std::make_shared<std::optional<Value>>();
    return { [start, select](const Context& context) { *start = select(context); },
             [start, select](const Context& context) { return start->has_value() && ! (select(context) == **start); } };
}
} // namespace when

/** A key combination, shown as key caps and pressed by solution steps. */
struct KeyCombo
{
    juce::String key;   // "T", "7", "space", "tab", "enter", "escape", "delete", "backspace", "left" … "F12", "+", "-", "[", "]"
    bool ctrl = false, shift = false, alt = false;

    [[nodiscard]] juce::KeyPress toKeyPress() const;
    /** The caps in the app's language ("de": { "Strg", "Umschalt", "T" }; any other: English). */
    [[nodiscard]] juce::StringArray caps(const juce::String& appLanguage = "de") const;
    /** The key names KeyCombo understands besides single letters and digits. */
    static const juce::StringArray& namedKeys();
};

/** A video next to a poster: the sidebar shows the poster with a play button,
    which opens the file in the system's player. */
struct Video
{
    juce::File file;
    juce::String alt;
    juce::File poster;
    [[nodiscard]] bool isEmpty() const noexcept { return file == juce::File(); }
};

/** When a walkthrough moves on to its next hint. */
enum class Advance
{
    click,     // the user clicks the lit control
    condition, // `until` holds (e.g. a menu entry was chosen)
    next,      // the user presses "Weiter"
    time,      // after holdMs
    goalDone   // only when the goal is reached (the walkthrough then ends)
};

/** One step of a walkthrough: something lights up, with a caption. */
struct Hint
{
    /** What lights up (see AnchorRef). Empty: only the caption, in the sidebar. */
    AnchorRef anchor;
    juce::String caption;
    /** Actions run first, in order: "view:arrangement", "open:jamTrack" … */
    std::vector<juce::String> before;
    /** The way to the anchor (from the catalog): run after `before`, but only
        if the anchor is not on screen already. */
    std::vector<juce::String> route;
    Advance advance = Advance::click;
    std::optional<Condition> until;  // Advance::condition
    std::optional<Condition> skipIf; // already true when the step comes up: left out
    int holdMs = 2500;               // Advance::time
    std::vector<KeyCombo> keys;      // shown as key caps with the caption
    juce::File image;                // shown in the sidebar under the caption (.png, .jpg, .gif)
    juce::String imageText;
    Video video;
};

/** Something a tutorial or goal needs (an audio input, a plugin): a tutorial's
    is checked when it starts, a goal's at the start and again when the goal is up. */
struct Requirement
{
    Condition check;
    juce::String reason;   // why it cannot be done without it
};

/** A track a goal remembers under a name when it is reached ("the track you made"). */
struct Remember
{
    juce::String name;
    TrackSelection track;
};

/** An example to listen to: a DI recording played through the live rig instead
    of the guitar, or (asIs) a file played unchanged while the rig is silent. */
struct Listen
{
    juce::String label;
    juce::File file;
    bool asIs = false;
};

/** A file the tutorial brings for the user to import himself (an NAM model, an IR, a
    piece of music): the app copies it into a folder the user sees and shows it there. */
struct Extra
{
    juce::File file;
    juce::String label;  // what it is, for the user
};

/** When help offers itself while a goal stays open. */
struct Nudge
{
    int tipAfterSeconds = 45;      // the "Tipp" button pulses
    int showMeAfterSeconds = 120;  // "Zeig es mir" pulses
    int missedClicks = 3;          // presses beside the lit control: the spotlight insists
};

/** One step of a goal's solution: what --tutorial-verify does in the app to
    prove the goal can be reached. Never run for users. */
struct SolutionStep
{
    enum class Kind { click, doubleClick, type, key, select, set, action, post, playInput, wait, drop };
    Kind kind = Kind::wait;
    AnchorRef anchor;            // click, doubleClick, type, select, set, drop (where the file is dropped)
    juce::String text;           // type: the text; select: the item's text
    bool enter = false;          // type: press Enter afterwards
    KeyCombo key;                // key
    double value = 0.0;          // set: the slider's value
    juce::String action;         // action (runtime form, "view:rig")
    juce::String event;          // post (runtime form)
    juce::File file;             // playInput
    int extra = -1;              // drop: the extra (index into Tutorial::extras) dragged from its folder
    int ms = 0;                  // wait, playInput: how long
};

struct Goal
{
    juce::String id;
    juce::String title;
    juce::String text;
    /** Shown in the goal's row when it is reached, until the next goal is reached. */
    juce::String reachedText;
    /** Reached when the user presses "Weiter" (done is never true then). */
    bool confirmed = false;
    /** Shown one after another when the user asks for a tip. */
    std::vector<juce::String> tips;
    /** "Zeig es mir": the controls involved, in order. */
    std::vector<Hint> walkthrough;
    Condition done;
    /** May be left open; it is passed by once a later goal is reached. */
    bool optional = false;
    /** Begins (and is checked) only once it is the current goal, instead of
        from the start of the tutorial. For conditions that compare with the
        state when this goal comes up ("one more track than before"). */
    bool beginsWhenCurrent = false;
    /** Not met when the tutorial starts: the goal is skipped. */
    std::vector<Requirement> needs;
    std::vector<Remember> remember;
    /** Holds after the goal was reached (measured from that moment): the goal is open again. */
    std::optional<Condition> lostIf;
    /** Overrides the tutorial's nudge for this goal. */
    std::optional<Nudge> nudge;
    /** Shown with the goal's text. */
    std::vector<KeyCombo> keys;
    juce::File image;
    juce::String imageText;      // what the picture shows (alternative text)
    Video video;
    std::vector<Listen> listen;
    juce::String manualSection;  // a heading of the handbook
    /** The tutorial's extras this goal is about (indices into Tutorial::extras): a button each. */
    std::vector<int> extras;
    /** For --tutorial-verify only. */
    std::vector<SolutionStep> solution;
};

/** The state a tutorial starts from. */
struct Practice
{
    enum class Project { current, blank, file };
    /** project: the sound saved with the practice project (Project::file only). */
    enum class Sound { current, cleanEffects, file, project };
    Project project = Project::current;
    juce::File projectFile;      // Project::file: a .tonproj with its folder (copied before use)
    Sound sound = Sound::current;
    juce::File soundFile;        // Sound::file: a sound as JSON
    [[nodiscard]] bool changesSomething() const noexcept { return project != Project::current || sound != Sound::current; }
};

/** Who wrote a tutorial. The id is the author's namespace: "jamfoundry" is
    reserved for the tutorials shipped with the app. */
struct Author
{
    juce::String id;
    juce::String name;
};

/** The author id of the shipped tutorials; an import with it is refused. */
inline constexpr const char* reservedAuthor = "jamfoundry";

struct Tutorial
{
    /** The full id "<author.id>.<localId>": key of progress, of --tutorial=, of the
        import folder and of the practice folder; what `after` names. */
    juce::String id;
    juce::String localId;  // the file's "id", unique within the author
    Author author;
    juce::String description;
    int minutes = 10;      // estimated duration
    juce::String difficulty = "beginner"; // "beginner", "intermediate", "advanced"
    juce::String title;
    juce::String intro;
    juce::String outro;
    juce::String chapter;  // for the menu
    int order = 0;         // in the menu, within the chapter
    int version = 1;
    /** Progress saved by an older version than this is dropped. */
    int keepsProgressFrom = 1;
    /** The catalog revision the file was written for. */
    int catalog = 1;
    juce::String language = "de";   // a language tag: "de", "en", "pt-BR" ...
    /** Tutorials recommended before this one (full ids). */
    juce::StringArray after;
    /** Offered once the first-run assistant is done. */
    bool offerAfterSetup = false;
    Practice practice;
    Nudge nudge;
    /** The file's folder; media and practice files are relative to it. */
    juce::File folder;
    /** Not met: the tutorial cannot start (the reasons are shown). */
    std::vector<Requirement> needs;
    /** Actions run when the tutorial starts (e.g. "view:rig"). */
    std::vector<juce::String> prepare;
    std::vector<Goal> goals;
    /** Files for the user to import himself; their names differ (they share one folder). */
    std::vector<Extra> extras;
};

/** Where an anchor is on screen, if it is (screen coordinates). */
class AnchorResolver
{
public:
    virtual ~AnchorResolver() = default;
    [[nodiscard]] virtual std::optional<juce::Rectangle<int>> screenBounds(const juce::String& anchor) const = 0;
};

/** Runs a navigation action ("view:arrangement"); false if unknown or impossible. */
class ActionRunner
{
public:
    virtual ~ActionRunner() = default;
    virtual bool run(const juce::String& action) = 0;
};

/** The full id of a tutorial from its author and its own id. */
[[nodiscard]] inline juce::String fullId(const juce::String& authorId, const juce::String& localId) { return authorId + "." + localId; }

/** "verb:argument" split at the first colon ("open:block:drive" -> "open", "block:drive"). */
[[nodiscard]] std::pair<juce::String, juce::String> splitAction(const juce::String& action);
/** "chain.block/drive" -> "chain.block", "drive"; "arrangement.record" -> "arrangement.record", "". */
[[nodiscard]] std::pair<juce::String, juce::String> splitAnchor(const juce::String& anchor);
/** Whether a menu entry's text is the one wanted: the text up to a tab (the
    shortcut) equals it, or (not exact) starts with it. */
[[nodiscard]] bool menuItemMatches(const juce::String& itemText, const juce::String& wanted, bool exact = false);
/** The reasons of the requirements that are not met now. */
[[nodiscard]] juce::StringArray unmetRequirements(const std::vector<Requirement>&, const Context&);
} // namespace tutorial
