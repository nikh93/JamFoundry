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
    add(id, component, AreaProvider {});
}

void Anchors::add(const juce::String& id, juce::Component& component, AreaProvider area)
{
    prune();
    entries.push_back({ id, &component, std::move(area), {} });
}

void Anchors::add(const juce::String& id, juce::Component& component, const juce::String& key)
{
    prune();
    entries.push_back({ id, &component, {}, key });
}

void Anchors::addMenuItem(const juce::String& id, juce::Component& owner, const juce::String& itemText, bool exact)
{
    prune();
    menuItems.erase(std::remove_if(menuItems.begin(), menuItems.end(), [&](const MenuItem& item) { return item.id == id; }), menuItems.end());
    menuItems.push_back({ id, itemText, exact, &owner });
}

const Anchors::MenuItem* Anchors::menuItem(const juce::String& anchor) const
{
    for (const auto& item : menuItems)
        if (item.id == anchor && item.owner != nullptr)
            return &item;
    // Any entry of the open menu or list by its text ("menu.entry/Take 2"): the row with exactly
    // this text if there is one (not "Take 10"), else the first that starts with it.
    static const juce::String anyPrefix { "menu.entry/" };
    if (anchor.startsWith(anyPrefix) && anchor.length() > anyPrefix.length())
    {
        const auto wanted = anchor.substring(anyPrefix.length());
        auto exact = false;
        if (auto* menu = openMenu())
            for (auto* row : menu->getChildren())
                if (auto* handler = row->getAccessibilityHandler(); handler != nullptr && row->isShowing() && menuItemMatches(handler->getTitle(), wanted, true))
                    exact = true;
        anyEntry = { anchor, wanted, exact, {} };
        return &anyEntry;
    }
    return nullptr;
}

bool Anchors::isMenuItem(const juce::String& anchor) const
{
    return menuItem(anchor) != nullptr;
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
    menuItems.erase(std::remove_if(menuItems.begin(), menuItems.end(), [](const MenuItem& item) { return item.owner == nullptr; }), menuItems.end());
}

std::optional<Anchors::Found> Anchors::find(const juce::String& anchor) const
{
    if (isMenuItem(anchor))
    {
        // The entry's own row in the open menu (JUCE titles each row with its text).
        const auto* item = menuItem(anchor);
        if (auto* menu = openMenu(); menu != nullptr && item != nullptr)
            for (auto* row : menu->getChildren())
                if (row->isShowing())
                    if (auto* handler = row->getAccessibilityHandler(); handler != nullptr && menuItemMatches(handler->getTitle(), item->text, item->exact))
                        return Found { nullptr, row->getScreenBounds() };
        return std::nullopt;
    }
    const auto [name, sub] = splitAnchor(anchor);
    for (auto entry = entries.rbegin(); entry != entries.rend(); ++entry)
    {
        auto* component = entry->component.getComponent();
        if (entry->id != name || component == nullptr || ! component->isShowing())
            continue;
        auto local = component->getLocalBounds();
        if (entry->key.isNotEmpty())
        {
            // One of several: only with its key ("track.arm/<uuid>").
            if (entry->key != sub)
                continue;
        }
        else if (sub.isNotEmpty() || entry->area)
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

void Anchors::forEachComponent(const std::function<void(const juce::String&, juce::Component&)>& visit) const
{
    for (const auto& entry : entries)
        if (auto* component = entry.component.getComponent())
            visit(entry.key.isNotEmpty() ? entry.id + "/" + entry.key : entry.area ? entry.id + "/*" : entry.id, *component);
}

void Anchors::setMenuHighlight(const juce::String& anchor)
{
    const auto* item = menuItem(anchor);
    const auto itemText = item != nullptr ? item->text : juce::String();
    const auto exact = item != nullptr && item->exact;
    if (highlightedItem == itemText && highlightExact == exact)
        return;
    highlightedItem = itemText;
    highlightExact = exact;
    if (auto* menu = openMenu())
        menu->repaint();
}

bool Anchors::isMenuItemLit(const juce::String& itemText) const
{
    return menuItemMatches(itemText, highlightedItem, highlightExact);
}

juce::Component* Anchors::openMenu() const
{
    for (auto menu = menus.rbegin(); menu != menus.rend(); ++menu)
        if (auto* component = menu->getComponent(); component != nullptr && component->isShowing())
            return component;
    return nullptr;
}

bool Anchors::isMenuWindow(const juce::Component* component) const
{
    for (const auto& menu : menus)
        if (auto* window = menu.getComponent(); window != nullptr && component != nullptr
                                                 && (window == component || window->isParentOf(component)))
            return true;
    return false;
}

void Anchors::connectMenuHooks()
{
    nam::ui::StudioLookAndFeel::menuItemLit = [](const juce::String& itemText) { return instance().isMenuItemLit(itemText); };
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
