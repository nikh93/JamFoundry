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

inline constexpr const char* textsSuffix = ".texts.json";

/** What the loader checks beyond the file itself. */
struct LoadOptions
{
    /** Media and practice files are relative to it; without one they are not checked. */
    juce::File folder;
    /** The handbook's headings; empty: "manual" sections are not checked. */
    juce::StringArray manualSections;
    /** The handbook's fixed section ids -> heading ("manual" may name either). */
    juce::StringPairArray manualIds;
};

/** Checks the text and builds the tutorial (anew each time: conditions keep
    their start values per run). */
[[nodiscard]] Loaded parseTutorial(const juce::String& json, const Catalog& = Catalog::instance(), const LoadOptions& = {});
/** Loads a file; with a language other than the file's, its texts come from
    the translation next to it ("<name>.<language>.texts.json"), which must
    cover every text of the file and nothing else. */
[[nodiscard]] Loaded loadTutorial(const juce::File&, const Catalog& = Catalog::instance(), const juce::String& language = {});

/** Loads a file for the app's language: the translation into it if the file has
    one, else the file as written (its own language). */
[[nodiscard]] Loaded loadTutorialForApp(const juce::File&, const Catalog& = Catalog::instance(), const juce::String& appLanguage = {});

/** The JSON pointers of every text for people in a tutorial file ("/title", "/goals/0/tips/1" …). */
[[nodiscard]] juce::StringArray textPointers(const juce::var& root);
/** The translation file of a tutorial file for a language. */
[[nodiscard]] juce::File translationFile(const juce::File& tutorialFile, const juce::String& language);

/** The handbook (docs/Arrangement.md or Handbuch.md next to the app) whose
    headings "manual" sections name; set once at start-up. */
void setHandbook(const juce::File&);
[[nodiscard]] juce::File handbook();
/** The headings (##, ###) of the handbook, without the hashes. */
[[nodiscard]] juce::StringArray handbookSections();
/** The fixed section ids of the handbook -> heading. A heading carries its id as a
    comment at the end of its line ("## Loop <!-- id: loop -->"): invisible when rendered,
    stable when the heading is reworded. Ids are only ever added. */
[[nodiscard]] juce::StringPairArray handbookIds();
/** The heading a "manual" section names (an id or a heading); empty if the handbook has none. */
[[nodiscard]] juce::String handbookHeading(const juce::String& idOrHeading);
/** The text of one handbook section (named by id or heading): from its heading up to the next
    heading of the same or a higher level (subsections included), without the id comments;
    empty if unknown. */
[[nodiscard]] juce::String handbookSection(const juce::String& idOrHeading);

/** The JSON Schema (draft 2020-12) of format 1 with every catalog entry. */
[[nodiscard]] juce::String tutorialSchema(const Catalog& = Catalog::instance());
/** The catalog as Markdown: anchors, queries, actions, events. */
[[nodiscard]] juce::String tutorialReference(const Catalog& = Catalog::instance());

/** One file's diagnostics as JSON: { "file", "valid", "diagnostics": [ … ] }. */
[[nodiscard]] juce::var checkReport(const juce::File&, const Loaded&);
} // namespace tutorial
