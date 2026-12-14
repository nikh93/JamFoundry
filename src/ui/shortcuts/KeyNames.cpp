#include "KeyNames.h"

namespace nam::ui::keys
{
namespace
{
std::optional<Platform>& forced()
{
    static std::optional<Platform> value;
    return value;
}

Platform detect()
{
    return (juce::SystemStats::getOperatingSystemType() & juce::SystemStats::MacOSX) != 0 ? Platform::mac : Platform::pc;
}

juce::String utf8(const char* text) { return juce::String(juce::CharPointer_UTF8(text)); }

bool isWordChar(juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit(c) || c == '_'; }

/** Replaces `word` where it stands as a whole word (not inside "Halt", "Alter", "Strgx"). */
juce::String replaceWord(const juce::String& text, const juce::String& word, const juce::String& with)
{
    juce::String out;
    int from = 0;
    for (;;)
    {
        const auto at = text.indexOf(from, word);
        if (at < 0)
            break;
        const auto end = at + word.length();
        const auto before = at > 0 ? text[at - 1] : juce::juce_wchar(' ');
        const auto after = end < text.length() ? text[end] : juce::juce_wchar(' ');
        out << text.substring(from, at);
        out << (isWordChar(before) || isWordChar(after) ? word : with);
        from = end;
    }
    out << text.substring(from);
    return out;
}

int modifierOrder(juce::juce_wchar c)
{
    // Apple's order: Control, Option, Shift, Command.
    if (c == 0x2303) return 0; // ⌃
    if (c == 0x2325) return 1; // ⌥
    if (c == 0x21E7) return 2; // ⇧
    if (c == 0x2318) return 3; // ⌘
    return -1;
}

/** "⌘+⇧+Z" → "⇧⌘Z": a run of modifier symbols joined by "+" before a single key. Before a
    word ("⌘ + Mausrad", "⌥ beim Ziehen") the modifiers stay apart, only in Apple's order. */
juce::String tidyCombos(const juce::String& text)
{
    juce::String out;
    auto i = 0;
    const auto n = text.length();
    while (i < n)
    {
        if (modifierOrder(text[i]) < 0)
        {
            out << juce::String::charToString(text[i]);
            ++i;
            continue;
        }
        juce::Array<juce::juce_wchar> mods;
        auto j = i;
        auto lastEnd = i;
        bool spaced = false;
        for (;;)
        {
            if (j >= n || modifierOrder(text[j]) < 0)
                break;
            mods.addIfNotAlreadyThere(text[j]);
            lastEnd = ++j;
            auto k = j;
            while (k < n && text[k] == ' ') { ++k; spaced = true; }
            if (k < n && text[k] == '+')
            {
                ++k;
                while (k < n && text[k] == ' ') { ++k; spaced = true; }
                j = k;
                continue;
            }
            j = lastEnd;
            break;
        }
        std::sort(mods.begin(), mods.end(), [](auto a, auto b) { return modifierOrder(a) < modifierOrder(b); });
        juce::String symbols;
        for (auto m : mods)
            symbols << juce::String::charToString(m);
        // The key after the last "+": one character (a letter, digit, + or -) or a key symbol.
        const auto keyStart = j;
        auto keyEnd = keyStart;
        if (keyStart > lastEnd) // there was a "+" after the last modifier
        {
            while (keyEnd < n && ! juce::CharacterFunctions::isWhitespace(text[keyEnd]) && text[keyEnd] != ',' && text[keyEnd] != ')'
                   && text[keyEnd] != '*' && text[keyEnd] != '/' && ! (text[keyEnd] == '.' && keyEnd > keyStart))
                ++keyEnd;
            const auto key = text.substring(keyStart, keyEnd);
            if (key.length() == 1 || key == "+" || key.startsWith("fn") || key.containsAnyOf(utf8("⌫⌦↩⇥←→↑↓")))
            {
                out << symbols << key.toUpperCase();
                i = keyEnd;
                continue;
            }
            // Before a word: "⌘ + Mausrad".
            juce::StringArray parts;
            for (auto m : mods)
                parts.add(juce::String::charToString(m));
            out << parts.joinIntoString(spaced ? " + " : "+") << (spaced ? " + " : "+");
            i = keyStart;
            continue;
        }
        out << symbols;
        i = lastEnd;
    }
    return out;
}
} // namespace

Platform platform()
{
    if (forced().has_value())
        return *forced();
    static const Platform detected = detect();
    return detected;
}

void setPlatformForTesting(std::optional<Platform> value) { forced() = value; }

juce::String command() { return platform() == Platform::mac ? utf8("⌘") : utf8("Strg"); }
juce::String alt() { return platform() == Platform::mac ? utf8("⌥") : utf8("Alt"); }
juce::String shift() { return platform() == Platform::mac ? utf8("⇧") : utf8("Umschalt"); }

juce::String combo(const juce::StringArray& modifiers, const juce::String& key)
{
    if (platform() == Platform::pc)
    {
        auto parts = modifiers;
        parts.add(key);
        return parts.joinIntoString(" + ");
    }
    auto sorted = modifiers;
    std::sort(sorted.begin(), sorted.end(), [](const juce::String& a, const juce::String& b)
              { return modifierOrder(a[0]) < modifierOrder(b[0]); });
    return sorted.joinIntoString({}) + key;
}

juce::String localise(const juce::String& text)
{
    if (platform() == Platform::pc || text.isEmpty())
        return text;
    auto result = replaceWord(text, "Strg", utf8("⌘"));
    result = replaceWord(result, "Alt", utf8("⌥"));
    result = replaceWord(result, "Umschalt", utf8("⇧"));
    // Removing the selection: both Delete keys work; a Mac keyboard has ⌫.
    result = replaceWord(result, "Entf", utf8("⌫"));
    // Home: fn + ← on a Mac keyboard.
    result = replaceWord(result, "Pos1", utf8("fn+←"));
    return tidyCombos(result);
}
} // namespace nam::ui::keys
