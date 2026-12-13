#pragma once

#include <functional>
#include <optional>

#include "TutorialFormat.h"

namespace tutorial
{
/** The tutorials the app knows: every "*.tutorial.json" in its folders and
    one folder down, where an imported tutorial lives ("<author.id>.<id>/<file>").
    The shipped resources/tutorials come first, then the user's folder. A tutorial
    is known by its full id "<author.id>.<id>": a second file with the same id in
    the folders is listed as broken (duplicateTutorial), and the author "jamfoundry"
    outside the first folder is refused (reservedAuthor), so nothing imported
    replaces a shipped tutorial. Only a file opened by hand for this session
    replaces an entry with the same id. A broken file never replaces a valid
    one; it is listed as broken. Keeps the progress of each tutorial in a JSON file. No components. */
class TutorialManager
{
public:
    enum class Status { fresh, begun, finished };

    /** The tutorial files of a folder as the manager reads them: its own, then those one
        folder down (an imported tutorial lives in "<id>/"); hidden folders are left out.
        --tutorial-check on a folder checks the same files. */
    [[nodiscard]] static juce::Array<juce::File> filesIn(const juce::File& folder);

    struct Entry
    {
        juce::String id;           // the full id; empty if the file is broken before its id
        juce::String title, chapter;
        juce::String authorId, authorName, description, difficulty;
        int minutes = 0;
        int order = 0;
        int version = 0;
        int keepsProgressFrom = 1;
        juce::StringArray after;
        bool offerAfterSetup = false;
        /** Written for a newer catalog: this app cannot run it (an update can). */
        bool catalogTooNew = false;
        juce::File file;
        juce::Time modified;
        bool openedByHand = false;
        std::vector<Diagnostic> diagnostics;
        [[nodiscard]] bool valid() const noexcept;
    };

    /** warn: where problems with the progress file are reported (the log). */
    explicit TutorialManager(juce::File progressFile, std::function<void(const juce::String&)> warn = {});

    /** The folders to scan, in order; the first holds the shipped tutorials. */
    void setFolders(juce::Array<juce::File>);
    /** Reads the folders anew (files opened by hand stay). */
    void rescan();
    /** Valid entries sorted by order and title, then broken ones. */
    [[nodiscard]] const std::vector<Entry>& entries() const noexcept { return list; }
    [[nodiscard]] const Entry* find(const juce::String& id) const;
    /** Adds a file for this session (it replaces an entry with the same id). */
    const Entry& addFile(const juce::File&);

    /** The tutorial built anew from its file; nothing if the file is broken now. */
    [[nodiscard]] Loaded load(const juce::String& id) const;

    /** The language tutorials are loaded in ("de" is the files' own). A
        tutorial without a translation into it is loaded in its own language. */
    void setLanguage(const juce::String&);
    [[nodiscard]] const juce::String& language() const noexcept { return lang; }

    /** Looks for changed files among those opened by hand for this session (hot
        reload while writing a tutorial; the folders are not watched, the menu
        rescans them); rescans if there are any and returns the ids whose file changed. */
    juce::StringArray poll();
    /** Whether any file was opened by hand, so polling has something to watch. */
    [[nodiscard]] bool watchesFiles() const noexcept { return ! handFiles.empty(); }

    // Order between tutorials -----------------------------------------------------
    /** The tutorial to recommend once `id` is done: one that names it in
        "after", is not finished and whose other prerequisites are; empty if none. */
    [[nodiscard]] juce::String recommendedAfter(const juce::String& id) const;
    /** The ids of the tutorials `id` names in "after" that exist and are not finished. */
    [[nodiscard]] juce::StringArray missingBefore(const juce::String& id) const;
    /** The tutorial offered after the first-run assistant: offered, valid,
        never started; the lowest order wins. Empty if none. */
    [[nodiscard]] juce::String offerAfterSetup() const;

    // Progress -----------------------------------------------------------------
    /** The format of the progress file; a newer one is set aside, not read. */
    static constexpr int progressFormat = 1;

    /** A tutorial finished once: kept apart from the run in progress, so it
        stays when a new run begins or a reached goal is lost again. */
    struct Completion
    {
        int version = 0;
        juce::Time when;
        /** The required goals that were skipped when it was finished (ids). */
        juce::StringArray skipped;
        /** Finished, but not every goal was reached. */
        [[nodiscard]] bool withSkipped() const noexcept { return ! skipped.isEmpty(); }
    };

    /** Finished once (and not by a version older than keepsProgressFrom), else
        begun (a run is kept), else fresh. */
    [[nodiscard]] Status status(const juce::String& id) const;
    /** When the tutorial was finished first; nothing if it never was. */
    [[nodiscard]] std::optional<Completion> completion(const juce::String& id) const;
    /** The run in progress; empty if there is none, it was kept by a version
        older than the tutorial's keepsProgressFrom, or the tutorial finished. */
    [[nodiscard]] Progress savedProgress(const juce::String& id) const;
    /** Keeps the run; a finished one (`finished`) becomes the completion and ends the run. */
    void saveProgress(const juce::String& id, int version, const Progress&);
    /** Drops the run in progress; the completion stays. */
    void resetRun(const juce::String& id);
    /** Drops everything kept of the tutorial, the completion too. */
    void resetProgress(const juce::String& id);
    /** The tutorial to offer going on with at the next start: the one that ran when the
        app closed or was left with "Später" in its practice; empty if none or it is no
        longer begun. Deliberately closing a tutorial, finishing or resetting it takes it back. */
    [[nodiscard]] juce::String resumeOffer() const;
    void setResumeOffer(const juce::String& id);
    /** Takes the offer back if it is for `id`. */
    void clearResumeOffer(const juce::String& id);
    /** Where an unreadable progress file was put aside. */
    [[nodiscard]] juce::File brokenProgressFile() const { return progress.getSiblingFile("tutorial-progress.broken.json"); }

private:
    Entry entryFor(const juce::File&, bool byHand) const;
    void sort();
    void readProgress();
    /** Progress written before authors existed is keyed by "<id>": rewritten to "jamfoundry.<id>". */
    void migrateLegacyProgressKeys();
    void writeProgress() const;
    /** Takes the offer back if it is for `id` (the caller writes). */
    void dropResumeOffer(const juce::String& id);
    void putAsideBroken(const juce::String& why);
    [[nodiscard]] juce::var tutorialData(const juce::String& id) const;
    [[nodiscard]] juce::DynamicObject& tutorialsObject() const;
    void crossCheck();
    [[nodiscard]] bool reachesItself(const Entry&) const;
    [[nodiscard]] std::map<juce::String, juce::Time> fileTimes() const;

    juce::File progress;
    juce::Array<juce::File> folders;
    std::vector<Entry> list;
    std::vector<juce::File> handFiles;
    juce::var progressData;
    std::function<void(const juce::String&)> warning;
    juce::String lang = "de";
    std::map<juce::String, juce::Time> times;
};
} // namespace tutorial
