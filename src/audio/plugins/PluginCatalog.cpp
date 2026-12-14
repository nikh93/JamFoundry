#include "PluginCatalog.h"

#include "WindowsPluginBridge.h"
#include "config/AppPaths.h"

namespace
{
juce::String utf8(const char* text) { return juce::String(juce::CharPointer_UTF8(text)); }

bool isInside(const juce::String& file, const juce::String& folder)
{
    return juce::File(file).isAChildOf(juce::File(folder));
}
} // namespace

juce::Array<juce::File> PluginCatalog::standardFolders()
{
    // The shipped plugins first: next to the exe, or Contents/PlugIns in the macOS app bundle.
    auto folders = apppaths::bundledPluginFolders();
   #if JUCE_WINDOWS
    folders.addArray({ juce::File("C:/Program Files/Common Files/VST3"),
                       juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("VST3") });
   #elif JUCE_MAC
    // The system-wide and the user's own VST3 folder.
    folders.addArray({ juce::File("/Library/Audio/Plug-Ins/VST3"),
                       juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins/VST3") });
   #else
    // ~/.vst3 includes ~/.vst3/yabridge with the bridged Windows plugins.
    folders.addArray({ juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile(".vst3"),
                       juce::File("/usr/lib/vst3"), juce::File("/usr/local/lib/vst3") });
   #endif
    return folders;
}

juce::StringArray PluginCatalog::filesToScan() const
{
    juce::FileSearchPath paths;
    for (const auto& directory : standardFolders())
        if (directory.isDirectory())
            paths.add(directory);
    for (const auto& folder : folders)
        if (juce::File(folder).isDirectory())
            paths.add(juce::File(folder));
    juce::StringArray result;
   #if JUCE_PLUGINHOST_VST3
    result = juce::VST3PluginFormat().searchPathsForPlugins(paths, true, false);
   #endif
    // The app folder is searched with its subfolders, so its "plugins" folder turns up twice.
    result.removeDuplicates(true);
    for (const auto& file : files)
        if (juce::File(file).exists())
            result.addIfNotAlreadyThere(file);
    // Linux: the shipped Windows plugins only run through their yabridge bridges.
    if (windowsbridge::isSupportedPlatform())
        for (int index = result.size(); --index >= 0;)
            if (juce::File(result[index]).isAChildOf(windowsbridge::bundledPluginFolder()))
                result.remove(index);
    return result;
}

juce::StringArray PluginCatalog::unscanned(const juce::StringArray& files) const
{
    // A description may name the bundle or a file inside it: both stand for the bundle.
    juce::Array<juce::File> known;
    for (const auto& description : plugins)
        known.addIfNotAlreadyThere(bundleOf(juce::File(description.fileOrIdentifier)));
    for (const auto& failure : failures)
        known.addIfNotAlreadyThere(bundleOf(juce::File(failure.file)));
    juce::StringArray result;
    for (const auto& file : files)
        if (! known.contains(bundleOf(juce::File(file))))
            result.add(file);
    return result;
}

namespace
{
std::function<juce::Array<juce::PluginDescription>()>& knownPlugins()
{
    static std::function<juce::Array<juce::PluginDescription>()> source;
    return source;
}
} // namespace

juce::PluginDescription PluginCatalog::locate(const juce::PluginDescription& saved, const juce::Array<juce::PluginDescription>& known)
{
    // ".vst3" may be a folder (bundle) or a file; an absolute path of another system is never there.
    if (juce::File::isAbsolutePath(saved.fileOrIdentifier) && juce::File(saved.fileOrIdentifier).exists())
        return saved;
    const auto available = [](const juce::PluginDescription& d) { return juce::File::isAbsolutePath(d.fileOrIdentifier) && juce::File(d.fileOrIdentifier).exists(); };
    // The VST3 class id is the same on every system; the name may differ in case or edition.
    if (saved.uniqueId != 0)
        for (const auto& candidate : known)
            if (candidate.pluginFormatName == saved.pluginFormatName && candidate.uniqueId == saved.uniqueId && available(candidate))
                return candidate;
    for (const auto& candidate : known)
        if (candidate.pluginFormatName == saved.pluginFormatName && candidate.name.equalsIgnoreCase(saved.name)
            && candidate.manufacturerName.equalsIgnoreCase(saved.manufacturerName) && available(candidate))
            return candidate;
    return saved;
}

juce::PluginDescription PluginCatalog::locate(const juce::PluginDescription& saved)
{
    const auto& source = knownPlugins();
    return source ? locate(saved, source()) : saved;
}

void PluginCatalog::setKnownPlugins(std::function<juce::Array<juce::PluginDescription>()> source)
{
    knownPlugins() = std::move(source);
}

juce::File PluginCatalog::bundleOf(const juce::File& file)
{
    for (auto parent = file.getParentDirectory(); parent != parent.getParentDirectory(); parent = parent.getParentDirectory())
        if (parent.isDirectory() && parent.hasFileExtension("vst3"))
            return parent;
    return file;
}

PluginCatalog::ScanResult PluginCatalog::scan(const juce::StringArray& filesToRead)
{
    ScanResult result;
    const auto executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName();
    for (const auto& file : filesToRead)
    {
        const auto report = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("ton-plugin-scan", ".xml");
        juce::ChildProcess child;
        juce::String reason;
        if (! child.start(juce::StringArray { executable, "--scan-vst3-all", file, report.getFullPathName() }))
            reason = utf8("Der Scanner ließ sich nicht starten.");
        else if (! child.waitForProcessToFinish(windowsbridge::isBridged(file) ? 180000 : 30000))
            reason = utf8("Keine Antwort – das Plugin hängt beim Laden.");
        else if (const auto xml = juce::XmlDocument::parse(report); xml == nullptr)
            reason = utf8("Das Plugin ist beim Laden abgestürzt.");
        else
        {
            const auto before = result.found.size();
            for (auto* item = xml->getFirstChildElement(); item != nullptr; item = item->getNextElement())
                if (juce::PluginDescription description; description.loadFromXml(*item))
                    result.found.add(description);
            if (result.found.size() == before)
                reason = utf8("Kein ladbares VST3-Plugin (falsche Architektur, fehlende Dateien oder kein Plugin).");
        }
        child.kill();
        report.deleteFile();
        if (reason.isNotEmpty())
            result.failures.push_back({ file, reason });
    }
    return result;
}

void PluginCatalog::merge(const juce::StringArray& scannedFiles, const ScanResult& result)
{
    const auto scanned = [&scannedFiles](const juce::String& file) { return scannedFiles.contains(file); };
    plugins.removeIf([&scanned](const juce::PluginDescription& description) { return scanned(description.fileOrIdentifier); });
    failures.erase(std::remove_if(failures.begin(), failures.end(), [&scanned](const Failure& failure) { return scanned(failure.file); }),
                   failures.end());
    for (const auto& description : result.found)
        plugins.add(description);
    failures.insert(failures.end(), result.failures.begin(), result.failures.end());
}

void PluginCatalog::removeFile(const juce::String& file)
{
    files.removeString(file);
    merge({ file }, {});
}

void PluginCatalog::removeFolder(const juce::String& folder)
{
    folders.removeString(folder);
    plugins.removeIf([&](const juce::PluginDescription& d) { return isInside(d.fileOrIdentifier, folder) && ! files.contains(d.fileOrIdentifier); });
    failures.erase(std::remove_if(failures.begin(), failures.end(), [&](const Failure& f) { return isInside(f.file, folder) && ! files.contains(f.file); }),
                   failures.end());
}

void PluginCatalog::setHidden(const juce::PluginDescription& description, bool hide)
{
    const auto id = description.createIdentifierString();
    if (hide)
        hidden.addIfNotAlreadyThere(id);
    else
        hidden.removeString(id);
}

bool PluginCatalog::isHidden(const juce::PluginDescription& description) const
{
    return hidden.contains(description.createIdentifierString());
}

juce::Array<juce::PluginDescription> PluginCatalog::visible() const
{
    juce::Array<juce::PluginDescription> result;
    for (const auto& description : plugins)
        if (! isHidden(description))
            result.add(description);
    return result;
}

juce::Array<juce::PluginDescription> PluginCatalog::instruments() const
{
    auto result = visible();
    result.removeIf([](const juce::PluginDescription& d) { return ! d.isInstrument; });
    return result;
}

juce::ValueTree PluginCatalog::toValueTree() const
{
    juce::ValueTree tree("pluginCatalog");
    const auto addStrings = [&tree](const char* type, const juce::StringArray& values)
    {
        juce::ValueTree list(type);
        for (const auto& value : values)
            list.appendChild(juce::ValueTree("item").setProperty("value", value, nullptr), nullptr);
        tree.appendChild(list, nullptr);
    };
    addStrings("folders", folders);
    addStrings("windowsFolders", windowsFolders);
    addStrings("files", files);
    addStrings("hidden", hidden);
    juce::ValueTree list("plugins");
    for (const auto& description : plugins)
        if (const auto xml = description.createXml())
            list.appendChild(juce::ValueTree::fromXml(*xml), nullptr);
    tree.appendChild(list, nullptr);
    juce::ValueTree failed("failures");
    for (const auto& failure : failures)
        failed.appendChild(juce::ValueTree("failure").setProperty("file", failure.file, nullptr).setProperty("reason", failure.reason, nullptr), nullptr);
    tree.appendChild(failed, nullptr);
    return tree;
}

PluginCatalog PluginCatalog::fromUiState(const juce::ValueTree& uiState)
{
    PluginCatalog catalog;
    const auto readPlugins = [&catalog](const juce::ValueTree& list)
    {
        for (const auto& item : list)
            if (const auto xml = item.createXml())
                if (juce::PluginDescription description; description.loadFromXml(*xml))
                    catalog.plugins.add(description);
    };
    const auto tree = uiState.getChildWithName("pluginCatalog");
    if (! tree.isValid())
    {
        readPlugins(uiState.getChildWithName("vst3Catalog"));
        return catalog;
    }
    const auto readStrings = [&tree](const char* type, juce::StringArray& into)
    {
        for (const auto& item : tree.getChildWithName(type))
            if (const auto value = item.getProperty("value").toString(); value.isNotEmpty())
                into.addIfNotAlreadyThere(value);
    };
    readStrings("folders", catalog.folders);
    readStrings("windowsFolders", catalog.windowsFolders);
    readStrings("files", catalog.files);
    readStrings("hidden", catalog.hidden);
    readPlugins(tree.getChildWithName("plugins"));
    for (const auto& item : tree.getChildWithName("failures"))
        catalog.failures.push_back({ item.getProperty("file").toString(), item.getProperty("reason").toString() });
    return catalog;
}
