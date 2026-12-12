#pragma once

#include "TutorialFormat.h"

namespace tutorial
{
/** The tutorials the app knows: every "*.tutorial.json" in its folders (the
    shipped resources/tutorials first, then the user's folder, whose files
    replace shipped ones with the same id), plus files opened by hand for this
    session. A broken file never replaces a valid one; it is listed as broken.
    Keeps the progress of each tutorial in a JSON file. No components. */
class TutorialManager
{
public:
    enum class Status { fresh, begun, finished };

    struct Entry
    {
        juce::String id;           // empty if the file is broken before its id
        juce::String title, chapter;
        int order = 0;
        int version = 0;
        juce::File file;
        bool openedByHand = false;
        std::vector<Diagnostic> diagnostics;
        [[nodiscard]] bool valid() const noexcept;
    };

    explicit TutorialManager(juce::File progressFile);

    /** The folders to scan, in order (later ones replace earlier ids). */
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

    // Progress -----------------------------------------------------------------
    [[nodiscard]] Status status(const juce::String& id) const;
    /** What was kept of the tutorial; empty if it never ran. */
    [[nodiscard]] Progress savedProgress(const juce::String& id) const;
    void saveProgress(const juce::String& id, int version, const Progress&);
    void resetProgress(const juce::String& id);

private:
    Entry entryFor(const juce::File&, bool byHand) const;
    void sort();
    void readProgress();
    void writeProgress() const;

    juce::File progress;
    juce::Array<juce::File> folders;
    std::vector<Entry> list;
    std::vector<juce::File> handFiles;
    juce::var progressData;
};
} // namespace tutorial
