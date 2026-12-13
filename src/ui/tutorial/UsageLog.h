#pragma once

#include <juce_core/juce_core.h>

namespace tutorial
{
/** A local record of how tutorials are used: one JSON object per line
    (tutorial-log.jsonl in the settings folder). Only kept on this computer;
    it goes along in a problem report. Old lines are dropped once the file
    grows past its limit. */
class UsageLog
{
public:
    explicit UsageLog(juce::File file, juce::int64 maximumBytes = 512 * 1024);

    /** Appends {"time", "tutorial", "version", "event", "goal"?, …details}. */
    void write(const juce::String& tutorial, int version, const juce::String& event, const juce::String& goal = {},
               const juce::NamedValueSet& details = {});
    [[nodiscard]] const juce::File& file() const noexcept { return target; }
    /** The lines as objects, oldest first. */
    [[nodiscard]] juce::Array<juce::var> entries() const;

private:
    juce::File target;
    juce::int64 limit;
};
} // namespace tutorial
