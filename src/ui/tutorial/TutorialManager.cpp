#include "TutorialManager.h"

namespace tutorial
{
bool TutorialManager::Entry::valid() const noexcept
{
    return id.isNotEmpty() && std::none_of(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); });
}

TutorialManager::TutorialManager(juce::File progressFile) : progress(std::move(progressFile))
{
    readProgress();
}

void TutorialManager::setFolders(juce::Array<juce::File> folderList)
{
    folders = std::move(folderList);
    rescan();
}

TutorialManager::Entry TutorialManager::entryFor(const juce::File& file, bool byHand) const
{
    Entry entry;
    entry.file = file;
    entry.openedByHand = byHand;
    const auto loaded = loadTutorial(file);
    entry.diagnostics = loaded.diagnostics;
    if (loaded.tutorial.has_value())
    {
        entry.id = loaded.tutorial->id;
        entry.title = loaded.tutorial->title;
        entry.chapter = loaded.tutorial->chapter;
        entry.order = loaded.tutorial->order;
        entry.version = loaded.tutorial->version;
    }
    else
    {
        // A broken file still shows under its name (and its id, if it has one).
        const auto root = juce::JSON::parse(file);
        entry.id = root.getProperty("id", {}).toString();
        entry.title = root.getProperty("title", file.getFileName()).toString();
    }
    return entry;
}

void TutorialManager::rescan()
{
    list.clear();
    const auto put = [this](Entry entry)
    {
        // Only a valid file replaces one with the same id; a broken one is listed beside it.
        auto existing = std::find_if(list.begin(), list.end(), [&](const Entry& other) { return entry.id.isNotEmpty() && other.id == entry.id; });
        if (existing != list.end() && entry.valid())
        {
            entry.diagnostics.push_back({ Diagnostic::Severity::warning, "/id", "replacesTutorial",
                                          text("Ersetzt das Tutorial gleicher Id aus ") + existing->file.getFullPathName() });
            *existing = std::move(entry);
        }
        else
            list.push_back(std::move(entry));
    };
    for (const auto& folder : folders)
    {
        auto files = folder.findChildFiles(juce::File::findFiles, false, juce::String("*") + fileSuffix);
        files.sort();
        for (const auto& file : files)
            put(entryFor(file, false));
    }
    for (const auto& file : handFiles)
        put(entryFor(file, true));
    sort();
}

void TutorialManager::sort()
{
    std::stable_sort(list.begin(), list.end(), [](const Entry& a, const Entry& b)
    {
        if (a.valid() != b.valid())
            return a.valid();
        if (a.order != b.order)
            return a.order < b.order;
        return a.title.compareNatural(b.title) < 0;
    });
}

const TutorialManager::Entry* TutorialManager::find(const juce::String& id) const
{
    for (const auto& entry : list)
        if (entry.id == id && id.isNotEmpty())
            return &entry;
    return nullptr;
}

const TutorialManager::Entry& TutorialManager::addFile(const juce::File& file)
{
    if (std::find(handFiles.begin(), handFiles.end(), file) == handFiles.end())
        handFiles.push_back(file);
    rescan();
    for (const auto& entry : list)
        if (entry.file == file)
            return entry;
    jassertfalse;
    return list.front();
}

Loaded TutorialManager::load(const juce::String& id) const
{
    if (const auto* entry = find(id))
        return loadTutorial(entry->file);
    Loaded none;
    none.diagnostics.push_back({ Diagnostic::Severity::error, "", "unknownTutorial", text("Kein Tutorial mit der Id „") + id + text("“.") });
    return none;
}

//==============================================================================
void TutorialManager::readProgress()
{
    progressData = progress.existsAsFile() ? juce::JSON::parse(progress) : juce::var();
    if (progressData.getDynamicObject() == nullptr)
        progressData = juce::var(new juce::DynamicObject());
}

void TutorialManager::writeProgress() const
{
    if (progress == juce::File())
        return;
    progress.getParentDirectory().createDirectory();
    progress.replaceWithText(juce::JSON::toString(progressData));
}

TutorialManager::Status TutorialManager::status(const juce::String& id) const
{
    const auto entry = progressData.getProperty(id, {});
    if (entry.getDynamicObject() == nullptr)
        return Status::fresh;
    return static_cast<bool>(entry.getProperty("finished", false)) ? Status::finished : Status::begun;
}

Progress TutorialManager::savedProgress(const juce::String& id) const
{
    Progress saved;
    const auto entry = progressData.getProperty(id, {});
    if (const auto* goals = entry.getProperty("reached", {}).getArray())
        for (const auto& goal : *goals)
            saved.reached.add(goal.toString());
    if (const auto* tracks = entry.getProperty("remembered", {}).getDynamicObject())
        for (const auto& [name, track] : tracks->getProperties())
            saved.remembered[name.toString()] = juce::Uuid(track.toString());
    saved.finished = static_cast<bool>(entry.getProperty("finished", false));
    return saved;
}

void TutorialManager::saveProgress(const juce::String& id, int version, const Progress& now)
{
    auto* entry = new juce::DynamicObject();
    entry->setProperty("version", version);
    juce::Array<juce::var> goals;
    for (const auto& goal : now.reached)
        goals.add(goal);
    entry->setProperty("reached", goals);
    auto* tracks = new juce::DynamicObject();
    for (const auto& [name, track] : now.remembered)
        tracks->setProperty(name, track.toString());
    entry->setProperty("remembered", juce::var(tracks));
    entry->setProperty("finished", now.finished);
    progressData.getDynamicObject()->setProperty(id, juce::var(entry));
    writeProgress();
}

void TutorialManager::resetProgress(const juce::String& id)
{
    progressData.getDynamicObject()->removeProperty(id);
    writeProgress();
}
} // namespace tutorial
