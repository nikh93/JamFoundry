#include "RecommendedPlugins.h"

namespace recommended
{
namespace
{
juce::String squeezed(const juce::String& name) { return name.removeCharacters(" -_").toLowerCase(); }
} // namespace

const std::vector<Plugin>& all()
{
    static const std::vector<Plugin> plugins {
        { "ValhallaSupermassive", "Valhalla Supermassive", "ValhallaSupermassive.vst3",
          juce::String(juce::CharPointer_UTF8("Hall und Delay, kostenlos; für den „Atmo-Hall“ der Begleitung und einige Tutorials")),
          "https://valhalladsp.com/demos-downloads/",
          juce::String(juce::CharPointer_UTF8("Supermassive steht ganz unten auf der Seite.")) },
    };
    return plugins;
}

bool offeredOnThisSystem()
{
   #if JUCE_WINDOWS || JUCE_MAC
    return true;
   #else
    return false;
   #endif
}

bool isKnown(const Plugin& plugin, const juce::Array<juce::PluginDescription>& known)
{
    for (const auto& description : known)
        if (squeezed(description.name) == squeezed(plugin.name))
            return true;
    return false;
}

juce::String findFile(const Plugin& plugin, const juce::StringArray& pluginFiles)
{
    // A path may end inside the bundle (…/X.vst3/Contents/…): every part counts.
    for (const auto& path : pluginFiles)
        for (const auto& part : juce::StringArray::fromTokens(path.replaceCharacter('\\', '/'), "/", {}))
            if (part.equalsIgnoreCase(plugin.bundle))
                return path;
    return {};
}

std::vector<Plugin> missing(const juce::Array<juce::PluginDescription>& known, const juce::StringArray& pluginFiles)
{
    std::vector<Plugin> result;
    for (const auto& plugin : all())
        if (! isKnown(plugin, known) && findFile(plugin, pluginFiles).isEmpty())
            result.push_back(plugin);
    return result;
}
} // namespace recommended
