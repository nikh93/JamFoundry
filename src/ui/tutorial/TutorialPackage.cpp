#include "TutorialPackage.h"

#include <set>

namespace tutorial
{
namespace
{
    void problem(Package& package, Diagnostic::Severity severity, const juce::String& path, const juce::String& code, const juce::String& message)
    {
        package.diagnostics.push_back({ severity, path, code, message });
    }
    void packageError(Package& package, const juce::String& message)
    {
        problem(package, Diagnostic::Severity::error, "", "packageInvalid", message);
    }

    /** A name inside a package: relative, "/" between folders, no part empty or beginning with ".". */
    bool safeRelativePath(const juce::String& path)
    {
        if (path.isEmpty() || path.startsWithChar('/') || path.containsChar('\\') || path.containsChar(':'))
            return false;
        const auto parts = juce::StringArray::fromTokens(path, "/", "");
        return std::none_of(parts.begin(), parts.end(), [](const juce::String& part) { return part.isEmpty() || part.startsWithChar('.'); });
    }

    /** What archivers add on their own (macOS: "__MACOSX/", ".DS_Store"; Windows: "Thumbs.db"). */
    bool archiverNoise(const juce::String& path)
    {
        const auto name = path.fromLastOccurrenceOf("/", false, false);
        return path.startsWith("__MACOSX/") || name.startsWithChar('.') || name.equalsIgnoreCase("Thumbs.db") || name.equalsIgnoreCase("desktop.ini");
    }

    juce::String relativeTo(const juce::File& file, const juce::File& root)
    {
        return file.getRelativePathFrom(root).replaceCharacter('\\', '/');
    }

    /** "<stem>.<language>.texts.json" beside the tutorial file: language -> file. */
    std::map<juce::String, juce::File> translations(const juce::File& tutorialFile)
    {
        const auto name = tutorialFile.getFileName();
        const auto stem = name.dropLastCharacters(static_cast<int>(juce::String(fileSuffix).length()));
        std::map<juce::String, juce::File> result;
        for (const auto& file : tutorialFile.getParentDirectory().findChildFiles(juce::File::findFiles, false, stem + ".*" + textsSuffix))
        {
            const auto language = file.getFileName().fromFirstOccurrenceOf(stem + ".", false, false)
                                      .dropLastCharacters(static_cast<int>(juce::String(textsSuffix).length()));
            if (language.isNotEmpty() && ! language.containsChar('.'))
                result[language] = file;
        }
        return result;
    }

    /** Unpacks an archive into `into` after checking every entry; false (with diagnostics) if it may not be used. */
    bool unpack(const juce::File& archive, const juce::File& into, Package& package)
    {
        juce::ZipFile zip(archive);
        if (zip.getNumEntries() == 0)
        {
            packageError(package, text("Kein lesbares ZIP-Archiv oder ein leeres: ") + archive.getFullPathName());
            return false;
        }
        if (zip.getNumEntries() > packageMaxFiles)
        {
            packageError(package, text("Mehr als ") + juce::String(packageMaxFiles) + text(" Dateien im Archiv."));
            return false;
        }
        juce::int64 total = 0;
        std::vector<int> wanted;
        for (int index = 0; index < zip.getNumEntries(); ++index)
        {
            const auto* entry = zip.getEntry(index);
            const auto name = entry->filename;
            if (name.endsWithChar('/') || archiverNoise(name))
                continue;
            if (! safeRelativePath(name) || entry->isSymbolicLink)
            {
                packageError(package, text("Eintrag „") + name + text("“: nur relative Pfade mit „/“, kein Teil mit „.“ am Anfang, keine Verknüpfungen."));
                return false;
            }
            total += entry->uncompressedSize;
            wanted.push_back(index);
        }
        if (total > packageMaxBytes)
        {
            packageError(package, text("Das Archiv ist entpackt größer als 1 GB."));
            return false;
        }
        for (const auto index : wanted)
        {
            const auto* entry = zip.getEntry(index);
            const auto target = into.getChildFile(entry->filename);
            if (! target.isAChildOf(into))
            {
                packageError(package, text("Eintrag „") + entry->filename + text("“ läge außerhalb des Pakets."));
                return false;
            }
            target.getParentDirectory().createDirectory();
            std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(index));
            juce::FileOutputStream out(target);
            if (in == nullptr || ! out.openedOk() || out.writeFromInputStream(*in, -1) != entry->uncompressedSize)
            {
                packageError(package, text("Eintrag „") + entry->filename + text("“ lässt sich nicht entpacken."));
                return false;
            }
        }
        return true;
    }

    /** Where an unpacked archive keeps its tutorials: one tutorial file at the top (or at the top of its
        only folder), or one folder per tutorial. The optional "package.json" is at the top. */
    struct Layout
    {
        std::vector<juce::File> tutorialFiles;
        juce::File packageJson;
        bool bundle = false;     // one folder per tutorial
        juce::File top;
    };

    juce::Array<juce::File> tutorialFilesIn(const juce::File& folder)
    {
        juce::Array<juce::File> found;
        for (const auto& file : folder.findChildFiles(juce::File::findFiles, false))
            if (file.getFileName().endsWith(fileSuffix))
                found.add(file);
        return found;
    }

    bool findLayout(const juce::File& unpacked, Package& error, Layout& layout, std::vector<Diagnostic>& setProblems)
    {
        layout.top = unpacked;
        const auto packageJson = unpacked.getChildFile(packageJsonName);
        if (packageJson.existsAsFile())
            layout.packageJson = packageJson;
        const auto others = [&](const juce::File& folder)
        {
            auto files = folder.findChildFiles(juce::File::findFiles, false);
            files.removeFirstMatchingValue(packageJson);
            return files;
        };
        auto folders = unpacked.findChildFiles(juce::File::findDirectories, false);
        folders.sort();
        const auto tutorialsAtTop = tutorialFilesIn(unpacked);

        layout.bundle = tutorialsAtTop.isEmpty() && (layout.packageJson != juce::File() || folders.size() >= 2);
        if (layout.bundle)
        {
            for (const auto& folder : folders)
            {
                const auto inFolder = tutorialFilesIn(folder);
                if (inFolder.size() == 1)
                    layout.tutorialFiles.push_back(inFolder.getFirst());
                else
                    setProblems.push_back({ Diagnostic::Severity::error, folder.getFileName(), "packageInvalid",
                                            inFolder.isEmpty() ? text("Der Ordner enthält keine Tutorial-Datei (*.tutorial.json): in einem Paket mit mehreren Tutorials hat jedes seinen Ordner.")
                                                               : text("Mehr als eine Tutorial-Datei im Ordner: jedes Tutorial eines Pakets hat seinen eigenen Ordner.") });
            }
            if (layout.tutorialFiles.empty() && setProblems.empty())
                setProblems.push_back({ Diagnostic::Severity::error, "", "packageInvalid", text("Keine Tutorial-Datei (*.tutorial.json) im Archiv.") });
            for (const auto& file : others(unpacked))
                setProblems.push_back({ Diagnostic::Severity::warning, file.getFileName(), "unusedFile",
                                        text("Oben im Paket gehört nur „package.json“ dazu; diese Datei wird nicht übernommen.") });
            return ! layout.tutorialFiles.empty();
        }
        auto top = unpacked;
        auto found = tutorialsAtTop;
        if (found.isEmpty() && others(unpacked).isEmpty() && folders.size() == 1)
        {
            top = folders.getFirst();
            found = tutorialFilesIn(top);
        }
        if (found.size() != 1)
        {
            packageError(error, found.isEmpty() ? text("Keine Tutorial-Datei (*.tutorial.json) oben im Archiv.")
                                                : text("Mehr als eine Tutorial-Datei oben im Archiv: für mehrere Tutorials hat jedes einen eigenen Ordner."));
            return false;
        }
        layout.tutorialFiles.push_back(found.getFirst());
        return true;
    }

    /** "package.json": {"format": 1, "title": Text, "description": Text (optional)}. */
    void readPackageJson(const juce::File& file, PackageSet& set)
    {
        const auto fail = [&](const juce::String& message)
        {
            set.diagnostics.push_back({ Diagnostic::Severity::error, packageJsonName, "packageInvalid", message });
        };
        juce::var root;
        if (const auto parsed = juce::JSON::parse(file.loadFileAsString(), root); parsed.failed() || ! root.isObject())
            return fail(text("„package.json“ ist kein JSON-Objekt."));
        const auto* object = root.getDynamicObject();
        for (const auto& property : object->getProperties())
            if (property.name.toString() != "format" && property.name.toString() != "title" && property.name.toString() != "description")
                return fail(text("„package.json“: das Feld „") + property.name.toString() + text("“ gibt es nicht (erlaubt: format, title, description)."));
        if (! object->hasProperty("format") || static_cast<int>(object->getProperty("format")) != 1 || ! object->getProperty("format").isInt())
            return fail(text("„package.json“: „format“ muss 1 sein."));
        if (! object->getProperty("title").isString() || object->getProperty("title").toString().trim().isEmpty())
            return fail(text("„package.json“: „title“ fehlt oder ist leer."));
        if (object->hasProperty("description") && ! object->getProperty("description").isString())
            return fail(text("„package.json“: „description“ muss Text sein."));
        set.title = object->getProperty("title").toString().trim();
        set.description = object->getProperty("description").toString().trim();
    }

    /** Every file the tutorial names, absolute. */
    juce::Array<juce::File> namedFiles(const Tutorial& tutorial)
    {
        juce::Array<juce::File> result;
        const auto add = [&result](const juce::File& file)
        {
            if (file != juce::File())
                result.addIfNotAlreadyThere(file);
        };
        add(tutorial.practice.projectFile);
        if (tutorial.practice.projectFile != juce::File())
            if (const auto audio = tutorial.practice.projectFile.getSiblingFile("Audio"); audio.isDirectory())
                for (const auto& file : audio.findChildFiles(juce::File::findFiles, true))
                    add(file);
        add(tutorial.practice.soundFile);
        for (const auto& goal : tutorial.goals)
        {
            add(goal.image);
            add(goal.video.file);
            add(goal.video.poster);
            for (const auto& step : goal.walkthrough)
            {
                add(step.image);
                add(step.video.file);
                add(step.video.poster);
            }
            for (const auto& listen : goal.listen)
                add(listen.file);
            for (const auto& step : goal.solution)
                add(step.file);
        }
        for (const auto& extra : tutorial.extras)
            add(extra.file);
        return result;
    }
} // namespace

bool isTutorialFile(const juce::File& file) { return file.getFileName().endsWithIgnoreCase(fileSuffix); }
bool isTutorialPackage(const juce::File& file) { return file.getFileName().endsWithIgnoreCase(packageSuffix); }

int Package::errors() const noexcept
{
    return static_cast<int>(std::count_if(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); }));
}

Package checkTutorial(const juce::File& tutorialFile, bool inArchive)
{
    Package package;
    package.tutorialFile = tutorialFile;
    package.root = package.tutorialFile.getParentDirectory();

    // The tutorial in its own language: everything about it.
    const auto loaded = loadTutorial(package.tutorialFile);
    for (const auto& diagnostic : loaded.diagnostics)
        package.diagnostics.push_back(diagnostic);
    package.catalogTooNew = std::any_of(loaded.diagnostics.begin(), loaded.diagnostics.end(), [](const Diagnostic& d) { return d.code == "catalogTooNew"; });
    if (! loaded.ok())
    {
        const auto root = juce::JSON::parse(package.tutorialFile);
        const auto author = root.getProperty("author", {}).getProperty("id", {}).toString();
        const auto own = root.getProperty("id", {}).toString();
        package.id = author.isNotEmpty() && own.isNotEmpty() ? fullId(author, own) : own;
        package.title = root.getProperty("title", package.tutorialFile.getFileName()).toString();
        return package;
    }
    const auto& tutorial = *loaded.tutorial;
    package.id = tutorial.id;
    package.title = tutorial.title;
    package.version = tutorial.version;
    package.authorName = tutorial.author.name;
    package.description = tutorial.description;
    package.minutes = tutorial.minutes;
    package.difficulty = tutorial.difficulty;
    // The author "jamfoundry" belongs to the tutorials shipped with the app: an import must not replace one.
    if (tutorial.author.id == reservedAuthor)
        problem(package, Diagnostic::Severity::error, "/author/id", "reservedAuthor",
                text("Der Autor „") + juce::String(reservedAuthor) + text("“ ist den mitgelieferten Tutorials vorbehalten; bitte eine eigene Autoren-Id wählen."));
    package.files.add(package.tutorialFile.getFileName());

    // Its translations: only the texts differ, so only their own problems count.
    for (const auto& [language, file] : translations(package.tutorialFile))
    {
        const auto translated = loadTutorial(package.tutorialFile, Catalog::instance(), language);
        for (const auto& diagnostic : translated.diagnostics)
            if (std::none_of(loaded.diagnostics.begin(), loaded.diagnostics.end(),
                             [&](const Diagnostic& own) { return own.code == diagnostic.code && own.path == diagnostic.path; }))
                package.diagnostics.push_back({ diagnostic.severity, file.getFileName() + ":" + diagnostic.path, diagnostic.code, diagnostic.message });
        package.files.add(file.getFileName());
    }

    // The files it names; they must lie inside the package.
    for (const auto& file : namedFiles(tutorial))
    {
        if (! file.isAChildOf(package.root))
        {
            packageError(package, text("Die Datei liegt nicht im Ordner der Tutorial-Datei: ") + file.getFullPathName());
            continue;
        }
        package.files.addIfNotAlreadyThere(relativeTo(file, package.root));
    }

    // In an archive, whatever the tutorial does not name is left out.
    if (inArchive)
        for (const auto& file : package.root.findChildFiles(juce::File::findFiles, true))
            if (const auto relative = relativeTo(file, package.root); ! package.files.contains(relative) && relative != packageJsonName)
                problem(package, Diagnostic::Severity::warning, relative, "unusedFile",
                        text("Das Tutorial nennt diese Datei nicht; sie wird nicht übernommen."));
    return package;
}

juce::Result provideExtras(const Tutorial& tutorial, const juce::File& folder, juce::Array<juce::File>* provided)
{
    if (tutorial.extras.empty())
        return juce::Result::ok();
    if (! folder.createDirectory())
        return juce::Result::fail(text("Der Ordner für die Übungsdateien ließ sich nicht anlegen: ") + folder.getFullPathName());
    for (const auto& extra : tutorial.extras)
    {
        const auto target = folder.getChildFile(extra.file.getFileName());
        if (provided != nullptr)
            provided->add(target);
        // The same file again (a restart, the button pressed twice) is not copied anew: the user may use it already.
        if (target.existsAsFile() && target.hasIdenticalContentTo(extra.file))
            continue;
        if (! extra.file.copyFileTo(target))
            return juce::Result::fail(text("Die Übungsdatei ließ sich nicht kopieren: ") + target.getFullPathName());
    }
    return juce::Result::ok();
}

int PackageSet::errors() const noexcept
{
    auto count = static_cast<int>(std::count_if(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); }));
    for (const auto& tutorial : tutorials)
        count += tutorial.errors();
    return count;
}

bool PackageSet::catalogTooNew() const noexcept
{
    return std::any_of(tutorials.begin(), tutorials.end(), [](const Package& p) { return p.catalogTooNew; });
}

namespace
{
    /** A folder of tutorial files: those at its top, else one from each folder directly in it. */
    juce::Array<juce::File> tutorialFilesOfFolder(const juce::File& folder)
    {
        auto files = tutorialFilesIn(folder);
        if (files.isEmpty())
        {
            auto folders = folder.findChildFiles(juce::File::findDirectories, false);
            folders.sort();
            for (const auto& sub : folders)
                files.addArray(tutorialFilesIn(sub));
        }
        files.sort();
        return files;
    }

    void addSource(PackageSet& set, const juce::File& source, const juce::File& scratch)
    {
        const auto fail = [&set](const juce::String& path, const juce::String& code, const juce::String& message)
        {
            set.diagnostics.push_back({ Diagnostic::Severity::error, path, code, message });
        };
        if (source.isDirectory())
        {
            const auto files = tutorialFilesOfFolder(source);
            if (files.isEmpty())
                fail(source.getFullPathName(), "packageInvalid", text("Keine Tutorial-Datei (*.tutorial.json) im Ordner."));
            for (const auto& file : files)
                set.tutorials.push_back(checkTutorial(file, false));
            if (source.getChildFile(packageJsonName).existsAsFile() && set.title.isEmpty())
                readPackageJson(source.getChildFile(packageJsonName), set);
            return;
        }
        if (! source.existsAsFile())
            return fail("", "fileNotFound", text("Datei nicht gefunden: ") + source.getFullPathName());
        if (isTutorialFile(source))
        {
            set.tutorials.push_back(checkTutorial(source, false));
            return;
        }
        if (! isTutorialPackage(source))
            return fail("", "packageInvalid", text("Weder eine Tutorial-Datei (*.tutorial.json) noch ein Paket (*.tutorial.zip): ") + source.getFileName());

        Package unpackError; // collects what goes wrong before any tutorial is known
        const auto into = scratch.getNonexistentChildFile("package", "", false);
        into.createDirectory();
        Layout layout;
        if (! unpack(source, into, unpackError) || ! findLayout(into, unpackError, layout, set.diagnostics))
        {
            for (const auto& diagnostic : unpackError.diagnostics)
                set.diagnostics.push_back(diagnostic);
            return;
        }
        set.bundle = set.bundle || layout.bundle;
        if (layout.packageJson != juce::File())
            readPackageJson(layout.packageJson, set);
        for (const auto& file : layout.tutorialFiles)
            set.tutorials.push_back(checkTutorial(file, true));
    }
} // namespace

PackageSet readPackages(const juce::Array<juce::File>& sources, const juce::File& scratch)
{
    PackageSet set;
    for (const auto& source : sources)
        addSource(set, source, scratch);
    // One id may appear only once: the folder of an imported tutorial is named by it.
    std::set<juce::String> seen;
    for (const auto& tutorial : set.tutorials)
        if (tutorial.id.isNotEmpty() && ! seen.insert(tutorial.id).second)
            set.diagnostics.push_back({ Diagnostic::Severity::error, "", "duplicateId",
                                        text("Die Kennung „") + tutorial.id + text("“ kommt in mehreren Tutorials des Pakets vor.") });
    return set;
}

PackageSet readPackages(const juce::File& source, const juce::File& scratch)
{
    return readPackages(juce::Array<juce::File> { source }, scratch);
}

Package readPackage(const juce::File& source, const juce::File& scratch)
{
    auto set = readPackages(source, scratch);
    if (set.tutorials.size() == 1)
    {
        auto package = std::move(set.tutorials.front());
        for (auto& diagnostic : set.diagnostics)
            package.diagnostics.push_back(std::move(diagnostic));
        return package;
    }
    Package package;
    package.diagnostics = std::move(set.diagnostics);
    if (! set.tutorials.empty())
        problem(package, Diagnostic::Severity::error, "", "packageInvalid", text("Das Paket enthält mehrere Tutorials."));
    return package;
}

juce::Result writePackages(const PackageSet& set, const juce::File& archive)
{
    if (! set.ok())
        return juce::Result::fail(text("Das Paket hat Fehler; erst --tutorial-check."));
    const auto single = set.tutorials.size() == 1 && set.title.isEmpty();
    juce::TemporaryFile packageJson;
    juce::ZipFile::Builder builder;
    for (const auto& package : set.tutorials)
        for (const auto& relative : package.files)
            builder.addFile(package.root.getChildFile(relative), 9, single ? relative : package.id + "/" + relative);
    if (! single && set.title.isNotEmpty())
    {
        auto* object = new juce::DynamicObject();
        object->setProperty("format", 1);
        object->setProperty("title", set.title);
        if (set.description.isNotEmpty())
            object->setProperty("description", set.description);
        if (! packageJson.getFile().replaceWithText(juce::JSON::toString(juce::var(object))))
            return juce::Result::fail(text("Das Archiv lässt sich nicht schreiben: ") + archive.getFullPathName());
        builder.addFile(packageJson.getFile(), 9, packageJsonName);
    }
    archive.getParentDirectory().createDirectory();
    juce::TemporaryFile temporary(archive);
    {
        juce::FileOutputStream out(temporary.getFile());
        if (! out.openedOk() || ! builder.writeToStream(out, nullptr))
            return juce::Result::fail(text("Das Archiv lässt sich nicht schreiben: ") + archive.getFullPathName());
    }
    return temporary.overwriteTargetFileWithTemporary() ? juce::Result::ok()
                                                         : juce::Result::fail(text("Das Archiv lässt sich nicht schreiben: ") + archive.getFullPathName());
}

juce::Result writePackage(const Package& package, const juce::File& archive)
{
    PackageSet set;
    set.tutorials.push_back(package);
    return writePackages(set, archive);
}

std::vector<ImportPlanEntry> importPlan(const PackageSet& set, const std::function<std::optional<int>(const juce::String&)>& installed)
{
    std::vector<ImportPlanEntry> plan;
    for (const auto& package : set.tutorials)
    {
        ImportPlanEntry entry;
        entry.id = package.id;
        entry.title = package.title;
        entry.version = package.version;
        if (const auto version = installed(package.id))
        {
            entry.replaces = true;
            entry.replacedVersion = *version;
        }
        plan.push_back(std::move(entry));
    }
    return plan;
}

juce::File installedFolder(const juce::File& userFolder, const juce::String& id)
{
    return userFolder.getChildFile(id);
}

juce::Result installPackages(const PackageSet& set, const juce::File& userFolder)
{
    if (! set.ok())
        return juce::Result::fail(text("Das Paket hat Fehler und wird nicht importiert."));
    // Everything is copied beside the targets first (hidden, so no scan sees it half done); only then are they swapped in.
    const auto stagingOf = [&](const Package& package) { return userFolder.getChildFile(".importing-" + package.id); };
    const auto backupOf = [&](const Package& package) { return userFolder.getChildFile(".replaced-" + package.id); };
    const auto cleanStaging = [&]
    {
        for (const auto& package : set.tutorials)
            stagingOf(package).deleteRecursively();
    };
    for (const auto& package : set.tutorials)
    {
        const auto staging = stagingOf(package);
        staging.deleteRecursively();
        if (! staging.createDirectory())
        {
            cleanStaging();
            return juce::Result::fail(text("Der Ordner lässt sich nicht anlegen: ") + staging.getFullPathName());
        }
        for (const auto& relative : package.files)
        {
            const auto to = staging.getChildFile(relative);
            to.getParentDirectory().createDirectory();
            if (! package.root.getChildFile(relative).copyFileTo(to))
            {
                cleanStaging();
                return juce::Result::fail(text("Die Datei lässt sich nicht kopieren: ") + package.id + "/" + relative);
            }
        }
    }
    std::vector<const Package*> swapped;
    const auto rollBack = [&]
    {
        for (const auto* package : swapped)
        {
            installedFolder(userFolder, package->id).deleteRecursively();
            if (backupOf(*package).isDirectory())
                backupOf(*package).moveFileTo(installedFolder(userFolder, package->id));
        }
        cleanStaging();
    };
    for (const auto& package : set.tutorials)
    {
        const auto target = installedFolder(userFolder, package.id);
        backupOf(package).deleteRecursively();
        if (target.exists() && ! target.moveFileTo(backupOf(package)))
        {
            rollBack();
            return juce::Result::fail(text("Das bisherige Tutorial lässt sich nicht ersetzen: ") + target.getFullPathName());
        }
        swapped.push_back(&package);
        if (! stagingOf(package).moveFileTo(target))
        {
            rollBack();
            return juce::Result::fail(text("Der Ordner lässt sich nicht anlegen: ") + target.getFullPathName());
        }
    }
    for (const auto& package : set.tutorials)
        backupOf(package).deleteRecursively();
    return juce::Result::ok();
}

juce::Result installPackage(const Package& package, const juce::File& userFolder)
{
    PackageSet set;
    set.tutorials.push_back(package);
    return installPackages(set, userFolder);
}

bool isRemovable(const juce::File& tutorialFile, const juce::File& userFolder)
{
    return tutorialFile.getParentDirectory() == userFolder || tutorialFile.getParentDirectory().getParentDirectory() == userFolder;
}

juce::Result removeInstalled(const juce::File& tutorialFile, const juce::File& userFolder)
{
    const auto folder = tutorialFile.getParentDirectory();
    if (folder.getParentDirectory() == userFolder)
        return folder.deleteRecursively() ? juce::Result::ok() : juce::Result::fail(text("Der Ordner lässt sich nicht löschen: ") + folder.getFullPathName());
    if (folder == userFolder)
    {
        auto ok = tutorialFile.deleteFile();
        for (const auto& [language, file] : translations(tutorialFile))
            ok = file.deleteFile() && ok;
        return ok ? juce::Result::ok() : juce::Result::fail(text("Die Datei lässt sich nicht löschen: ") + tutorialFile.getFullPathName());
    }
    return juce::Result::fail(text("Nur importierte Tutorials lassen sich entfernen."));
}

juce::var packageReport(const juce::File& source, const Package& package)
{
    auto* result = new juce::DynamicObject();
    result->setProperty("file", source.getFullPathName());
    result->setProperty("id", package.id);
    result->setProperty("author", package.authorName);
    result->setProperty("description", package.description);
    result->setProperty("minutes", package.minutes);
    result->setProperty("difficulty", package.difficulty);
    result->setProperty("valid", package.ok());
    juce::Array<juce::var> files;
    for (const auto& file : package.files)
        files.add(file);
    result->setProperty("files", files);
    juce::Array<juce::var> diagnostics;
    for (const auto& diagnostic : package.diagnostics)
        diagnostics.add(diagnostic.toVar());
    result->setProperty("diagnostics", diagnostics);
    return juce::var(result);
}

juce::var packageSetReport(const juce::File& source, const PackageSet& set)
{
    juce::Array<juce::var> diagnostics;
    for (const auto& diagnostic : set.diagnostics)
        diagnostics.add(diagnostic.toVar());
    if (set.tutorials.size() == 1 && set.title.isEmpty())
    {
        auto report = packageReport(source, set.tutorials.front());
        if (! set.diagnostics.empty())
        {
            auto all = report.getProperty("diagnostics", {});
            if (auto* list = all.getArray())
                list->addArray(diagnostics);
            report.getDynamicObject()->setProperty("diagnostics", all);
            report.getDynamicObject()->setProperty("valid", set.ok());
        }
        return report;
    }
    auto* result = new juce::DynamicObject();
    result->setProperty("file", source.getFullPathName());
    result->setProperty("title", set.title);
    result->setProperty("description", set.description);
    result->setProperty("valid", set.ok());
    result->setProperty("diagnostics", diagnostics);
    juce::Array<juce::var> tutorials;
    for (const auto& package : set.tutorials)
        tutorials.add(packageReport(package.tutorialFile, package));
    result->setProperty("tutorials", tutorials);
    return juce::var(result);
}
} // namespace tutorial
