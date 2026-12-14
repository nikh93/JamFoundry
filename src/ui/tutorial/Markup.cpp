#include "Markup.h"

#include "TutorialModel.h"
#include "../shortcuts/KeyNames.h"

namespace tutorial::markup
{
namespace
{
bool validUrl(const juce::String& url)
{
    if (! url.startsWith("https://") || url.length() <= 8)
        return false;
    for (auto character : url)
        if (character <= ' ' || character == '(' || character == ')' || character == '<' || character == '>' || character == '"')
            return false;
    return true;
}

/** One paragraph or list entry: its marks must close within it. */
class InlineReader
{
public:
    explicit InlineReader(const juce::String& source) : s(source) {}

    bool read(Block& block, juce::String& error)
    {
        juce::String run;
        const auto flush = [&]
        {
            if (run.isEmpty())
                return;
            block.spans.push_back({ run, bold, italic, {} });
            run = {};
        };
        const auto n = s.length();
        for (int i = 0; i < n; ++i)
        {
            const auto c = s[i];
            if (c == '\\' && i + 1 < n && (s[i + 1] == '*' || s[i + 1] == '[' || s[i + 1] == '\\'))
            {
                run += s[++i];
            }
            else if (c == '*')
            {
                flush();
                if (i + 1 < n && s[i + 1] == '*')
                {
                    bold = ! bold;
                    ++i;
                }
                else
                    italic = ! italic;
            }
            else if (c == '[')
            {
                const auto close = s.indexOfChar(i, ']');
                if (close < 0 || close + 1 >= n || s[close + 1] != '(')
                {
                    error = text("„[“ ohne „](https://…)“: ein Link braucht Text und Adresse. Soll „[“ Text sein, schreibe „\\[“.");
                    return false;
                }
                const auto label = s.substring(i + 1, close);
                const auto end = s.indexOfChar(close + 2, ')');
                if (end < 0)
                {
                    error = text("Der Link „[") + label + text("]“ hat keine schließende Klammer „)“.");
                    return false;
                }
                const auto url = s.substring(close + 2, end);
                if (label.isEmpty() || label.containsAnyOf("[]*\n"))
                {
                    error = text("Der Linktext „") + label + text("“ muss einfacher Text sein (nicht leer, ohne „*“, „[“, „]“).");
                    return false;
                }
                if (! validUrl(url))
                {
                    error = text("Die Linkadresse „") + url + text("“ muss mit „https://“ beginnen und darf keine Leerzeichen oder Klammern enthalten.");
                    return false;
                }
                flush();
                block.spans.push_back({ label, bold, italic, url });
                i = end;
            }
            else
                run += c;
        }
        flush();
        if (bold)
            error = text("„**“ (fett) wird nicht geschlossen. Soll „*“ Text sein, schreibe „\\*“.");
        else if (italic)
            error = text("„*“ (kursiv) wird nicht geschlossen. Soll „*“ Text sein, schreibe „\\*“.");
        return error.isEmpty();
    }

private:
    const juce::String& s;
    bool bold = false, italic = false;
};
} // namespace

Parsed parse(const juce::String& source)
{
    Parsed result;
    const auto lines = juce::StringArray::fromLines(source);
    juce::String paragraph;
    const auto add = [&](const juce::String& body, bool bullet)
    {
        Block block;
        block.bullet = bullet;
        InlineReader reader(body);
        if (result.error.isEmpty() && ! reader.read(block, result.error))
            return;
        result.blocks.push_back(std::move(block));
    };
    const auto endParagraph = [&]
    {
        if (paragraph.isNotEmpty())
            add(paragraph, false);
        paragraph = {};
    };
    for (const auto& raw : lines)
    {
        if (raw.trim().isEmpty())
            endParagraph();
        else if (raw.startsWith("- "))
        {
            endParagraph();
            add(raw.substring(2).trim(), true);
        }
        else
            paragraph += (paragraph.isEmpty() ? juce::String() : juce::String("\n")) + raw.trim();
    }
    endParagraph();
    if (! result.ok())
        result.blocks.clear();
    // Key names are written for a PC ("Strg+Z"); on a Mac the reader sees "⌘Z".
    for (auto& block : result.blocks)
        for (auto& span : block.spans)
            span.text = nam::ui::keys::localise(span.text);
    return result;
}

juce::String plain(const juce::String& source)
{
    const auto parsed = parse(source);
    if (! parsed.ok())
        return source;
    juce::String out;
    for (size_t index = 0; index < parsed.blocks.size(); ++index)
    {
        const auto& block = parsed.blocks[index];
        if (index > 0)
            out += block.bullet && parsed.blocks[index - 1].bullet ? "\n" : "\n\n";
        if (block.bullet)
            out += juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2 "));
        for (const auto& span : block.spans)
            out += span.text;
    }
    return out;
}

juce::StringArray links(const juce::String& source)
{
    juce::StringArray urls;
    const auto parsed = parse(source);
    for (const auto& block : parsed.blocks)
        for (const auto& span : block.spans)
            if (span.url.isNotEmpty())
                urls.add(span.url);
    return urls;
}
} // namespace tutorial::markup
