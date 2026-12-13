#include "Checkpoints.h"

namespace tutorial
{
juce::var progressToVar(const Progress& progress)
{
    auto* object = new juce::DynamicObject();
    const auto strings = [](const juce::StringArray& values)
    {
        juce::Array<juce::var> array;
        for (const auto& value : values)
            array.add(value);
        return array;
    };
    object->setProperty("reached", strings(progress.reached));
    auto* tracks = new juce::DynamicObject();
    for (const auto& [name, track] : progress.remembered)
        tracks->setProperty(name, track.toString());
    object->setProperty("remembered", juce::var(tracks));
    object->setProperty("skipped", strings(progress.skipped));
    juce::Array<juce::var> added;
    for (const auto& track : progress.added)
        added.add(track.toString());
    object->setProperty("added", added);
    object->setProperty("current", progress.currentGoal);
    object->setProperty("tips", progress.tips);
    object->setProperty("project", progress.projectPath);
    return juce::var(object);
}

Progress progressFromVar(const juce::var& value)
{
    Progress progress;
    const auto strings = [&](const char* name)
    {
        juce::StringArray result;
        if (const auto* array = value.getProperty(name, {}).getArray())
            for (const auto& item : *array)
                result.add(item.toString());
        return result;
    };
    progress.reached = strings("reached");
    progress.skipped = strings("skipped");
    if (const auto* tracks = value.getProperty("remembered", {}).getDynamicObject())
        for (const auto& [name, track] : tracks->getProperties())
            progress.remembered[name.toString()] = juce::Uuid(track.toString());
    for (const auto& track : strings("added"))
        progress.added.emplace_back(track);
    progress.currentGoal = value.getProperty("current", {}).toString();
    progress.tips = juce::jmax(0, static_cast<int>(value.getProperty("tips", 0)));
    progress.projectPath = value.getProperty("project", {}).toString();
    return progress;
}

//==============================================================================
Checkpoints::Checkpoints(juce::File folder) : root(std::move(folder))
{
    read();
}

void Checkpoints::read()
{
    list.clear();
    const auto parsed = juce::JSON::parse(root.getChildFile("index.json"));
    if (static_cast<int>(parsed.getProperty("format", 0)) != indexFormat)
        return;
    if (const auto* entries = parsed.getProperty("entries", {}).getArray())
        for (const auto& entry : *entries)
        {
            const auto goal = entry.getProperty("goal", {}).toString();
            // Only what the files still hold counts: a checkpoint without its folder is gone.
            if (goal.isNotEmpty() && folderFor(goal).isDirectory())
                list.push_back({ goal, progressFromVar(entry.getProperty("progress", {})) });
        }
}

void Checkpoints::write() const
{
    juce::Array<juce::var> entries;
    for (const auto& entry : list)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty("goal", entry.goal);
        object->setProperty("progress", progressToVar(entry.progress));
        entries.add(juce::var(object));
    }
    auto* index = new juce::DynamicObject();
    index->setProperty("format", indexFormat);
    index->setProperty("entries", entries);
    root.createDirectory();
    root.getChildFile("index.json").replaceWithText(juce::JSON::toString(juce::var(index)));
}

void Checkpoints::push(const juce::String& goal, const Progress& progress)
{
    list.erase(std::remove_if(list.begin(), list.end(), [&](const Entry& entry) { return entry.goal == goal; }), list.end());
    folderFor(goal).createDirectory();
    list.push_back({ goal, progress });
    restored = false;
    write();
}

bool Checkpoints::canGoBack() const noexcept
{
    return ! list.empty() && (! restored || list.size() > 1);
}

std::optional<Checkpoints::Entry> Checkpoints::peekBack() const
{
    if (! canGoBack())
        return std::nullopt;
    return restored ? list[list.size() - 2] : list.back();
}

std::optional<Checkpoints::Entry> Checkpoints::stepBack()
{
    if (! canGoBack())
        return std::nullopt;
    if (restored)
    {
        folderFor(list.back().goal).deleteRecursively();
        list.pop_back();
    }
    restored = true;
    write();
    return list.back();
}

void Checkpoints::clear()
{
    list.clear();
    restored = false;
    root.deleteRecursively();
}
} // namespace tutorial
