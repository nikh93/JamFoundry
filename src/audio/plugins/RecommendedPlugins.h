#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

/** Free plugins JamFoundry recommends but may not ship (their licence forbids
    redistribution). At start the app checks whether they are installed and
    otherwise offers their download page in a bar ("Plugins installieren"). */
namespace recommended
{
struct Plugin
{
    juce::String name;   // as the VST3 reports it, e.g. "ValhallaSupermassive"
    juce::String title;  // for people, e.g. "Valhalla Supermassive"
    juce::String bundle; // file or folder name in a VST3 folder
    juce::String purpose;
    juce::String url;    // the maker's download page
    juce::String where;  // where it is on that page
};

/** Every recommended plugin. */
[[nodiscard]] const std::vector<Plugin>& all();

/** Whether this system gets the offer: Windows and macOS (the plugins have no Linux build). */
[[nodiscard]] bool offeredOnThisSystem();

/** The catalog knows it (by name, spaces and case ignored). */
[[nodiscard]] bool isKnown(const Plugin&, const juce::Array<juce::PluginDescription>& known);

/** A file of it lies in the searched folders, scanned or not; empty when there is none. */
[[nodiscard]] juce::String findFile(const Plugin&, const juce::StringArray& pluginFiles);

/** The plugins neither known to the catalog nor lying in the searched folders. */
[[nodiscard]] std::vector<Plugin> missing(const juce::Array<juce::PluginDescription>& known, const juce::StringArray& pluginFiles);
} // namespace recommended
