#pragma once

#include <functional>
#include <optional>

#include "TutorialFormat.h"

/** Tutorials from elsewhere: a package is one tutorial file with everything it
    names (pictures, recordings, practice project and sound, translations),
    either as a zip archive ("<author.id>.<id>.tutorial.zip") or as the tutorial file in
    its folder. An archive may hold several tutorials, one folder each, with an optional
    "package.json" (title and description) at the top. Importing checks every tutorial of
    the package completely before anything is copied and installs each into the user's
    tutorial folder as "<author.id>.<id>/", where the TutorialManager finds it.
    Specified in docs/Tutorial-Format.md, section "Pakete und Import". No components. */
namespace tutorial
{
inline constexpr const char* packageSuffix = ".tutorial.zip";

/** Limits of an archive (more is refused as packageInvalid). */
inline constexpr int packageMaxFiles = 2000;
inline constexpr juce::int64 packageMaxBytes = 1024 * 1024 * 1024; // unpacked
/** The optional description of a package with several tutorials, at the top of the archive. */
inline constexpr const char* packageJsonName = "package.json";

/** A tutorial file or a package, by its name. */
[[nodiscard]] bool isTutorialFile(const juce::File&);
[[nodiscard]] bool isTutorialPackage(const juce::File&);

struct Package
{
    /** The folder the tutorial file is in (unpacked into a scratch folder for an archive). */
    juce::File root;
    juce::File tutorialFile;
    /** id: the full id "<author.id>.<id>". */
    juce::String id, title;
    juce::String authorName, description, difficulty;
    int minutes = 0;
    int version = 0;
    /** Written for a newer catalog than this app's. */
    bool catalogTooNew = false;
    /** Everything that belongs to the tutorial, relative to root with "/":
        the tutorial file, its translations, every file it names (and the
        folder "Audio" beside a practice project). */
    juce::StringArray files;
    /** Of the package (path "" or the archive entry) and of the tutorial file;
        a translation's are marked with its file name in front of the path. */
    std::vector<Diagnostic> diagnostics;

    [[nodiscard]] int errors() const noexcept;
    [[nodiscard]] bool ok() const noexcept { return id.isNotEmpty() && errors() == 0; }
};

/** Checks one tutorial file with its translations and everything it names (in an
    archive also what it leaves unnamed). */
[[nodiscard]] Package checkTutorial(const juce::File& tutorialFile, bool inArchive);

/** Everything that is handed over together: the tutorials of one archive, folder or
    list of files, checked as a whole. */
struct PackageSet
{
    /** From "package.json"; empty without one. */
    juce::String title, description;
    std::vector<Package> tutorials;
    /** Of the set itself (package.json, layout, duplicate ids); the tutorials carry their own. */
    std::vector<Diagnostic> diagnostics;
    /** The archive holds one folder per tutorial. */
    bool bundle = false;

    [[nodiscard]] int errors() const noexcept;
    [[nodiscard]] bool ok() const noexcept { return ! tutorials.empty() && errors() == 0; }
    [[nodiscard]] bool catalogTooNew() const noexcept;
};

/** Reads and checks a tutorial file, a package (archive) or a folder of tutorial files. An
    archive is unpacked into a new folder inside `scratch` (the caller removes `scratch` when
    done). Each tutorial is checked in its own language and with every translation beside it. */
[[nodiscard]] PackageSet readPackages(const juce::File& source, const juce::File& scratch);
/** The same for several sources at once (tutorial files, archives, folders), as --tutorial-pack takes them. */
[[nodiscard]] PackageSet readPackages(const juce::Array<juce::File>& sources, const juce::File& scratch);

/** The one tutorial of a file or archive; a set of several is a packageInvalid. Kept for callers of single packages. */
[[nodiscard]] Package readPackage(const juce::File& source, const juce::File& scratch);

/** Writes a checked set as a zip archive: one tutorial file at the top, or one folder per
    tutorial (named by its full id) plus "package.json" if the set has a title. Everything
    else at its relative path. Fails on a set with errors. */
juce::Result writePackages(const PackageSet&, const juce::File& archive);
/** Writes a checked package as a zip archive: the tutorial file at the top,
    everything else at its relative path. Fails on a package with errors. */
juce::Result writePackage(const Package&, const juce::File& archive);

/** What importing a set does to each tutorial. */
struct ImportPlanEntry
{
    juce::String id, title;
    int version = 0;
    /** An imported tutorial with this id is replaced; its version. */
    bool replaces = false;
    int replacedVersion = 0;
};
/** installed: the version of the imported tutorial with that id, nothing if there is none. */
[[nodiscard]] std::vector<ImportPlanEntry> importPlan(const PackageSet&, const std::function<std::optional<int>(const juce::String& id)>& installed);

/** The folder an imported tutorial lives in: <userFolder>/<author.id>.<id>. */
[[nodiscard]] juce::File installedFolder(const juce::File& userFolder, const juce::String& id);

/** Copies a checked set into <userFolder>/<author.id>.<id>/ for each tutorial, replacing what was
    there as a whole. All or nothing: everything is copied beside the targets first; a failure
    leaves the old tutorials. Fails on a set with errors. */
juce::Result installPackages(const PackageSet&, const juce::File& userFolder);
/** The same for one package. */
juce::Result installPackage(const Package&, const juce::File& userFolder);

/** Whether a tutorial file was imported or put into the user folder (and may be removed). */
[[nodiscard]] bool isRemovable(const juce::File& tutorialFile, const juce::File& userFolder);
/** Removes an imported tutorial: its folder <userFolder>/<author.id>.<id>/, or a file put
    straight into the user folder together with its translations. */
juce::Result removeInstalled(const juce::File& tutorialFile, const juce::File& userFolder);

/** Puts a tutorial's extras (the files the user imports himself) into `folder`, each under its
    file name; a file already there with the same content is left alone. Returns the files in
    the folder in the order of Tutorial::extras, or the reason it failed. */
juce::Result provideExtras(const Tutorial&, const juce::File& folder, juce::Array<juce::File>* provided = nullptr);

/** A package's diagnostics as JSON, as checkReport does for a file:
    { "file", "id", "valid", "files": [...], "diagnostics": [...] }. */
[[nodiscard]] juce::var packageReport(const juce::File& source, const Package&);
/** A set's report: the object of packageReport for one tutorial without a title of its own; else
    { "file", "title", "description", "valid", "diagnostics" (of the set), "tutorials": [packageReport ...] }. */
[[nodiscard]] juce::var packageSetReport(const juce::File& source, const PackageSet&);
} // namespace tutorial
