#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>
#include <optional>

/** Operating JUCE windows from outside, as a person would: what is on screen (windows,
    controls with their text, role and value), finding a control, and real input through
    the window's peer (pointer, wheel, keys). No knowledge of the app: the MCP tools in
    MainComponentAutomation.cpp build on it. Message thread only. */
namespace automation::ui
{
/** The app's windows on screen: the main window first, then the others, frontmost first
    (dialogs, menus, plugin windows). */
[[nodiscard]] std::vector<juce::Component*> windows();
void setMainWindow(juce::Component*);
/** Makes the app the active one if it is not (macOS closes menus of a background app and gives
    its fields no keys). Input goes through the windows as a person's would, so it needs that. */
void bringAppToFront();
[[nodiscard]] juce::Component* mainWindow();

/** "nam::ui::IconButton", without the compiler's decoration. */
[[nodiscard]] juce::String typeName(const juce::Component&);
/** The accessibility role in lower camel case ("button", "slider", "menuItem"); empty if none. */
[[nodiscard]] juce::String roleName(juce::Component&);
/** The text a person reads on it: button text, label, field, choice, else its accessible title or name. */
[[nodiscard]] juce::String textOf(juce::Component&);
/** Its value: a slider's number, a toggle's state, a field's or choice's text; void if none. */
[[nodiscard]] juce::var valueOf(juce::Component&);
/** Whether a person can operate it (button, field, slider, list entry …). */
[[nodiscard]] bool isInteractive(juce::Component&);

/** "w0/3/1": window index (see windows()), then child indices. */
[[nodiscard]] juce::String pathOf(const juce::Component&);
[[nodiscard]] juce::Component* fromPath(const juce::String&);

/** Anchor names by component (tutorial anchors), shown in the description. */
using AnchorNames = std::map<const juce::Component*, juce::StringArray>;

struct TreeOptions
{
    int window = -1;          // -1: all windows
    int maxDepth = 40;
    bool includeHidden = false;
    bool flat = true;         // a list of what matters instead of the whole tree
    juce::String filter;      // text, type or anchor contains this (case ignored)
    juce::String role;        // only this role
    int limit = 400;          // entries at most (flat)
};
/** The windows with their controls (flat: interactive or labelled ones only). */
[[nodiscard]] juce::var describe(const TreeOptions&, const AnchorNames&);
[[nodiscard]] juce::var describeWindow(juce::Component& window, int index);
[[nodiscard]] juce::var describeComponent(juce::Component&, const AnchorNames&);

/** Where an action goes: a control and a point on the screen. */
struct Target
{
    juce::Component* component = nullptr; // null for a bare point or a menu entry by anchor
    juce::Rectangle<int> area;            // screen coordinates
    juce::Point<int> point;               // where a click lands (screen)
    juce::String description, error;
    [[nodiscard]] bool ok() const noexcept { return error.isEmpty(); }
};
/** A tutorial anchor's component (may be null for menu entries) and screen area. */
using AnchorLookup = std::function<std::optional<std::pair<juce::Component*, juce::Rectangle<int>>>(const juce::String&)>;
/** Scrolls every viewport around the component until it is in view, as a person would; true if anything moved. */
bool scrollIntoView(juce::Component&);
/** Reads {"anchor"}, {"path"}, {"text" [, "role", "type", "exact", "index", "window"]} or {"x", "y" [, "window"]}
    (window coordinates; window 0 is the main window), with "offset_x"/"offset_y" from the centre. */
[[nodiscard]] Target resolve(const juce::var& target, const AnchorLookup&);
/** All visible controls whose text matches, frontmost window first, exact matches first. */
[[nodiscard]] std::vector<juce::Component*> findByText(const juce::String& text, bool exact, const juce::String& role,
                                                       const juce::String& type, int window);

enum class Button { left, right, middle };
/** The deepest component under a screen point. */
[[nodiscard]] juce::Component* componentAt(juce::Point<int> screen);
/** Press and release (count times) at a screen point, through the window's peer. */
bool click(juce::Point<int> screen, Button, int count, juce::ModifierKeys keys);
/** Press at from, move in steps to to, release there. */
bool drag(juce::Point<int> from, juce::Point<int> to, int steps, Button, juce::ModifierKeys keys);
bool hover(juce::Point<int> screen);
bool wheel(juce::Point<int> screen, float deltaX, float deltaY, juce::ModifierKeys keys);

/** "mod+s", "ctrl+shift+z", "space", "f5", "alt+left" (mod: Cmd on macOS, Ctrl elsewhere). */
[[nodiscard]] std::optional<juce::KeyPress> parseKey(const juce::String&, juce::String& error);
/** A key as from the keyboard: to the focused control's window (it goes up to the shortcuts);
    true if something used it. */
bool pressKey(const juce::KeyPress&);
/** Text as typed: into the focused text field, else key by key. */
bool typeText(const juce::String&);

/** The window (or all windows composed as on the screen) as an image. */
[[nodiscard]] juce::Image snapshot(juce::Component* window, float scale);
/** A screen area as on the screen (the windows over it composed). */
[[nodiscard]] juce::Image snapshotArea(juce::Rectangle<int> screenArea, float scale);
[[nodiscard]] juce::MemoryBlock encode(const juce::Image&, bool jpeg, int quality = 85);

[[nodiscard]] juce::var rectangle(juce::Rectangle<int>);
} // namespace automation::ui
