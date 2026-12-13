#include "TutorialFormat.h"
#include "GifDecoder.h"
#include "Markup.h"
#include "config/AppPaths.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <limits>
#include <set>

namespace tutorial
{
namespace
{
using Object = juce::DynamicObject;

const juce::StringArray goalBaselines { "tutorialStart", "goalCurrent" };
const juce::StringArray advanceKinds { "click", "next", "goalDone", "condition", "time" };
const juce::StringArray conditionTypes { "compare", "changed", "increased", "decreased", "event", "showing", "all", "any", "not", "never", "confirmed" };
const juce::StringArray operators { "eq", "ne", "lt", "le", "gt", "ge" };
const juce::StringArray trackByKinds { "index", "selected", "firstOfKind", "returnSlot", "added", "remembered" };
const juce::StringArray trackKinds { "audio", "drum", "midi" };
const juce::StringArray returnSlotNames { "A", "B", "C", "D" };
const juce::StringArray difficulties { "beginner", "intermediate", "advanced" };
const juce::StringArray offers { "never", "afterSetup" };
const juce::StringArray projectSources { "current", "blank", "file" };
const juce::StringArray soundSources { "current", "cleanEffects", "file", "project" };
const juce::StringArray solutionKinds { "click", "doubleClick", "type", "key", "select", "set", "action", "post", "playInput", "wait", "drop" };
const juce::StringArray imageExtensions { ".png", ".jpg", ".jpeg", ".gif" };
const juce::StringArray posterExtensions { ".png", ".jpg", ".jpeg" };
const juce::StringArray videoExtensions { ".mp4", ".webm" };
const juce::StringArray playModes { "throughRig", "asIs" };
const juce::StringArray audioExtensions { ".wav", ".flac" };
/** Extras: NAM models and what the library (IRs: .wav) and the arrangement import without FFmpeg. */
const juce::StringArray extraExtensions { ".nam", ".wav", ".flac", ".aif", ".aiff", ".ogg" };
/** The first catalog revision with extras (the field and the action showExtras). */
constexpr int extrasRevision = 3;
/** Fields whose strings are texts for people (translated per language). */
const juce::StringArray textFields { "title", "chapter", "intro", "outro", "description", "text", "say", "reason", "label", "alt", "reached" };
constexpr int minimumHoldMs = 100, maximumHoldMs = 600000;
// Limits of a tutorial's content (invalidValue beyond them).
constexpr int maximumGoals = 100, maximumSteps = 50, maximumTips = 20, maximumTextLength = 4000, maximumExtras = 20;
constexpr int maximumMinutes = 600;
constexpr int maximumImageSide = 4096;
constexpr juce::int64 maximumImageBytes = 10 * 1024 * 1024, maximumAudioBytes = 50 * 1024 * 1024;
constexpr int minimumNudgeSeconds = 5, maximumNudgeSeconds = 3600;

juce::File& handbookFile()
{
    static juce::File file;
    return file;
}

juce::String pointerPart(const juce::String& key)
{
    return key.replace("~", "~0").replace("/", "~1");
}

juce::String typeName(const juce::var& value)
{
    if (value.isVoid() || value.isUndefined()) return "null";
    if (value.isBool()) return "boolean";
    if (value.isInt() || value.isInt64() || value.isDouble()) return "number";
    if (value.isString()) return "string";
    if (value.isArray()) return "array";
    if (value.getDynamicObject() != nullptr) return "object";
    return "unknown";
}

bool isNumber(const juce::var& value) { return value.isInt() || value.isInt64() || value.isDouble(); }
bool isInteger(const juce::var& value)
{
    if (value.isInt() || value.isInt64())
        return true;
    return value.isDouble() && std::isfinite(static_cast<double>(value)) && std::floor(static_cast<double>(value)) == static_cast<double>(value);
}

bool isIdentifier(const juce::String& id)
{
    // lowerCamel or kebab: starts with a letter, then letters, digits, '-' (not at the end, not twice)
    if (id.isEmpty() || ! juce::CharacterFunctions::isLetter(id[0]) || id.endsWith("-") || id.contains("--"))
        return false;
    return id.containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-");
}

/** A language tag: "de", "en", "pt-BR" (a 2-3 letter language, then parts of 2-8 letters or digits). */
bool isLanguageTag(const juce::String& tag)
{
    const auto parts = juce::StringArray::fromTokens(tag, "-", "");
    if (parts.isEmpty() || tag.endsWith("-") || parts[0].length() < 2 || parts[0].length() > 3 || ! parts[0].containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"))
        return false;
    for (int index = 1; index < parts.size(); ++index)
        if (parts[index].length() < 2 || parts[index].length() > 8 || ! parts[index].containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"))
            return false;
    return true;
}

/** "author.id": two ids joined by a dot (what `after` names). */
bool isFullId(const juce::String& id)
{
    return id.containsChar('.') && isIdentifier(id.upToFirstOccurrenceOf(".", false, false)) && isIdentifier(id.fromFirstOccurrenceOf(".", false, false));
}

//==============================================================================
/** Finds keys that occur twice in one object (juce::JSON keeps only the last).
    Runs only on text that juce::JSON accepted, so it can be lenient. */
class DuplicateKeys
{
public:
    DuplicateKeys(const juce::String& source, std::vector<Diagnostic>& output) : out(output)
    {
        for (auto p = source.getCharPointer(); ! p.isEmpty();)
            chars.push_back(p.getAndAdvance());
    }

    void run()
    {
        position = 0;
        value({});
    }

private:
    juce::juce_wchar peek() const { return position < chars.size() ? chars[position] : 0; }
    void skipSpace()
    {
        while (position < chars.size() && juce::CharacterFunctions::isWhitespace(chars[position]))
            ++position;
    }
    juce::String quoted()
    {
        juce::String result;
        ++position; // opening quote
        while (position < chars.size() && chars[position] != '"')
        {
            if (chars[position] == '\\' && position + 1 < chars.size())
            {
                const auto escaped = chars[position + 1];
                position += 2;
                switch (escaped)
                {
                    case 'n': result << '\n'; break;
                    case 't': result << '\t'; break;
                    case 'r': result << '\r'; break;
                    case 'b': result << '\b'; break;
                    case 'f': result << '\f'; break;
                    case 'u':
                    {
                        juce::String hex;
                        for (size_t i = 0; i < 4 && position < chars.size(); ++i)
                            hex << chars[position++];
                        result << static_cast<juce::juce_wchar>(hex.getHexValue32());
                        break;
                    }
                    default: result << escaped; break;
                }
                continue;
            }
            result << chars[position++];
        }
        ++position; // closing quote
        return result;
    }
    void value(const juce::String& path)
    {
        skipSpace();
        const auto c = peek();
        if (c == '{')
        {
            ++position;
            std::set<juce::String> keys;
            for (;;)
            {
                skipSpace();
                if (peek() == '}' || peek() == 0) { ++position; return; }
                if (peek() == ',') { ++position; continue; }
                const auto key = quoted();
                if (! keys.insert(key).second)
                    out.push_back({ Diagnostic::Severity::error, path + "/" + pointerPart(key), "duplicateKey",
                                    text("Der Schlüssel „") + key + text("“ steht in diesem Objekt mehrfach.") });
                skipSpace();
                if (peek() == ':')
                    ++position;
                value(path + "/" + pointerPart(key));
            }
        }
        if (c == '[')
        {
            ++position;
            int index = 0;
            for (;;)
            {
                skipSpace();
                if (peek() == ']' || peek() == 0) { ++position; return; }
                if (peek() == ',') { ++position; continue; }
                value(path + "/" + juce::String(index++));
            }
        }
        if (c == '"')
        {
            quoted();
            return;
        }
        while (position < chars.size() && ! juce::String(",]} \t\r\n").containsChar(chars[position]))
            ++position;
    }

    std::vector<juce::juce_wchar> chars;
    std::vector<Diagnostic>& out;
    size_t position = 0;
};

//==============================================================================
/** Reads one file: checks every value and builds the tutorial. */
class Reader
{
public:
    Reader(const Catalog& catalogToUse, const LoadOptions& loadOptions, std::vector<Diagnostic>& output)
        : catalog(catalogToUse), options(loadOptions), out(output) {}

    std::optional<Tutorial> read(const juce::var& root)
    {
        const auto* object = asObject(root, "");
        if (object == nullptr)
            return std::nullopt;
        if (! object->hasProperty("format"))
        {
            error("/format", "missingField", text("Pflichtfeld „format“ fehlt."));
            return std::nullopt;
        }
        const auto& format = object->getProperty("format");
        if (! isInteger(format))
        {
            error("/format", "wrongType", text("„format“ muss eine ganze Zahl sein."));
            return std::nullopt;
        }
        if (static_cast<int>(format) != formatVersion)
        {
            error("/format", "unsupportedFormat", text("Format ") + format.toString() + text(" wird nicht unterstützt; diese App liest Format ")
                                                     + juce::String(formatVersion) + ".");
            return std::nullopt;
        }
        // A file for a newer catalog stops here: its unknown names are not mistakes.
        if (! object->hasProperty("catalog"))
            error("/catalog", "missingField", text("Pflichtfeld „catalog“ fehlt."));
        else if (const auto& revision = object->getProperty("catalog"); ! isInteger(revision))
            error("/catalog", "wrongType", text("„catalog“ muss eine ganze Zahl sein."));
        else if (static_cast<int>(revision) > Catalog::revision)
        {
            error("/catalog", "catalogTooNew", text("Die Datei braucht Katalog ") + revision.toString() + text(", diese App kennt Katalog ")
                                                   + juce::String(Catalog::revision) + text(": eine neuere JamFoundry-Version ist nötig."));
            return std::nullopt;
        }
        onlyFields(*object, "", { "$schema", "format", "catalog", "author", "id", "description", "minutes", "difficulty", "version", "keepsProgressFrom", "language",
                                  "title", "chapter", "order", "intro", "outro", "after", "offer", "practice", "nudge", "requires", "prepare", "goals", "extras" });
        if (object->hasProperty("$schema") && ! object->getProperty("$schema").isString())
            error("/$schema", "wrongType", text("„$schema“ muss Text sein."));

        Tutorial tutorial;
        tutorial.localId = identifier(*object, "", "id");
        if (const auto* authorValue = field(*object, "", "author"))
            if (const auto* author = asObject(*authorValue, "/author"))
            {
                onlyFields(*author, "/author", { "id", "name" });
                tutorial.author.id = identifier(*author, "/author", "id");
                tutorial.author.name = string(*author, "/author", "name");
            }
        tutorial.id = tutorial.localId.isNotEmpty() && tutorial.author.id.isNotEmpty() ? fullId(tutorial.author.id, tutorial.localId) : juce::String();
        tutorial.description = richString(*object, "", "description");
        tutorial.minutes = integer(*object, "", "minutes", 1, maximumMinutes);
        tutorial.difficulty = choice(*object, "", "difficulty", difficulties);
        tutorial.version = integer(*object, "", "version", 1, std::numeric_limits<int>::max());
        // Reported above if it is missing or not a whole number.
        if (object->hasProperty("catalog") && isInteger(object->getProperty("catalog")))
            tutorial.catalog = catalogRevision = integer(*object, "", "catalog", 1, Catalog::revision);
        tutorial.keepsProgressFrom = integer(*object, "", "keepsProgressFrom", 1, tutorial.version);
        tutorial.language = string(*object, "", "language");
        if (tutorial.language.isNotEmpty() && ! isLanguageTag(tutorial.language))
            error("/language", "invalidValue", text("„") + tutorial.language + text("“ ist kein Sprachkürzel (z. B. de, en, pt-BR)."));
        tutorial.folder = options.folder;
        tutorial.title = string(*object, "", "title");
        tutorial.chapter = string(*object, "", "chapter");
        tutorial.order = integer(*object, "", "order", 0, std::numeric_limits<int>::max());
        tutorial.intro = richString(*object, "", "intro");
        tutorial.outro = richString(*object, "", "outro");
        if (const auto* list = optionalList(*object, "", "after"))
            for (int index = 0; index < list->size(); ++index)
            {
                const auto entryPath = "/after/" + juce::String(index);
                const auto& entry = (*list)[index];
                if (! entry.isString() || ! isFullId(entry.toString()))
                    error(entryPath, entry.isString() ? "invalidValue" : "wrongType", text("Ein Eintrag von „after“ muss die vollständige Kennung eines Tutorials sein („autor.id“)."));
                else if (entry.toString() == tutorial.id)
                    error(entryPath, "invalidValue", text("Ein Tutorial kann nicht nach sich selbst kommen."));
                else if (tutorial.after.contains(entry.toString()))
                    error(entryPath, "duplicateId", text("„") + entry.toString() + text("“ steht schon in „after“."));
                else
                    tutorial.after.add(entry.toString());
            }
        tutorial.offerAfterSetup = choice(*object, "", "offer", offers) == "afterSetup";
        if (const auto* practiceValue = field(*object, "", "practice"))
            practice(*practiceValue, "/practice", tutorial.practice);
        if (const auto* nudgeValue = field(*object, "", "nudge"))
            if (auto parsed = nudge(*nudgeValue, "/nudge"))
                tutorial.nudge = *parsed;
        if (const auto* list = optionalList(*object, "", "requires"))
            for (int index = 0; index < list->size(); ++index)
                if (auto need = requirement((*list)[index], "/requires/" + juce::String(index)))
                    tutorial.needs.push_back(std::move(*need));
        // Before prepare and the goals: they may name the extras.
        extras(*object, tutorial.extras);
        if (const auto* list = optionalList(*object, "", "prepare"))
            for (int index = 0; index < list->size(); ++index)
                tutorial.prepare.push_back(action((*list)[index], "/prepare/" + juce::String(index)));
        if (const auto* goals = requiredList(*object, "", "goals"))
        {
            limit(goals->size(), maximumGoals, "/goals", text("Ziele"));
            std::set<juce::String> ids;
            for (int index = 0; index < goals->size(); ++index)
            {
                const auto path = "/goals/" + juce::String(index);
                auto parsed = goal((*goals)[index], path);
                if (parsed.id.isNotEmpty() && ! ids.insert(parsed.id).second)
                    error(path + "/id", "duplicateId", text("Die Ziel-Id „") + parsed.id + text("“ gibt es schon."));
                tutorial.goals.push_back(std::move(parsed));
                // Names remembered by this goal can be used by the goals after it.
                for (const auto& entry : tutorial.goals.back().remember)
                    rememberedNames.insert(entry.name);
            }
        }
        if (std::any_of(out.begin(), out.end(), [](const Diagnostic& d) { return d.isError(); }))
            return std::nullopt;
        return tutorial;
    }

private:
    // Diagnostics ----------------------------------------------------------------
    void error(const juce::String& path, const juce::String& code, const juce::String& message)
    {
        out.push_back({ Diagnostic::Severity::error, path, code, message });
    }
    void warning(const juce::String& path, const juce::String& code, const juce::String& message)
    {
        out.push_back({ Diagnostic::Severity::warning, path, code, message });
    }

    // Values ---------------------------------------------------------------------
    const Object* asObject(const juce::var& value, const juce::String& path)
    {
        if (auto* object = value.getDynamicObject(); object != nullptr && ! value.isArray())
            return object;
        error(path, "wrongType", text("Erwartet: Objekt, gefunden: ") + typeName(value) + ".");
        return nullptr;
    }
    void onlyFields(const Object& object, const juce::String& path, const juce::StringArray& allowed)
    {
        for (const auto& property : object.getProperties())
            if (! allowed.contains(property.name.toString()))
                error(path + "/" + pointerPart(property.name.toString()), "unknownField",
                      text("Unbekanntes Feld „") + property.name.toString() + text("“; erlaubt: ") + allowed.joinIntoString(", ") + ".");
    }
    const juce::var* field(const Object& object, const juce::String& path, const juce::String& name)
    {
        if (! object.hasProperty(name))
        {
            error(path + "/" + name, "missingField", text("Pflichtfeld „") + name + text("“ fehlt."));
            return nullptr;
        }
        return object.getProperties().getVarPointer(name);
    }
    juce::String string(const Object& object, const juce::String& path, const juce::String& name)
    {
        const auto* value = field(object, path, name);
        if (value == nullptr)
            return {};
        if (! value->isString())
        {
            error(path + "/" + name, "wrongType", text("„") + name + text("“ muss Text sein, gefunden: ") + typeName(*value) + ".");
            return {};
        }
        if (value->toString().trim().isEmpty())
            error(path + "/" + name, "emptyText", text("„") + name + text("“ darf nicht leer sein."));
        if (value->toString().length() > maximumTextLength)
            error(path + "/" + name, "invalidValue", text("„") + name + text("“ ist länger als ") + juce::String(maximumTextLength) + text(" Zeichen."));
        return value->toString();
    }
    /** More entries than a tutorial may have. */
    void limit(int count, int maximum, const juce::String& path, const juce::String& what)
    {
        if (count > maximum)
            error(path, "invalidValue", text("Höchstens ") + juce::String(maximum) + " " + what + text(" erlaubt, gefunden: ") + juce::String(count) + ".");
    }
    /** Reports marks that are not closed or links that are not https. */
    void checkMarkup(const juce::String& value, const juce::String& place)
    {
        if (value.isEmpty())
            return;
        if (const auto parsed = markup::parse(value); ! parsed.ok())
            error(place, "invalidMarkup", parsed.error);
    }
    /** A text for people that may carry marks (docs/Tutorial-Format.md, "Auszeichnung"). */
    juce::String richString(const Object& object, const juce::String& path, const juce::String& name)
    {
        auto value = string(object, path, name);
        checkMarkup(value, path + "/" + name);
        return value;
    }
    juce::String identifier(const Object& object, const juce::String& path, const juce::String& name)
    {
        const auto id = string(object, path, name);
        if (id.isNotEmpty() && ! isIdentifier(id))
            error(path + "/" + name, "invalidValue", text("„") + id + text("“ ist keine gültige Id (Buchstabe am Anfang, dann Buchstaben, Ziffern und einzelne Bindestriche)."));
        return id;
    }
    juce::String choice(const Object& object, const juce::String& path, const juce::String& name, const juce::StringArray& choices)
    {
        const auto value = string(object, path, name);
        if (value.isNotEmpty() && ! choices.contains(value))
        {
            error(path + "/" + name, "invalidValue", text("„") + value + text("“ ist nicht erlaubt; erlaubt: ") + choices.joinIntoString(", ") + ".");
            return {};
        }
        return value;
    }
    int integer(const Object& object, const juce::String& path, const juce::String& name, int minimum, int maximum)
    {
        const auto* value = field(object, path, name);
        if (value == nullptr)
            return minimum;
        if (! isInteger(*value))
        {
            error(path + "/" + name, "wrongType", text("„") + name + text("“ muss eine ganze Zahl sein, gefunden: ") + typeName(*value) + ".");
            return minimum;
        }
        const auto number = static_cast<juce::int64>(*value);
        if (number < minimum || number > maximum)
        {
            error(path + "/" + name, "invalidValue", text("„") + name + text("“ muss zwischen ") + juce::String(minimum) + text(" und ") + juce::String(maximum) + text(" liegen."));
            return minimum;
        }
        return static_cast<int>(number);
    }
    bool boolean(const Object& object, const juce::String& path, const juce::String& name)
    {
        const auto* value = field(object, path, name);
        if (value == nullptr)
            return false;
        if (! value->isBool())
        {
            error(path + "/" + name, "wrongType", text("„") + name + text("“ muss true oder false sein, gefunden: ") + typeName(*value) + ".");
            return false;
        }
        return static_cast<bool>(*value);
    }
    const juce::Array<juce::var>* listValue(const juce::var& value, const juce::String& path)
    {
        if (! value.isArray())
        {
            error(path, "wrongType", text("Erwartet: Liste, gefunden: ") + typeName(value) + ".");
            return nullptr;
        }
        if (value.getArray()->isEmpty())
        {
            error(path, "emptyList", text("Leere Listen sind nicht erlaubt: das Feld weglassen oder Einträge angeben."));
            return nullptr;
        }
        return value.getArray();
    }
    const juce::Array<juce::var>* requiredList(const Object& object, const juce::String& path, const juce::String& name)
    {
        const auto* value = field(object, path, name);
        return value != nullptr ? listValue(*value, path + "/" + name) : nullptr;
    }
    const juce::Array<juce::var>* optionalList(const Object& object, const juce::String& path, const juce::String& name)
    {
        return object.hasProperty(name) ? listValue(*object.getProperties().getVarPointer(name), path + "/" + name) : nullptr;
    }

    /** A file next to the tutorial: relative, with "/" between folders, no "..". */
    juce::File relativeFile(const Object& object, const juce::String& path, const juce::String& name, const juce::StringArray& extensions)
    {
        const auto relative = string(object, path, name);
        if (relative.isEmpty())
            return {};
        const auto place = path + "/" + name;
        const auto parts = juce::StringArray::fromTokens(relative, "/", "");
        const auto hidden = std::any_of(parts.begin(), parts.end(), [](const juce::String& part) { return part.isEmpty() || part.startsWithChar('.'); });
        if (relative.startsWith("/") || relative.containsChar('\\') || relative.containsChar(':') || hidden)
        {
            error(place, "invalidValue", text("„") + relative + text("“: nur ein relativer Pfad neben der Tutorial-Datei, Ordner mit „/“, kein Teil mit „.“ am Anfang."));
            return {};
        }
        if (! extensions.contains(relative.fromLastOccurrenceOf(".", true, false)))
        {
            error(place, "invalidValue", text("„") + relative + text("“: erlaubt sind ") + extensions.joinIntoString(", ") + text(" (klein geschrieben)."));
            return {};
        }
        const auto base = options.folder != juce::File() ? options.folder : juce::File::getCurrentWorkingDirectory();
        const auto file = base.getChildFile(relative);
        if (options.folder != juce::File() && ! file.existsAsFile())
            error(place, "mediaNotFound", text("Datei nicht gefunden: ") + file.getFullPathName());
        else if (options.folder != juce::File())
            checkMediaSize(file, place);
        return file;
    }

    /** Pictures up to 4096 x 4096 pixels and 10 MB; animations (GIF), videos, recordings and extras up to 50 MB. */
    void checkMediaSize(const juce::File& file, const juce::String& place)
    {
        const auto extension = file.getFileExtension().toLowerCase();
        if (extension == ".gif" || videoExtensions.contains(extension) || audioExtensions.contains(extension) || extraExtensions.contains(extension))
        {
            if (file.getSize() > maximumAudioBytes)
                error(place, "invalidValue", text("Die Datei ist größer als 50 MB: ") + file.getFileName());
        }
        else if (imageExtensions.contains(extension))
        {
            if (file.getSize() > maximumImageBytes)
                error(place, "invalidValue", text("Das Bild ist größer als 10 MB: ") + file.getFileName());
            else if (const auto image = juce::ImageFileFormat::loadFrom(file); image.isValid() && (image.getWidth() > maximumImageSide || image.getHeight() > maximumImageSide))
                error(place, "invalidValue", text("Das Bild ist größer als 4096 × 4096 Pixel: ") + file.getFileName());
        }
    }

    /** `extras` (from catalog 3): files the user imports himself. They are copied into one folder,
        so their file names differ; a model must be JSON, a recording must decode without FFmpeg. */
    void extras(const Object& root, std::vector<Extra>& result)
    {
        const auto* list = optionalList(root, "", "extras");
        if (list == nullptr)
            return;
        if (catalogRevision < extrasRevision)
            error("/extras", "invalidValue", text("„extras“ gibt es ab Katalog 3: „catalog“ auf 3 setzen."));
        limit(list->size(), maximumExtras, "/extras", text("Beigaben"));
        for (int index = 0; index < list->size(); ++index)
        {
            const auto entryPath = "/extras/" + juce::String(index);
            const auto& value = (*list)[index];
            const auto named = value.getProperty("file", {});
            extraNames.add(named.isString() ? named.toString() : juce::String());
            Extra extra;
            if (const auto* entry = asObject(value, entryPath))
            {
                onlyFields(*entry, entryPath, { "file", "label" });
                extra.file = relativeFile(*entry, entryPath, "file", extraExtensions);
                extra.label = string(*entry, entryPath, "label");
                const auto name = extra.file.getFileName();
                if (name.isNotEmpty() && std::any_of(result.begin(), result.end(), [&name](const Extra& other) { return other.file.getFileName().equalsIgnoreCase(name); }))
                    error(entryPath + "/file", "duplicateId", text("Eine andere Beigabe heißt schon „") + name + text("“: Beigaben landen in einem Ordner, ihre Dateinamen müssen sich unterscheiden."));
                if (options.folder != juce::File() && extra.file.existsAsFile())
                    checkExtra(extra.file, entryPath + "/file");
            }
            result.push_back(std::move(extra));
        }
    }

    /** What the app can do with an extra: a model is a JSON object, a recording decodes without FFmpeg. */
    void checkExtra(const juce::File& file, const juce::String& place)
    {
        if (file.getSize() > maximumAudioBytes)
            return; // reported by checkMediaSize
        if (file.hasFileExtension("nam"))
        {
            if (juce::JSON::parse(file).getDynamicObject() == nullptr)
                error(place, "invalidMedia", text("Das NAM-Modell ist keine lesbare Modelldatei (JSON): ") + file.getFileName());
            return;
        }
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        if (std::unique_ptr<juce::AudioFormatReader>(formats.createReaderFor(file)) == nullptr)
            error(place, "invalidMedia", text("Die Audiodatei lässt sich nicht lesen: ") + file.getFileName());
    }

    void practice(const juce::var& value, const juce::String& path, Practice& result)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return;
        onlyFields(*object, path, { "project", "sound" });
        if (const auto* projectValue = field(*object, path, "project"))
            if (const auto* project = asObject(*projectValue, path + "/project"))
            {
                const auto from = choice(*project, path + "/project", "from", projectSources);
                onlyFields(*project, path + "/project", from == "file" ? juce::StringArray { "from", "file" } : juce::StringArray { "from" });
                result.project = from == "blank" ? Practice::Project::blank : from == "file" ? Practice::Project::file : Practice::Project::current;
                if (from == "file")
                    result.projectFile = relativeFile(*project, path + "/project", "file", { ".tonproj" });
            }
        if (const auto* soundValue = field(*object, path, "sound"))
            if (const auto* sound = asObject(*soundValue, path + "/sound"))
            {
                const auto from = choice(*sound, path + "/sound", "from", soundSources);
                onlyFields(*sound, path + "/sound", from == "file" ? juce::StringArray { "from", "file" } : juce::StringArray { "from" });
                result.sound = from == "cleanEffects" ? Practice::Sound::cleanEffects : from == "file" ? Practice::Sound::file
                             : from == "project" ? Practice::Sound::project : Practice::Sound::current;
                if (from == "file")
                    result.soundFile = relativeFile(*sound, path + "/sound", "file", { ".json" });
                if (from == "project" && result.project != Practice::Project::file)
                    error(path + "/sound/from", "invalidValue", text("„project“ verlangt ein Übungsprojekt aus einer Datei (project.from = „file“)."));
                if (from == "project" && catalogRevision < 2)
                    error(path + "/sound/from", "invalidValue", text("„project“ gibt es ab Katalog 2: „catalog“ auf 2 setzen."));
            }
        if (result.project == Practice::Project::file && result.projectFile.existsAsFile())
            checkProject(result.projectFile, path + "/project/file", result.sound == Practice::Sound::project);
    }

    /** A practice project must open the same everywhere: every file it plays lies in its folder, and
        with sound "project" it was saved with its sound. */
    void checkProject(const juce::File& file, const juce::String& place, bool needsSound)
    {
        const auto xml = juce::XmlDocument::parse(file);
        const auto tree = xml != nullptr ? juce::ValueTree::fromXml(*xml) : juce::ValueTree();
        if (! apppaths::isProject(tree))
        {
            error(place, "invalidValue", text("Keine JamFoundry-Projektdatei: ") + file.getFileName());
            return;
        }
        const auto folder = file.getParentDirectory();
        const auto checkFile = [&](const juce::ValueTree& node, const char* name, const char* relativeName)
        {
            const auto value = node.getProperty(name).toString();
            if (value.isEmpty())
                return;
            if (! static_cast<bool>(node.getProperty(relativeName, false)))
                error(place, "projectNotSelfContained", text("Das Projekt spielt eine Datei außerhalb seines Ordners: ") + value
                                                            + text(". Mit „Projekt mit allen Dateien speichern unter …“ speichern."));
            else if (! folder.getChildFile(value).existsAsFile())
                error(place, "mediaNotFound", text("Audiodatei des Projekts fehlt: ") + value);
        };
        for (const auto& track : tree)
        {
            if (! track.hasType("Track"))
                continue;
            // A frozen render that is missing is rendered anew; the clips are what counts.
            for (const auto& clip : track)
                if (clip.hasType("Clip") && ! clip.hasProperty("pattern") && ! clip.getChildWithName("Notes").isValid())
                {
                    checkFile(clip, "file", "relative");
                    checkFile(clip, "dryFile", "dryRelative");
                }
        }
        if (needsSound && ! tree.getChildWithName("Session").getChildWithName("Sound").isValid())
            error(place, "projectWithoutSound", text("Das Projekt wurde ohne Sound gespeichert (ältere Version): einmal öffnen und speichern."));
    }

    std::optional<Nudge> nudge(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        onlyFields(*object, path, { "tipAfterSeconds", "showMeAfterSeconds", "missedClicks" });
        Nudge result;
        result.tipAfterSeconds = integer(*object, path, "tipAfterSeconds", minimumNudgeSeconds, maximumNudgeSeconds);
        result.showMeAfterSeconds = integer(*object, path, "showMeAfterSeconds", minimumNudgeSeconds, maximumNudgeSeconds);
        result.missedClicks = integer(*object, path, "missedClicks", 1, 20);
        if (object->hasProperty("tipAfterSeconds") && object->hasProperty("showMeAfterSeconds") && result.showMeAfterSeconds <= result.tipAfterSeconds)
            error(path + "/showMeAfterSeconds", "invalidValue", text("„showMeAfterSeconds“ muss größer sein als „tipAfterSeconds“: erst der Tipp, dann die Vorführung."));
        return result;
    }

    std::optional<KeyCombo> keyCombo(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        onlyFields(*object, path, { "key", "ctrl", "shift", "alt" });
        KeyCombo combo;
        combo.key = string(*object, path, "key");
        combo.ctrl = boolean(*object, path, "ctrl");
        combo.shift = boolean(*object, path, "shift");
        combo.alt = boolean(*object, path, "alt");
        const auto single = combo.key.length() == 1 && juce::String("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789").containsChar(combo.key[0]);
        if (combo.key.isNotEmpty() && ! single && ! KeyCombo::namedKeys().contains(combo.key))
        {
            error(path + "/key", "invalidValue", text("Unbekannte Taste „") + combo.key + text("“; erlaubt: A–Z, 0–9, ") + KeyCombo::namedKeys().joinIntoString(", ") + ".");
            return std::nullopt;
        }
        return combo;
    }

    std::vector<KeyCombo> keyList(const Object& object, const juce::String& path)
    {
        std::vector<KeyCombo> result;
        if (const auto* list = optionalList(object, path, "keys"))
            for (int index = 0; index < list->size(); ++index)
                if (auto combo = keyCombo((*list)[index], path + "/keys/" + juce::String(index)))
                    result.push_back(*combo);
        return result;
    }

    /** {"id": …, keys…} of an event, as posted ("window.opened:jamTrack"). */
    juce::String eventRef(const juce::var& value, const juce::String& path)
    {
        const auto* eventObject = asObject(value, path);
        if (eventObject == nullptr)
            return {};
        const auto id = string(*eventObject, path, "id");
        const auto* spec = catalog.event(id);
        if (spec == nullptr)
        {
            if (id.isNotEmpty())
                error(path + "/id", "unknownEvent", text("Unbekanntes Ereignis „") + id + text("“."));
            return {};
        }
        const auto selection = keys(*eventObject, path, spec->keys);
        return selection.has_value() ? Catalog::runtimeEvent(*spec, *selection) : juce::String();
    }

    // References -----------------------------------------------------------------
    std::optional<TrackSelection> trackSelection(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        const auto by = choice(*object, path, "by", trackByKinds);
        TrackSelection selection;
        if (by == "index")
        {
            onlyFields(*object, path, { "by", "index" });
            selection.by = TrackSelection::By::index;
            selection.index = integer(*object, path, "index", 1, 999);
        }
        else if (by == "selected" || by == "added")
        {
            onlyFields(*object, path, { "by" });
            selection.by = by == "selected" ? TrackSelection::By::selected : TrackSelection::By::added;
        }
        else if (by == "firstOfKind")
        {
            onlyFields(*object, path, { "by", "kind" });
            selection.by = TrackSelection::By::firstOfKind;
            selection.kind = choice(*object, path, "kind", trackKinds);
        }
        else if (by == "returnSlot")
        {
            onlyFields(*object, path, { "by", "slot" });
            selection.by = TrackSelection::By::returnSlot;
            selection.slot = juce::jmax(0, returnSlotNames.indexOf(choice(*object, path, "slot", returnSlotNames)));
        }
        else if (by == "remembered")
        {
            onlyFields(*object, path, { "by", "name" });
            selection.by = TrackSelection::By::remembered;
            selection.name = identifier(*object, path, "name");
            if (selection.name.isNotEmpty() && rememberedNames.count(selection.name) == 0)
                error(path + "/name", "unknownMemory", text("Keine Spur „") + selection.name + text("“ gemerkt: „remember“ muss in einem früheren Ziel stehen."));
        }
        else
            return std::nullopt;
        return selection;
    }

    /** {"id": …, key: value …} against the keys of a catalog entry. */
    std::optional<Selection> keys(const Object& object, const juce::String& path, const std::vector<KeySpec>& specs)
    {
        juce::StringArray allowed { "id" };
        for (const auto& key : specs)
            allowed.add(key.name);
        onlyFields(object, path, allowed);
        Selection selection;
        for (const auto& key : specs)
        {
            const auto keyPath = path + "/" + key.name;
            if (! object.hasProperty(key.name))
            {
                error(keyPath, "missingKey", text("Schlüssel „") + key.name + text("“ fehlt: ") + key.description);
                continue;
            }
            switch (key.kind)
            {
                case KeySpec::Kind::track:
                    selection.track = trackSelection(object.getProperty(key.name), keyPath);
                    break;
                case KeySpec::Kind::choice:
                    selection.values[key.name] = choice(object, path, key.name, key.choices);
                    break;
                case KeySpec::Kind::text:
                    selection.values[key.name] = string(object, path, key.name);
                    break;
            }
        }
        return selection;
    }

    std::optional<AnchorRef> anchor(const juce::var& value, const juce::String& path, const AnchorSpec** specOut = nullptr)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        const auto id = string(*object, path, "id");
        const auto* spec = catalog.anchor(id);
        if (spec == nullptr)
        {
            if (id.isNotEmpty())
                error(path + "/id", "unknownAnchor", text("Unbekannter Anker „") + id + text("“ (siehe Referenz)."));
            return std::nullopt;
        }
        AnchorRef ref(id);
        if (auto selection = keys(*object, path, spec->keys))
            ref.selection = std::move(*selection);
        if (specOut != nullptr)
            *specOut = spec;
        return ref;
    }

    juce::String action(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return {};
        const auto id = string(*object, path, "id");
        const auto* spec = catalog.action(id);
        if (spec == nullptr)
        {
            if (id.isNotEmpty())
                error(path + "/id", "unknownAction", text("Unbekannte Aktion „") + id + text("“."));
            return {};
        }
        if (id == "showExtras" && extraNames.isEmpty())
            error(path + "/id", "invalidValue", text("„showExtras“ zeigt die Beigaben: Die Datei hat keine („extras“)."));
        const auto selection = keys(*object, path, spec->keys);
        return selection.has_value() ? Catalog::runtimeAction(*spec, *selection) : juce::String();
    }

    struct QueryRef
    {
        const QuerySpec* spec = nullptr;
        Selection selection;
    };
    std::optional<QueryRef> query(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        const auto id = string(*object, path, "id");
        const auto* spec = catalog.query(id);
        if (spec == nullptr)
        {
            if (id.isNotEmpty())
                error(path + "/id", "unknownQuery", text("Unbekannte Abfrage „") + id + text("“."));
            return std::nullopt;
        }
        auto selection = keys(*object, path, spec->keys);
        if (! selection.has_value())
            return std::nullopt;
        return QueryRef { spec, std::move(*selection) };
    }

    // Conditions -----------------------------------------------------------------
    std::optional<Condition> condition(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        const auto type = choice(*object, path, "type", conditionTypes);
        if (type == "compare")
        {
            onlyFields(*object, path, { "type", "query", "op", "value" });
            const auto* queryValue = field(*object, path, "query");
            const auto ref = queryValue != nullptr ? query(*queryValue, path + "/query") : std::nullopt;
            const auto op = choice(*object, path, "op", operators);
            const auto* expected = field(*object, path, "value");
            if (! ref.has_value() || op.isEmpty() || expected == nullptr)
                return std::nullopt;
            const auto type_ = ref->spec->type;
            if (type_ != ValueType::number && op != "eq" && op != "ne")
            {
                error(path + "/op", "operatorNotAllowed", text("„") + op + text("“ gilt nur für Zahlen; diese Abfrage liefert ") + valueTypeName(type_) + ".");
                return std::nullopt;
            }
            if (! valueMatches(*ref->spec, *expected, path + "/value"))
                return std::nullopt;
            return compare(*ref, op, *expected);
        }
        if (type == "changed" || type == "increased" || type == "decreased")
        {
            const auto directed = type != "changed";
            onlyFields(*object, path, directed ? juce::StringArray { "type", "query", "atLeast" } : juce::StringArray { "type", "query" });
            const auto* queryValue = field(*object, path, "query");
            const auto ref = queryValue != nullptr ? query(*queryValue, path + "/query") : std::nullopt;
            double amount = 0.0;
            if (directed)
            {
                const auto* atLeast = field(*object, path, "atLeast");
                if (atLeast == nullptr)
                    return std::nullopt;
                if (! isNumber(*atLeast) || static_cast<double>(*atLeast) <= 0.0)
                {
                    error(path + "/atLeast", "invalidValue", text("„atLeast“ muss eine Zahl größer 0 sein."));
                    return std::nullopt;
                }
                amount = static_cast<double>(*atLeast);
            }
            if (! ref.has_value())
                return std::nullopt;
            if (directed && ref->spec->type != ValueType::number)
            {
                error(path + "/query/id", "queryNotNumeric", text("„") + type + text("“ braucht eine Abfrage mit Zahl; „") + ref->spec->id + text("“ liefert ") + valueTypeName(ref->spec->type) + ".");
                return std::nullopt;
            }
            return change(*ref, type == "increased" ? 1 : type == "decreased" ? -1 : 0, amount);
        }
        if (type == "event")
        {
            onlyFields(*object, path, { "type", "event", "count" });
            const auto* eventValue = field(*object, path, "event");
            const auto count = integer(*object, path, "count", 1, 1000);
            if (eventValue == nullptr)
                return std::nullopt;
            const auto event = eventRef(*eventValue, path + "/event");
            if (event.isEmpty())
                return std::nullopt;
            return when::event(event, count);
        }
        if (type == "showing")
        {
            onlyFields(*object, path, { "type", "anchor" });
            const auto* anchorValue = field(*object, path, "anchor");
            const auto ref = anchorValue != nullptr ? anchor(*anchorValue, path + "/anchor") : std::nullopt;
            if (! ref.has_value())
                return std::nullopt;
            return when::showing(*ref);
        }
        if (type == "all" || type == "any")
        {
            onlyFields(*object, path, { "type", "of" });
            const auto* parts = requiredList(*object, path, "of");
            if (parts == nullptr)
                return std::nullopt;
            if (parts->size() < 2)
            {
                error(path + "/of", "tooFewItems", text("„") + type + text("“ braucht mindestens zwei Bedingungen."));
                return std::nullopt;
            }
            std::vector<Condition> conditions;
            for (int index = 0; index < parts->size(); ++index)
                if (auto part = condition((*parts)[index], path + "/of/" + juce::String(index)))
                    conditions.push_back(std::move(*part));
            if (conditions.size() != static_cast<size_t>(parts->size()))
                return std::nullopt;
            return type == "all" ? when::all(std::move(conditions)) : when::any(std::move(conditions));
        }
        if (type == "not")
        {
            onlyFields(*object, path, { "type", "condition" });
            const auto* inner = field(*object, path, "condition");
            auto parsed = inner != nullptr ? condition(*inner, path + "/condition") : std::nullopt;
            if (! parsed.has_value())
                return std::nullopt;
            return when::negate(std::move(*parsed));
        }
        if (type == "never")
        {
            onlyFields(*object, path, { "type" });
            return when::never();
        }
        if (type == "confirmed")
        {
            onlyFields(*object, path, { "type" });
            if (path != confirmedPlace)
                error(path + "/type", "invalidValue", text("„confirmed“ ist nur als ganze Bedingung „done“ eines Ziels erlaubt."));
            return when::never();
        }
        return std::nullopt;
    }

    static juce::String valueTypeName(ValueType type)
    {
        switch (type)
        {
            case ValueType::boolean: return "boolean";
            case ValueType::number: return "number";
            case ValueType::text: return "text";
            case ValueType::choice: return "choice";
        }
        return {};
    }

    bool valueMatches(const QuerySpec& spec, const juce::var& value, const juce::String& path)
    {
        const auto mismatch = [&](const juce::String& expected)
        {
            error(path, "valueTypeMismatch", text("Die Abfrage „") + spec.id + text("“ liefert ") + expected + text(", gefunden: ") + typeName(value) + ".");
            return false;
        };
        switch (spec.type)
        {
            case ValueType::boolean: return value.isBool() || mismatch("boolean");
            case ValueType::number: return isNumber(value) || mismatch("number");
            case ValueType::text: return value.isString() || mismatch("text");
            case ValueType::choice:
                if (! value.isString())
                    return mismatch("choice");
                if (! spec.choices.contains(value.toString()))
                {
                    error(path, "invalidValue", text("„") + value.toString() + text("“ ist kein Wert von „") + spec.id + text("“; möglich: ") + spec.choices.joinIntoString(", ") + ".");
                    return false;
                }
                return true;
        }
        return false;
    }

    static Condition compare(const QueryRef& ref, const juce::String& op, const juce::var& expected)
    {
        const auto read = ref.spec->read;
        const auto selection = ref.selection;
        const auto type = ref.spec->type;
        return { {}, [read, selection, type, op, expected](const Context& context)
                 {
                     const auto now = read(context, selection);
                     if (now.isVoid())
                         return false; // its track does not exist: neither equal nor unequal
                     if (type == ValueType::number)
                     {
                         const auto a = static_cast<double>(now), b = static_cast<double>(expected);
                         if (op == "eq") return a == b;
                         if (op == "ne") return a != b;
                         if (op == "lt") return a < b;
                         if (op == "le") return a <= b;
                         if (op == "gt") return a > b;
                         return a >= b;
                     }
                     const auto same = type == ValueType::boolean ? static_cast<bool>(now) == static_cast<bool>(expected)
                                                                  : now.toString() == expected.toString();
                     return op == "eq" ? same : ! same;
                 } };
    }

    /** direction 0: any change; +1 / -1: grown / shrunk by at least `amount`. */
    static Condition change(const QueryRef& ref, int direction, double amount)
    {
        const auto read = ref.spec->read;
        const auto selection = ref.selection;
        auto start = std::make_shared<juce::var>();
        auto started = std::make_shared<bool>(false);
        return { [read, selection, start, started](const Context& context)
                 {
                     *start = read(context, selection);
                     *started = true;
                 },
                 [read, selection, start, started, direction, amount](const Context& context)
                 {
                     if (! *started)
                         return false;
                     const auto now = read(context, selection);
                     if (direction == 0)
                         return ! now.equalsWithSameType(*start);
                     if (now.isVoid() || start->isVoid())
                         return false;
                     const auto difference = static_cast<double>(now) - static_cast<double>(*start);
                     return direction > 0 ? difference >= amount : -difference >= amount;
                 } };
    }

    std::optional<Requirement> requirement(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        onlyFields(*object, path, { "check", "reason" });
        const auto reason = richString(*object, path, "reason");
        const auto* check = field(*object, path, "check");
        auto parsed = check != nullptr ? condition(*check, path + "/check") : std::nullopt;
        if (! parsed.has_value())
            return std::nullopt;
        return Requirement { std::move(*parsed), reason };
    }

    // Goals and steps ------------------------------------------------------------
    /** `image`: {"file", "alt"}; a GIF must decode (it is played by the app's own decoder). */
    void image(const Object& object, const juce::String& path, juce::File& file, juce::String& alt)
    {
        if (! object.hasProperty("image"))
            return;
        const auto place = path + "/image";
        const auto* image = asObject(object.getProperty("image"), place);
        if (image == nullptr)
            return;
        onlyFields(*image, place, { "file", "alt" });
        file = relativeFile(*image, place, "file", imageExtensions);
        alt = string(*image, place, "alt");
        if (file.getFileExtension() == ".gif" && options.folder != juce::File() && file.existsAsFile())
        {
            juce::String reason;
            if (decodeGif(file, &reason) == nullptr)
                error(place + "/file", "invalidMedia", text("Das GIF lässt sich nicht lesen: ") + reason);
        }
    }

    /** `video`: {"file", "alt", "poster"}. */
    void video(const Object& object, const juce::String& path, Video& result)
    {
        if (! object.hasProperty("video"))
            return;
        const auto place = path + "/video";
        const auto* entry = asObject(object.getProperty("video"), place);
        if (entry == nullptr)
            return;
        onlyFields(*entry, place, { "file", "alt", "poster" });
        result.file = relativeFile(*entry, place, "file", videoExtensions);
        result.alt = string(*entry, place, "alt");
        result.poster = relativeFile(*entry, place, "poster", posterExtensions);
    }

    Goal goal(const juce::var& value, const juce::String& path)
    {
        Goal result;
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return result;
        onlyFields(*object, path, { "id", "title", "text", "optional", "baseline", "tips", "done", "requires", "remember", "steps",
                                    "lostIf", "nudge", "keys", "image", "video", "listen", "manual", "solution", "reached", "extras" });
        result.id = identifier(*object, path, "id");
        result.title = string(*object, path, "title");
        result.text = richString(*object, path, "text");
        if (object->hasProperty("reached"))
            result.reachedText = richString(*object, path, "reached");
        result.optional = boolean(*object, path, "optional");
        result.beginsWhenCurrent = choice(*object, path, "baseline", goalBaselines) == "goalCurrent";
        if (const auto* tips = optionalList(*object, path, "tips"))
        {
            limit(tips->size(), maximumTips, path + "/tips", text("Tipps"));
            for (int index = 0; index < tips->size(); ++index)
            {
                const auto& tip = (*tips)[index];
                const auto tipPath = path + "/tips/" + juce::String(index);
                if (! tip.isString())
                    error(tipPath, "wrongType", text("Ein Tipp muss Text sein."));
                else if (tip.toString().trim().isEmpty())
                    error(tipPath, "emptyText", text("Ein Tipp darf nicht leer sein."));
                else
                {
                    if (tip.toString().length() > maximumTextLength)
                        error(tipPath, "invalidValue", text("Ein Tipp ist länger als ") + juce::String(maximumTextLength) + text(" Zeichen."));
                    checkMarkup(tip.toString(), tipPath);
                    result.tips.push_back(tip.toString());
                }
            }
        }
        if (const auto* done = field(*object, path, "done"))
        {
            confirmedPlace = path + "/done";
            if (auto parsed = condition(*done, path + "/done"))
                result.done = std::move(*parsed);
            confirmedPlace = {};
            result.confirmed = done->getProperty("type", {}).toString() == "confirmed";
        }
        if (const auto* list = optionalList(*object, path, "requires"))
            for (int index = 0; index < list->size(); ++index)
                if (auto need = requirement((*list)[index], path + "/requires/" + juce::String(index)))
                    result.needs.push_back(std::move(*need));
        if (const auto* list = optionalList(*object, path, "remember"))
            for (int index = 0; index < list->size(); ++index)
            {
                const auto entryPath = path + "/remember/" + juce::String(index);
                const auto* entry = asObject((*list)[index], entryPath);
                if (entry == nullptr)
                    continue;
                onlyFields(*entry, entryPath, { "name", "track" });
                Remember remember;
                remember.name = identifier(*entry, entryPath, "name");
                if (remember.name.isNotEmpty() && (rememberedNames.count(remember.name) > 0
                        || std::any_of(result.remember.begin(), result.remember.end(), [&](const Remember& r) { return r.name == remember.name; })))
                    error(entryPath + "/name", "duplicateId", text("Der Name „") + remember.name + text("“ wird schon gemerkt."));
                if (const auto* track = field(*entry, entryPath, "track"))
                    if (const auto selection = trackSelection(*track, entryPath + "/track"))
                        remember.track = *selection;
                result.remember.push_back(std::move(remember));
            }
        if (const auto* steps = optionalList(*object, path, "steps"))
        {
            limit(steps->size(), maximumSteps, path + "/steps", text("Schritte je Ziel"));
            for (int index = 0; index < steps->size(); ++index)
                result.walkthrough.push_back(step((*steps)[index], path + "/steps/" + juce::String(index)));
        }
        if (object->hasProperty("lostIf"))
        {
            // Measured once the goal is reached: its own remembered tracks are known by then.
            const auto before = rememberedNames;
            for (const auto& entry : result.remember)
                rememberedNames.insert(entry.name);
            result.lostIf = condition(object->getProperty("lostIf"), path + "/lostIf");
            rememberedNames = before;
        }
        if (object->hasProperty("nudge"))
            result.nudge = nudge(object->getProperty("nudge"), path + "/nudge");
        result.keys = keyList(*object, path);
        image(*object, path, result.image, result.imageText);
        video(*object, path, result.video);
        if (const auto* list = optionalList(*object, path, "listen"))
            for (int index = 0; index < list->size(); ++index)
            {
                const auto entryPath = path + "/listen/" + juce::String(index);
                if (const auto* entry = asObject((*list)[index], entryPath))
                {
                    onlyFields(*entry, entryPath, { "label", "file", "play" });
                    const auto label = string(*entry, entryPath, "label");
                    const auto file = relativeFile(*entry, entryPath, "file", audioExtensions);
                    const auto play = choice(*entry, entryPath, "play", playModes);
                    result.listen.push_back({ label, file, play == "asIs" });
                }
            }
        if (object->hasProperty("manual"))
            if (const auto* manual = asObject(object->getProperty("manual"), path + "/manual"))
            {
                onlyFields(*manual, path + "/manual", { "section" });
                result.manualSection = string(*manual, path + "/manual", "section");
                // An id or a heading, resolved to the heading now. An unknown one is only a warning (an app update
                // may have renamed it): the button is left out.
                if (result.manualSection.isNotEmpty() && ! options.manualSections.isEmpty())
                {
                    const auto named = result.manualSection;
                    if (options.manualIds.containsKey(named))
                        result.manualSection = options.manualIds[named];
                    else if (! options.manualSections.contains(named))
                    {
                        warning(path + "/manual/section", "unknownManualSection",
                                text("Das Handbuch hat keinen Abschnitt „") + named + text("“; der Knopf „Im Handbuch“ entfällt."));
                        result.manualSection = {};
                    }
                }
            }
        if (const auto* list = optionalList(*object, path, "extras"))
        {
            if (catalogRevision < extrasRevision)
                error(path + "/extras", "invalidValue", text("„extras“ gibt es ab Katalog 3: „catalog“ auf 3 setzen."));
            for (int index = 0; index < list->size(); ++index)
            {
                const auto entryPath = path + "/extras/" + juce::String(index);
                const auto& entry = (*list)[index];
                const auto found = entry.isString() && entry.toString().isNotEmpty() ? extraNames.indexOf(entry.toString()) : -1;
                if (! entry.isString())
                    error(entryPath, "wrongType", text("Ein Eintrag von „extras“ am Ziel ist der Pfad einer Beigabe (Text)."));
                else if (found < 0)
                    error(entryPath, "unknownExtra", text("„") + entry.toString() + text("“ ist keine Beigabe: Die Datei muss in „extras“ der Datei stehen, mit genau diesem Pfad."));
                else if (std::find(result.extras.begin(), result.extras.end(), found) != result.extras.end())
                    error(entryPath, "duplicateId", text("„") + entry.toString() + text("“ steht schon in „extras“."));
                else
                    result.extras.push_back(found);
            }
        }
        if (const auto* list = optionalList(*object, path, "solution"))
            for (int index = 0; index < list->size(); ++index)
                if (auto parsed = solutionStep((*list)[index], path + "/solution/" + juce::String(index)))
                    result.solution.push_back(std::move(*parsed));
        if (result.tips.empty() && result.walkthrough.empty() && ! result.confirmed)
            warning(path, "noHelp", text("Das Ziel hat weder Tipps noch Schritte: wer hängt, bekommt keine Hilfe."));
        if (result.solution.empty() && ! result.confirmed)
            warning(path, "noSolution", text("Das Ziel hat keinen Lösungsweg: --tutorial-verify kann es nicht prüfen."));
        return result;
    }

    std::optional<SolutionStep> solutionStep(const juce::var& value, const juce::String& path)
    {
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return std::nullopt;
        const auto kind = choice(*object, path, "do", solutionKinds);
        if (kind.isEmpty())
            return std::nullopt;
        SolutionStep step;
        step.kind = static_cast<SolutionStep::Kind>(solutionKinds.indexOf(kind));
        const auto anchorField = [&]
        {
            if (const auto* anchorValue = field(*object, path, "anchor"))
                if (auto ref = anchor(*anchorValue, path + "/anchor"))
                    step.anchor = std::move(*ref);
        };
        switch (step.kind)
        {
            case SolutionStep::Kind::click:
            case SolutionStep::Kind::doubleClick:
                onlyFields(*object, path, { "do", "anchor" });
                anchorField();
                break;
            case SolutionStep::Kind::type:
                onlyFields(*object, path, { "do", "anchor", "text", "enter" });
                anchorField();
                step.text = string(*object, path, "text");
                step.enter = boolean(*object, path, "enter");
                break;
            case SolutionStep::Kind::key:
                onlyFields(*object, path, { "do", "key" });
                if (const auto* keyValue = field(*object, path, "key"))
                    if (auto combo = keyCombo(*keyValue, path + "/key"))
                        step.key = *combo;
                break;
            case SolutionStep::Kind::select:
                onlyFields(*object, path, { "do", "anchor", "item" });
                anchorField();
                step.text = string(*object, path, "item");
                break;
            case SolutionStep::Kind::set:
                onlyFields(*object, path, { "do", "anchor", "value" });
                anchorField();
                if (const auto* number = field(*object, path, "value"))
                {
                    if (isNumber(*number))
                        step.value = static_cast<double>(*number);
                    else
                        error(path + "/value", "wrongType", text("„value“ muss eine Zahl sein."));
                }
                break;
            case SolutionStep::Kind::action:
                onlyFields(*object, path, { "do", "action" });
                if (const auto* actionValue = field(*object, path, "action"))
                    step.action = action(*actionValue, path + "/action");
                break;
            case SolutionStep::Kind::post:
                onlyFields(*object, path, { "do", "event" });
                if (const auto* eventValue = field(*object, path, "event"))
                    step.event = eventRef(*eventValue, path + "/event");
                break;
            case SolutionStep::Kind::playInput:
                onlyFields(*object, path, { "do", "file", "ms" });
                step.file = relativeFile(*object, path, "file", audioExtensions);
                step.ms = integer(*object, path, "ms", minimumHoldMs, maximumHoldMs);
                break;
            case SolutionStep::Kind::wait:
                onlyFields(*object, path, { "do", "ms" });
                step.ms = integer(*object, path, "ms", minimumHoldMs, maximumHoldMs);
                break;
            case SolutionStep::Kind::drop:
            {
                // An extra dropped onto a control, as the user drags it from the file manager (catalog 3).
                onlyFields(*object, path, { "do", "anchor", "file" });
                anchorField();
                if (catalogRevision < extrasRevision)
                    error(path + "/do", "invalidValue", text("„drop“ gibt es ab Katalog 3: „catalog“ auf 3 setzen."));
                const auto named = string(*object, path, "file");
                if (const auto found = extraNames.indexOf(named); named.isNotEmpty() && found < 0)
                    error(path + "/file", "unknownExtra", text("„") + named + text("“ ist keine Beigabe: „drop“ zieht eine Datei aus „extras“, mit genau diesem Pfad."));
                else if (found >= 0)
                    step.extra = found;
                break;
            }
        }
        return step;
    }

    Hint step(const juce::var& value, const juce::String& path)
    {
        Hint hint;
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return hint;
        onlyFields(*object, path, { "anchor", "say", "advance", "before", "skipIf", "keys", "image", "video" });
        hint.keys = keyList(*object, path);
        image(*object, path, hint.image, hint.imageText);
        video(*object, path, hint.video);
        if (object->hasProperty("anchor"))
        {
            const AnchorSpec* spec = nullptr;
            if (auto ref = anchor(object->getProperty("anchor"), path + "/anchor", &spec))
            {
                hint.anchor = std::move(*ref);
                hint.route = spec->route;
            }
        }
        hint.caption = richString(*object, path, "say");
        if (const auto* list = optionalList(*object, path, "before"))
            for (int index = 0; index < list->size(); ++index)
                hint.before.push_back(action((*list)[index], path + "/before/" + juce::String(index)));
        if (object->hasProperty("skipIf"))
            hint.skipIf = condition(object->getProperty("skipIf"), path + "/skipIf");

        const auto* advanceValue = field(*object, path, "advance");
        const auto* advance = advanceValue != nullptr ? asObject(*advanceValue, path + "/advance") : nullptr;
        if (advance == nullptr)
            return hint;
        const auto advancePath = path + "/advance";
        const auto on = choice(*advance, advancePath, "on", advanceKinds);
        if (on == "condition")
        {
            onlyFields(*advance, advancePath, { "on", "until" });
            hint.advance = Advance::condition;
            if (const auto* until = field(*advance, advancePath, "until"))
                hint.until = condition(*until, advancePath + "/until");
        }
        else if (on == "time")
        {
            onlyFields(*advance, advancePath, { "on", "ms" });
            hint.advance = Advance::time;
            hint.holdMs = integer(*advance, advancePath, "ms", minimumHoldMs, maximumHoldMs);
        }
        else if (on.isNotEmpty())
        {
            onlyFields(*advance, advancePath, { "on" });
            hint.advance = on == "click" ? Advance::click : on == "next" ? Advance::next : Advance::goalDone;
            if (hint.advance == Advance::click && ! object->hasProperty("anchor"))
                error(advancePath + "/on", "clickWithoutAnchor", text("„click“ braucht einen Anker: worauf soll geklickt werden?"));
        }
        return hint;
    }

    const Catalog& catalog;
    const LoadOptions& options;
    int catalogRevision = 1;
    /** The `file` of each extra as written (goals name them so); empty where it is no text. */
    juce::StringArray extraNames;
    std::vector<Diagnostic>& out;
    std::set<juce::String> rememberedNames;
    juce::String confirmedPlace;   // the one place "confirmed" is allowed: the goal's own "done"
};

//==============================================================================
// Schema building
juce::var object(std::initializer_list<std::pair<const char*, juce::var>> properties)
{
    auto* result = new Object();
    for (const auto& [name, value] : properties)
        result->setProperty(name, value);
    return juce::var(result);
}

juce::var array(const juce::StringArray& values)
{
    juce::Array<juce::var> result;
    for (const auto& value : values)
        result.add(value);
    return result;
}

juce::var array(std::vector<juce::var> values)
{
    juce::Array<juce::var> result;
    for (auto& value : values)
        result.add(std::move(value));
    return result;
}

juce::var ref(const juce::String& name) { return object({ { "$ref", "#/$defs/" + name } }); }
juce::var nonEmptyText() { return object({ { "type", "string" }, { "minLength", 1 }, { "maxLength", maximumTextLength } }); }

juce::var keySchema(const KeySpec& key)
{
    switch (key.kind)
    {
        case KeySpec::Kind::track: return ref("trackSelection");
        case KeySpec::Kind::choice: return object({ { "enum", array(key.choices) }, { "description", key.description } });
        case KeySpec::Kind::text: return object({ { "type", "string" }, { "minLength", 1 }, { "description", key.description } });
    }
    return {};
}

/** {"id": const, keys…} with exactly these fields. */
juce::var reference(const juce::String& id, const juce::String& description, const std::vector<KeySpec>& keys)
{
    auto* properties = new Object();
    properties->setProperty("id", object({ { "const", id } }));
    juce::StringArray required { "id" };
    for (const auto& key : keys)
    {
        properties->setProperty(key.name, keySchema(key));
        required.add(key.name);
    }
    return object({ { "type", "object" }, { "description", description }, { "properties", juce::var(properties) },
                    { "required", array(required) }, { "additionalProperties", false } });
}

juce::var strictObject(std::initializer_list<std::pair<const char*, juce::var>> properties, const juce::StringArray& required)
{
    auto* props = new Object();
    for (const auto& [name, value] : properties)
        props->setProperty(name, value);
    return object({ { "type", "object" }, { "properties", juce::var(props) }, { "required", array(required) }, { "additionalProperties", false } });
}

juce::var listOf(const juce::var& item, int minimum = 1)
{
    return object({ { "type", "array" }, { "items", item }, { "minItems", minimum } });
}

juce::var listOf(const juce::var& item, int minimum, int maximum)
{
    return object({ { "type", "array" }, { "items", item }, { "minItems", minimum }, { "maxItems", maximum } });
}

juce::var fullIdSchema() { return object({ { "type", "string" }, { "pattern", "^[A-Za-z][A-Za-z0-9]*(-[A-Za-z0-9]+)*\\.[A-Za-z][A-Za-z0-9]*(-[A-Za-z0-9]+)*$" } }); }

juce::var identifierSchema() { return object({ { "type", "string" }, { "pattern", "^[A-Za-z][A-Za-z0-9]*(-[A-Za-z0-9]+)*$" } }); }

/** A relative path next to the tutorial with one of the extensions. */
juce::var fileSchema(const juce::StringArray& extensions)
{
    juce::StringArray endings;
    for (const auto& extension : extensions)
        endings.add(extension.substring(1));
    return object({ { "type", "string" }, { "pattern", "^[^/\\\\:.][^/\\\\:]*(/[^/\\\\:.][^/\\\\:]*)*\\.(" + endings.joinIntoString("|") + ")$" } });
}

juce::var integerSchema(int minimum, int maximum)
{
    return object({ { "type", "integer" }, { "minimum", minimum }, { "maximum", maximum } });
}
} // namespace

//==============================================================================
juce::var Diagnostic::toVar() const
{
    return object({ { "severity", isError() ? "error" : "warning" }, { "path", path }, { "code", code }, { "message", message } });
}

int Loaded::errors() const noexcept
{
    return static_cast<int>(std::count_if(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); }));
}

namespace
{
Loaded readRoot(const juce::var& root, const Catalog& catalog, const LoadOptions& options, std::vector<Diagnostic> diagnostics)
{
    Loaded loaded;
    loaded.diagnostics = std::move(diagnostics);
    Reader reader(catalog, options, loaded.diagnostics);
    auto tutorial = reader.read(root);
    if (loaded.errors() == 0)
        loaded.tutorial = std::move(tutorial);
    return loaded;
}

void collectTexts(const juce::var& value, const juce::String& path, const juce::String& key, juce::StringArray& out)
{
    if (const auto* list = value.getArray())
    {
        for (int index = 0; index < list->size(); ++index)
        {
            const auto& item = (*list)[index];
            const auto itemPath = path + "/" + juce::String(index);
            if (key == "tips" && item.isString())
                out.add(itemPath);
            else
                collectTexts(item, itemPath, {}, out);
        }
        return;
    }
    if (auto* object = value.getDynamicObject())
    {
        for (const auto& property : object->getProperties())
        {
            const auto name = property.name.toString();
            const auto childPath = path + "/" + pointerPart(name);
            if (property.value.isString())
            {
                if (textFields.contains(name) || (path == "/author" && name == "name"))
                    out.add(childPath);
            }
            else
                collectTexts(property.value, childPath, name, out);
        }
    }
}

/** The text at a pointer that textPointers() listed. */
juce::String textAt(const juce::var& root, const juce::String& pointer)
{
    auto parts = juce::StringArray::fromTokens(pointer.substring(1), "/", "");
    juce::var node = root;
    for (const auto& raw : parts)
    {
        const auto part = raw.replace("~1", "/").replace("~0", "~");
        if (const auto* list = node.getArray())
            node = (*list)[part.getIntValue()];
        else
            node = node.getProperty(part, {});
    }
    return node.toString();
}

/** Puts `text` at a pointer that textPointers() listed (so it exists). */
void setAt(juce::var& root, const juce::String& pointer, const juce::String& newText)
{
    auto parts = juce::StringArray::fromTokens(pointer.substring(1), "/", "");
    juce::var* node = &root;
    for (int index = 0; index < parts.size(); ++index)
    {
        const auto part = parts[index].replace("~1", "/").replace("~0", "~");
        const auto last = index == parts.size() - 1;
        if (auto* list = node->getArray())
        {
            auto& item = list->getReference(part.getIntValue());
            if (last) item = newText; else node = &item;
        }
        else if (auto* object = node->getDynamicObject())
        {
            if (last) object->setProperty(part, newText);
            else node = object->getProperties().getVarPointer(part);
        }
    }
}
} // namespace

juce::StringArray textPointers(const juce::var& root)
{
    juce::StringArray result;
    collectTexts(root, {}, {}, result);
    return result;
}

juce::File translationFile(const juce::File& tutorialFile, const juce::String& language)
{
    const auto name = tutorialFile.getFileName();
    const auto stem = name.endsWithIgnoreCase(fileSuffix) ? name.dropLastCharacters(static_cast<int>(juce::String(fileSuffix).length()))
                                                           : tutorialFile.getFileNameWithoutExtension();
    return tutorialFile.getSiblingFile(stem + "." + language + textsSuffix);
}

void setHandbook(const juce::File& file) { handbookFile() = file; }
juce::File handbook() { return handbookFile(); }

namespace
{
    /** A heading line of the handbook ("## " or "### ") split into its text and its fixed id ("<!-- id: x -->"). */
    struct HeadingLine
    {
        int level = 0;
        juce::String heading, id;
    };

    HeadingLine parseHeading(const juce::String& line)
    {
        HeadingLine result;
        int hashes = 0;
        while (hashes < line.length() && line[hashes] == '#')
            ++hashes;
        if (hashes == 0 || line[hashes] != ' ')
            return result;
        result.level = hashes;
        auto text = line.substring(hashes + 1).trim();
        if (const auto open = text.lastIndexOf("<!--"); open >= 0 && text.endsWith("-->"))
        {
            const auto inside = text.substring(open + 4, text.length() - 3).trim();
            if (inside.startsWith("id:"))
            {
                result.id = inside.fromFirstOccurrenceOf(":", false, false).trim();
                text = text.substring(0, open).trim();
            }
        }
        result.heading = text;
        return result;
    }

    /** Lines [from, to) as text; the heading shows without its id comment. */
    juce::String sectionText(const juce::StringArray& lines, int from, int to)
    {
        juce::StringArray part;
        for (int index = from; index < to; ++index)
        {
            const auto heading = parseHeading(lines[index]);
            part.add(heading.level > 0 ? juce::String::repeatedString("#", heading.level) + " " + heading.heading : lines[index]);
        }
        return part.joinIntoString("\n").trim();
    }

    juce::StringArray handbookLines()
    {
        juce::StringArray lines;
        if (handbookFile().existsAsFile())
            lines.addLines(handbookFile().loadFileAsString());
        return lines;
    }
} // namespace

juce::StringArray handbookSections()
{
    juce::StringArray sections;
    for (const auto& line : handbookLines())
        if (const auto heading = parseHeading(line); heading.level == 2 || heading.level == 3)
            sections.add(heading.heading);
    return sections;
}

juce::StringPairArray handbookIds()
{
    juce::StringPairArray ids;
    for (const auto& line : handbookLines())
        if (const auto heading = parseHeading(line); (heading.level == 2 || heading.level == 3) && heading.id.isNotEmpty())
            ids.set(heading.id, heading.heading);
    return ids;
}

juce::String handbookHeading(const juce::String& idOrHeading)
{
    if (idOrHeading.isEmpty())
        return {};
    const auto ids = handbookIds();
    if (ids.containsKey(idOrHeading))
        return ids[idOrHeading];
    return handbookSections().contains(idOrHeading) ? idOrHeading : juce::String();
}

juce::String handbookSection(const juce::String& idOrHeading)
{
    const auto heading = handbookHeading(idOrHeading);
    if (heading.isEmpty())
        return {};
    const auto lines = handbookLines();
    int start = -1, depth = 0;
    for (int index = 0; index < lines.size(); ++index)
    {
        const auto here = parseHeading(lines[index]);
        if (start < 0)
        {
            if ((here.level == 2 || here.level == 3) && here.heading == heading)
            {
                start = index;
                depth = here.level;
            }
        }
        else if (here.level > 0 && here.level <= depth)
            return sectionText(lines, start, index);
    }
    return start < 0 ? juce::String() : sectionText(lines, start, lines.size());
}

Loaded parseTutorial(const juce::String& json, const Catalog& catalog, const LoadOptions& options)
{
    juce::var root;
    const auto parsed = juce::JSON::parse(json, root);
    if (parsed.failed())
    {
        Loaded loaded;
        loaded.diagnostics.push_back({ Diagnostic::Severity::error, "", "invalidJson", text("Kein gültiges JSON: ") + parsed.getErrorMessage() });
        return loaded;
    }
    std::vector<Diagnostic> diagnostics;
    DuplicateKeys(json, diagnostics).run();
    return readRoot(root, catalog, options, std::move(diagnostics));
}

Loaded loadTutorial(const juce::File& file, const Catalog& catalog, const juce::String& language)
{
    Loaded failed;
    if (! file.existsAsFile())
    {
        failed.diagnostics.push_back({ Diagnostic::Severity::error, "", "fileNotFound", text("Datei nicht gefunden: ") + file.getFullPathName() });
        return failed;
    }
    LoadOptions options;
    options.folder = file.getParentDirectory();
    options.manualSections = handbookSections();
    options.manualIds = handbookIds();
    const auto json = file.loadFileAsString();
    juce::var root;
    if (const auto parsed = juce::JSON::parse(json, root); parsed.failed())
    {
        failed.diagnostics.push_back({ Diagnostic::Severity::error, "", "invalidJson", text("Kein gültiges JSON: ") + parsed.getErrorMessage() });
        return failed;
    }
    std::vector<Diagnostic> diagnostics;
    DuplicateKeys(json, diagnostics).run();
    const auto ownLanguage = root.getProperty("language", {}).toString();
    const auto fullId = root.getProperty("author", {}).getProperty("id", {}).toString() + "." + root.getProperty("id", {}).toString();
    if (language.isEmpty() || language == ownLanguage)
        return readRoot(root, catalog, options, std::move(diagnostics));

    // A translation: same structure, the texts from "<name>.<language>.texts.json".
    const auto translated = translationFile(file, language);
    const auto fail = [&](const juce::String& path, const juce::String& code, const juce::String& message)
    {
        diagnostics.push_back({ Diagnostic::Severity::error, path, code, message });
    };
    juce::var texts;
    if (! translated.existsAsFile())
        fail("", "missingTranslation", text("Keine Übersetzung „") + language + text("“: ") + translated.getFullPathName());
    else if (const auto result = juce::JSON::parse(translated.loadFileAsString(), texts); result.failed() || texts.getDynamicObject() == nullptr)
        fail("", "invalidJson", text("Übersetzung ist kein gültiges JSON-Objekt: ") + translated.getFileName());
    else
    {
        const auto* object = texts.getDynamicObject();
        for (const auto& property : object->getProperties())
            if (! juce::StringArray { "format", "translates", "version", "language", "texts" }.contains(property.name.toString()))
                fail("/" + property.name.toString(), "unknownField", text("Unbekanntes Feld in der Übersetzung: ") + property.name.toString());
        if (static_cast<int>(texts.getProperty("format", 0)) != formatVersion)
            fail("/format", "unsupportedFormat", text("Die Übersetzung muss „format“: 1 haben."));
        if (texts.getProperty("translates", {}).toString() != fullId)
            fail("/translates", "invalidValue", text("„translates“ muss die vollständige Kennung des Tutorials sein („") + fullId + text("“)."));
        if (static_cast<int>(texts.getProperty("version", 0)) != static_cast<int>(root.getProperty("version", -1)))
            fail("/version", "translationOutdated", text("Die Übersetzung gehört zu einer anderen Version des Tutorials."));
        if (texts.getProperty("language", {}).toString() != language)
            fail("/language", "invalidValue", text("„language“ der Übersetzung muss „") + language + text("“ sein."));
        const auto wanted = textPointers(root);
        auto* entries = texts.getProperty("texts", {}).getDynamicObject();
        if (entries == nullptr)
            fail("/texts", "missingField", text("„texts“ fehlt oder ist kein Objekt."));
        else
        {
            for (const auto& pointer : wanted)
                if (! entries->hasProperty(pointer))
                    fail("/texts/" + pointerPart(pointer), "missingTranslation", text("Text fehlt in der Übersetzung: ") + pointer);
            for (const auto& property : entries->getProperties())
            {
                const auto pointer = property.name.toString();
                if (! wanted.contains(pointer))
                    fail("/texts/" + pointerPart(pointer), "unknownTranslation", text("Kein Text an dieser Stelle der Datei: ") + pointer);
                else if (! property.value.isString() || property.value.toString().trim().isEmpty())
                    fail("/texts/" + pointerPart(pointer), "emptyText", text("Übersetzter Text fehlt: ") + pointer);
                else
                {
                    auto original = markup::links(textAt(root, pointer));
                    auto translatedLinks = markup::links(property.value.toString());
                    original.sort(false);
                    translatedLinks.sort(false);
                    if (original != translatedLinks)
                        fail("/texts/" + pointerPart(pointer), "linkMismatch",
                             text("Die Übersetzung muss dieselben Links enthalten wie das Original: ") + original.joinIntoString(", "));
                    setAt(root, pointer, property.value.toString());
                }
            }
        }
    }
    if (std::any_of(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.isError(); }))
    {
        failed.diagnostics = std::move(diagnostics);
        return failed;
    }
    auto loaded = readRoot(root, catalog, options, std::move(diagnostics));
    if (loaded.tutorial.has_value())
        loaded.tutorial->language = language;
    return loaded;
}

Loaded loadTutorialForApp(const juce::File& file, const Catalog& catalog, const juce::String& appLanguage)
{
    // The translation into the app's language if the file has one; otherwise the file's own language.
    const auto wanted = appLanguage.isNotEmpty() && translationFile(file, appLanguage).existsAsFile() ? appLanguage : juce::String();
    return loadTutorial(file, catalog, wanted);
}

juce::var checkReport(const juce::File& file, const Loaded& loaded)
{
    juce::Array<juce::var> diagnostics;
    for (const auto& diagnostic : loaded.diagnostics)
        diagnostics.add(diagnostic.toVar());
    return object({ { "file", file.getFullPathName() }, { "valid", loaded.errors() == 0 }, { "diagnostics", diagnostics } });
}

juce::String tutorialSchema(const Catalog& catalog)
{
    auto* defs = new Object();

    // Track selection: one shape per "by".
    defs->setProperty("trackSelection", object({ { "oneOf", array({
        strictObject({ { "by", object({ { "const", "index" } }) }, { "index", object({ { "type", "integer" }, { "minimum", 1 }, { "maximum", 999 } }) } }, { "by", "index" }),
        strictObject({ { "by", object({ { "const", "selected" } }) } }, { "by" }),
        strictObject({ { "by", object({ { "const", "firstOfKind" } }) }, { "kind", object({ { "enum", array(trackKinds) } }) } }, { "by", "kind" }),
        strictObject({ { "by", object({ { "const", "returnSlot" } }) }, { "slot", object({ { "enum", array(returnSlotNames) } }) } }, { "by", "slot" }),
        strictObject({ { "by", object({ { "const", "added" } }) } }, { "by" }),
        strictObject({ { "by", object({ { "const", "remembered" } }) }, { "name", identifierSchema() } }, { "by", "name" }) }) } }));

    std::vector<juce::var> anchors, actions, events, queries, compares;
    for (const auto& spec : catalog.anchors())
        anchors.push_back(reference(spec.id, spec.description, spec.keys));
    for (const auto& spec : catalog.actions())
        actions.push_back(reference(spec.id, spec.description, spec.keys));
    for (const auto& spec : catalog.events())
        events.push_back(reference(spec.id, spec.description, spec.keys));
    juce::StringArray numericQueries;
    for (const auto& spec : catalog.queries())
    {
        const auto name = "query:" + spec.id;
        defs->setProperty(name, reference(spec.id, spec.description, spec.keys));
        queries.push_back(ref(name));
        juce::var valueSchema;
        juce::StringArray ops { "eq", "ne" };
        switch (spec.type)
        {
            case ValueType::boolean: valueSchema = object({ { "type", "boolean" } }); break;
            case ValueType::number: valueSchema = object({ { "type", "number" } }); ops = operators; break;
            case ValueType::text: valueSchema = object({ { "type", "string" } }); break;
            case ValueType::choice: valueSchema = object({ { "enum", array(spec.choices) } }); break;
        }
        if (spec.type == ValueType::number)
            numericQueries.add(name);
        compares.push_back(strictObject({ { "type", object({ { "const", "compare" } }) }, { "query", ref(name) },
                                          { "op", object({ { "enum", array(ops) } }) }, { "value", valueSchema } },
                                        { "type", "query", "op", "value" }));
    }
    defs->setProperty("anchor", object({ { "oneOf", array(anchors) } }));
    defs->setProperty("action", object({ { "oneOf", array(actions) } }));
    defs->setProperty("event", object({ { "oneOf", array(events) } }));
    defs->setProperty("query", object({ { "oneOf", array(queries) } }));
    std::vector<juce::var> numeric;
    for (const auto& name : numericQueries)
        numeric.push_back(ref(name));
    defs->setProperty("numericQuery", object({ { "oneOf", array(numeric) } }));

    std::vector<juce::var> conditions = compares;
    conditions.push_back(strictObject({ { "type", object({ { "const", "changed" } }) }, { "query", ref("query") } }, { "type", "query" }));
    for (const auto* type : { "increased", "decreased" })
        conditions.push_back(strictObject({ { "type", object({ { "const", type } }) }, { "query", ref("numericQuery") },
                                            { "atLeast", object({ { "type", "number" }, { "exclusiveMinimum", 0 } }) } },
                                          { "type", "query", "atLeast" }));
    conditions.push_back(strictObject({ { "type", object({ { "const", "event" } }) }, { "event", ref("event") },
                                        { "count", object({ { "type", "integer" }, { "minimum", 1 }, { "maximum", 1000 } }) } },
                                      { "type", "event", "count" }));
    conditions.push_back(strictObject({ { "type", object({ { "const", "showing" } }) }, { "anchor", ref("anchor") } }, { "type", "anchor" }));
    for (const auto* type : { "all", "any" })
        conditions.push_back(strictObject({ { "type", object({ { "const", type } }) }, { "of", listOf(ref("condition"), 2) } }, { "type", "of" }));
    conditions.push_back(strictObject({ { "type", object({ { "const", "not" } }) }, { "condition", ref("condition") } }, { "type", "condition" }));
    conditions.push_back(strictObject({ { "type", object({ { "const", "never" } }) } }, { "type" }));
    defs->setProperty("condition", object({ { "oneOf", array(conditions) } }));
    // "confirmed" only as the whole condition `done` of a goal.
    defs->setProperty("doneCondition", object({ { "oneOf", array({ ref("condition"), strictObject({ { "type", object({ { "const", "confirmed" } }) } }, { "type" }) }) } }));
    defs->setProperty("image", strictObject({ { "file", fileSchema(imageExtensions) }, { "alt", nonEmptyText() } }, { "file", "alt" }));
    defs->setProperty("video", strictObject({ { "file", fileSchema(videoExtensions) }, { "alt", nonEmptyText() }, { "poster", fileSchema(posterExtensions) } },
                                            { "file", "alt", "poster" }));

    defs->setProperty("requirement", strictObject({ { "check", ref("condition") }, { "reason", nonEmptyText() } }, { "check", "reason" }));
    defs->setProperty("advance", object({ { "oneOf", array({
        strictObject({ { "on", object({ { "const", "click" } }) } }, { "on" }),
        strictObject({ { "on", object({ { "const", "next" } }) } }, { "on" }),
        strictObject({ { "on", object({ { "const", "goalDone" } }) } }, { "on" }),
        strictObject({ { "on", object({ { "const", "condition" } }) }, { "until", ref("condition") } }, { "on", "until" }),
        strictObject({ { "on", object({ { "const", "time" } }) }, { "ms", object({ { "type", "integer" }, { "minimum", minimumHoldMs }, { "maximum", maximumHoldMs } }) } }, { "on", "ms" }) }) } }));
    juce::StringArray keyNames;
    for (const auto* letter : { "A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9" })
        keyNames.add(letter);
    keyNames.addArray(KeyCombo::namedKeys());
    defs->setProperty("key", strictObject({ { "key", object({ { "enum", array(keyNames) } }) }, { "ctrl", object({ { "type", "boolean" } }) },
                                            { "shift", object({ { "type", "boolean" } }) }, { "alt", object({ { "type", "boolean" } }) } },
                                          { "key", "ctrl", "shift", "alt" }));
    defs->setProperty("nudge", strictObject({ { "tipAfterSeconds", integerSchema(minimumNudgeSeconds, maximumNudgeSeconds) },
                                              { "showMeAfterSeconds", integerSchema(minimumNudgeSeconds, maximumNudgeSeconds) },
                                              { "missedClicks", integerSchema(1, 20) } },
                                            { "tipAfterSeconds", "showMeAfterSeconds", "missedClicks" }));
    const auto source = [](const juce::StringArray& kinds, const juce::String& extension)
    {
        std::vector<juce::var> shapes;
        for (const auto& kind : kinds)
            shapes.push_back(kind == "file" ? strictObject({ { "from", object({ { "const", kind } }) }, { "file", fileSchema({ extension }) } }, { "from", "file" })
                                            : strictObject({ { "from", object({ { "const", kind } }) } }, { "from" }));
        return object({ { "oneOf", array(shapes) } });
    };
    defs->setProperty("practice", strictObject({ { "project", source(projectSources, ".tonproj") }, { "sound", source(soundSources, ".json") } },
                                               { "project", "sound" }));
    const auto doing = [](const char* kind, std::initializer_list<std::pair<const char*, juce::var>> fields)
    {
        auto* properties = new Object();
        properties->setProperty("do", object({ { "const", kind } }));
        juce::StringArray required { "do" };
        for (const auto& [name, value] : fields)
        {
            properties->setProperty(name, value);
            required.add(name);
        }
        return object({ { "type", "object" }, { "properties", juce::var(properties) }, { "required", array(required) }, { "additionalProperties", false } });
    };
    const auto holdSchema = integerSchema(minimumHoldMs, maximumHoldMs);
    defs->setProperty("solutionStep", object({ { "oneOf", array({
        doing("click", { { "anchor", ref("anchor") } }),
        doing("doubleClick", { { "anchor", ref("anchor") } }),
        doing("type", { { "anchor", ref("anchor") }, { "text", nonEmptyText() }, { "enter", object({ { "type", "boolean" } }) } }),
        doing("key", { { "key", ref("key") } }),
        doing("select", { { "anchor", ref("anchor") }, { "item", nonEmptyText() } }),
        doing("set", { { "anchor", ref("anchor") }, { "value", object({ { "type", "number" } }) } }),
        doing("action", { { "action", ref("action") } }),
        doing("post", { { "event", ref("event") } }),
        doing("playInput", { { "file", fileSchema(audioExtensions) }, { "ms", holdSchema } }),
        doing("wait", { { "ms", holdSchema } }),
        doing("drop", { { "anchor", ref("anchor") }, { "file", nonEmptyText() } }) }) } }));
    defs->setProperty("step", strictObject({ { "anchor", ref("anchor") }, { "say", nonEmptyText() }, { "advance", ref("advance") },
                                             { "before", listOf(ref("action")) }, { "skipIf", ref("condition") }, { "keys", listOf(ref("key")) },
                                             { "image", ref("image") }, { "video", ref("video") } },
                                           { "say", "advance" }));
    defs->setProperty("remember", strictObject({ { "name", identifierSchema() }, { "track", ref("trackSelection") } }, { "name", "track" }));
    defs->setProperty("goal", strictObject({ { "id", identifierSchema() }, { "title", nonEmptyText() }, { "text", nonEmptyText() },
                                             { "optional", object({ { "type", "boolean" } }) }, { "baseline", object({ { "enum", array(goalBaselines) } }) },
                                             { "tips", listOf(nonEmptyText(), 1, maximumTips) }, { "done", ref("doneCondition") }, { "requires", listOf(ref("requirement")) },
                                             { "remember", listOf(ref("remember")) }, { "steps", listOf(ref("step"), 1, maximumSteps) },
                                             { "lostIf", ref("condition") }, { "nudge", ref("nudge") }, { "keys", listOf(ref("key")) },
                                             { "image", ref("image") }, { "video", ref("video") }, { "reached", nonEmptyText() },
                                             { "listen", listOf(strictObject({ { "label", nonEmptyText() }, { "file", fileSchema(audioExtensions) },
                                                                               { "play", object({ { "enum", array(playModes) } }) } }, { "label", "file", "play" })) },
                                             { "manual", strictObject({ { "section", nonEmptyText() } }, { "section" }) },
                                             { "extras", object({ { "type", "array" }, { "items", fileSchema(extraExtensions) }, { "minItems", 1 }, { "uniqueItems", true } }) },
                                             { "solution", listOf(ref("solutionStep")) } },
                                           { "id", "title", "text", "optional", "baseline", "done" }));

    auto root = strictObject({ { "$schema", object({ { "type", "string" } }) },
                               { "format", object({ { "const", formatVersion } }) },
                               { "catalog", integerSchema(1, Catalog::revision) },
                               { "author", strictObject({ { "id", identifierSchema() }, { "name", nonEmptyText() } }, { "id", "name" }) },
                               { "id", identifierSchema() },
                               { "description", nonEmptyText() },
                               { "minutes", integerSchema(1, maximumMinutes) },
                               { "difficulty", object({ { "enum", array(difficulties) } }) },
                               { "version", object({ { "type", "integer" }, { "minimum", 1 } }) },
                               { "keepsProgressFrom", object({ { "type", "integer" }, { "minimum", 1 } }) },
                               { "language", object({ { "type", "string" }, { "pattern", "^[a-zA-Z]{2,3}(-[a-zA-Z0-9]{2,8})*$" } }) },
                               { "title", nonEmptyText() }, { "chapter", nonEmptyText() },
                               { "order", object({ { "type", "integer" }, { "minimum", 0 } }) },
                               { "intro", nonEmptyText() }, { "outro", nonEmptyText() },
                               { "after", object({ { "type", "array" }, { "items", fullIdSchema() }, { "minItems", 1 }, { "uniqueItems", true } }) },
                               { "offer", object({ { "enum", array(offers) } }) },
                               { "practice", ref("practice") }, { "nudge", ref("nudge") },
                               { "requires", listOf(ref("requirement")) }, { "prepare", listOf(ref("action")) },
                               { "goals", listOf(ref("goal"), 1, maximumGoals) },
                               { "extras", listOf(strictObject({ { "file", fileSchema(extraExtensions) }, { "label", nonEmptyText() } }, { "file", "label" }), 1, maximumExtras) } },
                             { "format", "catalog", "author", "id", "description", "minutes", "difficulty", "version", "keepsProgressFrom", "language", "title", "chapter", "order", "intro", "outro",
                               "offer", "practice", "nudge", "goals" });
    auto* rootObject = root.getDynamicObject();
    // Keywords first, for readers of the file.
    auto* ordered = new Object();
    ordered->setProperty("$schema", "https://json-schema.org/draft/2020-12/schema");
    ordered->setProperty("$id", "https://jamfoundry.app/schema/tutorial-" + juce::String(formatVersion) + ".json");
    ordered->setProperty("title", text("JamFoundry-Tutorial, Format ") + juce::String(formatVersion));
    ordered->setProperty("description", text("Erzeugt aus dem Katalog der App (--tutorial-schema). Spezifikation: docs/Tutorial-Format.md."));
    for (const auto& property : rootObject->getProperties())
        ordered->setProperty(property.name, property.value);
    ordered->setProperty("$defs", juce::var(defs));
    return juce::JSON::toString(juce::var(ordered));
}

juce::String tutorialReference(const Catalog& catalog)
{
    const auto keyText = [](const std::vector<KeySpec>& keys)
    {
        juce::StringArray parts;
        for (const auto& key : keys)
            parts.add("`" + key.name + "`" + (key.kind == KeySpec::Kind::track ? text(": Spurauswahl")
                                             : key.kind == KeySpec::Kind::text ? text(": Text")
                                                                               : ": " + key.choices.joinIntoString(", ")));
        return parts.isEmpty() ? juce::String(text("–")) : parts.joinIntoString("; ");
    };
    const auto typeText = [](const QuerySpec& spec) -> juce::String
    {
        switch (spec.type)
        {
            case ValueType::boolean: return "boolean";
            case ValueType::number: return "number";
            case ValueType::text: return "text";
            case ValueType::choice: return "choice: " + spec.choices.joinIntoString(", ");
        }
        return {};
    };
    juce::String out;
    out << text("# Tutorial-Katalog (Format ") << formatVersion << ")\n\n"
        << text("Erzeugt von `JamFoundry --tutorial-schema`. Nicht von Hand ändern: Quelle ist `src/ui/tutorial/Catalog.cpp`.\n\n")
        << text("Katalog-Revision: **") << Catalog::revision << text("** (Feld `catalog` einer Datei).\n\n");
    out << text("## Anker\n\n| Id | Schlüssel | Ort | Beschreibung |\n|---|---|---|---|\n");
    for (const auto& spec : catalog.anchors())
        out << "| `" << spec.id << "` | " << keyText(spec.keys) << " | " << spec.place << " | " << spec.description
            << (spec.shownWhen.isNotEmpty() ? text(" Nur sichtbar, wenn ") + spec.shownWhen + "." : juce::String()) << " |\n";
    out << text("\n## Abfragen\n\n| Id | Typ | Schlüssel | Beschreibung |\n|---|---|---|---|\n");
    for (const auto& spec : catalog.queries())
        out << "| `" << spec.id << "` | " << typeText(spec) << " | " << keyText(spec.keys) << " | " << spec.description << " |\n";
    out << text("\n## Aktionen\n\n| Id | Schlüssel | Beschreibung |\n|---|---|---|\n");
    for (const auto& spec : catalog.actions())
        out << "| `" << spec.id << "` | " << keyText(spec.keys) << " | " << spec.description << " |\n";
    out << text("\n## Ereignisse\n\n| Id | Schlüssel | Beschreibung |\n|---|---|---|\n");
    for (const auto& spec : catalog.events())
        out << "| `" << spec.id << "` | " << keyText(spec.keys) << " | " << spec.description << " |\n";
    return out;
}
} // namespace tutorial
