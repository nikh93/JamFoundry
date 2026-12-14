#pragma once

#include "TutorialModel.h"

namespace tutorial
{
/** A key that picks one of several controls, or the subject of a query,
    action or event: a track, or one of fixed choices, or free text. */
struct KeySpec
{
    enum class Kind { track, choice, text };
    juce::String name;          // "track", "block", "kind", "return", "view", "window", "menu", "tab", "name", "export"
    Kind kind = Kind::choice;
    juce::StringArray choices;  // Kind::choice
    juce::String description;
};

/** The type of a query's value; compare checks values against it. */
enum class ValueType { boolean, number, text, choice };

/** A control tutorials can point at. Components register it in Anchors under
    the same id (with the key's value, or an area provider for drawn parts). */
struct AnchorSpec
{
    juce::String id, description;
    juce::String place;                // where it is, for authors ("RIG", "Fenster Jam-Track", "Menü „+ Spur“")
    std::vector<KeySpec> keys;         // at most one
    std::vector<juce::String> route;   // actions that bring it on screen
    /** Shown only in a state the user makes (no route can bring it): when. */
    juce::String shownWhen;
    // Catalog revision 3, for --tutorial-anchors: the values of a text key to look
    // for, and for a track key the kinds of track that have the control ("audio",
    // "midi", "drum", "return"; empty means "audio").
    juce::StringArray examples, trackKinds;
};

/** A value of the app's state that conditions read. */
struct QuerySpec
{
    juce::String id, description;
    ValueType type = ValueType::boolean;
    juce::StringArray choices;         // ValueType::choice
    std::vector<KeySpec> keys;
    /** The value now; a void var when its subject (a track) does not exist. */
    std::function<juce::var(const Context&, const Selection&)> read;
};

/** A navigation step (never a change to project or sound). */
struct ActionSpec
{
    juce::String id, description;
    std::vector<KeySpec> keys;         // at most one
    juce::String verb;                 // runtime form: verb + ":" + prefix + value
    juce::String prefix;
};

/** Something that happened and cannot be read from the state. Posted as
    id, or id + ":" + value with a key ("window.opened:jamTrack"). */
struct EventSpec
{
    juce::String id, description;
    std::vector<KeySpec> keys;         // at most one
};

/** What the app offers to tutorials: the single source for the loader, the
    schema, the reference and the app's own registrations. */
class Catalog
{
public:
    /** Grows by one with every addition (files name the revision they need, "catalog"). */
    static constexpr int revision = 7;

    static const Catalog& instance();

    [[nodiscard]] const std::vector<AnchorSpec>& anchors() const noexcept { return anchorSpecs; }
    [[nodiscard]] const std::vector<QuerySpec>& queries() const noexcept { return querySpecs; }
    [[nodiscard]] const std::vector<ActionSpec>& actions() const noexcept { return actionSpecs; }
    [[nodiscard]] const std::vector<EventSpec>& events() const noexcept { return eventSpecs; }

    [[nodiscard]] const AnchorSpec* anchor(const juce::String& id) const;
    [[nodiscard]] const QuerySpec* query(const juce::String& id) const;
    [[nodiscard]] const ActionSpec* action(const juce::String& id) const;
    [[nodiscard]] const EventSpec* event(const juce::String& id) const;

    /** "view:rig", "open:block:drive" … */
    [[nodiscard]] static juce::String runtimeAction(const ActionSpec&, const Selection&);
    /** "sound.savedAs", "window.opened:jamTrack" … */
    [[nodiscard]] static juce::String runtimeEvent(const EventSpec&, const Selection&);

    /** The built-in blocks of the signal chain. */
    [[nodiscard]] static const juce::StringArray& blocks();

private:
    Catalog();
    /** Revision 3: what the arrangement tutorials (A1 ... A9) need. */
    void addArrangementRevision3();
    /** Revision 4: view filters for the rig and library tutorials (R1, B1). */
    void addRevision4();
    /** Revision 5: edits in a plugin window (rig.pluginParameter). */
    void addRevision5();
    /** Revision 6: what the further tutorials need (signal paths, effects, jam track, editing, projects, freezing). */
    void addRevision6();
    /** Revision 7: the key display above the tracks (modal jamming). */
    void addRevision7();
    std::vector<AnchorSpec> anchorSpecs;
    std::vector<QuerySpec> querySpecs;
    std::vector<ActionSpec> actionSpecs;
    std::vector<EventSpec> eventSpecs;
};

/** A built-in block's settings as text (its controls, not its switch): what
    "rig.block.settings" reads and what tells which block a control moved.
    Empty for blocks without settings of their own and unknown ids. */
[[nodiscard]] juce::String blockSettings(const SoundState&, const juce::String& block);

/** Where a VST3 block of this name is: "beforeAmp", "afterAmp", "beside" or "none". */
[[nodiscard]] juce::String pluginPosition(const chain::Layout&, const juce::String& name);

/** The id of a chain endpoint as tutorials name it: a built-in block, "input", "output", "keys",
    "lastSide" (the block put beside the chain last) or a plugin's name. Empty if there is none. */
[[nodiscard]] juce::String chainEndpoint(const chain::Layout&, const juce::String& name);
} // namespace tutorial
