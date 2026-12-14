#include "UiDriver.h"

#if defined(__GNUC__) || defined(__clang__)
 #include <cxxabi.h>
 #include <cstdlib>
#endif

namespace automation::ui
{
namespace
{
juce::Component::SafePointer<juce::Component> mainWindowPointer;

/** A position of the desktop (scaled by Desktop's global scale factor, like every component
    position) in the window's own coordinates, which do not know that factor. */
juce::Point<float> peerPosition(juce::ComponentPeer& peer, juce::Point<int> screen)
{
    return peer.globalToLocal(screen.toFloat() * juce::Desktop::getInstance().getGlobalScaleFactor());
}

juce::ModifierKeys::Flags buttonFlag(Button button)
{
    switch (button)
    {
        case Button::right: return juce::ModifierKeys::rightButtonModifier;
        case Button::middle: return juce::ModifierKeys::middleButtonModifier;
        case Button::left: break;
    }
    return juce::ModifierKeys::leftButtonModifier;
}

/** Pointer events to the window's peer as from the mouse; menus read currentModifiers to tell a press from a release. */
struct Pointer
{
    juce::ComponentPeer& peer;
    juce::ModifierKeys keys;
    juce::int64 time = juce::Time::currentTimeMillis();

    void send(juce::Point<int> screen, int buttons)
    {
        const auto modifiers = keys.withoutMouseButtons().withFlags(buttons);
        juce::ModifierKeys::currentModifiers = modifiers;
        peer.handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, peerPosition(peer, screen), modifiers,
                              juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, time);
        time += 8;
    }
};

juce::String lower(const juce::String& text) { return text.toLowerCase(); }

/** Text as compared: trimmed, without the "&" of shortcut letters, case ignored. */
juce::String normalised(const juce::String& text)
{
    return text.upToFirstOccurrenceOf("\t", false, false).replace("&", "").trim().toLowerCase();
}

void collect(juce::Component& component, std::vector<juce::Component*>& into)
{
    if (! component.isVisible())
        return;
    into.push_back(&component);
    for (auto* child : component.getChildren())
        collect(*child, into);
}
} // namespace

void setMainWindow(juce::Component* window) { mainWindowPointer = window; }
juce::Component* mainWindow() { return mainWindowPointer.getComponent(); }

void bringAppToFront()
{
    if (! juce::Process::isForegroundProcess())
        juce::Process::makeForegroundProcess();
}

std::vector<juce::Component*> windows()
{
    std::vector<juce::Component*> result;
    auto* main = mainWindow();
    if (main != nullptr && main->isShowing())
        result.push_back(main);
    auto& desktop = juce::Desktop::getInstance();
    // Desktop keeps the frontmost window last.
    for (int index = desktop.getNumComponents(); --index >= 0;)
        if (auto* window = desktop.getComponent(index); window != nullptr && window != main && window->isShowing())
            result.push_back(window);
    return result;
}

juce::String typeName(const juce::Component& component)
{
    const char* raw = typeid(component).name();
   #if defined(__GNUC__) || defined(__clang__)
    int status = 0;
    if (char* demangled = abi::__cxa_demangle(raw, nullptr, nullptr, &status); demangled != nullptr)
    {
        juce::String result(demangled);
        std::free(demangled);
        return result;
    }
    return raw;
   #else
    return juce::String(raw).replace("class ", "").replace("struct ", "");
   #endif
}

juce::String roleName(juce::Component& component)
{
    auto* handler = component.getAccessibilityHandler();
    if (handler == nullptr)
        return {};
    using Role = juce::AccessibilityRole;
    switch (handler->getRole())
    {
        case Role::button: return "button";
        case Role::toggleButton: return "toggleButton";
        case Role::radioButton: return "radioButton";
        case Role::comboBox: return "comboBox";
        case Role::image: return "image";
        case Role::slider: return "slider";
        case Role::label: return "label";
        case Role::staticText: return "staticText";
        case Role::editableText: return "editableText";
        case Role::menuItem: return "menuItem";
        case Role::menuBar: return "menuBar";
        case Role::popupMenu: return "popupMenu";
        case Role::table: return "table";
        case Role::tableHeader: return "tableHeader";
        case Role::column: return "column";
        case Role::row: return "row";
        case Role::cell: return "cell";
        case Role::hyperlink: return "hyperlink";
        case Role::list: return "list";
        case Role::listItem: return "listItem";
        case Role::tree: return "tree";
        case Role::treeItem: return "treeItem";
        case Role::progressBar: return "progressBar";
        case Role::group: return "group";
        case Role::dialogWindow: return "dialogWindow";
        case Role::window: return "window";
        case Role::scrollBar: return "scrollBar";
        case Role::tooltip: return "tooltip";
        case Role::splashScreen: return "splashScreen";
        case Role::ignored: return "ignored";
        case Role::unspecified: break;
    }
    return "unspecified";
}

juce::String textOf(juce::Component& component)
{
    if (auto* button = dynamic_cast<juce::Button*>(&component); button != nullptr && button->getButtonText().isNotEmpty())
        return button->getButtonText();
    if (auto* label = dynamic_cast<juce::Label*>(&component))
        return label->getText();
    if (auto* editor = dynamic_cast<juce::TextEditor*>(&component))
        return editor->getText();
    if (auto* box = dynamic_cast<juce::ComboBox*>(&component))
        return box->getText();
    if (auto* handler = component.getAccessibilityHandler())
        if (const auto title = handler->getTitle(); title.isNotEmpty())
            return title;
    return component.getName();
}

juce::var valueOf(juce::Component& component)
{
    if (auto* slider = dynamic_cast<juce::Slider*>(&component))
        return slider->getValue();
    if (auto* button = dynamic_cast<juce::Button*>(&component))
        return button->getToggleState();
    if (auto* editor = dynamic_cast<juce::TextEditor*>(&component))
        return editor->getText();
    if (auto* box = dynamic_cast<juce::ComboBox*>(&component))
        return box->getText();
    if (auto* handler = component.getAccessibilityHandler())
        if (auto* value = handler->getValueInterface())
            return value->getCurrentValueAsString();
    return {};
}

bool isInteractive(juce::Component& component)
{
    if (dynamic_cast<juce::Button*>(&component) != nullptr || dynamic_cast<juce::Slider*>(&component) != nullptr
        || dynamic_cast<juce::ComboBox*>(&component) != nullptr || dynamic_cast<juce::TextEditor*>(&component) != nullptr)
        return true;
    static const juce::StringArray roles { "button", "toggleButton", "radioButton", "comboBox", "slider", "editableText", "menuItem",
                                           "listItem", "treeItem", "row", "cell", "hyperlink", "scrollBar" };
    return roles.contains(roleName(component));
}

juce::String pathOf(const juce::Component& component)
{
    juce::StringArray parts;
    const auto* current = &component;
    while (current->getParentComponent() != nullptr)
    {
        parts.insert(0, juce::String(current->getParentComponent()->getIndexOfChildComponent(current)));
        current = current->getParentComponent();
    }
    const auto all = windows();
    const auto found = std::find(all.begin(), all.end(), current);
    if (found == all.end())
        return {};
    parts.insert(0, "w" + juce::String(static_cast<int>(found - all.begin())));
    return parts.joinIntoString("/");
}

juce::Component* fromPath(const juce::String& path)
{
    auto parts = juce::StringArray::fromTokens(path, "/", "");
    parts.removeEmptyStrings();
    if (parts.isEmpty() || ! parts[0].startsWithChar('w'))
        return nullptr;
    const auto all = windows();
    const auto window = parts[0].substring(1).getIntValue();
    if (! juce::isPositiveAndBelow(window, static_cast<int>(all.size())))
        return nullptr;
    auto* current = all[static_cast<size_t>(window)];
    for (int index = 1; index < parts.size() && current != nullptr; ++index)
        current = current->getChildComponent(parts[index].getIntValue());
    return current;
}

juce::var rectangle(juce::Rectangle<int> area)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("x", area.getX());
    object->setProperty("y", area.getY());
    object->setProperty("width", area.getWidth());
    object->setProperty("height", area.getHeight());
    return juce::var(object);
}

juce::var describeWindow(juce::Component& window, int index)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("window", index);
    object->setProperty("title", window.getName());
    object->setProperty("type", typeName(window));
    object->setProperty("screen", rectangle(window.getScreenBounds()));
    object->setProperty("modal", window.isCurrentlyModal(false));
    object->setProperty("focused", window.hasKeyboardFocus(true));
    return juce::var(object);
}

juce::var describeComponent(juce::Component& component, const AnchorNames& anchors)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("path", pathOf(component));
    object->setProperty("type", typeName(component));
    if (const auto role = roleName(component); role.isNotEmpty() && role != "unspecified" && role != "ignored")
        object->setProperty("role", role);
    if (const auto text = textOf(component); text.isNotEmpty())
        object->setProperty("text", text.substring(0, 200));
    if (component.getName().isNotEmpty() && component.getName() != textOf(component))
        object->setProperty("name", component.getName());
    if (component.getComponentID().isNotEmpty())
        object->setProperty("id", component.getComponentID());
    if (const auto value = valueOf(component); ! value.isVoid())
        object->setProperty("value", value);
    if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&component); client != nullptr && client->getTooltip().isNotEmpty())
        object->setProperty("tooltip", client->getTooltip().substring(0, 200));
    if (auto* box = dynamic_cast<juce::ComboBox*>(&component))
    {
        juce::Array<juce::var> items;
        for (int item = 0; item < box->getNumItems() && item < 60; ++item)
            items.add(box->getItemText(item));
        object->setProperty("items", items);
    }
    if (! component.isEnabled())
        object->setProperty("enabled", false);
    if (! component.isShowing())
        object->setProperty("showing", false);
    if (component.hasKeyboardFocus(false))
        object->setProperty("focused", true);
    if (const auto found = anchors.find(&component); found != anchors.end())
        object->setProperty("anchors", found->second);
    object->setProperty("screen", rectangle(component.getScreenBounds()));
    return juce::var(object);
}

juce::var describe(const TreeOptions& options, const AnchorNames& anchors)
{
    const auto all = windows();
    juce::Array<juce::var> result;
    auto listed = 0;
    auto truncated = false;
    const auto matches = [&options, &anchors](juce::Component& component)
    {
        if (options.role.isNotEmpty() && roleName(component) != options.role)
            return false;
        if (options.filter.isEmpty())
            return true;
        const auto wanted = lower(options.filter);
        if (lower(textOf(component)).contains(wanted) || lower(typeName(component)).contains(wanted) || lower(component.getName()).contains(wanted))
            return true;
        if (const auto found = anchors.find(&component); found != anchors.end())
            for (const auto& name : found->second)
                if (lower(name).contains(wanted))
                    return true;
        return false;
    };
    std::function<juce::var(juce::Component&, int)> tree = [&](juce::Component& component, int depth) -> juce::var
    {
        auto node = describeComponent(component, anchors);
        if (depth < options.maxDepth)
        {
            juce::Array<juce::var> children;
            for (auto* child : component.getChildren())
                if (options.includeHidden || child->isVisible())
                    children.add(tree(*child, depth + 1));
            if (! children.isEmpty())
                node.getDynamicObject()->setProperty("children", children);
        }
        return node;
    };
    for (size_t index = 0; index < all.size(); ++index)
    {
        if (options.window >= 0 && static_cast<int>(index) != options.window)
            continue;
        auto& window = *all[index];
        auto entry = describeWindow(window, static_cast<int>(index));
        if (options.flat)
        {
            juce::Array<juce::var> controls;
            std::function<void(juce::Component&, int)> walk = [&](juce::Component& component, int depth)
            {
                if (depth > options.maxDepth || (! options.includeHidden && ! component.isVisible()))
                    return;
                const auto named = anchors.count(&component) > 0 || isInteractive(component)
                                   || (dynamic_cast<juce::Label*>(&component) != nullptr && textOf(component).isNotEmpty())
                                   || roleName(component) == "staticText" || roleName(component) == "label";
                if (&component != &window && named && matches(component) && (options.includeHidden || component.isShowing()))
                {
                    if (listed < options.limit)
                        controls.add(describeComponent(component, anchors));
                    else
                        truncated = true;
                    ++listed;
                }
                for (auto* child : component.getChildren())
                    walk(*child, depth + 1);
            };
            walk(window, 0);
            entry.getDynamicObject()->setProperty("controls", controls);
        }
        else
            entry.getDynamicObject()->setProperty("tree", tree(window, 0));
        result.add(entry);
    }
    auto* object = new juce::DynamicObject();
    object->setProperty("windows", result);
    if (truncated)
        object->setProperty("truncated", "More than " + juce::String(options.limit) + " controls: narrow with filter, role or window.");
    return juce::var(object);
}

std::vector<juce::Component*> findByText(const juce::String& text, bool exact, const juce::String& role, const juce::String& type, int window)
{
    const auto wanted = normalised(text);
    std::vector<juce::Component*> exactMatches, partialMatches;
    const auto all = windows();
    // Frontmost first: a dialog or menu before the main window behind it.
    std::vector<size_t> order;
    for (size_t index = 1; index < all.size(); ++index)
        order.push_back(index);
    if (! all.empty())
        order.push_back(0);
    for (const auto index : order)
    {
        if (window >= 0 && static_cast<int>(index) != window)
            continue;
        std::vector<juce::Component*> components;
        collect(*all[index], components);
        for (auto* component : components)
        {
            if (! component->isShowing() || component == all[index])
                continue;
            if (role.isNotEmpty() && roleName(*component) != role)
                continue;
            if (type.isNotEmpty() && ! lower(typeName(*component)).contains(lower(type)))
                continue;
            juce::StringArray texts { textOf(*component), component->getName() };
            if (auto* handler = component->getAccessibilityHandler())
                texts.add(handler->getTitle());
            if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(component))
                texts.add(client->getTooltip());
            auto isExact = false, isPartial = false;
            for (const auto& candidate : texts)
            {
                const auto value = normalised(candidate);
                if (value.isEmpty())
                    continue;
                if (value == wanted)
                    isExact = true;
                else if (value.contains(wanted))
                    isPartial = true;
            }
            if (isExact)
                exactMatches.push_back(component);
            else if (isPartial && ! exact)
                partialMatches.push_back(component);
        }
    }
    // Of a control and the parts inside it with the same text, the control (the outermost) is meant;
    // interactive ones come first.
    const auto arrange = [](std::vector<juce::Component*>& list)
    {
        std::vector<juce::Component*> kept;
        for (auto* component : list)
        {
            auto insideAnother = false;
            for (auto* other : list)
                if (other != component && other->isParentOf(component))
                    insideAnother = true;
            if (! insideAnother)
                kept.push_back(component);
        }
        std::stable_partition(kept.begin(), kept.end(), [](juce::Component* component) { return isInteractive(*component); });
        list = std::move(kept);
    };
    arrange(exactMatches);
    arrange(partialMatches);
    exactMatches.insert(exactMatches.end(), partialMatches.begin(), partialMatches.end());
    return exactMatches;
}

bool scrollIntoView(juce::Component& component)
{
    auto moved = false;
    for (auto* viewport = component.findParentComponentOfClass<juce::Viewport>(); viewport != nullptr;
         viewport = viewport->findParentComponentOfClass<juce::Viewport>())
    {
        auto* viewed = viewport->getViewedComponent();
        if (viewed == nullptr || ! viewed->isParentOf(&component))
            continue;
        const auto wanted = viewed->getLocalArea(&component, component.getLocalBounds());
        const auto view = viewport->getViewArea();
        if (view.contains(wanted))
            continue;
        auto position = view.getPosition();
        // The end that is out of view comes in; something larger than the view shows its start.
        if (wanted.getBottom() > view.getBottom()) position.y = wanted.getBottom() - view.getHeight();
        if (wanted.getY() < position.y) position.y = wanted.getY();
        if (wanted.getRight() > view.getRight()) position.x = wanted.getRight() - view.getWidth();
        if (wanted.getX() < position.x) position.x = wanted.getX();
        if (position != view.getPosition())
        {
            viewport->setViewPosition(position);
            moved = true;
        }
    }
    return moved;
}

Target resolve(const juce::var& target, const AnchorLookup& anchorLookup)
{
    Target result;
    if (! target.isObject())
    {
        result.error = "A target is an object: {\"anchor\"}, {\"path\"}, {\"text\"} or {\"x\", \"y\"}.";
        return result;
    }
    const auto window = static_cast<int>(target.getProperty("window", -1));
    if (const auto anchor = target.getProperty("anchor", {}).toString(); anchor.isNotEmpty())
    {
        const auto found = anchorLookup ? anchorLookup(anchor) : std::nullopt;
        if (! found.has_value())
        {
            result.error = "Anchor not on screen: " + anchor + " (list_anchors shows those that are; navigate brings a view or window up).";
            return result;
        }
        result.component = found->first;
        result.area = found->second;
        result.description = "anchor " + anchor;
    }
    else if (const auto path = target.getProperty("path", {}).toString(); path.isNotEmpty())
    {
        result.component = fromPath(path);
        if (result.component == nullptr || ! result.component->isShowing())
        {
            result.error = "No control showing at path " + path + " (paths change when windows open or close: read get_ui again).";
            return result;
        }
        result.area = result.component->getScreenBounds();
        result.description = "path " + path;
    }
    else if (const auto text = target.getProperty("text", {}).toString(); text.isNotEmpty())
    {
        const auto matches = findByText(text, static_cast<bool>(target.getProperty("exact", false)), target.getProperty("role", {}).toString(),
                                        target.getProperty("type", {}).toString(), window);
        const auto index = static_cast<int>(target.getProperty("index", 0));
        if (! juce::isPositiveAndBelow(index, static_cast<int>(matches.size())))
        {
            result.error = matches.empty() ? "No control showing with the text \"" + text + "\"."
                                           : "Only " + juce::String(static_cast<int>(matches.size())) + " controls with the text \"" + text + "\".";
            return result;
        }
        result.component = matches[static_cast<size_t>(index)];
        result.area = result.component->getScreenBounds();
        result.description = "\"" + textOf(*result.component) + "\" (" + typeName(*result.component) + ", " + pathOf(*result.component) + ")";
        if (matches.size() > 1)
            result.description << ", 1 of " << static_cast<int>(matches.size()) << " matches";
    }
    else if (target.hasProperty("x") && target.hasProperty("y"))
    {
        const auto all = windows();
        const auto index = window < 0 ? 0 : window;
        if (! juce::isPositiveAndBelow(index, static_cast<int>(all.size())))
        {
            result.error = "No window " + juce::String(index) + ".";
            return result;
        }
        const juce::Point<int> local { static_cast<int>(target["x"]), static_cast<int>(target["y"]) };
        const auto screen = all[static_cast<size_t>(index)]->localPointToGlobal(local);
        result.area = { screen.x, screen.y, 1, 1 };
        result.description = "point " + local.toString() + " in window " + juce::String(index);
    }
    else
    {
        result.error = "A target needs \"anchor\", \"path\", \"text\" or \"x\" and \"y\".";
        return result;
    }
    // Like a person: a control in a scrolled area is scrolled into view before it is clicked or read.
    if (result.component != nullptr)
    {
        const auto before = result.component->getScreenPosition();
        if (scrollIntoView(*result.component))
            result.area += result.component->getScreenPosition() - before;
    }
    result.point = result.area.getCentre() + juce::Point<int> { static_cast<int>(target.getProperty("offset_x", 0)),
                                                                 static_cast<int>(target.getProperty("offset_y", 0)) };
    return result;
}

juce::Component* componentAt(juce::Point<int> screen)
{
    auto* found = juce::Desktop::getInstance().findComponentAt(screen);
    if (found != nullptr)
        if (auto* top = found->getTopLevelComponent())
            if (auto* deepest = top->getComponentAt(top->getLocalPoint(nullptr, screen)))
                return deepest;
    return found;
}

bool click(juce::Point<int> screen, Button button, int count, juce::ModifierKeys keys)
{
    auto* target = componentAt(screen);
    if (target == nullptr || target->getPeer() == nullptr)
        return false;
    juce::Desktop::setMousePosition(screen);
    Pointer pointer { *target->getPeer(), keys };
    pointer.send(screen, 0);
    for (int index = 0; index < juce::jmax(1, count); ++index)
    {
        pointer.send(screen, buttonFlag(button));
        pointer.send(screen, 0);
    }
    juce::ModifierKeys::currentModifiers = juce::ModifierKeys();
    return true;
}

bool drag(juce::Point<int> from, juce::Point<int> to, int steps, Button button, juce::ModifierKeys keys)
{
    auto* target = componentAt(from);
    if (target == nullptr || target->getPeer() == nullptr)
        return false;
    juce::Desktop::setMousePosition(from);
    Pointer pointer { *target->getPeer(), keys };
    pointer.send(from, 0);
    pointer.send(from, buttonFlag(button));
    const auto count = juce::jlimit(1, 200, steps);
    for (int step = 1; step <= count; ++step)
    {
        const auto at = from + (to - from) * step / count;
        juce::Desktop::setMousePosition(at);
        pointer.send(at, buttonFlag(button));
        pointer.time += 8;
    }
    pointer.send(to, 0);
    juce::ModifierKeys::currentModifiers = juce::ModifierKeys();
    return true;
}

bool hover(juce::Point<int> screen)
{
    auto* target = componentAt(screen);
    if (target == nullptr || target->getPeer() == nullptr)
        return false;
    juce::Desktop::setMousePosition(screen);
    Pointer pointer { *target->getPeer(), {} };
    pointer.send(screen, 0);
    return true;
}

bool wheel(juce::Point<int> screen, float deltaX, float deltaY, juce::ModifierKeys keys)
{
    auto* target = componentAt(screen);
    if (target == nullptr || target->getPeer() == nullptr)
        return false;
    juce::Desktop::setMousePosition(screen);
    auto& peer = *target->getPeer();
    juce::ModifierKeys::currentModifiers = keys.withoutMouseButtons();
    juce::MouseWheelDetails details;
    details.deltaX = deltaX;
    details.deltaY = deltaY;
    details.isReversed = false;
    details.isSmooth = false;
    details.isInertial = false;
    peer.handleMouseWheel(juce::MouseInputSource::InputSourceType::mouse, peerPosition(peer, screen), juce::Time::currentTimeMillis(), details);
    juce::ModifierKeys::currentModifiers = juce::ModifierKeys();
    return true;
}

std::optional<juce::KeyPress> parseKey(const juce::String& text, juce::String& error)
{
    auto spec = text.trim();
    // "ctrl++" and "+" mean the plus key.
    juce::String keyName;
    if (spec.endsWith("++") || spec == "+")
    {
        keyName = "+";
        spec = spec.dropLastCharacters(spec == "+" ? 1 : 2);
    }
    auto parts = juce::StringArray::fromTokens(spec, "+", "");
    parts.trim();
    parts.removeEmptyStrings();
    if (keyName.isEmpty())
    {
        if (parts.isEmpty())
        {
            error = "No key in \"" + text + "\".";
            return std::nullopt;
        }
        keyName = parts[parts.size() - 1];
        parts.remove(parts.size() - 1);
    }
    int modifiers = 0;
    for (const auto& part : parts)
    {
        const auto name = part.toLowerCase();
        if (name == "mod" || name == "cmd" || name == "command" || name == "meta")
            modifiers |= juce::ModifierKeys::commandModifier;
        else if (name == "ctrl" || name == "control")
            modifiers |= juce::ModifierKeys::ctrlModifier;
        else if (name == "shift")
            modifiers |= juce::ModifierKeys::shiftModifier;
        else if (name == "alt" || name == "option" || name == "opt")
            modifiers |= juce::ModifierKeys::altModifier;
        else
        {
            error = "Unknown modifier \"" + part + "\" (mod, ctrl, cmd, shift, alt).";
            return std::nullopt;
        }
    }
    static const std::map<juce::String, int> named {
        { "space", juce::KeyPress::spaceKey }, { "tab", juce::KeyPress::tabKey }, { "enter", juce::KeyPress::returnKey },
        { "return", juce::KeyPress::returnKey }, { "escape", juce::KeyPress::escapeKey }, { "esc", juce::KeyPress::escapeKey },
        { "delete", juce::KeyPress::deleteKey }, { "del", juce::KeyPress::deleteKey }, { "backspace", juce::KeyPress::backspaceKey },
        { "up", juce::KeyPress::upKey }, { "down", juce::KeyPress::downKey }, { "left", juce::KeyPress::leftKey },
        { "right", juce::KeyPress::rightKey }, { "home", juce::KeyPress::homeKey }, { "end", juce::KeyPress::endKey },
        { "pageup", juce::KeyPress::pageUpKey }, { "pagedown", juce::KeyPress::pageDownKey }, { "insert", juce::KeyPress::insertKey },
        { "plus", '+' }, { "minus", '-' },
        { "f1", juce::KeyPress::F1Key }, { "f2", juce::KeyPress::F2Key }, { "f3", juce::KeyPress::F3Key }, { "f4", juce::KeyPress::F4Key },
        { "f5", juce::KeyPress::F5Key }, { "f6", juce::KeyPress::F6Key }, { "f7", juce::KeyPress::F7Key }, { "f8", juce::KeyPress::F8Key },
        { "f9", juce::KeyPress::F9Key }, { "f10", juce::KeyPress::F10Key }, { "f11", juce::KeyPress::F11Key }, { "f12", juce::KeyPress::F12Key },
    };
    const auto shift = (modifiers & juce::ModifierKeys::shiftModifier) != 0;
    if (const auto found = named.find(keyName.toLowerCase()); found != named.end())
    {
        const auto character = found->second == '+' || found->second == '-' ? static_cast<juce::juce_wchar>(found->second)
                             : found->second == juce::KeyPress::spaceKey ? static_cast<juce::juce_wchar>(' ') : static_cast<juce::juce_wchar>(0);
        return juce::KeyPress(found->second, juce::ModifierKeys(modifiers), character);
    }
    if (keyName.length() == 1)
    {
        const auto character = keyName[0];
        if (juce::CharacterFunctions::isLetter(character))
        {
            const auto upper = juce::CharacterFunctions::toUpperCase(character);
            return juce::KeyPress(static_cast<int>(upper), juce::ModifierKeys(modifiers), shift ? upper : juce::CharacterFunctions::toLowerCase(character));
        }
        return juce::KeyPress(static_cast<int>(character), juce::ModifierKeys(modifiers), character);
    }
    error = "Unknown key \"" + keyName + "\" (a letter, digit or sign, space, tab, enter, escape, delete, backspace, arrows, home, end, pageup, pagedown, f1-f12).";
    return std::nullopt;
}

bool pressKey(const juce::KeyPress& key)
{
    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    juce::ComponentPeer* peer = focused != nullptr ? focused->getPeer() : nullptr;
    if (peer == nullptr)
    {
        // Nothing has the focus: the frontmost window (a dialog), else the main window.
        const auto all = windows();
        for (size_t index = 1; index < all.size() && peer == nullptr; ++index)
            if (all[index]->isCurrentlyModal(false))
                peer = all[index]->getPeer();
        if (peer == nullptr && ! all.empty())
            peer = all.front()->getPeer();
    }
    if (peer == nullptr)
        return false;
    juce::ModifierKeys::currentModifiers = key.getModifiers();
    const auto used = peer->handleKeyPress(key);
    juce::ModifierKeys::currentModifiers = juce::ModifierKeys();
    return used;
}

bool typeText(const juce::String& text)
{
    if (auto* editor = dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()))
    {
        if (editor->isReadOnly())
            return false;
        editor->insertTextAtCaret(text);
        return true;
    }
    auto used = true;
    for (auto character : text)
    {
        juce::KeyPress key;
        if (character == '\n' || character == '\r')
            key = juce::KeyPress(juce::KeyPress::returnKey);
        else if (character == '\t')
            key = juce::KeyPress(juce::KeyPress::tabKey);
        else
        {
            const auto code = juce::CharacterFunctions::isLetter(character) ? juce::CharacterFunctions::toUpperCase(character) : character;
            const auto upper = juce::CharacterFunctions::isUpperCase(character);
            key = juce::KeyPress(static_cast<int>(code), upper ? juce::ModifierKeys(juce::ModifierKeys::shiftModifier) : juce::ModifierKeys(), character);
        }
        used = pressKey(key) && used;
    }
    return used;
}

juce::Image snapshot(juce::Component* window, float scale)
{
    if (window != nullptr)
        return window->createComponentSnapshot(window->getLocalBounds(), true, scale);
    juce::Rectangle<int> all;
    for (auto* each : windows())
        all = all.isEmpty() ? each->getScreenBounds() : all.getUnion(each->getScreenBounds());
    return snapshotArea(all, scale);
}

juce::Image snapshotArea(juce::Rectangle<int> screenArea, float scale)
{
    if (screenArea.isEmpty())
        return {};
    juce::Image image(juce::Image::ARGB, juce::jmax(1, juce::roundToInt(static_cast<float>(screenArea.getWidth()) * scale)),
                      juce::jmax(1, juce::roundToInt(static_cast<float>(screenArea.getHeight()) * scale)), true);
    juce::Graphics g(image);
    g.fillAll(juce::Colours::black);
    g.addTransform(juce::AffineTransform::scale(scale));
    auto all = windows();
    // Back to front: the main window, then the others from the back.
    std::vector<juce::Component*> order;
    if (! all.empty())
        order.push_back(all.front());
    for (size_t index = all.size(); index-- > 1;)
        order.push_back(all[index]);
    for (auto* window : order)
    {
        const auto bounds = window->getScreenBounds();
        if (! bounds.intersects(screenArea))
            continue;
        const auto picture = window->createComponentSnapshot(window->getLocalBounds(), true, 1.0f);
        g.drawImageAt(picture, bounds.getX() - screenArea.getX(), bounds.getY() - screenArea.getY());
    }
    return image;
}

juce::MemoryBlock encode(const juce::Image& image, bool jpeg, int quality)
{
    juce::MemoryOutputStream stream;
    if (jpeg)
    {
        juce::JPEGImageFormat format;
        format.setQuality(static_cast<float>(juce::jlimit(10, 100, quality)) / 100.0f);
        format.writeImageToStream(image.convertedToFormat(juce::Image::RGB), stream);
    }
    else
        juce::PNGImageFormat().writeImageToStream(image, stream);
    return stream.getMemoryBlock();
}
} // namespace automation::ui
