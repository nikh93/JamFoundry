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

/** A separate profile (--profile=<folder>, set once at start before anything reads a path):
    settings, log, caches and the documents folder all live in it, so automated runs never
    touch the user's own. Empty: the usual places. */
inline juce::File& profileFolderStorage()
{
    static juce::File folder;
    return folder;
}
inline void setProfileFolder(const juce::File& folder) { profileFolderStorage() = folder; }
[[nodiscard]] inline juce::File profileFolder() { return profileFolderStorage(); }

/** Settings, log and caches: %APPDATA%\JamFoundry on Windows, ~/.config/JamFoundry on Linux,
    ~/Library/Application Support/JamFoundry on macOS (with a profile: the profile folder). */
inline juce::File dataFolder()
{
    if (profileFolder() != juce::File())
        return profileFolder();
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

/** Documents/JamFoundry: the model folder and new projects (with a profile: its "Documents"). */
inline juce::File documentsFolder()
{
    if (profileFolder() != juce::File())
        return profileFolder().getChildFile("Documents");
    return folderIn(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory));
}

inline const juce::Identifier projectType { "JamFoundryProject" };

inline bool isProject(const juce::ValueTree& tree)
{
    return tree.hasType(projectType);
}
} // namespace apppaths
