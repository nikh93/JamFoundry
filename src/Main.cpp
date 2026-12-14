#include <cstdio>

#include <juce_gui_extra/juce_gui_extra.h>

#include "ui/MainComponent.h"
#include "automation/McpServer.h"
#include "automation/UiDriver.h"
#include "config/AppPaths.h"
#include "config/SingleInstance.h"
#include "ui/tutorial/TutorialFormat.h"
#include "ui/tutorial/TutorialManager.h"
#include "daw/ArrangementController.h"
#include "ui/tutorial/TutorialPackage.h"
#include "audio/plugins/PluginInstrument.h"
#include "audio/setup/SimulatedDevices.h"
#include "../tests/PluginHostChecks.h"
#include "../tests/NamPedalChecks.h"
#include "../tests/RigChecks.h"
#include "../tests/RigAudioChecks.h"
#include "../tests/DrumInstrumentChecks.h"
#include "../tests/ChainRoutingChecks.h"

class JamFoundryApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "JamFoundry"; }
    const juce::String getApplicationVersion() override { return JAMFOUNDRY_VERSION; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise(const juce::String& commandLine) override
    {
        // A normal start (no switch but --setup; a project or tutorial file is fine) runs once per
        // user. The diagnostic modes, the plugin scanner ("--scan-vst3-all") and agents start freely.
        auto words = juce::StringArray::fromTokens(commandLine, true);
        // A --profile run is an instance of its own (per profile folder); --simulated-audio changes nothing here.
        auto normalStart = true;
        juce::String profile;
        int others = 0;
        for (const auto& word : words)
        {
            const auto arg = word.unquoted();
            if (arg.startsWith("--profile="))
                profile = juce::File::getCurrentWorkingDirectory().getChildFile(arg.fromFirstOccurrenceOf("=", false, false).unquoted()).getFullPathName();
            else if (arg != "--simulated-audio" && (++others > 1 || (arg.startsWith("--") && arg != "--setup")))
                normalStart = false;
        }
        if (! normalStart)
        {
            start(commandLine);
            return;
        }
        instance = std::make_unique<SingleInstance>(profile);
        if (instance->claim())
        {
            listenToSecondStarts();
            start(commandLine);
            return;
        }
        askAboutRunningInstance(commandLine);
    }

    /** Another JamFoundry runs: end it (it saves as on every quit) and start here, or leave it. */
    void askAboutRunningInstance(const juce::String& commandLine)
    {
        // The window that sets the app's look does not exist yet.
        dialogLook = std::make_unique<nam::ui::StudioLookAndFeel>();
        juce::LookAndFeel::setDefaultLookAndFeel(dialogLook.get());
        auto options = juce::MessageBoxOptions()
                           .withIconType(juce::MessageBoxIconType::QuestionIcon)
                           .withTitle(juce::String::fromUTF8("JamFoundry läuft bereits"))
                           .withMessage(juce::String::fromUTF8("JamFoundry ist schon geöffnet. Soll die laufende Instanz beendet "
                                                               "und JamFoundry hier neu gestartet werden?\n\nDas offene Projekt und der "
                                                               "Sound dort werden wie beim normalen Beenden gespeichert."))
                           .withButton(juce::String::fromUTF8("Alte Instanz beenden"))
                           .withButton(juce::String::fromUTF8("Abbrechen"));
        juce::AlertWindow::showAsync(options, [this, commandLine](int button)
        {
            if (button != 1)
            {
                instance->send("front");   // the running one comes to the front instead
                quit();
                return;
            }
            instance->send("quit");
            waitForOtherToEnd(commandLine, juce::Time::getMillisecondCounter() + 30000);
        });
    }

    void waitForOtherToEnd(const juce::String& commandLine, juce::uint32 deadline)
    {
        if (instance->claim())
        {
            juce::LookAndFeel::setDefaultLookAndFeel(nullptr);   // the main window brings its own
            listenToSecondStarts();
            start(commandLine);
            return;
        }
        if (juce::Time::getMillisecondCounter() > deadline)
        {
            juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                             .withIconType(juce::MessageBoxIconType::WarningIcon)
                                             .withTitle(juce::String::fromUTF8("JamFoundry läuft bereits"))
                                             .withMessage(juce::String::fromUTF8("Die laufende Instanz hat sich nicht beendet. "
                                                                                 "Bitte schließe sie selbst und starte JamFoundry dann erneut."))
                                             .withButton("OK"),
                                         [](int) { quit(); });
            return;
        }
        juce::Timer::callAfterDelay(250, [this, commandLine, deadline] { waitForOtherToEnd(commandLine, deadline); });
    }

    void listenToSecondStarts()
    {
        instance->onQuitRequested = [this] { systemRequestedQuit(); };
        instance->onFrontRequested = [this]
        {
            if (mainWindow == nullptr)
                return;
            if (mainWindow->isMinimised())
                mainWindow->setMinimised(false);
            mainWindow->toFront(true);
        };
    }

    void start(const juce::String& commandLine)
    {
        auto args = juce::StringArray::fromTokens(commandLine, true);
        for (auto& arg : args) arg=arg.unquoted();
        // A separate profile (--profile=folder): settings, log and documents of this run stay in it.
        // Before anything else reads a path.
        for (const auto& arg : args)
            if (arg.startsWith("--profile="))
            {
                const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile(arg.fromFirstOccurrenceOf("=", false, false).unquoted());
                folder.createDirectory();
                apppaths::setProfileFolder(folder);
            }
        windowsbridge::prepareEnvironment();
        if (args.size()==3 && args[0]=="--rig-audio-test")
        {
            setApplicationReturnValue(runRigAudioChecks(juce::File(args[1]),juce::File(args[2])));
            quit(); return;
        }
        // Tutorial files without a window: the schema and the catalog reference (--tutorial-schema=folder),
        // a check of a file or a folder of files (--tutorial-check=path [--tutorial-report=file]; exit 1 on errors).
        const auto argument = [&args](const juce::String& name) -> juce::String
        {
            for (const auto& arg : args)
                if (arg.startsWith(name + "="))
                    return arg.fromFirstOccurrenceOf("=", false, false).unquoted();
            return {};
        };
        // Every value of a switch given more than once (--tutorial-pack takes several files).
        const auto arguments = [&args](const juce::String& name)
        {
            juce::StringArray values;
            for (const auto& arg : args)
                if (arg.startsWith(name + "="))
                    values.add(arg.fromFirstOccurrenceOf("=", false, false).unquoted());
            return values;
        };
        if (const auto folder = argument("--tutorial-schema"); folder.isNotEmpty())
        {
            const auto target = juce::File::getCurrentWorkingDirectory().getChildFile(folder);
            target.createDirectory();
            const auto schemaOk = target.getChildFile("tutorial-" + juce::String(tutorial::formatVersion) + ".schema.json").replaceWithText(tutorial::tutorialSchema());
            const auto referenceOk = target.getChildFile("Tutorial-Katalog.md").replaceWithText(tutorial::tutorialReference());
            setApplicationReturnValue(schemaOk && referenceOk ? 0 : 1);
            quit(); return;
        }
        // The language of --tutorial-check, --tutorial-preview, --tutorial-verify and --tutorial (a translation must exist).
        const auto tutorialLanguage = argument("--tutorial-language");
        if (const auto path = argument("--tutorial-check"); path.isNotEmpty())
        {
            // "manual" sections are checked against the handbook (run from the project folder or beside resources/).
            const auto here = juce::File::getCurrentWorkingDirectory();
            for (const auto& handbook : { here.getChildFile("resources/Handbuch.md"), here.getChildFile("docs/Arrangement.md") })
                if (handbook.existsAsFile())
                {
                    tutorial::setHandbook(handbook);
                    break;
                }
            const auto target = juce::File::getCurrentWorkingDirectory().getChildFile(path);
            juce::Array<juce::File> files;
            if (target.isDirectory())
            {
                // The files the app would read there (one folder down too), and packages.
                files = tutorial::TutorialManager::filesIn(target);
                files.addArray(target.findChildFiles(juce::File::findFiles, false, juce::String("*") + tutorial::packageSuffix));
            }
            else
                files.add(target);
            files.sort();
            juce::Array<juce::var> reports;
            auto errors = 0;
            const juce::TemporaryFile scratch;
            for (const auto& file : files)
            {
                if (tutorial::isTutorialPackage(file))
                {
                    // A package: unpacked and every tutorial in it checked with everything it names (translations included).
                    const auto set = tutorial::readPackages(file, scratch.getFile());
                    errors += juce::jmax(set.errors(), set.ok() ? 0 : 1);
                    reports.add(tutorial::packageSetReport(file, set));
                    continue;
                }
                const auto loaded = tutorial::loadTutorial(file, tutorial::Catalog::instance(), tutorialLanguage);
                errors += loaded.errors();
                reports.add(tutorial::checkReport(file, loaded));
            }
            scratch.getFile().deleteRecursively();
            auto* result = new juce::DynamicObject();
            result->setProperty("format", tutorial::formatVersion);
            result->setProperty("valid", errors == 0 && ! files.isEmpty());
            result->setProperty("files", reports);
            const auto json = juce::JSON::toString(juce::var(result));
            if (const auto report = argument("--tutorial-report"); report.isNotEmpty())
                juce::File::getCurrentWorkingDirectory().getChildFile(report).replaceWithText(json);
            std::fputs(json.toRawUTF8(), stdout);
            std::fputs("\n", stdout);
            std::fflush(stdout);
            setApplicationReturnValue(errors == 0 && ! files.isEmpty() ? 0 : 1);
            quit(); return;
        }
        // Sharing tutorials: a checked file packed with everything it names (--tutorial-pack=file [--tutorial-out=folder]),
        // and a file or package imported into the user's tutorial folder, as the menu does (--tutorial-import=path).
        // Both print a report like --tutorial-check (and write it with --tutorial-report=file); exit 1 on errors.
        const auto packOrImport = [&](const juce::StringArray& paths, bool install)
        {
            const auto here = juce::File::getCurrentWorkingDirectory();
            for (const auto& handbook : { here.getChildFile("resources/Handbuch.md"), here.getChildFile("docs/Arrangement.md") })
                if (handbook.existsAsFile())
                {
                    tutorial::setHandbook(handbook);
                    break;
                }
            juce::Array<juce::File> sources;
            for (const auto& path : paths)
                sources.add(here.getChildFile(path));
            const juce::TemporaryFile scratch;
            const auto set = tutorial::readPackages(sources, scratch.getFile());
            auto report = tutorial::packageSetReport(sources.getFirst(), set);
            auto result = juce::Result::fail(tutorial::text("Das Paket hat Fehler."));
            if (set.ok())
            {
                // Per tutorial: a single one reports at the top, several in "tutorials".
                const auto each = [&report, &set](const std::function<void(juce::DynamicObject&, const tutorial::Package&)>& add)
                {
                    if (auto* list = report.getProperty("tutorials", {}).getArray())
                    {
                        for (int index = 0; index < list->size() && index < static_cast<int>(set.tutorials.size()); ++index)
                            add(*(*list)[index].getDynamicObject(), set.tutorials[static_cast<size_t>(index)]);
                    }
                    else
                        add(*report.getDynamicObject(), set.tutorials.front());
                };
                if (install)
                {
                    auto options = AppSettings::defaultOptions();
                    const auto folder = options.getDefaultFile().getParentDirectory().getChildFile("tutorials");
                    result = tutorial::installPackages(set, folder);
                    each([&folder](juce::DynamicObject& object, const tutorial::Package& package)
                         { object.setProperty("installed", tutorial::installedFolder(folder, package.id).getFullPathName()); });
                }
                else
                {
                    const auto out = argument("--tutorial-out").isNotEmpty() ? here.getChildFile(argument("--tutorial-out"))
                                                                            : sources.getFirst().getParentDirectory();
                    // One tutorial: named by its id. Several: by the folder they came from, else "<author>.bundle".
                    juce::String name = set.tutorials.front().id;
                    if (set.tutorials.size() > 1 || set.title.isNotEmpty())
                        name = sources.size() == 1 && sources.getFirst().isDirectory() ? sources.getFirst().getFileName()
                                                                                       : set.tutorials.front().id.upToFirstOccurrenceOf(".", false, false) + ".bundle";
                    const auto archive = out.getChildFile(name + tutorial::packageSuffix);
                    result = tutorial::writePackages(set, archive);
                    report.getDynamicObject()->setProperty("package", archive.getFullPathName());
                }
            }
            scratch.getFile().deleteRecursively();
            if (result.failed())
                report.getDynamicObject()->setProperty("error", result.getErrorMessage());
            report.getDynamicObject()->setProperty("valid", result.wasOk());
            const auto json = juce::JSON::toString(report);
            if (const auto file = argument("--tutorial-report"); file.isNotEmpty())
                here.getChildFile(file).replaceWithText(json);
            std::fputs(json.toRawUTF8(), stdout);
            std::fputs("\n", stdout);
            std::fflush(stdout);
            return result.wasOk() ? 0 : 1;
        };
        if (const auto paths = arguments("--tutorial-pack"); ! paths.isEmpty())
        {
            setApplicationReturnValue(packOrImport(paths, false));
            quit(); return;
        }
        if (const auto paths = arguments("--tutorial-import"); ! paths.isEmpty())
        {
            setApplicationReturnValue(packOrImport(paths, true));
            quit(); return;
        }
        if (args.size()==3 && args[0]=="--rig-test")
        {
            setApplicationReturnValue(runRigChecks(juce::File(args[1]),juce::File(args[2])));
            quit(); return;
        }
        // Device-free integration checks for the independent pedal slot.
        if (args.size()==3 && args[0]=="--nam-pedal-test")
        {
            setApplicationReturnValue(runNamPedalChecks(juce::File(args[1]),juce::File(args[2])));
            quit(); return;
        }
        if (args.size()==3 && args[0]=="--vst3-test")
        {
            setApplicationReturnValue(runPluginHostChecks(juce::File(args[1]),juce::File(args[2])));
            quit(); return;
        }
        if (args.size()==4 && args[0]=="--chain-routing-test")
        {
            setApplicationReturnValue(runChainRoutingChecks(juce::File(args[1]),juce::File(args[2]),juce::File(args[3])));
            quit(); return;
        }
        if (args.size()==3 && args[0]=="--drum-instrument-test")
        {
            setApplicationReturnValue(runDrumInstrumentChecks(juce::File(args[1]),juce::File(args[2])));
            quit(); return;
        }
        if (args.size()==3 && args[0]=="--scan-vst3-all")
        {
            juce::XmlElement report("plugins");
            for (const auto& description : Vst3Slot::scanFile(juce::File(args[1])))
                report.addChildElement(description.createXml().release());
            report.writeTo(juce::File(args[2]));
            quit(); return;
        }
        // The setup assistant on simulated devices: to try it (--setup-demo), for pictures of its steps
        // (--setup-preview=folder) or of the closing animation after "Einrichtung überspringen" (--intro-preview=folder).
        const auto setupPreview = argument("--setup-preview").isNotEmpty();
        const auto introPreview = argument("--intro-preview").isNotEmpty();
        const auto setupDemo = args.size() == 1 && args[0] == "--setup-demo";
        // A tutorial: started directly (--tutorial=id or file), or its walkthroughs as pictures (--tutorial-preview=folder [--tutorial-file=file]).
        // Checks in the real app on simulated devices: every catalog anchor through its route (--tutorial-anchors=folder),
        // every goal's solution with synthetic input (--tutorial-verify=folder [--tutorial-file=file]); exit 1 on failures.
        const auto tutorialPreview = argument("--tutorial-preview").isNotEmpty();
        const auto tutorialAnchors = argument("--tutorial-anchors");
        const auto tutorialVerify = argument("--tutorial-verify");
        // The practice projects of A2-A9, built and saved by the app (--tutorial-build-projects=folder
        // --tutorial-build-media=folder with the dry guitar takes [--tutorial-report=file]); exit 1 on problems.
        const auto buildProjects = argument("--tutorial-build-projects");
        // Agents operate the app through MCP (--mcp[=port] [--mcp-port-file=file] [--mcp-token=token], docs/Automation.md);
        // --simulated-audio gives them (and CI machines without sound) the simulated devices.
        const auto mcpPort = args.contains("--mcp") ? 0 : argument("--mcp").isNotEmpty() ? argument("--mcp").getIntValue() : -1;
        if (setupPreview || introPreview || setupDemo || tutorialPreview || tutorialAnchors.isNotEmpty() || tutorialVerify.isNotEmpty()
            || buildProjects.isNotEmpty() || args.contains("--simulated-audio"))
            setup::simulation::enable();
        // New projects of a check or preview (the anchor test project, a practice left) go to its
        // output folder, not into the user's documents.
        for (const auto* outputSwitch : { "--tutorial-preview", "--tutorial-anchors", "--tutorial-verify", "--tutorial-build-projects" })
            if (const auto output = argument(outputSwitch); output.isNotEmpty())
            {
                daw::ArrangementController::setNewProjectFolder(juce::File::getCurrentWorkingDirectory().getChildFile(output).getChildFile("Projekte"));
                break;
            }
        mainWindow = std::make_unique<MainWindow>(getApplicationName());
       #if JUCE_MAC
        // The app menu next to the Apple menu: the settings, where a Mac user looks for them.
        juce::PopupMenu appMenu;
        appMenu.addItem(juce::PopupMenu::Item(juce::String::fromUTF8("Einstellungen …")).setAction([this]
        {
            if (auto* c = mainWindow != nullptr ? dynamic_cast<MainComponent*>(mainWindow->getContentComponent()) : nullptr)
                c->openSettings();
        }));
        juce::MenuBarModel::setMacMainMenu(&macMenu, &appMenu);
       #endif
        if (args.size() == 1 && args[0].endsWithIgnoreCase(".tonproj"))
            if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                c->openProject(juce::File::getCurrentWorkingDirectory().getChildFile(args[0]));
        if (mcpPort >= 0 && ! startMcp(mcpPort, argument("--mcp-token"), argument("--mcp-port-file")))
        {
            setApplicationReturnValue(2);
            quit();
            return;
        }
        if (args.size() == 1 && args[0] == "--device-test")
        {
            // Switches through all drivers and buffer sizes (see the log), then quits.
            juce::Timer::callAfterDelay(2500, [this] {
                if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                    c->runDeviceSwitchTest([this](int failures) { setApplicationReturnValue(failures == 0 ? 0 : 1); quit(); });
                else
                    quit();
            });
        }
        if (tutorialLanguage.isNotEmpty())
            if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                c->setTutorialLanguage(tutorialLanguage);
        if (tutorialAnchors.isNotEmpty() || tutorialVerify.isNotEmpty())
        {
            const auto here = juce::File::getCurrentWorkingDirectory();
            const auto file = argument("--tutorial-file").isNotEmpty() ? here.getChildFile(argument("--tutorial-file")) : juce::File();
            juce::Timer::callAfterDelay(1800, [this, here, file, tutorialAnchors, tutorialVerify] {
                auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent());
                if (c == nullptr)
                {
                    setApplicationReturnValue(1);
                    quit();
                    return;
                }
                const auto finish = [this](bool ok) { setApplicationReturnValue(ok ? 0 : 1); quit(); };
                if (tutorialAnchors.isNotEmpty())
                    c->auditTutorialAnchors(here.getChildFile(tutorialAnchors), finish);
                else
                    c->verifyTutorial(here.getChildFile(tutorialVerify), file, finish);
            });
            return;
        }
        if (buildProjects.isNotEmpty())
        {
            const auto here = juce::File::getCurrentWorkingDirectory();
            const auto media = here.getChildFile(argument("--tutorial-build-media"));
            const auto reportFile = argument("--tutorial-report").isNotEmpty() ? here.getChildFile(argument("--tutorial-report")) : juce::File();
            juce::Timer::callAfterDelay(1800, [this, here, buildProjects, media, reportFile] {
                auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent());
                if (c == nullptr)
                {
                    setApplicationReturnValue(1);
                    quit();
                    return;
                }
                c->buildTutorialProjects(here.getChildFile(buildProjects), media, [this, reportFile](bool ok, const juce::var& report) {
                    const auto text = juce::JSON::toString(report);
                    std::fputs(text.toRawUTF8(), stdout);
                    if (reportFile != juce::File())
                        reportFile.replaceWithText(text);
                    setApplicationReturnValue(ok ? 0 : 1);
                    quit();
                });
            });
            return;
        }
        if (tutorialPreview)
        {
            const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile(argument("--tutorial-preview"));
            const auto file = argument("--tutorial-file").isNotEmpty() ? juce::File::getCurrentWorkingDirectory().getChildFile(argument("--tutorial-file")) : juce::File();
            juce::Timer::callAfterDelay(1800, [this, folder, file] {
                if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                    c->exportTutorialPreviews(folder, file, [] { quit(); });
                else
                    quit();
            });
            return;
        }
        if (setupPreview || introPreview)
        {
            auto folder = juce::File(introPreview ? argument("--intro-preview") : argument("--setup-preview"));
            juce::Timer::callAfterDelay(1800, [this, folder, introPreview] {
                if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                {
                    if (introPreview)
                        c->exportIntroPreviews(folder, [] { quit(); });
                    else
                        c->exportSetupPreviews(folder, [] { quit(); });
                }
                else
                    quit();
            });
            return;
        }
        // The first start (or --setup) opens the setup assistant; the diagnostic modes stay untouched.
        const auto plainStart = args.isEmpty() || (args.size() == 1 && args[0].endsWithIgnoreCase(".tonproj"));
        const auto forceSetup = setupDemo || (args.size() == 1 && args[0] == "--setup");
        if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
        {
            if (forceSetup || (plainStart && c->needsSetup()))
                c->startSetup(true);
            else if (plainStart)
                c->playStartIntro();
        }
        if (const auto which = argument("--tutorial"); which.isNotEmpty())
        {
            // An id of the tutorial manager, or a tutorial file.
            juce::Timer::callAfterDelay(800, [this, which] {
                if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                {
                    if (which.endsWithIgnoreCase(tutorial::fileSuffix))
                        c->startTutorialFile(juce::File::getCurrentWorkingDirectory().getChildFile(which));
                    else
                        c->startTutorial(which);
                }
            });
        }
        // A tutorial file or package given as the only argument (opened with the app): imported as from the menu.
        if (args.size() == 1 && ! args[0].startsWith("--"))
            if (const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(args[0]);
                tutorial::isTutorialFile(file) || tutorial::isTutorialPackage(file))
                juce::Timer::callAfterDelay(800, [this, file] {
                    if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                        c->importTutorials({ file });
                });
        if (argument("--design-preview").isNotEmpty())
        {
            auto folder = juce::File(argument("--design-preview"));
            juce::Timer::callAfterDelay(1800, [this, folder] {
                if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                    c->exportDesignPreviews(folder, [] { quit(); });
                else
                    quit();
            });
        }
    }

    void shutdown() override
    {
        // No tool call may reach a window that is being destroyed.
        mcpServer.reset();
       #if JUCE_MAC
        juce::MenuBarModel::setMacMainMenu(nullptr);
       #endif
        mainWindow.reset();
        if (dialogLook != nullptr)
            juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    }
    void systemRequestedQuit() override { quit(); }

    /** macOS hands a project opened in the Finder (double click, "Open With") to the running app. */
    void anotherInstanceStarted(const juce::String& commandLine) override
    {
        // Also how macOS delivers files opened in the Finder while the app runs.
        const auto path = commandLine.unquoted().trim();
        if (! juce::File::isAbsolutePath(path))
            return;
        const juce::File file(path);
        if (auto* c = mainWindow != nullptr ? dynamic_cast<MainComponent*>(mainWindow->getContentComponent()) : nullptr)
        {
            if (file.hasFileExtension(".tonproj"))
                c->openProject(file);
            else if (tutorial::isTutorialFile(file) || tutorial::isTutorialPackage(file))
                c->importTutorials({ file });
        }
    }

private:
    /** The MCP server for agents on 127.0.0.1 (port 0: any free one). Its address goes to stdout,
        the log and, as JSON, to portFile (written last: a launcher may wait for it). */
    bool startMcp(int port, const juce::String& token, const juce::String& portFile)
    {
        auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent());
        if (c == nullptr)
            return false;
        automation::ui::setMainWindow(mainWindow.get());
        automation::ui::bringAppToFront();
        mcp = std::make_unique<automation::McpProtocol>("jamfoundry", JAMFOUNDRY_VERSION, juce::String::fromUTF8(
            "JamFoundry, a guitar app (NAM amps, effects, multitrack arrangement). Its interface is German. "
            "Begin with get_state; get_ui and list_anchors show what is on screen. Operate it like a person with click, drag, "
            "type_text, press_key and set_value (targets: an anchor, a path or the visible text), or directly with navigate, "
            "run_command, transport, project, set_sound. wait_for waits for a state; screenshot shows it. "
            "File dialogs of the system cannot be automated: use the project and import_models tools with absolute paths."));
        c->addAutomationTools(*mcp);
        automation::McpHttpServer::Options options;
        options.port = port;
        options.token = token;
        options.log = [](const juce::String& line) { juce::Logger::writeToLog(line); };
        mcpServer = std::make_unique<automation::McpHttpServer>(*mcp, options);
        if (! mcpServer->start())
        {
            std::fprintf(stderr, "MCP: cannot listen on 127.0.0.1:%d\n", port);
            mcpServer.reset();
            return false;
        }
        const auto url = "http://127.0.0.1:" + juce::String(mcpServer->port()) + "/mcp";
        std::fprintf(stdout, "MCP: %s\n", url.toRawUTF8());
        std::fflush(stdout);
        if (portFile.isNotEmpty())
        {
            auto* info = new juce::DynamicObject();
            info->setProperty("url", url);
            info->setProperty("port", mcpServer->port());
            info->setProperty("version", JAMFOUNDRY_VERSION);
            const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(portFile);
            file.getParentDirectory().createDirectory();
            const auto temporary = file.getSiblingFile(file.getFileName() + ".part");
            temporary.replaceWithText(juce::JSON::toString(juce::var(info)));
            temporary.moveFileTo(file);
        }
        return true;
    }

    /** Held by a normal start: a second one asks whether to end this one (see initialise). */
    std::unique_ptr<SingleInstance> instance;
    std::unique_ptr<nam::ui::StudioLookAndFeel> dialogLook;   // the look of that question
    std::unique_ptr<automation::McpProtocol> mcp;
    std::unique_ptr<automation::McpHttpServer> mcpServer;

    class MainWindow final : public juce::DocumentWindow
    {
    public:
        explicit MainWindow(const juce::String& name)
            : DocumentWindow(name, nam::ui::AmberTheme::background(), DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setResizable(true, true);
            setResizeLimits(1020, 860, 2600, 1800);
            auto* content = new MainComponent();
            setContentOwned(content, true);
            if (const auto savedBounds = content->appSettings().loadWindowBounds())
                setBounds(savedBounds->withSize(juce::jmax(1020, savedBounds->getWidth()), juce::jmax(860, savedBounds->getHeight())));
            else
                centreWithSize(1280, 900);
            setVisible(true);
        }

        ~MainWindow() override
        {
            if (auto* content = dynamic_cast<MainComponent*>(getContentComponent()))
                content->appSettings().saveWindowBounds(getBounds());
        }

        void parentHierarchyChanged() override { DocumentWindow::parentHierarchyChanged(); nam::ui::useDarkTitleBar(*this); }
        void closeButtonPressed() override
        {
            JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };

    std::unique_ptr<MainWindow> mainWindow;

   #if JUCE_MAC
    /** No menus of its own: JamFoundry has its menus in the window; this carries the app menu's items. */
    struct MacMenu final : juce::MenuBarModel
    {
        juce::StringArray getMenuBarNames() override { return {}; }
        juce::PopupMenu getMenuForIndex(int, const juce::String&) override { return {}; }
        void menuItemSelected(int, int) override {}
    };
    MacMenu macMenu;
   #endif
};

START_JUCE_APPLICATION(JamFoundryApplication)
