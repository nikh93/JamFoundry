#pragma once

#include "TutorialFormat.h"

/** Tutorials from elsewhere: a package is one tutorial file with everything it
    names (pictures, recordings, practice project and sound, translations),
    either as a zip archive ("<author.id>.<id>.tutorial.zip") or as the tutorial file in
    its folder. Importing checks the package completely and installs it into
    the user's tutorial folder as "<author.id>.<id>/", where the TutorialManager finds it.
    Specified in docs/Tutorial-Format.md, section "Pakete und Import". No components. */
namespace tutorial
{
inline constexpr const char* packageSuffix = ".tutorial.zip";

/** Limits of an archive (more is refused as packageInvalid). */
inline constexpr int packageMaxFiles = 2000;
inline constexpr juce::int64 packageMaxBytes = 1024 * 1024 * 1024; // unpacked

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

/** Reads and checks a tutorial file or package. An archive is unpacked into a
    new folder inside `scratch` (the caller removes `scratch` when done). The
    tutorial is checked in its own language and with every translation beside it. */
[[nodiscard]] Package readPackage(const juce::File& source, const juce::File& scratch);

/** Writes a checked package as a zip archive: the tutorial file at the top,
    everything else at its relative path. Fails on a package with errors. */
juce::Result writePackage(const Package&, const juce::File& archive);

/** The folder an imported tutorial lives in: <userFolder>/<author.id>.<id>. */
[[nodiscard]] juce::File installedFolder(const juce::File& userFolder, const juce::String& id);

/** Copies a checked package into <userFolder>/<author.id>.<id>/, replacing what was there
    as a whole (a failed copy leaves the old one). Fails on a package with errors. */
juce::Result installPackage(const Package&, const juce::File& userFolder);

/** Whether a tutorial file was imported or put into the user folder (and may be removed). */
[[nodiscard]] bool isRemovable(const juce::File& tutorialFile, const juce::File& userFolder);
/** Removes an imported tutorial: its folder <userFolder>/<author.id>.<id>/, or a file put
    straight into the user folder together with its translations. */
juce::Result removeInstalled(const juce::File& tutorialFile, const juce::File& userFolder);

/** A package's diagnostics as JSON, as checkReport does for a file:
    { "file", "id", "valid", "files": [...], "diagnostics": [...] }. */
[[nodiscard]] juce::var packageReport(const juce::File& source, const Package&);
} // namespace tutorial
