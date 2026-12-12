#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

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
    /** Whether an anchor (a control, a window's control) is on screen. */
    [[nodiscard]] virtual bool isShowing(const juce::String& anchor) const = 0;
};

/** What a condition sees: the app, and how often each event was posted since
    the tutorial started (when::event counts from its own begin()). */
class Context
{
public:
    Context(const Probe& appState, const std::map<juce::String, int>& eventsSinceBegin)
        : app(appState), counts(eventsSinceBegin) {}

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

    const Probe& app;

private:
    const std::map<juce::String, int>& counts;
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
Condition showing(const juce::String& anchor);
Condition all(std::vector<Condition>);
Condition any(std::vector<Condition>);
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

/** When a walkthrough moves on to its next hint. */
enum class Advance
{
    click,     // the user clicks the lit control
    condition, // `until` holds (e.g. a menu entry was chosen)
    next,      // the user presses "Weiter"
    time       // after holdMs
};

/** One step of a walkthrough: something lights up, with a caption. */
struct Hint
{
    /** What lights up: a registered anchor ("arrangement.record"), an area of
        one ("chain/drive") or a menu entry ("menu:Return-Spur"). Empty: only
        the caption, in the sidebar. */
    juce::String anchor;
    juce::String caption;
    /** Actions run first, in order: "view:arrangement", "open:jamTrack" … */
    std::vector<juce::String> before;
    Advance advance = Advance::click;
    std::optional<Condition> until;  // Advance::condition
    std::optional<Condition> skipIf; // already true when the step comes up: left out
    int holdMs = 2500;               // Advance::time
};

struct Goal
{
    juce::String id;
    juce::String title;
    juce::String text;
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
};

struct Tutorial
{
    juce::String id;
    juce::String title;
    juce::String intro;
    juce::String outro;
    /** Actions run when the tutorial starts (e.g. "view:rig"). */
    std::vector<juce::String> prepare;
    std::vector<Goal> goals;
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

/** "verb:argument" split at the first colon ("open:block:drive" -> "open", "block:drive"). */
[[nodiscard]] std::pair<juce::String, juce::String> splitAction(const juce::String& action);
/** "chain/drive" -> "chain", "drive"; "arrangement.record" -> "arrangement.record", "". */
[[nodiscard]] std::pair<juce::String, juce::String> splitAnchor(const juce::String& anchor);
/** Menu anchors: "menu:Return-Spur" -> "Return-Spur"; empty for other anchors. */
[[nodiscard]] juce::String menuItemOf(const juce::String& anchor);
/** Whether a menu entry's text is the one a menu anchor names: the text up to a
    tab (the shortcut) equals it or starts with it. */
[[nodiscard]] bool menuItemMatches(const juce::String& itemText, const juce::String& wanted);
} // namespace tutorial
