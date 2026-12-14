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
    themselves under their catalog id (Catalog.cpp) where they are made, in
    any window:

        tutorial::anchors().add("arrangement.record", record);
        tutorial::anchors().add("track.arm", arm, trackId.toString());   // one of many: with its key
        tutorial::anchors().add("chain.block", chainStrip, [this](const juce::String& block) { ... });
        tutorial::anchors().addMenuItem("menu.addTrack.return", *this, "Return-Spur");

    "track.arm/<uuid>" finds the control registered with that key,
    "chain.block/drive" asks the provider for its area "drive". A menu entry
    shows while the open menu has a row with its text. Message thread only; components
    that are deleted drop out by themselves. */
class Anchors final : public AnchorResolver
{
public:
    static Anchors& instance();

    void add(const juce::String& id, juce::Component&);
    void add(const juce::String& id, juce::Component&, AreaProvider);
    /** One of several controls with the same id: `key` tells it apart (a track's uuid). */
    void add(const juce::String& id, juce::Component&, const juce::String& key);
    /** A menu entry by its text (up to the shortcut): exact, or the text it starts with.
        The owner is the component that builds the menu (the entry lives as long). */
    void addMenuItem(const juce::String& id, juce::Component& owner, const juce::String& itemText, bool exact = false);
    [[nodiscard]] bool isMenuItem(const juce::String& anchor) const;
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
    /** Every registered component with its name ("id" or "id/key"; an area provider: "id/*"),
        for the automation interface's view of the window (src/automation). */
    void forEachComponent(const std::function<void(const juce::String& name, juce::Component&)>&) const;

    // Menu entries -------------------------------------------------------------
    /** The menu entry that lights up in every menu (a menu anchor id); anything else: none. */
    void setMenuHighlight(const juce::String& anchor);
    /** Whether a menu entry with this text is the one lit now. */
    [[nodiscard]] bool isMenuItemLit(const juce::String& itemText) const;
    /** The menu window that opened last, while it is open. */
    [[nodiscard]] juce::Component* openMenu() const;
    /** Whether the component is (inside) a menu window that opened. */
    [[nodiscard]] bool isMenuWindow(const juce::Component*) const;
    /** Connects the hooks of StudioLookAndFeel (once, at start). */
    static void connectMenuHooks();

private:
    Anchors() = default;
    struct Entry
    {
        juce::String id;
        juce::Component::SafePointer<juce::Component> component;
        AreaProvider area;
        juce::String key;
    };
    struct MenuItem
    {
        juce::String id, text;
        bool exact = false;
        juce::Component::SafePointer<juce::Component> owner;
    };
    void prune();
    [[nodiscard]] const MenuItem* menuItem(const juce::String& anchor) const;

    std::vector<Entry> entries;
    std::vector<MenuItem> menuItems;
    mutable MenuItem anyEntry; // "menu.entry/<text>": any row of the open menu, by its text
    juce::String highlightedItem;
    bool highlightExact = false;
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
