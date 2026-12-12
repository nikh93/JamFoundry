#include <cstdio>

#include <juce_gui_extra/juce_gui_extra.h>

#include "ui/MainComponent.h"
#include "ui/tutorial/TutorialFormat.h"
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
        windowsbridge::prepareEnvironment();
        auto args = juce::StringArray::fromTokens(commandLine, true);
        for (auto& arg : args) arg=arg.unquoted();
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
                files = target.findChildFiles(juce::File::findFiles, false, juce::String("*") + tutorial::fileSuffix);
            else
                files.add(target);
            files.sort();
            juce::Array<juce::var> reports;
            auto errors = 0;
            for (const auto& file : files)
            {
                const auto loaded = tutorial::loadTutorial(file, tutorial::Catalog::instance(), tutorialLanguage);
                errors += loaded.errors();
                reports.add(tutorial::checkReport(file, loaded));
            }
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
        const auto setupPreview = commandLine.startsWith("--setup-preview=");
        const auto introPreview = commandLine.startsWith("--intro-preview=");
        const auto setupDemo = args.size() == 1 && args[0] == "--setup-demo";
        // A tutorial: started directly (--tutorial=id or file), or its walkthroughs as pictures (--tutorial-preview=folder [--tutorial-file=file]).
        // Checks in the real app on simulated devices: every catalog anchor through its route (--tutorial-anchors=folder),
        // every goal's solution with synthetic input (--tutorial-verify=folder [--tutorial-file=file]); exit 1 on failures.
        const auto tutorialPreview = commandLine.startsWith("--tutorial-preview=");
        const auto tutorialAnchors = argument("--tutorial-anchors");
        const auto tutorialVerify = argument("--tutorial-verify");
        if (setupPreview || introPreview || setupDemo || tutorialPreview || tutorialAnchors.isNotEmpty() || tutorialVerify.isNotEmpty())
            setup::simulation::enable();
        mainWindow = std::make_unique<MainWindow>(getApplicationName());
        if (args.size() == 1 && args[0].endsWithIgnoreCase(".tonproj"))
            if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                c->openProject(juce::File::getCurrentWorkingDirectory().getChildFile(args[0]));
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
            auto folder = juce::File(commandLine.fromFirstOccurrenceOf("=", false, false).unquoted());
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
        if (commandLine.startsWith("--design-preview="))
        {
            auto folder = juce::File(commandLine.fromFirstOccurrenceOf("=", false, false).unquoted());
            juce::Timer::callAfterDelay(1800, [this, folder] {
                if (auto* c = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
                    c->exportDesignPreviews(folder, [] { quit(); });
                else
                    quit();
            });
        }
    }

    void shutdown() override { mainWindow.reset(); }
    void systemRequestedQuit() override { quit(); }

private:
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
};

START_JUCE_APPLICATION(JamFoundryApplication)
