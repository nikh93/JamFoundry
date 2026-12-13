#include "UsageLog.h"

namespace tutorial
{
UsageLog::UsageLog(juce::File file, juce::int64 maximumBytes) : target(std::move(file)), limit(maximumBytes) {}

void UsageLog::write(const juce::String& tutorial, int version, const juce::String& event, const juce::String& goal,
                     const juce::NamedValueSet& details)
{
    if (target == juce::File())
        return;
    auto* entry = new juce::DynamicObject();
    entry->setProperty("time", juce::Time::getCurrentTime().toISO8601(true));
    entry->setProperty("tutorial", tutorial);
    entry->setProperty("version", version);
    entry->setProperty("event", event);
    if (goal.isNotEmpty())
        entry->setProperty("goal", goal);
    for (const auto& detail : details)
        entry->setProperty(detail.name, detail.value);
    const auto line = juce::JSON::toString(juce::var(entry), true) + "\n";
    target.getParentDirectory().createDirectory();
    target.appendText(line, false, false, "\n");
    if (target.getSize() > limit)
    {
        // Keep the newer half.
        juce::StringArray lines;
        lines.addLines(target.loadFileAsString());
        lines.removeEmptyStrings();
        lines.removeRange(0, lines.size() / 2);
        target.replaceWithText(lines.joinIntoString("\n") + "\n", false, false, "\n");
    }
}

juce::Array<juce::var> UsageLog::entries() const
{
    juce::Array<juce::var> result;
    juce::StringArray lines;
    lines.addLines(target.loadFileAsString());
    for (const auto& line : lines)
        if (line.isNotEmpty())
            if (const auto value = juce::JSON::parse(line); value.getDynamicObject() != nullptr)
                result.add(value);
    return result;
}
} // namespace tutorial
