#include "TutorialModel.h"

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

Condition showing(const juce::String& anchor)
{
    return { {}, [anchor](const Context& context) { return context.isShowing(anchor); } };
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
    if (anchor.startsWith("menu:"))
        return { anchor, {} };
    const auto slash = anchor.indexOfChar('/');
    if (slash < 0)
        return { anchor, {} };
    return { anchor.substring(0, slash), anchor.substring(slash + 1) };
}

juce::String menuItemOf(const juce::String& anchor)
{
    return anchor.startsWith("menu:") ? anchor.substring(5).trim() : juce::String();
}

bool menuItemMatches(const juce::String& itemText, const juce::String& wanted)
{
    if (wanted.isEmpty())
        return false;
    const auto shown = itemText.upToFirstOccurrenceOf("\t", false, false).trim();
    return shown == wanted || shown.startsWith(wanted);
}
} // namespace tutorial
