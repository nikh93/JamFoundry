#pragma once

#include <vector>

#include <juce_core/juce_core.h>

/** The few marks a tutorial text may use (docs/Tutorial-Format.md, "Auszeichnung"):
    `**bold**`, `*italic*`, `[text](https://address)`, a blank line between
    paragraphs and lines starting with "- " as a list. A backslash takes the
    next `*`, `[` or `\` literally. Everything else is plain text; a mark that is
    not closed is an error. */
namespace tutorial::markup
{
struct Span
{
    juce::String text;
    bool bold = false;
    bool italic = false;
    juce::String url;   // not empty: a link (https only)
};

struct Block
{
    bool bullet = false;
    std::vector<Span> spans;
};

struct Parsed
{
    std::vector<Block> blocks;
    juce::String error;   // German, empty if the text is valid
    [[nodiscard]] bool ok() const noexcept { return error.isEmpty(); }
};

[[nodiscard]] Parsed parse(const juce::String& source);
/** The text without its marks: paragraphs apart by a blank line, list entries with a bullet. */
[[nodiscard]] juce::String plain(const juce::String& source);
/** The addresses of the links, in order. */
[[nodiscard]] juce::StringArray links(const juce::String& source);
} // namespace tutorial::markup
