#include "TutorialManager.h"

#include "Checkpoints.h"

namespace tutorial
{
bool TutorialManager::Entry::valid() const noexcept
{
    return id.isNotEmpty() && std::none_of(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); });
}

TutorialManager::TutorialManager(juce::File progressFile, std::function<void(const juce::String&)> warn)
    : progress(std::move(progressFile)), warning(std::move(warn))
{
    readProgress();
}

/** The tutorial files of a folder: its own, then those one folder down (an
    imported tutorial lives in "<id>/"); hidden folders are left out. */
static juce::Array<juce::File> tutorialFilesIn(const juce::File& folder)
{
    const auto pattern = juce::String("*") + fileSuffix;
    auto files = folder.findChildFiles(juce::File::findFiles, false, pattern);
    files.sort();
    auto subfolders = folder.findChildFiles(juce::File::findDirectories, false);
    subfolders.sort();
    for (const auto& subfolder : subfolders)
        if (! subfolder.getFileName().startsWithChar('.'))
        {
            auto inside = subfolder.findChildFiles(juce::File::findFiles, false, pattern);
            inside.sort();
            files.addArray(inside);
        }
    return files;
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
    entry.modified = file.getLastModificationTime();
    const auto loaded = loadTutorialForApp(file, Catalog::instance(), lang);
    entry.diagnostics = loaded.diagnostics;
    entry.catalogTooNew = std::any_of(loaded.diagnostics.begin(), loaded.diagnostics.end(),
                                      [](const Diagnostic& d) { return d.code == "catalogTooNew"; });
    if (loaded.tutorial.has_value())
    {
        entry.id = loaded.tutorial->id;
        entry.title = loaded.tutorial->title;
        entry.chapter = loaded.tutorial->chapter;
        entry.authorId = loaded.tutorial->author.id;
        entry.authorName = loaded.tutorial->author.name;
        entry.description = loaded.tutorial->description;
        entry.minutes = loaded.tutorial->minutes;
        entry.difficulty = loaded.tutorial->difficulty;
        entry.order = loaded.tutorial->order;
        entry.version = loaded.tutorial->version;
        entry.keepsProgressFrom = loaded.tutorial->keepsProgressFrom;
        entry.after = loaded.tutorial->after;
        entry.offerAfterSetup = loaded.tutorial->offerAfterSetup;
    }
    else
    {
        // A broken file still shows under its name (and its id, if it has one).
        const auto root = juce::JSON::parse(file);
        const auto author = root.getProperty("author", {}).getProperty("id", {}).toString();
        const auto own = root.getProperty("id", {}).toString();
        entry.id = author.isNotEmpty() && own.isNotEmpty() ? fullId(author, own) : own;
        entry.title = root.getProperty("title", file.getFileName()).toString();
    }
    return entry;
}

void TutorialManager::rescan()
{
    list.clear();
    const auto put = [this](Entry entry, int folderIndex)
    {
        // Only a file opened by hand replaces an entry with the same id (folderIndex < 0); in the folders the first one stays.
        auto existing = std::find_if(list.begin(), list.end(), [&](const Entry& other) { return entry.id.isNotEmpty() && other.id == entry.id; });
        // A copy with the same id but another version: say which is older, so nobody tests the wrong file.
        if (existing != list.end() && entry.valid() && existing->valid() && folderIndex < 0 && entry.version < existing->version)
            entry.diagnostics.push_back({ Diagnostic::Severity::warning, "/version", "olderVersion",
                                          text("Diese Fassung (Version ") + juce::String(entry.version) + text(") ist älter als die ersetzte (Version ")
                                              + juce::String(existing->version) + text(").") });
        else if (existing != list.end() && entry.valid() && existing->valid() && folderIndex >= 0 && entry.version > existing->version)
            existing->diagnostics.push_back({ Diagnostic::Severity::warning, "/version", "olderVersion",
                                              text("Eine neuere Fassung (Version ") + juce::String(entry.version) + text(") liegt in ")
                                                  + entry.file.getFullPathName() + text(" und wird nicht verwendet.") });
        if (folderIndex > 0 && entry.valid() && entry.authorId == reservedAuthor)
            entry.diagnostics.push_back({ Diagnostic::Severity::error, "/author/id", "reservedAuthor",
                                          text("Der Autor „") + juce::String(reservedAuthor) + text("“ ist den mitgelieferten Tutorials vorbehalten.") });
        else if (existing != list.end() && entry.valid() && folderIndex >= 0)
            entry.diagnostics.push_back({ Diagnostic::Severity::error, "/id", "duplicateTutorial",
                                          text("Die Kennung „") + entry.id + text("“ gibt es schon: ") + existing->file.getFullPathName() });
        if (existing != list.end() && entry.valid() && folderIndex < 0)
        {
            entry.diagnostics.push_back({ Diagnostic::Severity::warning, "/id", "replacesTutorial",
                                          text("Ersetzt das Tutorial gleicher Kennung aus ") + existing->file.getFullPathName() });
            *existing = std::move(entry);
        }
        else
            list.push_back(std::move(entry));
    };
    for (int index = 0; index < folders.size(); ++index)
        for (const auto& file : tutorialFilesIn(folders[index]))
            put(entryFor(file, false), index);
    for (const auto& file : handFiles)
        put(entryFor(file, true), -1);
    sort();
    crossCheck();
    times = fileTimes();
}

/** Whether following "after" from the entry leads back to it (the ids that exist only). */
bool TutorialManager::reachesItself(const Entry& start) const
{
    juce::StringArray seen, open = start.after;
    while (! open.isEmpty())
    {
        const auto id = open[open.size() - 1];
        open.remove(open.size() - 1);
        if (id == start.id)
            return true;
        if (seen.contains(id))
            continue;
        seen.add(id);
        if (const auto* other = find(id); other != nullptr && other->valid())
            open.addArray(other->after);
    }
    return false;
}

void TutorialManager::crossCheck()
{
    // What one file cannot know: the ids it names in "after", and a second offer after setup.
    const Entry* offered = nullptr;
    for (auto& entry : list)
    {
        if (! entry.valid())
            continue;
        for (int index = 0; index < entry.after.size(); ++index)
            if (find(entry.after[index]) == nullptr)
                entry.diagnostics.push_back({ Diagnostic::Severity::warning, "/after/" + juce::String(index), "unknownTutorial",
                                              text("Kein Tutorial mit der Kennung „") + entry.after[index] + text("“: die Empfehlung entfällt.") });
        if (reachesItself(entry))
            entry.diagnostics.push_back({ Diagnostic::Severity::warning, "/after", "afterCycle",
                                          text("„after“ führt im Kreis zurück zu diesem Tutorial: die Empfehlungen laufen sich fest.") });
        if (entry.offerAfterSetup)
        {
            if (offered != nullptr)
                entry.diagnostics.push_back({ Diagnostic::Severity::warning, "/offer", "duplicateOffer",
                                              text("Auch „") + offered->title + text("“ wird nach der Einrichtung angeboten; es gilt das mit der kleineren order.") });
            else
                offered = &entry;
        }
    }
}

std::map<juce::String, juce::Time> TutorialManager::fileTimes() const
{
    // Only the files opened for this session: the folders are not walked every second.
    std::map<juce::String, juce::Time> result;
    for (const auto& file : handFiles)
    {
        result[file.getFullPathName()] = file.getLastModificationTime();
        // A translation changes the texts too.
        if (const auto translated = translationFile(file, lang); translated.existsAsFile())
            result[translated.getFullPathName()] = translated.getLastModificationTime();
    }
    return result;
}

juce::StringArray TutorialManager::poll()
{
    if (handFiles.empty())
        return {};
    const auto now = fileTimes();
    if (now == times)
        return {};
    juce::StringArray changed;
    for (const auto& entry : list)
    {
        if (! entry.openedByHand)
            continue;
        const auto file = entry.file.getFullPathName();
        const auto translated = translationFile(entry.file, lang).getFullPathName();
        const auto differs = [&](const juce::String& path)
        {
            const auto before = times.find(path);
            const auto after = now.find(path);
            return (before == times.end()) != (after == now.end())
                || (before != times.end() && after != now.end() && before->second != after->second);
        };
        if (entry.id.isNotEmpty() && (differs(file) || differs(translated)))
            changed.addIfNotAlreadyThere(entry.id);
    }
    rescan();
    return changed;
}

void TutorialManager::setLanguage(const juce::String& language)
{
    if (language == lang)
        return;
    lang = language.isEmpty() ? juce::String("de") : language;
    rescan();
}

juce::String TutorialManager::recommendedAfter(const juce::String& id) const
{
    for (const auto& entry : list)
        if (entry.valid() && entry.id != id && entry.after.contains(id) && status(entry.id) != Status::finished)
        {
            const auto others = missingBefore(entry.id);
            if (others.isEmpty() || (others.size() == 1 && others[0] == id))
                return entry.id;
        }
    return {};
}

juce::StringArray TutorialManager::missingBefore(const juce::String& id) const
{
    juce::StringArray ids;
    if (const auto* entry = find(id))
        for (const auto& before : entry->after)
            if (const auto* other = find(before); other != nullptr && other->valid() && status(before) != Status::finished)
                ids.addIfNotAlreadyThere(other->id);
    return ids;
}

juce::String TutorialManager::offerAfterSetup() const
{
    for (const auto& entry : list)   // sorted by order
        if (entry.valid() && entry.offerAfterSetup)
            return status(entry.id) == Status::fresh ? entry.id : juce::String();
    return {};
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
        return loadTutorialForApp(entry->file, Catalog::instance(), lang);
    Loaded none;
    none.diagnostics.push_back({ Diagnostic::Severity::error, "", "unknownTutorial", text("Kein Tutorial mit der Kennung „") + id + text("“.") });
    return none;
}

//==============================================================================
/** Progress files before the "format" field: the tutorial ids at the top, each
    with version, reached, remembered and finished. Becomes format 1, where a
    finished tutorial is a completion and any other a run. Later changes of the
    layout (such as author-prefixed ids) hook in here as further steps. */
static juce::var upgradeLegacyProgress(const juce::var& legacy)
{
    auto* tutorials = new juce::DynamicObject();
    if (const auto* object = legacy.getDynamicObject())
        for (const auto& [id, old] : object->getProperties())
        {
            const auto* oldEntry = old.getDynamicObject();
            if (oldEntry == nullptr)
                continue;
            auto* entry = new juce::DynamicObject();
            const auto version = oldEntry->getProperty("version");
            if (static_cast<bool>(oldEntry->getProperty("finished")))
            {
                auto* completed = new juce::DynamicObject();
                completed->setProperty("version", version);
                completed->setProperty("date", juce::String());
                entry->setProperty("completed", juce::var(completed));
            }
            else
            {
                auto* run = new juce::DynamicObject();
                run->setProperty("version", version);
                run->setProperty("reached", oldEntry->getProperty("reached"));
                run->setProperty("remembered", oldEntry->getProperty("remembered"));
                entry->setProperty("run", juce::var(run));
            }
            tutorials->setProperty(id, juce::var(entry));
        }
    auto* root = new juce::DynamicObject();
    root->setProperty("format", TutorialManager::progressFormat);
    root->setProperty("tutorials", juce::var(tutorials));
    return juce::var(root);
}

void TutorialManager::putAsideBroken(const juce::String& why)
{
    const auto aside = brokenProgressFile();
    const auto moved = progress.moveFileTo(aside);
    if (warning)
        warning("[Tutorial] progress file " + progress.getFileName() + " " + why + (moved ? "; put aside as " + aside.getFileName() : "; it could not be put aside"));
}

void TutorialManager::readProgress()
{
    progressData = juce::var();
    if (progress != juce::File() && progress.existsAsFile() && progress.getSize() > 0)
    {
        juce::var parsed;
        const auto result = juce::JSON::parse(progress.loadFileAsString(), parsed);
        if (result.failed() || parsed.getDynamicObject() == nullptr)
            putAsideBroken("is not readable");
        else if (! parsed.hasProperty("format"))
        {
            progressData = upgradeLegacyProgress(parsed);
            writeProgress();   // rewritten in the current layout
        }
        else if (const auto format = static_cast<int>(parsed.getProperty("format", 0));
                 format < 1 || format > progressFormat || parsed.getProperty("tutorials", {}).getDynamicObject() == nullptr)
            putAsideBroken("has format " + juce::String(format) + ", which this version does not read");
        else
            progressData = parsed;
    }
    if (progressData.getDynamicObject() == nullptr)
    {
        auto* root = new juce::DynamicObject();
        root->setProperty("format", progressFormat);
        root->setProperty("tutorials", juce::var(new juce::DynamicObject()));
        progressData = juce::var(root);
    }
    migrateLegacyProgressKeys();
}

void TutorialManager::migrateLegacyProgressKeys()
{
    // Only entries (objects) are tutorials' progress; a key without an author belongs to a shipped tutorial.
    auto* all = progressData.getProperty("tutorials", {}).getDynamicObject();
    if (all == nullptr)
        return;
    std::vector<juce::Identifier> old;
    for (const auto& [name, value] : all->getProperties())
        if (value.getDynamicObject() != nullptr && ! name.toString().containsChar('.'))
            old.push_back(name);
    if (old.empty())
        return;
    for (const auto& name : old)
    {
        const auto moved = juce::Identifier(juce::String(reservedAuthor) + "." + name.toString());
        const juce::var entry = all->getProperty(name); // a copy: setProperty may move the set's storage
        if (! all->hasProperty(moved))
            all->setProperty(moved, entry);
        all->removeProperty(name);
    }
    writeProgress();
}

void TutorialManager::writeProgress() const
{
    if (progress == juce::File())
        return;
    if (! progress.getParentDirectory().createDirectory().wasOk() || ! progress.replaceWithText(juce::JSON::toString(progressData)))
        if (warning)
            warning("[Tutorial] progress could not be written to " + progress.getFullPathName());
}

juce::DynamicObject& TutorialManager::tutorialsObject() const
{
    return *progressData.getProperty("tutorials", {}).getDynamicObject();
}

juce::var TutorialManager::tutorialData(const juce::String& id) const
{
    return tutorialsObject().getProperty(id);
}

/** A kept run or completion counts only for the version that wrote it or a later one
    that keeps its progress. */
static bool stillMeaningful(const juce::var& kept, const TutorialManager::Entry* known)
{
    return kept.getDynamicObject() != nullptr && (known == nullptr || static_cast<int>(kept.getProperty("version", 0)) >= known->keepsProgressFrom);
}

std::optional<TutorialManager::Completion> TutorialManager::completion(const juce::String& id) const
{
    const auto completed = tutorialData(id).getProperty("completed", {});
    if (! stillMeaningful(completed, find(id)))
        return std::nullopt;
    Completion result { static_cast<int>(completed.getProperty("version", 0)), juce::Time::fromISO8601(completed.getProperty("date", {}).toString()), {} };
    if (const auto* skipped = completed.getProperty("skipped", {}).getArray())
        for (const auto& goal : *skipped)
            result.skipped.add(goal.toString());
    return result;
}

TutorialManager::Status TutorialManager::status(const juce::String& id) const
{
    if (completion(id).has_value())
        return Status::finished;
    return stillMeaningful(tutorialData(id).getProperty("run", {}), find(id)) ? Status::begun : Status::fresh;
}

Progress TutorialManager::savedProgress(const juce::String& id) const
{
    const auto run = tutorialData(id).getProperty("run", {});
    if (! stillMeaningful(run, find(id)))
        return {};   // none, or kept by a version whose goals mean something else now
    return progressFromVar(run);
}

void TutorialManager::saveProgress(const juce::String& id, int version, const Progress& now)
{
    auto* entry = new juce::DynamicObject();
    // The first completion stays (its date), unless a newer version's keepsProgressFrom dropped it.
    const auto before = tutorialData(id).getProperty("completed", {});
    if (before.getDynamicObject() != nullptr && stillMeaningful(before, find(id)))
        entry->setProperty("completed", before);
    if (now.finished)
    {
        if (! entry->hasProperty("completed"))
        {
            auto* completed = new juce::DynamicObject();
            completed->setProperty("version", version);
            completed->setProperty("date", juce::Time::getCurrentTime().toISO8601(true));
            juce::Array<juce::var> skipped;
            for (const auto& goal : now.skipped)
                skipped.add(goal);
            completed->setProperty("skipped", skipped);
            entry->setProperty("completed", juce::var(completed));
        }
    }
    else
    {
        auto run = progressToVar(now);
        run.getDynamicObject()->setProperty("version", version);
        entry->setProperty("run", run);
    }
    tutorialsObject().setProperty(id, juce::var(entry));
    if (now.finished)
        dropResumeOffer(id);
    writeProgress();
}

void TutorialManager::resetRun(const juce::String& id)
{
    if (auto* entry = tutorialData(id).getDynamicObject())
    {
        entry->removeProperty("run");
        if (! entry->hasProperty("completed"))
            tutorialsObject().removeProperty(id);
        dropResumeOffer(id);
        writeProgress();
    }
}

void TutorialManager::resetProgress(const juce::String& id)
{
    tutorialsObject().removeProperty(id);
    dropResumeOffer(id);
    writeProgress();
}

juce::String TutorialManager::resumeOffer() const
{
    const auto id = progressData.getProperty("resume", {}).toString();
    const auto* entry = find(id);
    return entry != nullptr && entry->valid() && status(id) == Status::begun ? id : juce::String();
}

void TutorialManager::setResumeOffer(const juce::String& id)
{
    if (progressData.getProperty("resume", {}).toString() == id)
        return;
    if (id.isEmpty())
        progressData.getDynamicObject()->removeProperty("resume");
    else
        progressData.getDynamicObject()->setProperty("resume", id);
    writeProgress();
}

void TutorialManager::clearResumeOffer(const juce::String& id)
{
    if (progressData.getProperty("resume", {}).toString() == id)
    {
        progressData.getDynamicObject()->removeProperty("resume");
        writeProgress();
    }
}

void TutorialManager::dropResumeOffer(const juce::String& id)
{
    if (progressData.getProperty("resume", {}).toString() == id)
        progressData.getDynamicObject()->removeProperty("resume");
}
} // namespace tutorial
