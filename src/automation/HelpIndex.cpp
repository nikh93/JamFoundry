#include "HelpIndex.h"

namespace automation::help
{
namespace
{
juce::String withoutIdComments(const juce::String& text)
{
    auto result = text;
    for (auto start = result.indexOf("<!--"); start >= 0; start = result.indexOf("<!--"))
    {
        const auto end = result.indexOf(start, "-->");
        if (end < 0)
            break;
        result = result.substring(0, start).trimEnd() + result.substring(end + 3);
    }
    return result;
}

juce::String idOf(const juce::String& headingLine)
{
    const auto start = headingLine.indexOf("<!--");
    if (start < 0)
        return {};
    const auto comment = headingLine.substring(start + 4).upToFirstOccurrenceOf("-->", false, false).trim();
    return comment.startsWith("id:") ? comment.substring(3).trim() : juce::String();
}

/** "einfrieren" -> "einfrier": common German and English endings off, so inflections meet. */
juce::String stem(const juce::String& word)
{
    for (const auto* ending : { "ungen", "ung", "en", "er", "es", "e", "n", "s" })
        if (word.length() - juce::String(ending).length() >= 4 && word.endsWith(ending))
            return word.dropLastCharacters(juce::String(ending).length());
    return word;
}

int occurrences(const juce::String& text, const juce::String& word)
{
    int count = 0;
    for (auto at = text.indexOf(word); at >= 0 && count < 20; at = text.indexOf(at + word.length(), word))
        ++count;
    return count;
}

juce::String shortened(const juce::String& line, int at, int length)
{
    constexpr int around = 110;
    const auto from = juce::jmax(0, at - around);
    const auto to = juce::jmin(line.length(), at + length + around);
    return (from > 0 ? "..." : "") + line.substring(from, to).trim() + (to < line.length() ? "..." : "");
}
} // namespace

std::vector<Section> parse(const juce::String& markdown)
{
    std::vector<Section> sections;
    juce::StringArray lines;
    lines.addLines(markdown);
    bool fenced = false;
    juce::StringArray body;
    const auto finish = [&]
    {
        if (! sections.empty())
            sections.back().body = withoutIdComments(body.joinIntoString("\n")).trim();
        body.clear();
    };
    for (const auto& line : lines)
    {
        if (line.trimStart().startsWith("```"))
            fenced = ! fenced;
        int level = 0;
        while (! fenced && level < line.length() && line[level] == '#')
            ++level;
        if (level == 0 || level > 6 || level >= line.length() || line[level] != ' ')
        {
            body.add(line);
            continue;
        }
        finish();
        Section section;
        section.level = level;
        section.id = idOf(line);
        section.heading = withoutIdComments(line.substring(level)).trim();
        for (auto index = static_cast<int>(sections.size()) - 1, wanted = level; index >= 0 && wanted > 1; --index)
            if (sections[static_cast<size_t>(index)].level < wanted)
            {
                wanted = sections[static_cast<size_t>(index)].level;
                section.path.insert(0, sections[static_cast<size_t>(index)].heading);
            }
        sections.push_back(section);
    }
    finish();
    return sections;
}

std::vector<Hit> search(const std::vector<Section>& sections, const juce::String& query, int limit, bool* allWords)
{
    juce::StringArray words;
    words.addTokens(query.toLowerCase(), " \t\n,.;:!?\"'()", "");
    words.removeEmptyStrings();
    for (int index = words.size(); --index >= 0;)
        if (words[index].length() < 2)
            words.remove(index);
        else
            words.set(index, stem(words[index]));
    words.removeDuplicates(false);
    if (allWords != nullptr)
        *allWords = true;
    if (words.isEmpty() || limit <= 0)
        return {};

    std::vector<Hit> every, some;
    for (size_t index = 0; index < sections.size(); ++index)
    {
        const auto& section = sections[index];
        const auto heading = section.heading.toLowerCase();
        const auto body = section.body.toLowerCase();
        double score = 0.0;
        int found = 0;
        for (const auto& word : words)
        {
            const auto inHeading = heading.contains(word);
            const auto inBody = occurrences(body, word);
            if (inHeading || inBody > 0)
                ++found;
            score += (inHeading ? 10.0 : 0.0) + juce::jmin(inBody, 6);
        }
        if (found == 0)
            continue;
        // A long section mentions much in passing: a little less for each screen of text.
        score /= 1.0 + section.body.length() / 6000.0;

        Hit hit { static_cast<int>(index), score, {} };
        juce::StringArray lines;
        lines.addLines(section.body);
        int bestCount = 0;
        for (const auto& line : lines)
        {
            const auto lower = line.toLowerCase();
            int count = 0;
            for (const auto& word : words)
                count += lower.contains(word) ? 1 : 0;
            if (count > bestCount)
            {
                bestCount = count;
                int at = -1;
                for (const auto& word : words)
                    if (const auto position = lower.indexOf(word); position >= 0 && (at < 0 || position < at))
                        at = position;
                hit.snippet = shortened(line, at, words[0].length());
            }
        }
        if (hit.snippet.isEmpty())
            hit.snippet = shortened(section.body.upToFirstOccurrenceOf("\n", false, false), 0, 0);
        (found == words.size() ? every : some).push_back(hit);
    }
    auto& result = every.empty() ? some : every;
    if (allWords != nullptr)
        *allWords = ! every.empty();
    std::stable_sort(result.begin(), result.end(), [](const Hit& a, const Hit& b) { return a.score > b.score; });
    if (static_cast<int>(result.size()) > limit)
        result.resize(static_cast<size_t>(limit));
    return result;
}

int find(const std::vector<Section>& sections, const juce::String& idOrHeading)
{
    const auto wanted = idOrHeading.trim().trimCharactersAtStart("#").trim();
    if (wanted.isEmpty())
        return -1;
    for (const auto exactness : { 0, 1, 2 })
        for (size_t index = 0; index < sections.size(); ++index)
        {
            const auto& section = sections[index];
            const auto match = exactness == 0 ? (section.id == wanted || section.heading == wanted)
                             : exactness == 1 ? (section.id.equalsIgnoreCase(wanted) || section.heading.equalsIgnoreCase(wanted))
                                              : section.heading.containsIgnoreCase(wanted);
            if (match)
                return static_cast<int>(index);
        }
    return -1;
}

juce::String fullText(const std::vector<Section>& sections, int index)
{
    if (index < 0 || index >= static_cast<int>(sections.size()))
        return {};
    juce::StringArray parts;
    const auto level = sections[static_cast<size_t>(index)].level;
    for (auto at = static_cast<size_t>(index); at < sections.size(); ++at)
    {
        const auto& section = sections[at];
        if (at != static_cast<size_t>(index) && section.level <= level)
            break;
        parts.add(juce::String::repeatedString("#", section.level) + " " + section.heading);
        if (section.body.isNotEmpty())
            parts.add(section.body);
    }
    return parts.joinIntoString("\n\n");
}
} // namespace automation::help
