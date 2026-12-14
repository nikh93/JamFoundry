#include "TutorialModel.h"
#include "../shortcuts/KeyNames.h"

#include <algorithm>

namespace tutorial
{
namespace when
{
Condition state(std::function<bool(const Context&)> check)
{
    return { {}, std::move(check) };
}

Condition event(const juce::String& id, int times)
{
    // Counted from begin(): the goal's (or the walkthrough step's) start.
    auto start = std::make_shared<int>(0);
    return { [start, id](const Context& context) { *start = context.events(id); },
             [start, id, times](const Context& context) { return context.events(id) - *start >= times; } };
}

Condition showing(const AnchorRef& anchor)
{
    return { {}, [anchor](const Context& context) { return context.isShowing(anchor); } };
}

Condition negate(Condition inner)
{
    auto shared = std::make_shared<Condition>(std::move(inner));
    return { [shared](const Context& context) { shared->start(context); },
             [shared](const Context& context) { return shared->test && ! shared->holds(context); } };
}

Condition all(std::vector<Condition> parts)
{
    auto shared = std::make_shared<std::vector<Condition>>(std::move(parts));
    return { [shared](const Context& context) { for (const auto& part : *shared) part.start(context); },
             [shared](const Context& context)
             {
                 for (const auto& part : *shared)
                     if (! part.holds(context))
                         return false;
                 return ! shared->empty();
             } };
}

Condition any(std::vector<Condition> parts)
{
    auto shared = std::make_shared<std::vector<Condition>>(std::move(parts));
    return { [shared](const Context& context) { for (const auto& part : *shared) part.start(context); },
             [shared](const Context& context)
             {
                 for (const auto& part : *shared)
                     if (part.holds(context))
                         return true;
                 return false;
             } };
}

Condition never()
{
    return { {}, [](const Context&) { return false; } };
}
} // namespace when

std::pair<juce::String, juce::String> splitAction(const juce::String& action)
{
    const auto colon = action.indexOfChar(':');
    if (colon < 0)
        return { action.trim(), {} };
    return { action.substring(0, colon).trim(), action.substring(colon + 1).trim() };
}

std::pair<juce::String, juce::String> splitAnchor(const juce::String& anchor)
{
    const auto slash = anchor.indexOfChar('/');
    if (slash < 0)
        return { anchor, {} };
    return { anchor.substring(0, slash), anchor.substring(slash + 1) };
}

bool menuItemMatches(const juce::String& itemText, const juce::String& wanted, bool exact)
{
    if (wanted.isEmpty())
        return false;
    const auto shown = itemText.upToFirstOccurrenceOf("\t", false, false).trim();
    return shown == wanted || (! exact && shown.startsWith(wanted));
}

juce::StringArray unmetRequirements(const std::vector<Requirement>& needs, const Context& context)
{
    juce::StringArray reasons;
    for (const auto& need : needs)
    {
        need.check.start(context);
        if (! need.check.holds(context))
            reasons.add(need.reason);
    }
    return reasons;
}

//==============================================================================
void Memory::observe(const daw::ArrangementState& state, bool initial)
{
    for (const auto& track : state.tracks)
    {
        if (std::find(known.begin(), known.end(), track.id) != known.end())
            continue;
        known.push_back(track.id);
        if (! initial)
            added.push_back(track.id);
    }
}

const daw::Track* Context::track(const TrackSelection& selection) const
{
    const auto& tracks = app.arrangement().tracks;
    const auto byId = [&](const juce::Uuid& id) -> const daw::Track* { return app.arrangement().findTrack(id); };
    switch (selection.by)
    {
        case TrackSelection::By::index:
            return selection.index >= 1 && selection.index <= static_cast<int>(tracks.size()) ? &tracks[static_cast<size_t>(selection.index - 1)] : nullptr;
        case TrackSelection::By::selected:
        {
            const auto index = app.selectedTrack();
            return index >= 0 && index < static_cast<int>(tracks.size()) ? &tracks[static_cast<size_t>(index)] : nullptr;
        }
        case TrackSelection::By::firstOfKind:
            for (const auto& track : tracks)
            {
                const auto kind = track.isReturn() ? "return" : track.drums ? "drum" : track.midi ? "midi" : "audio";
                if (selection.kind == kind)
                    return &track;
            }
            return nullptr;
        case TrackSelection::By::returnSlot:
        {
            const auto index = app.arrangement().returnTrackIndex(selection.slot);
            return index >= 0 ? &tracks[static_cast<size_t>(index)] : nullptr;
        }
        case TrackSelection::By::added:
            if (memory != nullptr)
                for (auto id = memory->added.rbegin(); id != memory->added.rend(); ++id)
                    if (const auto* track = byId(*id))
                        return track;
            return nullptr;
        case TrackSelection::By::remembered:
            if (memory != nullptr)
                if (const auto found = memory->remembered.find(selection.name); found != memory->remembered.end())
                    return byId(found->second);
            return nullptr;
    }
    return nullptr;
}

juce::String Context::concreteAnchor(const AnchorRef& anchor) const
{
    if (anchor.selection.track.has_value())
    {
        const auto* found = track(*anchor.selection.track);
        return anchor.id + "/" + (found != nullptr ? found->id.toString() : juce::String("-"));
    }
    if (! anchor.selection.values.empty())
        return anchor.id + "/" + anchor.selection.values.begin()->second;
    return anchor.id;
}

//==============================================================================
namespace
{
struct NamedKey { const char* name; const char* german; const char* english; int code; };
const std::vector<NamedKey>& keyTable()
{
    static const std::vector<NamedKey> table {
        { "space", "Leertaste", "Space", juce::KeyPress::spaceKey }, { "tab", "Tab", "Tab", juce::KeyPress::tabKey },
        { "enter", "Enter", "Enter", juce::KeyPress::returnKey }, { "escape", "Esc", "Esc", juce::KeyPress::escapeKey },
        { "delete", "Entf", "Del", juce::KeyPress::deleteKey }, { "backspace", "Rücktaste", "Backspace", juce::KeyPress::backspaceKey },
        { "left", "←", "←", juce::KeyPress::leftKey }, { "right", "→", "→", juce::KeyPress::rightKey },
        { "up", "↑", "↑", juce::KeyPress::upKey }, { "down", "↓", "↓", juce::KeyPress::downKey },
        { "home", "Pos1", "Home", juce::KeyPress::homeKey }, { "end", "Ende", "End", juce::KeyPress::endKey },
        { "F1", "F1", "F1", juce::KeyPress::F1Key }, { "F2", "F2", "F2", juce::KeyPress::F2Key }, { "F3", "F3", "F3", juce::KeyPress::F3Key },
        { "F4", "F4", "F4", juce::KeyPress::F4Key }, { "F5", "F5", "F5", juce::KeyPress::F5Key }, { "F6", "F6", "F6", juce::KeyPress::F6Key },
        { "F7", "F7", "F7", juce::KeyPress::F7Key }, { "F8", "F8", "F8", juce::KeyPress::F8Key }, { "F9", "F9", "F9", juce::KeyPress::F9Key },
        { "F10", "F10", "F10", juce::KeyPress::F10Key }, { "F11", "F11", "F11", juce::KeyPress::F11Key }, { "F12", "F12", "F12", juce::KeyPress::F12Key },
        { "+", "+", "+", '+' }, { "-", "-", "-", '-' }, { "[", "[", "[", '[' }, { "]", "]", "]", ']' } };
    return table;
}
} // namespace

const juce::StringArray& KeyCombo::namedKeys()
{
    static const juce::StringArray names = []
    {
        juce::StringArray result;
        for (const auto& entry : keyTable())
            result.add(entry.name);
        return result;
    }();
    return names;
}

juce::KeyPress KeyCombo::toKeyPress() const
{
    auto code = 0;
    for (const auto& entry : keyTable())
        if (key == entry.name)
            code = entry.code;
    if (code == 0 && key.length() == 1)
        code = static_cast<int>(juce::CharacterFunctions::toUpperCase(key[0]));
    int modifiers = 0;
    if (ctrl) modifiers |= juce::ModifierKeys::commandModifier;
    if (shift) modifiers |= juce::ModifierKeys::shiftModifier;
    if (alt) modifiers |= juce::ModifierKeys::altModifier;
    return juce::KeyPress(code, juce::ModifierKeys(modifiers), 0);
}

juce::StringArray KeyCombo::caps(const juce::String& appLanguage) const
{
    const auto german = appLanguage.isEmpty() || appLanguage.upToFirstOccurrenceOf("-", false, false).equalsIgnoreCase("de");
    const auto mac = nam::ui::keys::platform() == nam::ui::keys::Platform::mac;
    juce::StringArray result;
    // A Mac shows its keys in Apple's order (⌥ ⇧ ⌘); "ctrl" means the command key there.
    if (mac)
    {
        if (alt) result.add(juce::CharPointer_UTF8("\xe2\x8c\xa5"));   // ⌥
        if (shift) result.add(juce::CharPointer_UTF8("\xe2\x87\xa7")); // ⇧
        if (ctrl) result.add(juce::CharPointer_UTF8("\xe2\x8c\x98"));  // ⌘
    }
    else
    {
        if (ctrl) result.add(german ? "Strg" : "Ctrl");
        if (shift) result.add(german ? "Umschalt" : "Shift");
        if (alt) result.add("Alt");
    }
    auto name = key.toUpperCase();
    for (const auto& entry : keyTable())
        if (key == entry.name)
            name = juce::CharPointer_UTF8(german ? entry.german : entry.english);
    if (mac)
    {
        // The keys as a Mac keyboard labels them.
        if (key == "delete") name = juce::CharPointer_UTF8("\xe2\x8c\xa6");          // ⌦
        else if (key == "backspace") name = juce::CharPointer_UTF8("\xe2\x8c\xab");  // ⌫
        else if (key == "enter") name = juce::CharPointer_UTF8("\xe2\x86\xa9");      // ↩
        else if (key == "home") name = juce::CharPointer_UTF8("fn \xe2\x86\x90");    // fn ←
        else if (key == "end") name = juce::CharPointer_UTF8("fn \xe2\x86\x92");     // fn →
        else if (key == "escape") name = "esc";
    }
    result.add(name);
    return result;
}
} // namespace tutorial
