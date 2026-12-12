#pragma once

#include "Catalog.h"

/** Tutorial files: JSON, format 1, specified in docs/Tutorial-Format.md. The
    loader checks a file completely against the specification and the catalog
    and turns it into a Tutorial; every problem is reported with its place in
    the file (a JSON pointer such as "/goals/1/steps/0/anchor/id"). */
namespace tutorial
{
inline constexpr int formatVersion = 1;
inline constexpr const char* fileSuffix = ".tutorial.json";

struct Diagnostic
{
    enum class Severity { error, warning };
    Severity severity = Severity::error;
    juce::String path;     // JSON pointer; "" = the whole file
    juce::String code;     // e.g. "unknownAnchor" (docs/Tutorial-Format.md, Fehlercodes)
    juce::String message;  // German, for people

    [[nodiscard]] bool isError() const noexcept { return severity == Severity::error; }
    [[nodiscard]] juce::var toVar() const;
};

struct Loaded
{
    std::optional<Tutorial> tutorial;      // only without errors
    std::vector<Diagnostic> diagnostics;
    [[nodiscard]] bool ok() const noexcept { return tutorial.has_value(); }
    [[nodiscard]] int errors() const noexcept;
};

/** Checks the text and builds the tutorial (anew each time: conditions keep
    their start values per run). */
[[nodiscard]] Loaded parseTutorial(const juce::String& json, const Catalog& = Catalog::instance());
[[nodiscard]] Loaded loadTutorial(const juce::File&, const Catalog& = Catalog::instance());

/** The JSON Schema (draft 2020-12) of format 1 with every catalog entry. */
[[nodiscard]] juce::String tutorialSchema(const Catalog& = Catalog::instance());
/** The catalog as Markdown: anchors, queries, actions, events. */
[[nodiscard]] juce::String tutorialReference(const Catalog& = Catalog::instance());

/** One file's diagnostics as JSON: { "file", "valid", "diagnostics": [ … ] }. */
[[nodiscard]] juce::var checkReport(const juce::File&, const Loaded&);
} // namespace tutorial
