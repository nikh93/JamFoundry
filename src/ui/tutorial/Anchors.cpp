#include "Anchors.h"

#include "ui/components/AmberTheme.h"

namespace tutorial
{
Anchors& Anchors::instance()
{
    static Anchors anchors;
    return anchors;
}

void Anchors::add(const juce::String& id, juce::Component& component)
{
    add(id, component, {});
}

void Anchors::add(const juce::String& id, juce::Component& component, AreaProvider area)
{
    prune();
    entries.push_back({ id, &component, std::move(area) });
}

void Anchors::remove(juce::Component& component)
{
    entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const Entry& entry) { return entry.component.getComponent() == &component; }),
                  entries.end());
}

void Anchors::prune()
{
    entries.erase(std::remove_if(entries.begin(), entries.end(), [](const Entry& entry) { return entry.component == nullptr; }), entries.end());
    menus.erase(std::remove_if(menus.begin(), menus.end(), [](const auto& menu) { return menu == nullptr; }), menus.end());
}

std::optional<Anchors::Found> Anchors::find(const juce::String& anchor) const
{
    if (menuItemOf(anchor).isNotEmpty())
    {
        if (auto* menu = openMenu())
            return Found { nullptr, menu->getScreenBounds() };
        return std::nullopt;
    }
    const auto [name, sub] = splitAnchor(anchor);
    for (auto entry = entries.rbegin(); entry != entries.rend(); ++entry)
    {
        auto* component = entry->component.getComponent();
        if (entry->id != name || component == nullptr || ! component->isShowing())
            continue;
        auto local = component->getLocalBounds();
        if (sub.isNotEmpty() || entry->area)
        {
            if (! entry->area)
                continue;
            const auto area = entry->area(sub);
            if (! area.has_value() || area->isEmpty())
                continue;
            local = *area;
        }
        // localAreaToGlobal follows transforms (the enlarged rig).
        return Found { component, component->localAreaToGlobal(local) };
    }
    return std::nullopt;
}

std::optional<juce::Rectangle<int>> Anchors::screenBounds(const juce::String& anchor) const
{
    if (const auto found = find(anchor))
        return found->screen;
    return std::nullopt;
}

juce::StringArray Anchors::names() const
{
    juce::StringArray result;
    for (const auto& entry : entries)
        if (entry.component != nullptr)
            result.addIfNotAlreadyThere(entry.id);
    return result;
}

void Anchors::setMenuHighlight(const juce::String& itemText)
{
    if (highlightedItem == itemText)
        return;
    highlightedItem = itemText;
    if (auto* menu = openMenu())
        menu->repaint();
}

juce::Component* Anchors::openMenu() const
{
    for (auto menu = menus.rbegin(); menu != menus.rend(); ++menu)
        if (auto* component = menu->getComponent(); component != nullptr && component->isShowing())
            return component;
    return nullptr;
}

void Anchors::connectMenuHooks()
{
    nam::ui::StudioLookAndFeel::menuItemLit = [](const juce::String& itemText) { return menuItemMatches(itemText, instance().highlightedItem); };
    nam::ui::StudioLookAndFeel::menuWindowOpened = [](juce::Component& window)
    {
        auto& self = instance();
        self.prune();
        self.menus.emplace_back(&window);
    };
}

//==============================================================================
Actions& Actions::instance()
{
    static Actions actions;
    return actions;
}

void Actions::add(const juce::String& verb, juce::Component& owner, Handler handler)
{
    entries.erase(std::remove_if(entries.begin(), entries.end(), [](const Entry& entry) { return entry.owner == nullptr; }), entries.end());
    entries.push_back({ verb, &owner, std::move(handler) });
}

bool Actions::run(const juce::String& action)
{
    const auto [verb, argument] = splitAction(action);
    // Newest first; a handler may open windows that register further actions, so iterate over a copy.
    const auto snapshot = entries;
    for (auto entry = snapshot.rbegin(); entry != snapshot.rend(); ++entry)
        if (entry->verb == verb && entry->owner != nullptr && entry->handler && entry->handler(argument))
            return true;
    DBG("tutorial: no handler for action " << action);
    return false;
}

bool Actions::knows(const juce::String& verb) const
{
    return std::any_of(entries.begin(), entries.end(), [&](const Entry& entry) { return entry.verb == verb && entry.owner != nullptr; });
}

//==============================================================================
namespace
{
std::function<void(const juce::String&)>& eventSink()
{
    static std::function<void(const juce::String&)> sink;
    return sink;
}
} // namespace

void post(const juce::String& event)
{
    if (auto& sink = eventSink())
        sink(event);
}

void setEventSink(std::function<void(const juce::String&)> sink)
{
    eventSink() = std::move(sink);
}
} // namespace tutorial
