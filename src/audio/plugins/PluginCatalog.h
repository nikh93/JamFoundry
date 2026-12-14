#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>

/** The VST3 plugins the app knows: where it looks for them, what the last scan
    found or could not load, and which plugins the user hid from the menus.
    The scan itself runs each plugin file in a child process ("--scan-vst3-all"),
    so a crashing plugin cannot take the app down. */
class PluginCatalog
{
public:
    struct Failure
    {
        juce::String file, reason;
    };
    struct ScanResult
    {
        juce::Array<juce::PluginDescription> found;
        std::vector<Failure> failures;
    };

    /** Folders searched without asking: the app folder, its "plugins" folder and the system VST3 folders. */
    [[nodiscard]] static juce::Array<juce::File> standardFolders();
    /** Every plugin file to scan: those in the standard and user folders plus imported files. */
    [[nodiscard]] juce::StringArray filesToScan() const;
    /** Those of `files` that no known plugin and no failure stands for: added since the last
        search (an update or installer that brings a plugin, a file copied into a search folder). */
    [[nodiscard]] juce::StringArray unscanned(const juce::StringArray& files) const;
    /** A chosen file inside a VST3 bundle stands for the bundle (".../X.vst3/Contents/..." → ".../X.vst3"). */
    [[nodiscard]] static juce::File bundleOf(const juce::File&);

    /** Blocking: scans the files one after another in child processes (worker thread).
        Bridged Windows plugins get more time: their first load starts Wine. */
    [[nodiscard]] static ScanResult scan(const juce::StringArray& files);
    /** Takes a scan result: the scanned files' old entries and failures are replaced. */
    void merge(const juce::StringArray& scannedFiles, const ScanResult&);

    /** A saved plugin whose file is not where it was saved - a project or preset from another
        computer or another system (C:\...\X.vst3 on a Mac): the same plugin among `known`, found by
        its VST3 class id, else by name and maker. The saved description when its file exists or
        nothing matches (the slot then reports the missing plugin as before). */
    [[nodiscard]] static juce::PluginDescription locate(const juce::PluginDescription& saved,
                                                        const juce::Array<juce::PluginDescription>& known);
    /** The same against the plugins the running app knows (see setKnownPlugins). Message thread. */
    [[nodiscard]] static juce::PluginDescription locate(const juce::PluginDescription& saved);
    /** Set by the app: where locate() finds the known plugins. Message thread; empty to forget. */
    static void setKnownPlugins(std::function<juce::Array<juce::PluginDescription>()>);

    /** Forgets an imported file or user folder (and the plugins found there). */
    void removeFile(const juce::String& file);
    void removeFolder(const juce::String& folder);
    void setHidden(const juce::PluginDescription&, bool hidden);
    [[nodiscard]] bool isHidden(const juce::PluginDescription&) const;
    /** The plugins offered in the menus (not hidden). */
    [[nodiscard]] juce::Array<juce::PluginDescription> visible() const;
    [[nodiscard]] juce::Array<juce::PluginDescription> instruments() const;

    [[nodiscard]] juce::ValueTree toValueTree() const;
    /** Also reads the plain plugin list ("vst3Catalog") of earlier versions. */
    [[nodiscard]] static PluginCatalog fromUiState(const juce::ValueTree& uiState);

    juce::StringArray folders;                // added by the user
    juce::StringArray windowsFolders;         // Linux: folders of Windows plugins, bridged with yabridge
    juce::StringArray files;                  // single imported plugin files
    juce::StringArray hidden;                 // plugin identifiers left out of the menus
    juce::Array<juce::PluginDescription> plugins;
    std::vector<Failure> failures;
    juce::String bridgeStatus;                // Linux: result of the last yabridge setup (not saved)
};
