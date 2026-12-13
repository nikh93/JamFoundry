#pragma once

#include <optional>

#include "TutorialModel.h"

namespace tutorial
{
/** A run's progress as JSON (the "run" object of the progress file and the
    state of a checkpoint), without the version and the finished mark. */
[[nodiscard]] juce::var progressToVar(const Progress&);
[[nodiscard]] Progress progressFromVar(const juce::var&);

/** The jump-back points of one practice: one per reached goal, plus one at the
    start, in the order they were made. A checkpoint is a folder
    "<folder>/<goal id>/" in which the app keeps the project (with the sound and
    the view, as a project holds them) and an entry of "<folder>/index.json"
    with the run's progress at that moment. The app makes them itself; the
    tutorial file knows nothing of them. No components, no project knowledge:
    the app writes and reads the files in the folders given out here. */
class Checkpoints
{
public:
    /** The "goal" of the checkpoint made when the tutorial starts. */
    static constexpr const char* startGoal = "_start";

    struct Entry
    {
        juce::String goal;
        Progress progress;
    };

    /** folder: where the checkpoints live (tutorial-practice/<id>/checkpoints); read from index.json if there. */
    explicit Checkpoints(juce::File folder);

    [[nodiscard]] const std::vector<Entry>& entries() const noexcept { return list; }
    /** Where the app puts the files of the checkpoint for a goal. */
    [[nodiscard]] juce::File folderFor(const juce::String& goal) const { return root.getChildFile(goal); }
    [[nodiscard]] const juce::File& folder() const noexcept { return root; }

    /** Adds the checkpoint made now (its folder is filled by the caller first). A
        checkpoint of the same goal is replaced. */
    void push(const juce::String& goal, const Progress&);
    /** "Back" would restore something: a checkpoint is left, and when the last
        press already restored the newest, an older one. */
    [[nodiscard]] bool canGoBack() const noexcept;
    /** The checkpoint to restore on this press: the newest one at first; while no
        goal was reached since, each further press goes one back (and drops the
        newer one). Nothing if there is none. */
    std::optional<Entry> stepBack();
    /** The checkpoint the next press of "back" restores, without moving. */
    [[nodiscard]] std::optional<Entry> peekBack() const;
    /** Removes all checkpoints and their files. */
    void clear();

    /** The layout of index.json. */
    static constexpr int indexFormat = 1;

private:
    void read();
    void write() const;

    juce::File root;
    std::vector<Entry> list;
    bool restored = false;
};
} // namespace tutorial
