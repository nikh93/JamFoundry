#pragma once

#include <juce_core/juce_core.h>

#include <vector>

/** The handbook (Markdown) for agents: its sections with their place in the outline, and a
    search over them. Used by the MCP tool help; pure text, no app or window. */
namespace automation::help
{
struct Section
{
    juce::String heading;     // without hashes and id comment
    juce::String id;          // from "<!-- id: ... -->" at the end of the heading; may be empty
    int level = 1;            // 1 = "#"
    juce::StringArray path;   // headings of the enclosing sections, outermost first
    juce::String body;        // own text up to the next heading of any level, id comments removed
};

/** The sections in document order (headings inside ``` fences do not count). Text before the
    first heading is dropped. */
[[nodiscard]] std::vector<Section> parse(const juce::String& markdown);

struct Hit
{
    int section = 0;          // index into the parsed sections
    double score = 0.0;
    juce::String snippet;     // the line that matched best, shortened around the match
};

/** Sections that contain every word of the query (case ignored; a word also matches its stem,
    "Einfrieren" finds "einfriert"), best first: words in the heading count more than in the text.
    If no section has every word, sections with some of them; allWords tells which it was. */
[[nodiscard]] std::vector<Hit> search(const std::vector<Section>&, const juce::String& query, int limit, bool* allWords = nullptr);

/** The section named by id or heading (exact first, then case ignored, then the heading
    contains it); -1 if none. */
[[nodiscard]] int find(const std::vector<Section>&, const juce::String& idOrHeading);

/** Its text with every subsection (deeper levels) up to the next heading of its own level or
    higher, headings as in the file (without id comments). */
[[nodiscard]] juce::String fullText(const std::vector<Section>&, int index);
} // namespace automation::help
