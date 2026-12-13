#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Markup.h"

namespace tutorial
{
/** A text with marks (see Markup.h) laid out for painting: bold, italic, list
    entries, links underlined and with their areas for clicking. */
struct RichText
{
    struct Link
    {
        juce::Rectangle<float> area;   // relative to the layout's top left
        juce::String url;
    };
    juce::TextLayout layout;
    std::vector<Link> links;
    float height = 0.0f;

    /** `bold`: the whole text is bold (headings); `lineSpacing` in pixels. */
    static RichText build(const juce::String& marked, const juce::Font& base, juce::Colour colour, juce::Colour linkColour,
                          float width, float lineSpacing = 2.0f);
    /** Draws into `area` (only its top left and width count); links get an underline. */
    void draw(juce::Graphics&, juce::Rectangle<float> area, juce::Colour linkColour) const;
    /** The link at a point relative to the layout's top left. */
    [[nodiscard]] const Link* linkAt(juce::Point<float>) const;
};
} // namespace tutorial
