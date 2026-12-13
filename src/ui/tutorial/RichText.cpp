#include "RichText.h"

namespace tutorial
{
namespace
{
const juce::String bulletMark = juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2  "));
}

RichText RichText::build(const juce::String& marked, const juce::Font& base, juce::Colour colour, juce::Colour linkColour,
                         float width, float lineSpacing)
{
    const auto parsed = markup::parse(marked);
    struct Range { int start, end; juce::String url; };
    std::vector<Range> linkRanges;
    juce::AttributedString attributed;
    attributed.setLineSpacing(lineSpacing);
    int length = 0;
    const auto append = [&](const juce::String& piece, const juce::Font& font, juce::Colour pieceColour)
    {
        attributed.append(piece, font, pieceColour);
        length += piece.length();
    };
    if (! parsed.ok())
        append(marked, base, colour); // not valid: shown as it is
    for (size_t index = 0; index < parsed.blocks.size(); ++index)
    {
        const auto& block = parsed.blocks[index];
        if (index > 0)
            append(block.bullet && parsed.blocks[index - 1].bullet ? "\n" : "\n\n", base, colour);
        if (block.bullet)
            append(bulletMark, base, colour);
        for (const auto& span : block.spans)
        {
            auto font = span.bold ? base.boldened() : base;
            if (span.italic)
                font = font.italicised();
            const auto start = length;
            append(span.text, font, span.url.isNotEmpty() ? linkColour : colour);
            if (span.url.isNotEmpty())
                linkRanges.push_back({ start, length, span.url });
        }
    }

    RichText result;
    result.layout.createLayout(attributed, width);
    result.height = result.layout.getHeight();
    // The area of each link: the glyphs of its characters, line by line.
    for (const auto& link : linkRanges)
        for (const auto& line : result.layout)
        {
            const auto top = line.lineOrigin.y - line.ascent, lineHeight = line.ascent + line.descent;
            for (const auto* run : line.runs)
            {
                const auto from = juce::jmax(link.start, run->stringRange.getStart()), to = juce::jmin(link.end, run->stringRange.getEnd());
                if (from >= to || run->glyphs.isEmpty())
                    continue;
                const auto count = run->glyphs.size();
                const auto characters = run->stringRange.getLength();
                // One glyph per character in almost every case; otherwise the share of the run's width.
                const auto first = characters == count ? from - run->stringRange.getStart() : (from - run->stringRange.getStart()) * count / characters;
                const auto last = characters == count ? to - run->stringRange.getStart() : juce::jmax(first + 1, (to - run->stringRange.getStart()) * count / characters);
                const auto& startGlyph = run->glyphs.getReference(juce::jlimit(0, count - 1, first));
                const auto& endGlyph = run->glyphs.getReference(juce::jlimit(0, count - 1, last - 1));
                const auto left = startGlyph.anchor.x, right = endGlyph.anchor.x + endGlyph.width;
                if (right > left)
                    result.links.push_back({ { left, top, right - left, lineHeight }, link.url });
            }
        }
    return result;
}

void RichText::draw(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour linkColour) const
{
    layout.draw(g, area);
    g.setColour(linkColour);
    for (const auto& link : links)
    {
        const auto shown = link.area.translated(area.getX(), area.getY());
        g.fillRect(shown.getX(), shown.getBottom() - 1.0f, shown.getWidth(), 1.0f);
    }
}

const RichText::Link* RichText::linkAt(juce::Point<float> point) const
{
    for (const auto& link : links)
        if (link.area.contains(point))
            return &link;
    return nullptr;
}
} // namespace tutorial
