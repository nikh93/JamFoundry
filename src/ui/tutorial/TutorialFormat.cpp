#include "TutorialFormat.h"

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
const juce::StringArray conditionTypes { "compare", "changed", "increased", "decreased", "event", "showing", "all", "any", "not", "never" };
const juce::StringArray operators { "eq", "ne", "lt", "le", "gt", "ge" };
const juce::StringArray trackByKinds { "index", "selected", "firstOfKind", "returnSlot", "added", "remembered" };
const juce::StringArray trackKinds { "audio", "drum", "midi" };
const juce::StringArray returnSlotNames { "A", "B", "C", "D" };
const juce::StringArray languages { "de" };
constexpr int minimumHoldMs = 100, maximumHoldMs = 600000;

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
    Reader(const Catalog& catalogToUse, std::vector<Diagnostic>& output) : catalog(catalogToUse), out(output) {}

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
        onlyFields(*object, "", { "$schema", "format", "id", "version", "language", "title", "chapter", "order", "intro", "outro", "requires", "prepare", "goals" });
        if (object->hasProperty("$schema") && ! object->getProperty("$schema").isString())
            error("/$schema", "wrongType", text("„$schema“ muss Text sein."));

        Tutorial tutorial;
        tutorial.id = identifier(*object, "", "id");
        tutorial.version = integer(*object, "", "version", 1, std::numeric_limits<int>::max());
        choice(*object, "", "language", languages);
        tutorial.title = string(*object, "", "title");
        tutorial.chapter = string(*object, "", "chapter");
        tutorial.order = integer(*object, "", "order", 0, std::numeric_limits<int>::max());
        tutorial.intro = string(*object, "", "intro");
        tutorial.outro = string(*object, "", "outro");
        if (const auto* list = optionalList(*object, "", "requires"))
            for (int index = 0; index < list->size(); ++index)
                if (auto need = requirement((*list)[index], "/requires/" + juce::String(index)))
                    tutorial.needs.push_back(std::move(*need));
        if (const auto* list = optionalList(*object, "", "prepare"))
            for (int index = 0; index < list->size(); ++index)
                tutorial.prepare.push_back(action((*list)[index], "/prepare/" + juce::String(index)));
        if (const auto* goals = requiredList(*object, "", "goals"))
        {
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
        return value->toString();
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
            const auto* eventObject = asObject(*eventValue, path + "/event");
            if (eventObject == nullptr)
                return std::nullopt;
            const auto id = string(*eventObject, path + "/event", "id");
            const auto* spec = catalog.event(id);
            if (spec == nullptr)
            {
                if (id.isNotEmpty())
                    error(path + "/event/id", "unknownEvent", text("Unbekanntes Ereignis „") + id + text("“."));
                return std::nullopt;
            }
            const auto selection = keys(*eventObject, path + "/event", spec->keys);
            if (! selection.has_value())
                return std::nullopt;
            return when::event(Catalog::runtimeEvent(*spec, *selection), count);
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
        const auto reason = string(*object, path, "reason");
        const auto* check = field(*object, path, "check");
        auto parsed = check != nullptr ? condition(*check, path + "/check") : std::nullopt;
        if (! parsed.has_value())
            return std::nullopt;
        return Requirement { std::move(*parsed), reason };
    }

    // Goals and steps ------------------------------------------------------------
    Goal goal(const juce::var& value, const juce::String& path)
    {
        Goal result;
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return result;
        onlyFields(*object, path, { "id", "title", "text", "optional", "baseline", "tips", "done", "requires", "remember", "steps" });
        result.id = identifier(*object, path, "id");
        result.title = string(*object, path, "title");
        result.text = string(*object, path, "text");
        result.optional = boolean(*object, path, "optional");
        result.beginsWhenCurrent = choice(*object, path, "baseline", goalBaselines) == "goalCurrent";
        if (const auto* tips = optionalList(*object, path, "tips"))
            for (int index = 0; index < tips->size(); ++index)
            {
                const auto& tip = (*tips)[index];
                const auto tipPath = path + "/tips/" + juce::String(index);
                if (! tip.isString())
                    error(tipPath, "wrongType", text("Ein Tipp muss Text sein."));
                else if (tip.toString().trim().isEmpty())
                    error(tipPath, "emptyText", text("Ein Tipp darf nicht leer sein."));
                else
                    result.tips.push_back(tip.toString());
            }
        if (const auto* done = field(*object, path, "done"))
            if (auto parsed = condition(*done, path + "/done"))
                result.done = std::move(*parsed);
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
            for (int index = 0; index < steps->size(); ++index)
                result.walkthrough.push_back(step((*steps)[index], path + "/steps/" + juce::String(index)));
        if (result.tips.empty() && result.walkthrough.empty())
            warning(path, "noHelp", text("Das Ziel hat weder Tipps noch Schritte: wer hängt, bekommt keine Hilfe."));
        return result;
    }

    Hint step(const juce::var& value, const juce::String& path)
    {
        Hint hint;
        const auto* object = asObject(value, path);
        if (object == nullptr)
            return hint;
        onlyFields(*object, path, { "anchor", "say", "advance", "before", "skipIf" });
        if (object->hasProperty("anchor"))
        {
            const AnchorSpec* spec = nullptr;
            if (auto ref = anchor(object->getProperty("anchor"), path + "/anchor", &spec))
            {
                hint.anchor = std::move(*ref);
                hint.route = spec->route;
            }
        }
        hint.caption = string(*object, path, "say");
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
    std::vector<Diagnostic>& out;
    std::set<juce::String> rememberedNames;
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
juce::var nonEmptyText() { return object({ { "type", "string" }, { "minLength", 1 } }); }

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

juce::var identifierSchema() { return object({ { "type", "string" }, { "pattern", "^[A-Za-z][A-Za-z0-9]*(-[A-Za-z0-9]+)*$" } }); }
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

Loaded parseTutorial(const juce::String& json, const Catalog& catalog)
{
    Loaded loaded;
    juce::var root;
    const auto parsed = juce::JSON::parse(json, root);
    if (parsed.failed())
    {
        loaded.diagnostics.push_back({ Diagnostic::Severity::error, "", "invalidJson", text("Kein gültiges JSON: ") + parsed.getErrorMessage() });
        return loaded;
    }
    DuplicateKeys(json, loaded.diagnostics).run();
    Reader reader(catalog, loaded.diagnostics);
    auto tutorial = reader.read(root);
    if (loaded.errors() == 0)
        loaded.tutorial = std::move(tutorial);
    return loaded;
}

Loaded loadTutorial(const juce::File& file, const Catalog& catalog)
{
    if (! file.existsAsFile())
    {
        Loaded loaded;
        loaded.diagnostics.push_back({ Diagnostic::Severity::error, "", "fileNotFound", text("Datei nicht gefunden: ") + file.getFullPathName() });
        return loaded;
    }
    return parseTutorial(file.loadFileAsString(), catalog);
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

    defs->setProperty("requirement", strictObject({ { "check", ref("condition") }, { "reason", nonEmptyText() } }, { "check", "reason" }));
    defs->setProperty("advance", object({ { "oneOf", array({
        strictObject({ { "on", object({ { "const", "click" } }) } }, { "on" }),
        strictObject({ { "on", object({ { "const", "next" } }) } }, { "on" }),
        strictObject({ { "on", object({ { "const", "goalDone" } }) } }, { "on" }),
        strictObject({ { "on", object({ { "const", "condition" } }) }, { "until", ref("condition") } }, { "on", "until" }),
        strictObject({ { "on", object({ { "const", "time" } }) }, { "ms", object({ { "type", "integer" }, { "minimum", minimumHoldMs }, { "maximum", maximumHoldMs } }) } }, { "on", "ms" }) }) } }));
    defs->setProperty("step", strictObject({ { "anchor", ref("anchor") }, { "say", nonEmptyText() }, { "advance", ref("advance") },
                                             { "before", listOf(ref("action")) }, { "skipIf", ref("condition") } },
                                           { "say", "advance" }));
    defs->setProperty("remember", strictObject({ { "name", identifierSchema() }, { "track", ref("trackSelection") } }, { "name", "track" }));
    defs->setProperty("goal", strictObject({ { "id", identifierSchema() }, { "title", nonEmptyText() }, { "text", nonEmptyText() },
                                             { "optional", object({ { "type", "boolean" } }) }, { "baseline", object({ { "enum", array(goalBaselines) } }) },
                                             { "tips", listOf(nonEmptyText()) }, { "done", ref("condition") }, { "requires", listOf(ref("requirement")) },
                                             { "remember", listOf(ref("remember")) }, { "steps", listOf(ref("step")) } },
                                           { "id", "title", "text", "optional", "baseline", "done" }));

    auto root = strictObject({ { "$schema", object({ { "type", "string" } }) },
                               { "format", object({ { "const", formatVersion } }) },
                               { "id", identifierSchema() },
                               { "version", object({ { "type", "integer" }, { "minimum", 1 } }) },
                               { "language", object({ { "enum", array(languages) } }) },
                               { "title", nonEmptyText() }, { "chapter", nonEmptyText() },
                               { "order", object({ { "type", "integer" }, { "minimum", 0 } }) },
                               { "intro", nonEmptyText() }, { "outro", nonEmptyText() },
                               { "requires", listOf(ref("requirement")) }, { "prepare", listOf(ref("action")) },
                               { "goals", listOf(ref("goal")) } },
                             { "format", "id", "version", "language", "title", "chapter", "order", "intro", "outro", "goals" });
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
        << text("Erzeugt von `JamFoundry --tutorial-schema`. Nicht von Hand ändern: Quelle ist `src/ui/tutorial/Catalog.cpp`.\n\n");
    out << text("## Anker\n\n| Id | Schlüssel | Ort | Beschreibung |\n|---|---|---|---|\n");
    for (const auto& spec : catalog.anchors())
        out << "| `" << spec.id << "` | " << keyText(spec.keys) << " | " << spec.place << " | " << spec.description << " |\n";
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
