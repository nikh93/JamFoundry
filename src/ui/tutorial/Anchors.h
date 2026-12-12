#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "TutorialModel.h"

namespace tutorial
{
/** An area drawn inside a component that is not a component of its own (a
    block of the signal chain, a tab): local coordinates of that component,
    empty if there is no such area right now. */
using AreaProvider = std::function<std::optional<juce::Rectangle<int>>(const juce::String& sub)>;

/** Where the controls are that tutorials point at. Components register
    themselves under a name where they are made, in any window:

        tutorial::anchors().add("arrangement.record", record);
        tutorial::anchors().add("chain", chainStrip, [this](const juce::String& block) { ... });

    "chain/drive" then asks the "chain" component for its area "drive". A
    menu anchor ("menu:Return-Spur") names a menu entry; it counts as showing
    while a menu is open. Message thread only; components that are deleted drop
    out by themselves. */
class Anchors final : public AnchorResolver
{
public:
    static Anchors& instance();

    void add(const juce::String& id, juce::Component&);
    void add(const juce::String& id, juce::Component&, AreaProvider);
    /** Forgets every anchor of the component (optional: deleted ones drop out anyway). */
    void remove(juce::Component&);

    struct Found
    {
        juce::Component* host = nullptr; // the registered component (null for a menu)
        juce::Rectangle<int> screen;     // screen coordinates
    };
    /** The anchor, if it is on screen. Of several components with the same
        name the one added last that is showing wins. */
    [[nodiscard]] std::optional<Found> find(const juce::String& anchor) const;
    [[nodiscard]] std::optional<juce::Rectangle<int>> screenBounds(const juce::String& anchor) const override;
    [[nodiscard]] bool isShowing(const juce::String& anchor) const { return find(anchor).has_value(); }
    [[nodiscard]] juce::StringArray names() const;

    // Menu entries -------------------------------------------------------------
    /** The menu entry that lights up in every menu (its text, or the start of it); empty: none. */
    void setMenuHighlight(const juce::String& itemText);
    [[nodiscard]] const juce::String& menuHighlight() const noexcept { return highlightedItem; }
    /** The menu window that opened last, while it is open. */
    [[nodiscard]] juce::Component* openMenu() const;
    /** Connects the hooks of StudioLookAndFeel (once, at start). */
    static void connectMenuHooks();

private:
    Anchors() = default;
    struct Entry
    {
        juce::String id;
        juce::Component::SafePointer<juce::Component> component;
        AreaProvider area;
    };
    void prune();

    std::vector<Entry> entries;
    juce::String highlightedItem;
    std::vector<juce::Component::SafePointer<juce::Component>> menus;
};

inline Anchors& anchors() { return Anchors::instance(); }

/** Named navigation steps a walkthrough runs: "view:arrangement",
    "open:jamTrack", "menu:addTrack". Components that can do them register a
    handler for the verb; a handler gets the rest ("arrangement", "jamTrack")
    and returns false if it does not know it, then the next one is asked.
    Actions only navigate (views, windows, menus, selections), they never
    change the project or the sound. */
class Actions final : public ActionRunner
{
public:
    using Handler = std::function<bool(const juce::String& argument)>;

    static Actions& instance();
    /** The handler lives as long as its owner. */
    void add(const juce::String& verb, juce::Component& owner, Handler);
    bool run(const juce::String& action) override;
    [[nodiscard]] bool knows(const juce::String& verb) const;

private:
    Actions() = default;
    struct Entry
    {
        juce::String verb;
        juce::Component::SafePointer<juce::Component> owner;
        Handler handler;
    };
    std::vector<Entry> entries;
};

inline Actions& actions() { return Actions::instance(); }

/** Records an event for the running tutorial ("sound.savedAs"); nothing happens without one. */
void post(const juce::String& event);
/** Set by the tutorial host while a tutorial runs. */
void setEventSink(std::function<void(const juce::String&)>);
} // namespace tutorial
