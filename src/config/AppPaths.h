#pragma once

#include <juce_data_structures/juce_data_structures.h>

/** Folder names of the app and the type of its project files. */
namespace apppaths
{
inline const juce::String appName { "JamFoundry" };

/** The app's folder inside `parent` (settings and log in AppData, see AppSettings). */
inline juce::File folderIn(const juce::File& parent)
{
    return parent.getChildFile(appName);
}

/** Settings, log and caches: %APPDATA%\JamFoundry on Windows, ~/.config/JamFoundry on Linux,
    ~/Library/Application Support/JamFoundry on macOS. */
inline juce::File dataFolder()
{
    const auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    return folderIn(base.getChildFile("Application Support")); // userApplicationDataDirectory is ~/Library there
   #else
    return folderIn(base);
   #endif
}

/** The folder of the running program: next to JamFoundry.exe, the AppImage's usr/bin, or
    Contents/MacOS inside the macOS app bundle. */
inline juce::File programFolder()
{
    return juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
}

/** The macOS app bundle (JamFoundry.app), or an empty File elsewhere and for a bare executable. */
inline juce::File appBundle()
{
   #if JUCE_MAC
    const auto bundle = juce::File::getSpecialLocation(juce::File::currentApplicationFile);
    if (bundle.hasFileExtension("app") && bundle.isDirectory())
        return bundle;
   #endif
    return {};
}

/** Where the package keeps the shipped files (resources/, licences, ffmpeg): next to the
    program, or Contents/Resources in the macOS app bundle. */
inline juce::File packageFolder()
{
    if (const auto bundle = appBundle(); bundle != juce::File())
        return bundle.getChildFile("Contents").getChildFile("Resources");
    return programFolder();
}

/** The shipped VST3 plugins: next to the program (and in its "plugins" folder), or
    Contents/PlugIns in the macOS app bundle. */
inline juce::Array<juce::File> bundledPluginFolders()
{
    if (const auto bundle = appBundle(); bundle != juce::File())
        return { bundle.getChildFile("Contents").getChildFile("PlugIns") };
    return { programFolder(), programFolder().getChildFile("plugins") };
}

/** Documents/JamFoundry: the model folder and new projects. */
inline juce::File documentsFolder()
{
    return folderIn(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory));
}

inline const juce::Identifier projectType { "JamFoundryProject" };

inline bool isProject(const juce::ValueTree& tree)
{
    return tree.hasType(projectType);
}
} // namespace apppaths
