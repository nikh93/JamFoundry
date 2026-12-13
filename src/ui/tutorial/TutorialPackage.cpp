#include "TutorialPackage.h"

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

    /** The tutorial file of an unpacked archive: the only "*.tutorial.json" at the top, or at the top of its only folder. */
    juce::File findTutorialFile(const juce::File& unpacked, Package& package)
    {
        auto top = unpacked;
        auto files = top.findChildFiles(juce::File::findFiles, false);
        auto folders = top.findChildFiles(juce::File::findDirectories, false);
        if (files.isEmpty() && folders.size() == 1)
        {
            top = folders.getFirst();
            files = top.findChildFiles(juce::File::findFiles, false);
        }
        juce::Array<juce::File> found;
        for (const auto& file : files)
            if (file.getFileName().endsWith(fileSuffix))
                found.add(file);
        if (found.size() != 1)
        {
            packageError(package, found.isEmpty() ? text("Keine Tutorial-Datei (*.tutorial.json) oben im Archiv.")
                                                  : text("Mehr als eine Tutorial-Datei oben im Archiv: ein Paket enthält genau ein Tutorial."));
            return {};
        }
        return found.getFirst();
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
        return result;
    }
} // namespace

bool isTutorialFile(const juce::File& file) { return file.getFileName().endsWithIgnoreCase(fileSuffix); }
bool isTutorialPackage(const juce::File& file) { return file.getFileName().endsWithIgnoreCase(packageSuffix); }

int Package::errors() const noexcept
{
    return static_cast<int>(std::count_if(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); }));
}

Package readPackage(const juce::File& source, const juce::File& scratch)
{
    Package package;
    if (! source.existsAsFile())
    {
        problem(package, Diagnostic::Severity::error, "", "fileNotFound", text("Datei nicht gefunden: ") + source.getFullPathName());
        return package;
    }
    if (isTutorialPackage(source))
    {
        const auto into = scratch.getNonexistentChildFile("package", "", false);
        into.createDirectory();
        if (! unpack(source, into, package))
            return package;
        package.tutorialFile = findTutorialFile(into, package);
        if (package.tutorialFile == juce::File())
            return package;
    }
    else if (isTutorialFile(source))
        package.tutorialFile = source;
    else
    {
        packageError(package, text("Weder eine Tutorial-Datei (*.tutorial.json) noch ein Paket (*.tutorial.zip): ") + source.getFileName());
        return package;
    }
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
    if (isTutorialPackage(source))
        for (const auto& file : package.root.findChildFiles(juce::File::findFiles, true))
            if (const auto relative = relativeTo(file, package.root); ! package.files.contains(relative))
                problem(package, Diagnostic::Severity::warning, relative, "unusedFile",
                        text("Das Tutorial nennt diese Datei nicht; sie wird nicht übernommen."));
    return package;
}

juce::Result writePackage(const Package& package, const juce::File& archive)
{
    if (! package.ok())
        return juce::Result::fail(text("Das Tutorial hat Fehler; erst --tutorial-check."));
    juce::ZipFile::Builder builder;
    for (const auto& relative : package.files)
        builder.addFile(package.root.getChildFile(relative), 9, relative);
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

juce::File installedFolder(const juce::File& userFolder, const juce::String& id)
{
    return userFolder.getChildFile(id);
}

juce::Result installPackage(const Package& package, const juce::File& userFolder)
{
    if (! package.ok())
        return juce::Result::fail(text("Das Tutorial hat Fehler und wird nicht importiert."));
    // Copied beside the target first (hidden, so no scan sees it half done), then swapped in.
    const auto target = installedFolder(userFolder, package.id);
    const auto staging = userFolder.getChildFile(".importing-" + package.id);
    staging.deleteRecursively();
    if (! staging.createDirectory())
        return juce::Result::fail(text("Der Ordner lässt sich nicht anlegen: ") + staging.getFullPathName());
    for (const auto& relative : package.files)
    {
        const auto to = staging.getChildFile(relative);
        to.getParentDirectory().createDirectory();
        if (! package.root.getChildFile(relative).copyFileTo(to))
        {
            staging.deleteRecursively();
            return juce::Result::fail(text("Die Datei lässt sich nicht kopieren: ") + relative);
        }
    }
    if (target.exists() && ! target.deleteRecursively())
    {
        staging.deleteRecursively();
        return juce::Result::fail(text("Das bisherige Tutorial lässt sich nicht ersetzen: ") + target.getFullPathName());
    }
    if (! staging.moveFileTo(target))
    {
        staging.deleteRecursively();
        return juce::Result::fail(text("Der Ordner lässt sich nicht anlegen: ") + target.getFullPathName());
    }
    return juce::Result::ok();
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
} // namespace tutorial
