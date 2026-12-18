#include "MainComponent.h"
#include "audio/setup/SimulatedDevices.h"
#include "config/AppPaths.h"
#include "daw/DrumStyles.h"
#include "daw/Harmony.h"
#include "daw/Organ.h"
#include "tutorial/Markup.h"
#include "tutorial/TutorialPackage.h"
#include "audio/RigChain.h"
#include "daw/AudioData.h"
#include "daw/Harmony.h"
#include "ui/arrangement/JamTrackPanel.h"

// The tutorials in the app: the anchors and actions of the main window, the
// tutorial menu, practice projects, and the switches --tutorial-preview,
// --tutorial-anchors and --tutorial-verify.

namespace
{
using Theme = nam::ui::AmberTheme;

juce::String uiText(const char* utf8Text)
{
    return juce::String(juce::CharPointer_UTF8(utf8Text));
}

/** One section of the handbook to read beside the app, and the whole handbook. */
class HandbookWindow final : public juce::DocumentWindow
{
public:
    HandbookWindow() : juce::DocumentWindow(uiText("Handbuch"), Theme::background(), juce::DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&content, false);
        setResizable(true, false);
        centreWithSize(680, 600);
    }

    void show(const juce::String& title, const juce::String& markdown, juce::File whole)
    {
        setName(uiText("Handbuch – ") + title);
        content.show(markdown, std::move(whole));
        setVisible(true);
        toFront(true);
    }

    void closeButtonPressed() override { setVisible(false); }

private:
    struct Content final : juce::Component
    {
        Content()
        {
            text.setMultiLine(true, true);
            text.setReadOnly(true);
            text.setScrollbarsShown(true);
            text.setCaretVisible(false);
            text.setFont(Theme::font(15.0f));
            text.setColour(juce::TextEditor::backgroundColourId, Theme::surface());
            text.setColour(juce::TextEditor::textColourId, Theme::text());
            text.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(text);
            openWhole.setButtonText(uiText("Ganzes Handbuch öffnen"));
            openWhole.onClick = [this] { whole.startAsProcess(); };
            addAndMakeVisible(openWhole);
            setSize(680, 600);
        }
        void show(const juce::String& markdown, juce::File file)
        {
            whole = std::move(file);
            openWhole.setEnabled(whole.existsAsFile());
            // Read as text: headings stand alone, no markup characters.
            juce::StringArray lines;
            lines.addLines(markdown);
            for (auto& line : lines)
            {
                while (line.startsWith("#"))
                    line = line.substring(1);
                line = line.replace("**", "").replace("`", "").replace("<br>", " ");
            }
            text.setText(lines.joinIntoString("\n").trim(), false);
            text.moveCaretToTop(false);
        }
        void paint(juce::Graphics& g) override { g.fillAll(Theme::background()); }
        void resized() override
        {
            auto area = getLocalBounds().reduced(12);
            openWhole.setBounds(area.removeFromBottom(30).removeFromRight(220));
            area.removeFromBottom(10);
            text.setBounds(area);
        }
        juce::TextEditor text;
        juce::TextButton openWhole;
        juce::File whole;
    };
    Content content;
};
} // namespace


void MainComponent::configureTutorials()
{
    tutorialProbe = std::make_unique<tutorial::AppProbe>(tutorial::AppProbe::Sources {
        [this] { return juce::String(view == View::rig ? "rig" : view == View::arrangement ? "arrangement" : "library"); },
        [this]() -> const SoundState&
        {
            // currentSound lags behind the amp card's knobs and the pedal window; the capture does not.
            tutorialSound = captureSoundState(false);
            return tutorialSound;
        },
        [this]() -> const daw::ArrangementState& { return arrangementController.state(); },
        [this]
        {
            tutorial::Transport transport;
            auto& engine = arrangementController.engine();
            transport.playing = engine.isPlaying();
            transport.recording = engine.isRecording();
            transport.freeRecording = arrangementController.isRecordingFree();
            transport.position = engine.position();
            transport.hasProjectFile = arrangementController.projectFile() != juce::File();
            transport.unsaved = arrangementController.hasUnsavedChanges();
            transport.metronome = engine.isMetronomeOn();
            transport.countIn = arrangementController.isCountInEnabled();
            transport.loopRecording = arrangementController.isRecordingLoop();
            return transport;
        },
        [this] { return arrangementView.selectedTrackIndex(); },
        [this]
        {
            auto* device = audioEngine.deviceManager().getCurrentAudioDevice();
            return device != nullptr && device->getActiveInputChannels().countNumberOfSetBits() > 0;
        },
        [this](const juce::String& name)
        {
            for (const auto& description : pluginCatalog.plugins)
                if (description.name == name)
                    return true;
            // Remembered for the start of a tutorial: a plugin search comes before skipping.
            tutorialMissingPlugins.addIfNotAlreadyThere(name);
            return false;
        },
        [this] { return juce::String(arrangementController.projectGeneration()); },
        [this] { return arrangementController.projectFile().getFullPathName(); },
        [this]
        {
            tutorial::RigExtras extras;
            extras.knownPlugins = pluginCatalog.plugins.size();
            for (const auto& [block, window] : pluginEditors)
                if (window != nullptr && window->isVisible())
                    if (const auto* node = currentSound.layout.find(block))
                        extras.openPluginWindows.add(node->name);
            extras.ownSounds = presetManager.presets().size();
            return extras;
        },
        [this]
        {
            tutorial::LibraryState library;
            const auto list = [](const nam::ui::LibraryBrowser& browser, const LibraryManager& manager)
            {
                return tutorial::LibraryList { manager.items().size(), browser.shownCount(), browser.searchText() };
            };
            library.models = list(namBrowser, namLibrary);
            library.irs = list(irBrowser, irLibrary);
            library.active = activeLibrary == &irBrowser ? "irs" : "models";
            return library;
        },
        // Catalog revision 3 (arrangement tutorials).
        [this] { return arrangementView.timelineZoom(); },
        // Simulated devices (checks, previews) have no keyboard, whatever is plugged into this computer.
        [] { return ! setup::simulation::enabled() && ! juce::MidiInput::getAvailableDevices().isEmpty(); },
        // Catalog revision 6.
        [this] { return arrangementView.selectedClipCount(); } });
    tutorialHost = std::make_unique<tutorial::TutorialHost>(*this, *tutorialProbe);
    tutorialHost->onLayoutChanged = [this] { resized(); repaint(); };
    // A recording in a practice is marked in its folder: at the end the user is asked to keep it.
    arrangementController.onRecorded = [this]
    {
        if (practiceReturn.has_value() && arrangementController.projectFile().isAChildOf(practiceFolder(practiceReturn->tutorialId)))
            practiceFolder(practiceReturn->tutorialId).getChildFile("recorded").create();
    };

    // The handbook "Im Handbuch" opens: shipped as resources/Handbuch.md, in the source tree docs/Arrangement.md.
    const auto resources = defaultAssetsDirectory().getParentDirectory();
    for (const auto& candidate : { resources.getChildFile("Handbuch.md"), resources.getSiblingFile("docs").getChildFile("Arrangement.md") })
        if (candidate.existsAsFile())
        {
            tutorial::setHandbook(candidate);
            break;
        }

    // Tutorial files: the shipped ones (resources/tutorials), then the user's (settings folder/tutorials).
    const auto settingsFolder = audioEngine.appSettings().settingsFile().getParentDirectory();
    tutorialManager = std::make_unique<tutorial::TutorialManager>(
        settingsFolder.getChildFile("tutorial-progress.json"),
        [this](const juce::String& line) { audioEngine.diagnosticLog().log(Logger::Level::warning, line); });
    tutorialManager->setFolders({ resources.getChildFile("tutorials"), tutorialUserFolder() });
    tutorialUsage = std::make_unique<tutorial::UsageLog>(settingsFolder.getChildFile("tutorial-log.jsonl"));
    tutorialHost->setUsageLog(tutorialUsage.get());
    tutorialHost->onProgress = [this](const tutorial::Tutorial& running, const tutorial::Progress& now)
    {
        if (tutorialPreviewRunning || tutorialManager->find(running.id) == nullptr)
            return;
        tutorialManager->saveProgress(running.id, running.version, now);
        if (checkpoints == nullptr)
            return;
        if (now.finished)
        {
            // Done: the way back is no longer needed.
            checkpoints->clear();
            checkpoints.reset();
            return;
        }
        // A checkpoint for what was reached since the last one (several at once get the last one's name).
        juce::StringArray fresh;
        for (const auto& goal : now.reached)
            if (! checkpointedGoals.contains(goal))
                fresh.add(goal);
        checkpointedGoals = now.reached;
        if (! fresh.isEmpty())
            makeCheckpoint(fresh[fresh.size() - 1], now);
    };
    tutorialHost->onRestart = [this]
    {
        if (tutorialHost->isActive())
            restartTutorial(tutorialHost->tutorialGuide().tutorial().id);
    };
    tutorialHost->onGoBack = [this] { goBackInTutorial(); };
    tutorialHost->canGoBack = [this] { return checkpoints != nullptr && checkpoints->canGoBack(); };
    tutorialHost->onEnded = [this](const tutorial::Tutorial& ended, bool finished) { tutorialEnded(ended, finished); };
    tutorialHost->blockedReason = [this]
    {
        if (setupWizard != nullptr)
            return uiText("Der Einrichtungsassistent ist offen.");
        if (intro != nullptr)
            return uiText("Einen Moment, die Animation läuft.");
        return juce::String();
    };
    tutorialHost->playInput = [this](const juce::File& file, bool asIs)
    {
        if (! sourceBeforeListening.has_value())
            sourceBeforeListening = audioEngine.getSourceMode();
        if (audioEngine.loadWav(file).failed())
            return false;
        audioEngine.player().setLooping(true);
        audioEngine.setFilePassesRig(asIs);
        audioEngine.setSourceMode(AudioEngine::SourceMode::wav);
        audioEngine.player().play();
        return true;
    };
    tutorialHost->stopInput = [this]
    {
        audioEngine.player().stop();
        audioEngine.setFilePassesRig(false);
        if (sourceBeforeListening.has_value())
            audioEngine.setSourceMode(*std::exchange(sourceBeforeListening, std::nullopt));
    };
    tutorialHost->openManual = [this](const juce::String& section) { showHandbookSection(section); };
    tutorialHost->showExtra = [this](int extra) { return showTutorialExtra(extra); };
    tutorialHost->openLink = [this](const juce::String& url)
    {
        // Never straight to the browser: the person sees where it goes first.
        auto options = juce::MessageBoxOptions()
                           .withIconType(juce::MessageBoxIconType::QuestionIcon)
                           .withTitle(uiText("Link öffnen?"))
                           .withMessage(uiText("Das Tutorial möchte diese Adresse im Browser öffnen:\n\n") + url)
                           .withButton(uiText("Öffnen"))
                           .withButton(uiText("Abbrechen"))
                           .withAssociatedComponent(this);
        juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), url](int button)
        {
            if (safe == nullptr)
                return;
            safe->grabKeyboardFocus();
            if (button == 1)
                juce::URL(url).launchInDefaultBrowser();
        });
    };
    tutorialHost->recommendNext = [this](const tutorial::Tutorial& done)
    {
        const auto* next = tutorialManager->find(tutorialManager->recommendedAfter(done.id));
        return next != nullptr ? next->title : juce::String();
    };
    tutorialHost->onNextTutorial = [this](const tutorial::Tutorial& done)
    {
        const auto next = tutorialManager->recommendedAfter(done.id);
        // Not from inside the sidebar's button: the running tutorial ends first.
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<MainComponent>(this), next, id = done.id, title = done.title]
        {
            if (safe == nullptr)
                return;
            const auto inPractice = safe->practiceReturn.has_value() && safe->practiceReturn->tutorialId == id;
            if (next.isEmpty())
            {
                if (inPractice)
                    safe->askLeavingPractice(true);
                return;
            }
            // Ended in its practice: ask first ("Ja, weiter" or back to the user's project).
            if (! inPractice)
            {
                safe->startTutorial(next);
                return;
            }
            if (safe->practiceHasRecording(id))
                safe->offerKeepingPractice(title, [safe, next]
                {
                    if (safe != nullptr)
                        safe->askNextTutorial(next);
                });
            else
                safe->askNextTutorial(next);
        });
    };
    {
        const auto uiState = audioEngine.appSettings().loadUiState();
        tutorialHost->sidebarComponent().setTextScale(static_cast<float>(static_cast<double>(uiState.getProperty("tutorialTextScale", 1.0))));
    }
    tutorialPoller = std::make_unique<FilePoller>(*this);

    // What tutorials can point at in the main window (ArrangementView registers its own).
    auto& anchors = tutorial::anchors();
    anchors.add("tabs.tab", tabs, [this](const juce::String& tab) -> std::optional<juce::Rectangle<int>>
    {
        const juce::StringArray names { "rig", "arrangement", "library" };
        const auto index = names.indexOf(tab);
        if (index < 0 || index >= tabs.numTabs())
            return std::nullopt;
        return tabs.tabArea(index);
    });
    anchors.add("chain.strip", chainViewport); // just the visible part
    // The strip scrolls sideways: a block or "+" out of view is scrolled into it, so the guide (and
    // --tutorial-verify) points at what the user can see and click.
    const auto inView = [this](std::optional<juce::Rectangle<int>> area)
    {
        if (area.has_value() && ! chainViewport.getViewArea().contains(*area))
        {
            const auto view = chainViewport.getViewArea();
            const auto x = area->getRight() > view.getRight() ? area->getRight() + 12 - view.getWidth() : area->getX() - 12;
            chainViewport.setViewPosition(juce::jmax(0, x), view.getY());
        }
        return area;
    };
    anchors.add("chain.block", chainStrip, [this, inView](const juce::String& block) { return inView(chainStrip.blockArea(block)); });
    anchors.add("chain.blockSwitch", chainStrip, [this, inView](const juce::String& block) { return inView(chainStrip.switchArea(block)); });
    anchors.add("rig.amp", ampSelector);
    anchors.add("rig.configuration", configurationSelector);
    anchors.add("rig.ir", irSelector);
    anchors.add("rig.sound", presetBrowser);
    anchors.add("rig.blockEditor", effectParameters);
    anchors.add("app.settings", settingsButton);
    anchors.add("app.tutorial", tutorialButton);
    // Revision 3: the rest of the rig, the sound bar and the library.
    anchors.add("chain.add", chainStrip, [this, inView](const juce::String&) { return inView(chainStrip.addArea(false)); });
    anchors.add("chain.addSide", chainStrip, [this, inView](const juce::String&) { return inView(chainStrip.addArea(true)); });
    anchors.add("chain.plugin", chainStrip, [this, inView](const juce::String& name) { return inView(chainStrip.pluginArea(name)); });
    const std::pair<const char*, nam::ui::RotaryParameterControl*> ampKnobs[] {
        { "input", &inputGain }, { "bass", &bass }, { "mid", &mid }, { "treble", &treble }, { "output", &outputGain } };
    for (const auto& [name, knob] : ampKnobs)
        anchors.add("rig.ampKnob", *knob, name);
    for (const auto& spec : tutorial::Catalog::instance().anchors())
        if (spec.place == "RIG, Block-Editor" && spec.id != "rig.pitch" && ! spec.keys.empty())
            for (const auto& control : spec.keys.front().choices)
                if (auto* component = effectParameters.control(spec.id.fromFirstOccurrenceOf("rig.", false, false), control))
                    anchors.add(spec.id, *component, control);
    anchors.add("rig.pitch", pitchEditor.semitoneSlider(), "semitones");
    anchors.add("rig.pitch", pitchEditor.mixSlider(), "mix");
    for (auto* button : pitchEditor.quickButtons())
        anchors.add("rig.pitchQuick", *button, button->getButtonText());
    anchors.add("rig.soundSelector", presetBrowser.selector());
    anchors.add("rig.soundSave", presetBrowser.saveControl());
    anchors.add("rig.soundMenu", presetBrowser.menuControl());
    anchors.add("rig.soundAB", presetBrowser.abControl(true), "A");
    anchors.add("rig.soundAB", presetBrowser.abControl(false), "B");
    anchors.addMenuItem("menu.chainAdd.effect", chainStrip, uiText("Effekt / Audio"));
    anchors.addMenuItem("menu.chainAdd.beside", chainStrip, uiText("Neben die Kette (hört"));
    anchors.addMenuItem("menu.chainAdd.instrument", chainStrip, uiText("Instrument"));
    anchors.addMenuItem("menu.chainAdd.rescan", chainStrip, uiText("VST3-Plugins"));
    anchors.addMenuItem("menu.chainAdd.manage", chainStrip, uiText("Plugins verwalten"));
    anchors.addMenuItem("menu.block.toSide", chainStrip, uiText("Neben die Kette stellen"));
    anchors.addMenuItem("menu.block.toChain", chainStrip, uiText("In die Kette (ans Ende) stellen"));
    anchors.addMenuItem("menu.sound.saveAs", presetBrowser, uiText("Speichern unter"));
    anchors.add("library.list", namBrowser, "models");
    anchors.add("library.list", irBrowser, "irs");
    anchors.add("library.search", namBrowser.searchField(), "models");
    anchors.add("library.search", irBrowser.searchField(), "irs");
    anchors.add("library.import", libraryImport);
    anchors.add("library.rename", libraryRename);
    anchors.add("library.tags", libraryTags);
    anchors.addMenuItem("menu.libraryImport.files", namBrowser, uiText("Dateien importieren"));
    anchors.addMenuItem("menu.libraryImport.folder", namBrowser, uiText("Ordner importieren"));
    anchors.addMenuItem("menu.instrument.organ", *this, uiText("Zugriegel, Leslie und Zerre einstellen"));
    for (const auto* preset : { "pad", "keys", "bass", "lead", "atmo", "swell", "sub", "glass" })
        anchors.addMenuItem(juce::String("menu.instrument.synth/") + preset, *this,
                            juce::String(preset).substring(0, 1).toUpperCase() + juce::String(preset).substring(1), true);
    anchors.addMenuItem("menu.instrument.sampled/guitar", *this, uiText("E-Gitarre (DI)"));
    anchors.addMenuItem("menu.instrument.sampled/bass", *this, uiText("E-Bass (Plektrum)"));
    // Revision 6: the ends of the chain, the graphic EQ, the NAM pedal, the shortcuts.
    anchors.add("chain.end", chainStrip, [this, inView](const juce::String& end) { return inView(chainStrip.blockArea(end)); });
    anchors.add("rig.geq", graphicEqEditor.presetBox(), "preset");
    {
        const char* bands[] { "31", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k" };
        for (size_t band = 0; band < std::size(bands); ++band)
            anchors.add("rig.geq", graphicEqEditor.bandSlider(band), bands[band]);
    }
    anchors.add("pedal.model", pedalPanel.modelBox());
    anchors.add("pedal.on", pedalPanel.onSwitch());
    anchors.add("app.shortcuts", shortcutsButton);

    // Navigation for walkthroughs.
    auto& actions = tutorial::actions();
    actions.add("view", *this, [this](const juce::String& target)
    {
        if (target == "rig") setView(View::rig);
        else if (target == "arrangement") setView(View::arrangement);
        else if (target == "library") setView(View::library);
        else return false;
        return true;
    });
    actions.add("show", *this, [this](const juce::String& target)
    {
        return target == "extras" && showTutorialExtra(-1);
    });
    // View filters (catalog 4): they change what a list offers, never project or sound.
    actions.add("filter", *this, [this](const juce::String& target)
    {
        if (target != "ampsWithConfigurations")
            return false;
        ampsWithConfigurationsOnly = true;
        fillModelSelectors();
        showAmpSelection(currentSound);
        showLibrarySelection(currentSound);
        return true;
    });
    actions.add("hide", *this, [this](const juce::String& target)
    {
        if (target != "libraryLikeExtras")
            return false;
        hideLibraryItemsLikeExtras();
        return true;
    });
    namBrowser.hides = [this](const LibraryItem& item) { return hiddenLibraryItems.contains(item.id); };
    irBrowser.hides = [this](const LibraryItem& item) { return hiddenLibraryItems.contains(item.id); };
    actions.add("open", *this, [this](const juce::String& target)
    {
        if (target == "organ")
        {
            // The organ of the selected MIDI track, else of the first MIDI track that has one (never makes one).
            const auto& tracks = arrangementController.state().tracks;
            const auto isOrgan = [](const daw::Track& track) { return track.midi && track.instrument->settings.getProperty("type").toString() == "organ"; };
            const auto selected = arrangementView.selectedTrackIndex();
            juce::Uuid organ = juce::isPositiveAndBelow(selected, static_cast<int>(tracks.size())) && isOrgan(tracks[static_cast<size_t>(selected)])
                                   ? tracks[static_cast<size_t>(selected)].id : juce::Uuid::null();
            for (const auto& track : tracks)
                if (organ.isNull() && isOrgan(track))
                    organ = track.id;
            if (organ.isNull())
                return false;
            openOrganEditor(organ);
            return true;
        }
        if (target == "pluginManager")
        {
            showPluginManager();
            return true;
        }
        if (! target.startsWith("block:"))
            return false;
        const auto block = target.fromFirstOccurrenceOf("block:", false, false);
        if (currentSound.layout.find(block) == nullptr)
            return false;
        setView(View::rig);
        openChainBlock(block);
        return true;
    });
    actions.add("close", *this, [this](const juce::String& target)
    {
        if (target == "settings")
        {
            if (settingsWindow != nullptr)
                settingsWindow->setVisible(false);
            return true;
        }
        if (target != "organ")
            return false;
        for (auto it = instrumentEditors.begin(); it != instrumentEditors.end();)
            it = it->second != nullptr && it->second->getName().containsIgnoreCase("Orgel") ? instrumentEditors.erase(it) : std::next(it);
        return true;
    });
    actions.add("menu", *this, [this](const juce::String& target)
    {
        if (target != "chainAdd" && target != "sound" && target != "libraryImport" && ! target.startsWith("chainBlock:"))
            return false;
        if (tutorial::anchors().openMenu() != nullptr)
            return true; // the user opened it already (the click a walkthrough asked for)
        if (target.startsWith("chainBlock:"))
        {
            // A block's context menu, as a right click opens it (revision 6).
            const auto id = tutorial::chainEndpoint(currentSound.layout, target.fromFirstOccurrenceOf("chainBlock:", false, false));
            if (id.isEmpty())
                return false;
            setView(View::rig);
            chainStrip.openBlockMenu(id);
        }
        else if (target == "chainAdd")
        {
            setView(View::rig);
            chainStrip.openAddMenu();
        }
        else if (target == "sound")
        {
            setView(View::rig);
            presetBrowser.showMenu();
        }
        else
        {
            setView(View::library);
            activeLibrary->showImportMenu(libraryImport);
        }
        return true;
    });
}

/** "10 Min., Anfänger": the duration and level of a tutorial, as the menu and the import dialog show them. */
static juce::String tutorialFacts(int minutes, const juce::String& difficulty)
{
    const auto level = difficulty == "advanced" ? uiText("Fortgeschrittene") : difficulty == "intermediate" ? uiText("Mittel") : uiText("Anfänger");
    return juce::String(minutes) + uiText(" Min., ") + level;
}

void MainComponent::showTutorialMenu()
{
    using Status = tutorial::TutorialManager::Status;
    tutorialManager->rescan();
    juce::PopupMenu menu;
    juce::String chapter;
    auto anyBroken = false;
    for (const auto& entry : tutorialManager->entries())
    {
        if (! entry.valid())
        {
            anyBroken = true;
            continue;
        }
        if (entry.chapter != chapter)
        {
            chapter = entry.chapter;
            menu.addSectionHeader(chapter);
        }
        const auto status = tutorialManager->status(entry.id);
        auto label = entry.title + (status == Status::finished ? uiText("  ✓") : status == Status::begun ? uiText("  (begonnen)") : juce::String());
        if (auto before = tutorialManager->missingBefore(entry.id); ! before.isEmpty() && status == Status::fresh)
        {
            for (auto& beforeId : before)
                if (const auto* other = tutorialManager->find(beforeId))
                    beforeId = other->title;
            label << uiText("  – am besten nach „") << before.joinIntoString(uiText("“, „")) << uiText("“");
        }
        auto item = juce::PopupMenu::Item(label).setAction([this, id = entry.id] { startTutorial(id); });
        item.shortcutKeyDescription = tutorialFacts(entry.minutes, entry.difficulty);   // right-aligned in the menu
        menu.addItem(item);
    }
    for (const auto& entry : tutorialManager->entries())
        if (entry.catalogTooNew)
            menu.addItem(entry.title + uiText(" – braucht eine neuere JamFoundry-Version"), false, false, nullptr);
    if (anyBroken)
    {
        juce::PopupMenu broken;
        for (const auto& entry : tutorialManager->entries())
            if (! entry.valid() && ! entry.catalogTooNew)
                broken.addItem(entry.file.getFileName(), [this, file = entry.file]
                {
                    const auto loaded = tutorial::loadTutorial(file);
                    juce::StringArray lines;
                    for (const auto& diagnostic : loaded.diagnostics)
                        lines.add(diagnostic.path + "  " + diagnostic.message);
                    showTutorialProblems(file.getFileName(), lines);
                });
        menu.addSeparator();
        menu.addSubMenu(uiText("Fehlerhafte Tutorial-Dateien"), broken);
    }
    menu.addSeparator();
    menu.addItem(uiText("Tutorial importieren …"), [this]
    {
        tutorialChooser = std::make_shared<juce::FileChooser>(uiText("Tutorial importieren"), juce::File(),
                                                              juce::String("*") + tutorial::packageSuffix + ";*" + tutorial::fileSuffix);
        tutorialChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                         | juce::FileBrowserComponent::canSelectMultipleItems,
                                     [this](const juce::FileChooser& chooser) { importTutorials(chooser.getResults()); });
    });
    juce::PopupMenu about;
    for (const auto& entry : tutorialManager->entries())
        if (entry.valid())
            about.addItem(entry.title, [this, entry]
            {
                auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::InfoIcon).withTitle(entry.title)
                                   .withMessage(uiText("Von ") + entry.authorName + "\n" + tutorialFacts(entry.minutes, entry.difficulty) + "\n\n" + tutorial::markup::plain(entry.description))
                                   .withButton(uiText("OK")).withAssociatedComponent(this);
                juce::AlertWindow::showAsync(options, nullptr);
            });
    menu.addSubMenu(uiText("Über ein Tutorial …"), about, about.getNumItems() > 0);
    juce::PopupMenu removable;
    for (const auto& entry : tutorialManager->entries())
        if (! entry.openedByHand && entry.id.isNotEmpty() && tutorial::isRemovable(entry.file, tutorialUserFolder()))
            removable.addItem(entry.title, [this, id = entry.id] { removeImportedTutorial(id); });
    menu.addSubMenu(uiText("Importiertes Tutorial entfernen"), removable, removable.getNumItems() > 0);
    menu.addItem(uiText("Tutorial-Datei nur für diese Sitzung öffnen …"), [this]
    {
        tutorialChooser = std::make_shared<juce::FileChooser>(uiText("Tutorial-Datei öffnen"), juce::File(), juce::String("*") + tutorial::fileSuffix);
        tutorialChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                     [this](const juce::FileChooser& chooser)
                                     {
                                         if (chooser.getResult() != juce::File())
                                             startTutorialFile(chooser.getResult());
                                     });
    });
    juce::PopupMenu reset;
    for (const auto& entry : tutorialManager->entries())
        if (entry.valid() && tutorialManager->status(entry.id) != Status::fresh)
            reset.addItem(entry.title, [this, id = entry.id]
            {
                tutorialManager->resetProgress(id);
                if (! (practiceReturn.has_value() && practiceReturn->tutorialId == id))
                    practiceFolder(id).getChildFile("checkpoints").deleteRecursively();
            });
    menu.addSubMenu(uiText("Fortschritt zurücksetzen"), reset, reset.getNumItems() > 0);
    juce::PopupMenu restart;
    for (const auto& entry : tutorialManager->entries())
        if (entry.valid() && (tutorialManager->status(entry.id) != Status::fresh || (tutorialHost->isActive() && tutorialHost->tutorialGuide().tutorial().id == entry.id)))
            restart.addItem(entry.title, [this, id = entry.id] { restartTutorial(id); });
    menu.addSubMenu(uiText("Tutorial neu beginnen"), restart, restart.getNumItems() > 0);
    juce::PopupMenu size;
    for (const auto scale : { 1.0f, 1.15f, 1.3f, 1.5f })
        size.addItem(juce::String(juce::roundToInt(scale * 100.0f)) + " %", true,
                     std::abs(tutorialHost->sidebarComponent().textScale() - scale) < 0.01f, [this, scale] { setTutorialTextScale(scale); });
    menu.addSubMenu(uiText("Textgröße der Tutorial-Leiste"), size);
    if (tutorialHost != nullptr && tutorialHost->isActive())
        menu.addItem(uiText("Laufendes Tutorial beenden"), [this] { tutorialHost->stop(); });
    else if (practiceReturn.has_value())
        menu.addItem(uiText("Übung verlassen: zurück zu meinem Projekt"), [this] { leavePractice(false); });
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&tutorialButton));
}

void MainComponent::showTutorialProblems(const juce::String& title, const juce::StringArray& lines)
{
    juce::StringArray unique;
    for (const auto& line : lines)
        unique.addIfNotAlreadyThere(line);
    juce::StringArray shown;
    for (int index = 0; index < juce::jmin(10, unique.size()); ++index)
        shown.add(unique[index]);
    if (unique.size() > shown.size())
        shown.add(uiText("… und ") + juce::String(unique.size() - shown.size()) + uiText(" weitere"));
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, title, shown.joinIntoString("\n"));
}

bool MainComponent::startTutorial(const juce::String& id)
{
    if (tutorialHost == nullptr || tutorialManager == nullptr)
        return false;
    auto loaded = tutorialManager->load(id);
    if (! loaded.ok())
    {
        juce::StringArray lines;
        for (const auto& diagnostic : loaded.diagnostics)
            if (diagnostic.isError())
                lines.add(diagnostic.path + "  " + diagnostic.message);
        showTutorialProblems(uiText("Tutorial lässt sich nicht starten"), lines);
        return false;
    }
    auto& running = *loaded.tutorial;
    const std::map<juce::String, int> noEvents;
    // A plugin the tutorial or one of its goals needs may be installed but not searched yet
    // (the catalog is from before an update, or a search runs): search once, then decide.
    // Only what is still missing afterwards stops the tutorial or skips its goal.
    tutorialMissingPlugins.clear();
    for (const auto& goal : running.goals)
        (void) tutorial::unmetRequirements(goal.needs, tutorial::Context(*tutorialProbe, noEvents));
    const auto unmet = tutorial::unmetRequirements(running.needs, tutorial::Context(*tutorialProbe, noEvents));
    if (! tutorialMissingPlugins.isEmpty() && (scanningPlugins || ! tutorialRunSearchedPlugins))
    {
        audioEngine.diagnosticLog().log(Logger::Level::info, "[Tutorial] " + id + " needs " + tutorialMissingPlugins.joinIntoString(", ")
                                                                 + ": searching the plugins first");
        searchPluginsForTutorialRun([self = juce::Component::SafePointer<MainComponent>(this), id]
        {
            if (self != nullptr)
                self->startTutorial(id);
        });
        status.setText(uiText("Suche Plugins für „") + running.title + uiText("“ …"), juce::dontSendNotification);
        return true;   // starts once the search is done
    }
    if (! unmet.isEmpty())
    {
        juce::StringArray reasons;
        for (const auto& reason : unmet)
            reasons.add(tutorial::markup::plain(reason));
        showTutorialProblems(running.title + uiText(": noch nicht möglich"), reasons);
        return false;   // the running tutorial goes on
    }
    // A begun tutorial goes on where it was; a finished one starts over, and
    // keeps its "done" mark (kept apart from the run).
    auto resume = tutorialManager->savedProgress(id);
    auto begun = tutorialManager->status(id) == tutorial::TutorialManager::Status::begun;
    auto practiceLost = false;
    const auto fresh = [this, &id, &resume, &begun]
    {
        tutorialManager->resetRun(id);
        practiceFolder(id).getChildFile("checkpoints").deleteRecursively();
        resume = {};
        begun = false;
    };
    if (begun && running.practice.project != tutorial::Practice::Project::current && ! practiceProjectFile(running).existsAsFile())
    {
        // The practice is gone: reached goals in an empty project would mean nothing.
        fresh();
        practiceLost = true;
    }
    else if (begun && running.practice.project == tutorial::Practice::Project::current && resume.projectPath.isNotEmpty()
             && resume.projectPath != arrangementController.projectFile().getFullPathName())
    {
        // Begun in another project than the one open now: open that one or begin anew here.
        const juce::File theirs(resume.projectPath);
        auto options = juce::MessageBoxOptions()
                           .withIconType(juce::MessageBoxIconType::QuestionIcon)
                           .withTitle(uiText("Tutorial fortsetzen"))
                           .withMessage(uiText("„") + running.title + uiText("“ wurde im Projekt „") + theirs.getFileNameWithoutExtension()
                                        + uiText("“ begonnen. Jetzt ist „") + arrangementController.projectFile().getFileNameWithoutExtension() + uiText("“ offen.")
                                        + (theirs.existsAsFile() ? juce::String() : uiText(" Das Projekt gibt es nicht mehr.")))
                           .withAssociatedComponent(this);
        if (theirs.existsAsFile())
            options = options.withButton(uiText("Dieses Projekt öffnen"));
        options = options.withButton(uiText("Hier neu beginnen")).withButton(uiText("Abbrechen"));
        const auto canOpen = theirs.existsAsFile();
        auto pending = std::make_shared<tutorial::Tutorial>(std::move(running));
        juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), pending, resume, canOpen, theirs, id](int button)
        {
            if (safe == nullptr)
                return;
            safe->grabKeyboardFocus();
            const auto choice = canOpen ? button : button + 1;   // 1 open, 2 begin anew here, 0 or 3 cancel
            if (choice == 1)
            {
                safe->arrangementView.autosave();
                if (const auto result = safe->arrangementController.openProject(theirs); result.failed())
                {
                    safe->showTutorialProblems(pending->title, { result.getErrorMessage() });
                    return;
                }
                safe->launchTutorial(std::move(*pending), resume, true);
            }
            else if (choice == 2)
            {
                safe->tutorialManager->resetRun(id);
                safe->launchTutorial(std::move(*pending), {}, false);
            }
        });
        return true;
    }
    if (! launchTutorial(std::move(running), resume, begun))
        return false;
    if (practiceLost)
        tutorialHost->showNotice(uiText("Die Übung dieses Tutorials gab es nicht mehr; es beginnt von vorn."));
    return true;
}

bool MainComponent::launchTutorial(tutorial::Tutorial running, const tutorial::Progress& resume, bool begun)
{
    // Loaded and possible: now another tutorial ends (its practice is left without asking).
    if (tutorialHost->isActive())
    {
        const juce::ScopedValueSetter<bool> switching(switchingTutorial, true);
        tutorialHost->stop();
    }
    checkpoints.reset();
    const auto id = running.id;
    const auto inPractice = running.practice.project != tutorial::Practice::Project::current;
    if (! enterPractice(running, begun))
        return false;
    const auto extras = provideTutorialExtras(running);
    if (! begun)
        revealedLibraryRecord(id).deleteFile(); // a new start hides the practice entries again
    tutorialHost->start(std::move(running), resume);
    if (! tutorialPreviewRunning)
    {
        tutorialManager->setResumeOffer(id);
        if (inPractice && practiceReturn.has_value() && practiceReturn->tutorialId == id)
        {
            checkpoints = std::make_unique<tutorial::Checkpoints>(practiceFolder(id).getChildFile("checkpoints"));
            checkpointedGoals = resume.reached;
            if (! begun)
            {
                checkpoints->clear();
                makeCheckpoint(tutorial::Checkpoints::startGoal, tutorialHost->tutorialGuide().progress());
            }
        }
    }
    if (extras.failed())
        tutorialHost->showNotice(extras.getErrorMessage());
    else if (practiceReturn.has_value() && ! tutorialHost->sidebarComponent().content().notice.isNotEmpty())
        tutorialHost->showNotice(uiText("Du übst in einem eigenen Projekt. Dein Projekt und dein Sound sind gesichert und kommen danach zurück."));
    return true;
}

juce::File MainComponent::tutorialExtrasFolder(const juce::String& tutorialId)
{
    const auto root = tutorialExtrasRoot != juce::File() ? tutorialExtrasRoot : apppaths::documentsFolder().getChildFile(uiText("Tutorial-Dateien"));
    return root.getChildFile(tutorialId);
}

juce::Result MainComponent::provideTutorialExtras(const tutorial::Tutorial& running)
{
    const auto result = tutorial::provideExtras(running, tutorialExtrasFolder(running.id));
    if (result.failed())
        audioEngine.diagnosticLog().log(Logger::Level::warning, "Tutorial " + running.id + ": " + result.getErrorMessage());
    return result;
}

bool MainComponent::showTutorialExtra(int extra)
{
    if (tutorialHost == nullptr || ! tutorialHost->isActive())
        return false;
    const auto& running = tutorialHost->tutorialGuide().tutorial();
    if (running.extras.empty() || extra >= static_cast<int>(running.extras.size()))
        return false;
    // Again each time: the user may have moved or deleted a file meanwhile.
    juce::Array<juce::File> provided;
    const auto folder = tutorialExtrasFolder(running.id);
    if (const auto result = tutorial::provideExtras(running, folder, &provided); result.failed())
    {
        audioEngine.diagnosticLog().log(Logger::Level::warning, "Tutorial " + running.id + ": " + result.getErrorMessage());
        return false;
    }
    // Checks and previews open nothing that would stay on the screen.
    if (tutorialPreviewRunning)
    {
        audioEngine.diagnosticLog().log(Logger::Level::info, "Tutorial " + running.id + ": extras provided in " + folder.getFullPathName());
        return true;
    }
    if (extra < 0)
        return folder.startAsProcess();
    provided[extra].revealToUser();
    return true;
}

juce::File MainComponent::practiceProjectFile(const tutorial::Tutorial& running)
{
    return practiceFolder(running.id).getChildFile(running.practice.project == tutorial::Practice::Project::file ? running.practice.projectFile.getFileName()
                                                                                                                   : uiText("Übung.tonproj"));
}

void MainComponent::makeCheckpoint(const juce::String& goal, const tutorial::Progress& progress)
{
    if (checkpoints == nullptr)
        return;
    const auto folder = checkpoints->folderFor(goal);
    folder.deleteRecursively();
    folder.createDirectory();
    auto kept = progress;
    kept.projectPath = arrangementController.projectFile().getFullPathName();
    // The project as it is now, with the live sound and the view; recordings stay where they are.
    if (const auto result = arrangementController.saveCopy(folder.getChildFile(uiText("Übung.tonproj"))); result.failed())
    {
        folder.deleteRecursively();
        audioEngine.diagnosticLog().log(Logger::Level::warning, "[Tutorial] checkpoint not written: " + result.getErrorMessage());
        return;
    }
    checkpoints->push(goal, kept);
}

void MainComponent::goBackInTutorial()
{
    if (checkpoints == nullptr || ! tutorialHost->isActive() || ! practiceReturn.has_value())
        return;
    const auto target = checkpoints->peekBack();
    if (! target.has_value())
        return;
    const auto& running = tutorialHost->tutorialGuide().tutorial();
    juce::String goalTitle;
    for (const auto& goal : running.goals)
        if (goal.id == target->goal)
            goalTitle = goal.title;
    const auto message = goalTitle.isEmpty() ? uiText("Zurück zum Anfang des Tutorials? Alles, was du seitdem in der Übung gemacht hast, geht verloren.")
                                             : uiText("Zurück zu dem Stand, als du „") + goalTitle + uiText("“ erreicht hast? Alles, was du seitdem in der Übung gemacht hast, geht verloren.");
    auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Zurück zum letzten Ziel"))
                       .withMessage(message).withButton(uiText("Zurück")).withButton(uiText("Abbrechen")).withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), id = running.id](int button)
    {
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus();
        if (button != 1 || safe->checkpoints == nullptr || ! safe->tutorialHost->isActive() || safe->tutorialHost->tutorialGuide().tutorial().id != id)
            return;
        // The practice project is the one open: the checkpoint's project goes over it, so the files it names resolve.
        const auto live = safe->arrangementController.projectFile();
        if (! live.isAChildOf(safe->practiceFolder(id)))
        {
            safe->showTutorialProblems(uiText("Zurück zum letzten Ziel"), { uiText("Das Übungsprojekt ist nicht mehr offen.") });
            return;
        }
        const auto entry = safe->checkpoints->stepBack();
        if (! entry.has_value())
            return;
        const auto saved = safe->checkpoints->folderFor(entry->goal).getChildFile(uiText("Übung.tonproj"));
        juce::Result result = saved.existsAsFile() && saved.copyFileTo(live) ? juce::Result::ok() : juce::Result::fail(uiText("Der Rücksprungpunkt ist nicht mehr da."));
        if (result.wasOk())
        {
            const juce::ScopedValueSetter<SessionRestore> asSaved(safe->sessionRestore, SessionRestore::tutorial);
            result = safe->arrangementController.openProject(live);
        }
        if (result.failed())
        {
            safe->showTutorialProblems(uiText("Zurück zum letzten Ziel"), { result.getErrorMessage() });
            return;
        }
        // The run goes on from there; what was measured before is measured anew.
        auto again = safe->tutorialHost->tutorialGuide().tutorial();
        safe->checkpointedGoals = entry->progress.reached;
        safe->tutorialHost->start(std::move(again), entry->progress, false);
        if (entry->progress.reached.isEmpty() && entry->progress.skipped.isEmpty())
            safe->tutorialManager->resetRun(id);
        else
            safe->tutorialManager->saveProgress(id, safe->tutorialHost->tutorialGuide().tutorial().version, entry->progress);
        if (safe->tutorialUsage != nullptr)
            safe->tutorialUsage->write(id, safe->tutorialHost->tutorialGuide().tutorial().version, "goBack", entry->goal);
    });
}

void MainComponent::restartTutorial(const juce::String& id)
{
    const auto* entry = tutorialManager != nullptr ? tutorialManager->find(id) : nullptr;
    if (entry == nullptr)
        return;
    const auto running = tutorialHost->isActive() && tutorialHost->tutorialGuide().tutorial().id == id;
    const auto inPractice = (practiceReturn.has_value() && practiceReturn->tutorialId == id) || practiceFolder(id).isDirectory();
    auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Tutorial neu beginnen"))
                       .withMessage(uiText("„") + entry->title + uiText("“ beginnt von vorn: Der Fortschritt")
                                    + (inPractice ? uiText(", die Übung und die Rücksprungpunkte gehen verloren; die Übung wird frisch angelegt.")
                                                  : uiText(" geht verloren; dein Projekt bleibt, wie es ist."))
                                    + (tutorialManager->status(id) == tutorial::TutorialManager::Status::finished ? uiText(" Das Häkchen bleibt.") : juce::String()))
                       .withButton(uiText("Neu beginnen")).withButton(uiText("Abbrechen")).withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), id, running](int button)
    {
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus();
        if (button != 1)
            return;
        // A practice left with "Später" is closed first, so a fresh one is made.
        if (! running && safe->practiceReturn.has_value() && safe->practiceReturn->tutorialId == id)
            safe->leavePractice(false);
        safe->checkpoints.reset();
        safe->tutorialManager->resetRun(id);
        safe->practiceFolder(id).getChildFile("checkpoints").deleteRecursively();
        if (safe->tutorialUsage != nullptr)
            if (const auto* known = safe->tutorialManager->find(id))
                safe->tutorialUsage->write(id, known->version, "restart");
        safe->startTutorial(id);
    });
}

void MainComponent::offerTutorialResume()
{
    if (tutorialManager == nullptr || tutorialHost == nullptr || tutorialHost->isActive() || tutorialOfferSuppressed || tutorialPreviewRunning)
        return;
    const auto id = tutorialManager->resumeOffer();
    const auto* entry = tutorialManager->find(id);
    if (entry == nullptr)
        return;
    const auto reached = tutorialManager->savedProgress(id).reached.size();
    auto options = juce::MessageBoxOptions()
                       .withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Tutorial fortsetzen?"))
                       .withMessage(uiText("„") + entry->title + uiText("“ ist noch nicht fertig (") + juce::String(reached) + uiText(" Ziele erreicht). Dort weitermachen, wo du aufgehört hast?"))
                       .withButton(uiText("Fortsetzen"))
                       .withButton(uiText("Später"))
                       .withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), id, version = entry->version](int button)
    {
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus();
        // Asked once; "Später" leaves the run (and the menu's "begonnen") as it is.
        safe->tutorialManager->clearResumeOffer(id);
        if (safe->tutorialUsage != nullptr)
            safe->tutorialUsage->write(id, version, button == 1 ? "resumeAccepted" : "resumeDeclined");
        if (button == 1)
            safe->startTutorial(id);
    });
}

//==============================================================================
juce::File MainComponent::practiceFolder(const juce::String& tutorialId)
{
    return audioEngine.appSettings().settingsFile().getParentDirectory().getChildFile("tutorial-practice").getChildFile(tutorialId);
}

bool MainComponent::enterPractice(const tutorial::Tutorial& running, bool resumed)
{
    using Practice = tutorial::Practice;
    const auto& practice = running.practice;
    if (practiceReturn.has_value() && practiceReturn->tutorialId == running.id)
        return true; // still in it
    if (practiceReturn.has_value())
        leavePractice(false);
    if (! practice.changesSomething())
        return true;

    PracticeReturn back;
    back.tutorialId = running.id;
    // Opening a project brings its own sound: the user's comes back afterwards either way.
    back.sound = captureSoundState();
    std::optional<SoundState> sound;
    if (practice.sound == Practice::Sound::current)
        sound = back.sound;
    else if (practice.sound != Practice::Sound::project)
    {
        if (practice.sound == Practice::Sound::cleanEffects)
        {
            sound = SoundState::defaults();
            sound->retainAmpFrom(*back.sound);
        }
        else
        {
            juce::String error;
            const auto tree = PresetManager::valueTreeFromJson(juce::JSON::parse(practice.soundFile), &error);
            auto loaded = tree.has_value() ? SoundState::fromValueTree(*tree, &error) : std::nullopt;
            if (! loaded.has_value() && tree.has_value())
                if (const auto preset = Preset::fromValueTree(*tree); preset.has_value())
                    loaded = preset->sound;
            if (! loaded.has_value())
            {
                showTutorialProblems(running.title + uiText(": Übungssound fehlerhaft"), { practice.soundFile.getFileName() + "  " + error });
                return false;
            }
            sound = *loaded;
        }
    }
    if (practice.project != Practice::Project::current)
    {
        arrangementView.autosave();
        back.project = arrangementController.projectFile();
        const auto folder = practiceFolder(running.id);
        const auto target = practiceProjectFile(running);
        // A begun tutorial goes on in its practice project; a new start begins afresh.
        if (! (resumed && target.existsAsFile()))
        {
            folder.deleteRecursively();
            folder.createDirectory();
            if (practice.project == Practice::Project::file)
            {
                practice.projectFile.copyFileTo(target);
                if (const auto audio = practice.projectFile.getSiblingFile("Audio"); audio.isDirectory())
                    audio.copyDirectoryTo(folder.getChildFile("Audio"));
            }
        }
        juce::Result result = juce::Result::ok();
        const auto resuming = resumed && target.existsAsFile();
        if (target.existsAsFile())
        {
            // The start state as saved: tracks, sound and view (rig or arrangement, position, zoom, selection).
            const juce::ScopedValueSetter<SessionRestore> asSaved(sessionRestore, SessionRestore::tutorial);
            result = arrangementController.openProject(target);
            // Going on in a begun practice: its own saved sound, not the start sound again.
            if (result.wasOk() && resuming && projectHadSound && practice.sound != Practice::Sound::current)
                sound.reset();
        }
        else
        {
            arrangementController.newProject();
            result = arrangementController.saveAs(target);
        }
        if (result.failed())
        {
            if (back.project.existsAsFile() && arrangementController.projectFile() != back.project)
                arrangementController.openProject(back.project);
            showTutorialProblems(running.title + uiText(": Übungsprojekt lässt sich nicht öffnen"), { result.getErrorMessage() });
            return false;
        }
    }
    if (sound.has_value())
        applySoundState(*sound);
    else if (practice.sound == Practice::Sound::project && ! projectHadSound)
        showTutorialProblems(running.title + uiText(": Übungsprojekt ohne Sound"), { uiText("Das Projekt wurde ohne Sound gespeichert.") });
    practiceReturn = std::move(back);
    if (tutorialUsage != nullptr)
        tutorialUsage->write(running.id, running.version, "practice", {},
                             { { "project", practice.project != Practice::Project::current }, { "sound", practice.sound != Practice::Sound::current }, { "resumed", resumed } });
    return true;
}

void MainComponent::leavePractice(bool finished)
{
    if (! practiceReturn.has_value())
        return;
    const auto back = std::move(*practiceReturn);
    practiceReturn.reset();
    if (! switchingTutorial && ! tutorialPreviewRunning && tutorialManager != nullptr)
        tutorialManager->clearResumeOffer(back.tutorialId);
    const auto folder = practiceFolder(back.tutorialId);
    const auto open = arrangementController.projectFile();
    if (open.isAChildOf(folder) || (back.keptAs != juce::File() && open == back.keptAs))
    {
        // The practice stays for a begun tutorial; a finished one throws it away.
        if (! finished)
            arrangementView.autosave();
        if (back.project.existsAsFile())
        {
            if (const auto result = arrangementController.openProject(back.project); result.failed())
                status.setText(result.getErrorMessage(), juce::dontSendNotification);
        }
        else
            arrangementController.newProject();
    }
    if (finished)
        folder.deleteRecursively();
    if (back.sound.has_value())
        applySoundState(*back.sound);
    status.setText(uiText("Zurück in deinem Projekt") + (back.sound.has_value() ? uiText(" mit deinem Sound.") : juce::String(".")), juce::dontSendNotification);
}

void MainComponent::tutorialEnded(const tutorial::Tutorial& ended, bool finished)
{
    checkpoints.reset();
    endTutorialViewFilters();
    const auto inPractice = practiceReturn.has_value() && practiceReturn->tutorialId == ended.id;
    // Closed on purpose (or done): nothing to offer at the next start. Left running or
    // left in the practice with "Später", it is offered.
    if (! switchingTutorial && ! tutorialPreviewRunning && (finished || ! inPractice))
        tutorialManager->clearResumeOffer(ended.id);
    if (! inPractice)
        return;
    if (switchingTutorial || tutorialPreviewRunning)
    {
        leavePractice(finished);
        return;
    }
    // "Next tutorial" pressed: onNextTutorial asks whether to go on, not whether to leave.
    if (tutorialHost->isEndingForNextTutorial())
        return;
    if (finished && practiceHasRecording(ended.id))
    {
        offerKeepingPractice(ended.title, [safe = juce::Component::SafePointer<MainComponent>(this)]
        {
            if (safe != nullptr)
                safe->askLeavingPractice(true);
        });
        return;
    }
    askLeavingPractice(finished);
}

void MainComponent::askLeavingPractice(bool finished)
{
    const auto message = (finished ? uiText("Geschafft! ") : uiText("Dein Fortschritt bleibt; beim nächsten Start geht es in der Übung weiter. "))
                       + uiText("Zurück zu deinem Projekt und deinem Sound?");
    auto options = juce::MessageBoxOptions()
                       .withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Übung verlassen"))
                       .withMessage(message)
                       .withButton(uiText("Zurück zu meinem Projekt"))
                       .withButton(uiText("Später"))
                       .withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), finished](int button)
    {
        // "Später": the tutorial menu leads back; closing the app restores the user's project anyway.
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus(); // the shortcuts work again
        if (button == 1)
            safe->leavePractice(finished);
    });
}

void MainComponent::askNextTutorial(const juce::String& next)
{
    const auto* entry = tutorialManager != nullptr ? tutorialManager->find(next) : nullptr;
    if (entry == nullptr)
    {
        askLeavingPractice(true);
        return;
    }
    auto options = juce::MessageBoxOptions()
                       .withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Weiter zum nächsten Tutorial?"))
                       .withMessage(uiText("Geschafft! Als Nächstes: „") + entry->title + uiText("“."))
                       .withButton(uiText("Ja, weiter"))
                       .withButton(uiText("Zurück zu meinem Projekt"))
                       .withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), next](int button)
    {
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus(); // the shortcuts work again
        // The finished tutorial's practice is left either way (Escape counts as going back).
        safe->leavePractice(true);
        if (button == 1)
            safe->startTutorial(next);
    });
}

juce::File MainComponent::revealedLibraryRecord(const juce::String& tutorialId)
{
    // Entries brought back by an import stay visible when the tutorial goes on after a restart.
    return audioEngine.appSettings().settingsFile().getParentDirectory().getChildFile("tutorial-revealed").getChildFile(tutorialId + ".txt");
}

void MainComponent::hideLibraryItemsLikeExtras()
{
    if (tutorialHost == nullptr || ! tutorialHost->isActive())
        return;
    const auto& running = tutorialHost->tutorialGuide().tutorial();
    const auto revealed = juce::StringArray::fromLines(revealedLibraryRecord(running.id).loadFileAsString());
    for (const auto& extra : running.extras)
    {
        const auto size = extra.file.getSize();
        for (const auto* library : { static_cast<const LibraryManager*>(&namLibrary), static_cast<const LibraryManager*>(&irLibrary) })
            for (const auto& item : library->items())
                if (! item.isMissing() && item.linkedFile.getSize() == size && item.linkedFile.hasIdenticalContentTo(extra.file))
                {
                    if (std::none_of(practiceLibraryEntries.begin(), practiceLibraryEntries.end(), [&](const auto& kept) { return kept.id == item.id; }))
                        practiceLibraryEntries.push_back({ item.id, library == &namLibrary, item.displayName, item.tags });
                    if (! revealed.contains(item.id.toString()))
                        hiddenLibraryItems.addIfNotAlreadyThere(item.id);
                }
    }
    namBrowser.refresh();
    irBrowser.refresh();
    fillModelSelectors();
    showAmpSelection(currentSound);
    showLibrarySelection(currentSound);
}

void MainComponent::endTutorialViewFilters()
{
    if (! ampsWithConfigurationsOnly && hiddenLibraryItems.isEmpty() && practiceLibraryEntries.empty())
        return;
    ampsWithConfigurationsOnly = false;
    hiddenLibraryItems.clear();
    // The practice entries get their names and tags back.
    if (! practiceLibraryEntries.empty())
    {
        for (const auto& kept : practiceLibraryEntries)
        {
            auto& library = kept.nam ? static_cast<LibraryManager&>(namLibrary) : static_cast<LibraryManager&>(irLibrary);
            if (library.find(kept.id) != nullptr)
            {
                library.rename(kept.id, kept.name);
                library.setTags(kept.id, kept.tags);
            }
        }
        practiceLibraryEntries.clear();
        auto& settings = audioEngine.appSettings();
        settings.saveNamLibrary(namLibrary.toValueTree());
        settings.saveIrLibrary(irLibrary.toValueTree());
        settings.flush();
    }
    namBrowser.refresh();
    irBrowser.refresh();
    fillModelSelectors();
    showAmpSelection(currentSound);
    showLibrarySelection(currentSound);
}

bool MainComponent::isHiddenLibraryFile(const juce::File& file) const
{
    for (const auto& id : hiddenLibraryItems)
        for (const auto* library : { static_cast<const LibraryManager*>(&namLibrary), static_cast<const LibraryManager*>(&irLibrary) })
            if (const auto* item = library->find(id); item != nullptr && item->linkedFile == file)
                return true;
    return false;
}

bool MainComponent::isHiddenCuratedModel(const CuratedAmpModel& model) const
{
    return ! hiddenLibraryItems.isEmpty() && isHiddenLibraryFile(defaultAssetsDirectory().getChildFile(model.namFile));
}

bool MainComponent::practiceHasRecording(const juce::String& tutorialId)
{
    const auto folder = practiceFolder(tutorialId);
    if (! folder.getChildFile("recorded").existsAsFile() || ! arrangementController.projectFile().isAChildOf(folder))
        return false;
    // Undone down to nothing (A1's "Alles verwerfen"): there is nothing left to keep.
    for (const auto& track : arrangementController.state().tracks)
        if (! track.clips.empty())
            return true;
    return false;
}

void MainComponent::offerKeepingPractice(const juce::String& tutorialTitle, std::function<void()> then)
{
    auto options = juce::MessageBoxOptions()
                       .withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Projekt speichern?"))
                       .withMessage(uiText("In „") + tutorialTitle + uiText("“ hast du aufgenommen. Die Übung wird gelöscht, wenn du sie verlässt. "
                                    "Soll sie mit allen Aufnahmen als eigenes Projekt gespeichert werden?"))
                       .withButton(uiText("Speichern …"))
                       .withButton(uiText("Nicht speichern"))
                       .withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), title = tutorialTitle, then = std::move(then)](int button)
    {
        if (safe == nullptr)
            return;
        if (button != 1)
        {
            then();
            return;
        }
        const auto suggested = apppaths::documentsFolder().getChildFile("Projekte").getChildFile(juce::File::createLegalFileName(title) + ".tonproj");
        safe->practiceChooser = std::make_shared<juce::FileChooser>(uiText("Projekt speichern unter"), suggested, "*.tonproj");
        safe->practiceChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                               | juce::FileBrowserComponent::warnAboutOverwriting,
            [safe, title, then](const juce::FileChooser& chooser)
            {
                if (safe == nullptr)
                    return;
                auto file = chooser.getResult();
                safe->practiceChooser.reset();
                if (file != juce::File())
                {
                    // As "Speichern unter": each project gets its own folder, recordings move into its Audio folder.
                    file = file.withFileExtension(".tonproj");
                    if (file.getParentDirectory().getFileName() != file.getFileNameWithoutExtension())
                        file = file.getParentDirectory().getChildFile(file.getFileNameWithoutExtension()).getChildFile(file.getFileName());
                    const auto result = safe->arrangementController.saveAs(file, true);
                    if (result.wasOk() && safe->practiceReturn.has_value())
                        safe->practiceReturn->keptAs = safe->arrangementController.projectFile();
                    safe->status.setText(result.wasOk() ? uiText("Gespeichert: ") + safe->arrangementController.projectFile().getFullPathName()
                                                        : result.getErrorMessage(),
                                         juce::dontSendNotification);
                    if (result.failed())
                    {
                        // Not kept: ask again rather than throw the recordings away.
                        safe->offerKeepingPractice(title, then);
                        return;
                    }
                }
                then();
            });
    });
}

//==============================================================================
void MainComponent::showHandbookSection(const juce::String& section)
{
    const auto text = tutorial::handbookSection(section);
    if (text.isEmpty())
    {
        if (tutorial::handbook().existsAsFile())
            tutorial::handbook().startAsProcess();
        else
            status.setText(uiText("Das Handbuch wurde nicht gefunden."), juce::dontSendNotification);
        return;
    }
    if (handbookWindow == nullptr)
        handbookWindow = std::make_unique<HandbookWindow>();
    static_cast<HandbookWindow&>(*handbookWindow).show(section, text, tutorial::handbook());
}

void MainComponent::offerTutorialAfterSetup()
{
    if (tutorialManager == nullptr || tutorialHost == nullptr || tutorialHost->isActive() || tutorialOfferSuppressed)
        return;
    const auto id = tutorialManager->offerAfterSetup();
    const auto* entry = tutorialManager->find(id);
    if (entry == nullptr)
        return;
    auto options = juce::MessageBoxOptions()
                       .withIconType(juce::MessageBoxIconType::InfoIcon)
                       .withTitle(uiText("Kurzer Rundgang?"))
                       .withMessage(uiText("„") + entry->title + uiText("“ zeigt dir in wenigen Minuten, wie JamFoundry funktioniert: "
                                    "rechts erscheint eine Leiste mit Aufgaben, Tipps und „Zeig es mir“. "
                                    "Du findest alle Tutorials jederzeit oben unter „Tutorial“."))
                       .withButton(uiText("Los geht's"))
                       .withButton(uiText("Später"))
                       .withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), id, version = entry->version](int button)
    {
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus(); // the shortcuts (and F2 … F4) work again
        if (safe->tutorialUsage != nullptr)
            safe->tutorialUsage->write(id, version, button == 1 ? "offerAccepted" : "offerDeclined");
        if (button == 1)
            safe->startTutorial(id);
    });
}

void MainComponent::reloadTutorialFiles()
{
    // Only files opened by hand for this session are watched (the folders are rescanned by the menu).
    if (tutorialManager == nullptr || tutorialHost == nullptr || ! tutorialHost->isActive() || tutorialPreviewRunning
        || ! tutorialManager->watchesFiles())
        return;
    const auto changed = tutorialManager->poll();
    const auto& running = tutorialHost->tutorialGuide().tutorial();
    if (! changed.contains(running.id))
        return;
    auto loaded = tutorialManager->load(running.id);
    if (! loaded.ok())
    {
        juce::String first;
        for (const auto& diagnostic : loaded.diagnostics)
            if (diagnostic.isError())
            {
                first = diagnostic.path + "  " + diagnostic.message;
                break;
            }
        tutorialHost->showNotice(uiText("Die geänderte Tutorial-Datei hat Fehler, es läuft die vorige Fassung weiter: ") + first);
        return;
    }
    // The goals reached so far stay reached (by id).
    const auto progress = tutorialHost->tutorialGuide().progress();
    tutorialHost->start(std::move(*loaded.tutorial), progress, false);   // prepare ran at the start already
    tutorialHost->showNotice(uiText("Die Tutorial-Datei wurde neu geladen."));
}

void MainComponent::setTutorialTextScale(float scale)
{
    tutorialHost->sidebarComponent().setTextScale(scale);
    auto& settings = audioEngine.appSettings();
    auto uiState = settings.loadUiState();
    if (! uiState.isValid())
        uiState = juce::ValueTree("uiState");
    uiState.setProperty("tutorialTextScale", scale, nullptr);
    settings.saveUiState(uiState);
    resized();
    repaint();
}

juce::File MainComponent::tutorialUserFolder()
{
    return audioEngine.appSettings().settingsFile().getParentDirectory().getChildFile("tutorials");
}

void MainComponent::importTutorials(juce::Array<juce::File> files)
{
    if (files.isEmpty() || tutorialManager == nullptr)
        return;
    const auto source = files.removeAndReturn(0);
    const auto next = [safe = juce::Component::SafePointer<MainComponent>(this), files]
    {
        if (safe != nullptr)
        {
            safe->grabKeyboardFocus(); // the shortcuts work again
            safe->importTutorials(files);
        }
    };

    // Every tutorial checked completely (an archive unpacked into a scratch folder) before anything is copied.
    const auto scratch = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("JamFoundry-tutorial-import", "", false);
    auto set = std::make_shared<tutorial::PackageSet>(tutorial::readPackages(source, scratch));
    const auto cleanUp = [scratch] { scratch.deleteRecursively(); };
    const auto many = set->tutorials.size() > 1 || set->title.isNotEmpty();
    const auto title = set->title.isNotEmpty() ? set->title
                       : set->tutorials.size() == 1 && set->tutorials.front().title.isNotEmpty() ? set->tutorials.front().title : source.getFileName();
    if (! set->ok())
    {
        cleanUp();
        if (set->catalogTooNew())
        {
            auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::WarningIcon)
                               .withTitle(uiText("Tutorial nicht importiert"))
                               .withMessage(uiText("„") + title + uiText("“ braucht eine neuere JamFoundry-Version. Nach einem Update lässt es sich importieren."))
                               .withButton(uiText("OK")).withAssociatedComponent(this);
            juce::AlertWindow::showAsync(options, [next](int) { next(); });
            return;
        }
        // The findings per tutorial; nothing of the package is imported.
        juce::StringArray lines;
        const auto add = [&lines, many](const juce::String& who, const std::vector<tutorial::Diagnostic>& diagnostics)
        {
            for (const auto& diagnostic : diagnostics)
                if (diagnostic.isError())
                    lines.add((many && who.isNotEmpty() ? who + ": " : juce::String()) + (diagnostic.path.isNotEmpty() ? diagnostic.path + "  " : juce::String()) + diagnostic.message);
        };
        add({}, set->diagnostics);
        for (const auto& package : set->tutorials)
            add(package.title.isNotEmpty() ? package.title : package.id, package.diagnostics);
        showTutorialProblems(uiText("„") + title + uiText("“ lässt sich nicht importieren"), lines);
        next();
        return;
    }

    const auto install = [safe = juce::Component::SafePointer<MainComponent>(this), set, title, many, cleanUp, next]
    {
        if (safe == nullptr)
            return cleanUp();
        const auto result = tutorial::installPackages(*set, safe->tutorialUserFolder());
        cleanUp();
        if (result.failed())
        {
            safe->showTutorialProblems(uiText("„") + title + uiText("“ lässt sich nicht importieren"), { result.getErrorMessage() });
            return next();
        }
        safe->tutorialManager->rescan();
        int notes = 0;
        juce::String firstNote;
        for (const auto& package : set->tutorials)
        {
            if (safe->tutorialUsage != nullptr)
                safe->tutorialUsage->write(package.id, package.version, "imported", {});
            for (const auto& diagnostic : package.diagnostics)
                if (! diagnostic.isError() && ++notes == 1)
                    firstNote = diagnostic.message;
        }
        auto message = many ? uiText("„") + title + uiText("“ (") + juce::String(static_cast<int>(set->tutorials.size())) + uiText(" Tutorials) steht jetzt im Tutorial-Menü.")
                            : uiText("„") + title + uiText("“ steht jetzt im Tutorial-Menü.");
        if (notes > 0)
            message << uiText("\n\n") << juce::String(notes) << uiText(" Hinweis(e), z. B.: ") << firstNote;
        auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::InfoIcon)
                           .withTitle(uiText("Tutorial importiert")).withMessage(message)
                           .withButton(uiText("Jetzt starten")).withButton(uiText("Später")).withAssociatedComponent(safe.getComponent());
        juce::AlertWindow::showAsync(options, [safe, id = set->tutorials.front().id, next](int button)
        {
            if (safe != nullptr && button == 1)
            {
                safe->grabKeyboardFocus();
                safe->startTutorial(id);
                return; // the rest of the files wait for the next import
            }
            next();
        });
    };

    // One question for the whole package: what is new, what is replaced (with both versions). Nothing is copied before the answer.
    const auto plan = tutorial::importPlan(*set, [this](const juce::String& id) -> std::optional<int>
    {
        const auto* existing = tutorialManager->find(id);
        if (existing != nullptr && ! existing->openedByHand && tutorial::isRemovable(existing->file, tutorialUserFolder()))
            return existing->version;
        return std::nullopt;
    });
    juce::String message;
    if (! many)
    {
        const auto& package = set->tutorials.front();
        message = uiText("„") + title + uiText("“ von ") + package.authorName + "\n" + tutorialFacts(package.minutes, package.difficulty)
                  + "\n\n" + tutorial::markup::plain(package.description);
        if (plan.front().replaces)
            message << uiText("\n\nEs ersetzt die importierte Version ") << juce::String(plan.front().replacedVersion)
                    << (package.version < plan.front().replacedVersion ? uiText(" (die neue ist älter): Version ") : uiText(" durch Version "))
                    << juce::String(package.version) << ".";
    }
    else
    {
        message = uiText("Paket „") + title + uiText("“ mit ") + juce::String(static_cast<int>(set->tutorials.size())) + uiText(" Tutorials");
        if (set->description.isNotEmpty())
            message << "\n\n" << tutorial::markup::plain(set->description);
        for (size_t index = 0; index < plan.size(); ++index)
        {
            const auto& entry = plan[index];
            const auto& package = set->tutorials[index];
            message << "\n\n" << (entry.replaces ? uiText("ersetzt: ") : uiText("neu: ")) << "„" << entry.title << uiText("“ von ") << package.authorName
                    << " (" << tutorialFacts(package.minutes, package.difficulty) << "), " << uiText("Version ") << juce::String(entry.version);
            if (entry.replaces)
                message << uiText(" statt ") << juce::String(entry.replacedVersion) << (entry.version < entry.replacedVersion ? uiText(" (älter)") : juce::String());
        }
    }
    auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(many ? uiText("Tutorial-Paket importieren?") : uiText("Tutorial importieren?")).withMessage(message)
                       .withButton(uiText("Importieren")).withButton(uiText("Abbrechen")).withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [install, cleanUp, next](int button)
    {
        if (button == 1)
            return install();
        cleanUp();
        next();
    });
}

void MainComponent::removeImportedTutorial(const juce::String& id)
{
    const auto* entry = tutorialManager->find(id);
    if (entry == nullptr)
        return;
    auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon)
                       .withTitle(uiText("Tutorial entfernen?"))
                       .withMessage(uiText("„") + entry->title + uiText("“ und seine Dateien werden gelöscht. Der Fortschritt bleibt, falls du es wieder importierst."))
                       .withButton(uiText("Entfernen")).withButton(uiText("Abbrechen")).withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, [safe = juce::Component::SafePointer<MainComponent>(this), id, file = entry->file](int button)
    {
        if (safe == nullptr)
            return;
        safe->grabKeyboardFocus();
        if (button != 1)
            return;
        if (safe->tutorialHost->isActive() && safe->tutorialHost->tutorialGuide().tutorial().id == id)
            safe->tutorialHost->stop();
        if (const auto result = tutorial::removeInstalled(file, safe->tutorialUserFolder()); result.failed())
            safe->showTutorialProblems(uiText("Tutorial nicht entfernt"), { result.getErrorMessage() });
        safe->tutorialManager->rescan();
    });
}

bool MainComponent::startTutorialFile(const juce::File& file)
{
    if (tutorialManager == nullptr)
        return false;
    const auto& entry = tutorialManager->addFile(file);
    if (! entry.valid())
    {
        juce::StringArray lines;
        for (const auto& diagnostic : entry.diagnostics)
            if (diagnostic.isError())
                lines.add(diagnostic.path + "  " + diagnostic.message);
        showTutorialProblems(file.getFileName(), lines);
        return false;
    }
    return startTutorial(entry.id);
}

void MainComponent::fitWindowForTutorialRun()
{
    // Always the layout of a 1440 x 900 window (the tutorial sidebar docked beside the app), but
    // never larger than the screen's work area: synthetic clicks outside it would land on the
    // taskbar or another program. A smaller screen gets the same layout scaled down.
    auto* window = getTopLevelComponent();
    if (window == nullptr)
        return;
    auto workArea = [window]
    {
        const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        auto area = display != nullptr ? display->userArea : juce::Rectangle<int>(0, 0, 1440, 900);
        if (auto* peer = window->getPeer())
            if (const auto frame = peer->getFrameSizeIfPresent())
                area = frame->subtractedFrom(area);
        return area;
    };
    auto area = workArea();
    const auto scale = juce::jmin(1.0, area.getWidth() / 1440.0, area.getHeight() / 900.0);
    if (scale < 1.0)
    {
        auto& desktop = juce::Desktop::getInstance();
        desktop.setGlobalScaleFactor(desktop.getGlobalScaleFactor() * static_cast<float>(scale * 0.99));
        area = workArea();
        audioEngine.diagnosticLog().log(Logger::Level::info, "[Tutorial] screen smaller than 1440 x 900: the window is scaled by " + juce::String(scale * 0.99, 2));
    }
    window->setBounds(area.withSizeKeepingCentre(juce::jmin(1440, area.getWidth()), juce::jmin(900, area.getHeight())));
}

void MainComponent::searchPluginsForTutorialRun(std::function<void()> then)
{
    if (scanningPlugins)
    {
        // A first start searches already: wait for it.
        juce::Timer::callAfterDelay(500, [self = juce::Component::SafePointer<MainComponent>(this), then = std::move(then)]() mutable
        {
            if (self != nullptr)
                self->searchPluginsForTutorialRun(std::move(then));
        });
        return;
    }
    if (tutorialRunSearchedPlugins)
    {
        then();
        return;
    }
    // The saved catalog may know only some plugins; a goal's "requires" is decided at its start.
    tutorialRunSearchedPlugins = true;
    audioEngine.diagnosticLog().log(Logger::Level::info, "[Tutorial] searching the plugins before the run");
    scanPlugins({}, std::move(then));
}

void MainComponent::exportTutorialPreviews(const juce::File& folder, const juce::File& tutorialFile, std::function<void()> done)
{
    if (scanningPlugins || ! tutorialRunSearchedPlugins)
    {
        searchPluginsForTutorialRun([self = juce::Component::SafePointer<MainComponent>(this), folder, tutorialFile, done]
        {
            if (self != nullptr)
                self->exportTutorialPreviews(folder, tutorialFile, done);
        });
        return;
    }
    folder.createDirectory();
    const auto source = tutorialFile != juce::File() ? tutorialFile : defaultAssetsDirectory().getParentDirectory().getChildFile("tutorials").getChildFile("rundgang.tutorial.json");
    auto loaded = tutorial::loadTutorialForApp(source, tutorial::Catalog::instance(), tutorialManager->language());
    const auto writeReport = [folder](const juce::var& report) { folder.getChildFile("report.json").replaceWithText(juce::JSON::toString(report)); };
    if (! loaded.ok())
    {
        writeReport(tutorial::checkReport(source, loaded));
        if (done)
            done();
        return;
    }

    struct Run
    {
        enum class Phase { start, goal, steps, finish };
        Phase phase = Phase::start;
        int goal = -1, shotStep = -1, counter = 0;
        juce::Array<juce::var> steps, goals;
    };
    auto run = std::make_shared<Run>();
    juce::Component::SafePointer<MainComponent> self(this);
    tutorialPreviewRunning = true;
    fitWindowForTutorialRun();
    setView(View::rig);
    // As the user would start it: with its practice project and sound (extras in the output folder).
    enterPractice(*loaded.tutorial, false);
    tutorialExtrasRoot = folder.getChildFile(uiText("Tutorial-Dateien"));
    provideTutorialExtras(*loaded.tutorial);
    const auto tutorialId = loaded.tutorial->id;
    tutorialHost->start(std::move(*loaded.tutorial));

    const auto write = [folder, run](const juce::String& name, const juce::Image& image)
    {
        const auto fileName = "tutorial-" + juce::String(++run->counter).paddedLeft('0', 2) + "-" + name + ".png";
        const auto file = folder.getChildFile(fileName);
        file.deleteFile();
        juce::FileOutputStream stream(file);
        juce::PNGImageFormat().writeImageToStream(image, stream);
        return fileName;
    };
    // The window the step's control is in: the app, another window (its content) or the open menu.
    const auto capture = [self, write](const juce::String& name, const juce::String& anchor) -> std::pair<juce::String, juce::String>
    {
        self->tutorialHost->spotlightLayer().refresh();
        auto& anchors = tutorial::anchors();
        if (anchor.isNotEmpty() && anchors.isMenuItem(anchor))
            if (auto* menu = anchors.openMenu())
            {
                menu->repaint();
                return { write(name, menu->createComponentSnapshot(menu->getLocalBounds(), true, 1.0f)), "menu" };
            }
        if (const auto found = anchor.isNotEmpty() ? anchors.find(anchor) : std::nullopt; found.has_value() && found->host != nullptr)
            if (auto* window = dynamic_cast<juce::ResizableWindow*>(found->host->getTopLevelComponent());
                window != nullptr && window != self->getTopLevelComponent() && window->getContentComponent() != nullptr)
            {
                auto* content = window->getContentComponent();
                return { write(name, content->createComponentSnapshot(content->getLocalBounds(), true, 1.0f)), "window" };
            }
        return { write(name, self->createComponentSnapshot(self->getLocalBounds(), true, 1.0f)), "main" };
    };

    auto tick = std::make_shared<std::function<void()>>();
    *tick = [self, run, tick, capture, writeReport, done, source, tutorialId]
    {
        if (self == nullptr)
            return;
        auto& host = *self->tutorialHost;
        host.update();
        const auto& guide = host.tutorialGuide();
        const auto& walk = host.tutorialWalkthrough();
        const auto goalId = [&](int index) { return guide.tutorial().goals[static_cast<size_t>(index)].id; };
        switch (run->phase)
        {
            case Run::Phase::start:
                // Goals already met (by the app's state) are ticked off at once.
                for (int index = 0; index < guide.numGoals(); ++index)
                    if (guide.state(index) == tutorial::Guide::GoalState::reached)
                        run->goals.add(juce::JSON::parse("{\"goal\":\"" + goalId(index) + "\",\"result\":\"alreadyReached\"}"));
                capture("start", {});
                run->phase = Run::Phase::goal;
                break;
            case Run::Phase::goal:
            {
                run->goal = guide.currentGoal();
                if (run->goal < 0)
                {
                    run->phase = Run::Phase::finish;
                    break;
                }
                const auto& goal = guide.tutorial().goals[static_cast<size_t>(run->goal)];
                if (! goal.tips.empty())
                {
                    host.tip();
                    capture(goal.id + "-tipp", {});
                }
                run->shotStep = -1;
                host.showMe();
                run->phase = Run::Phase::steps;
                break;
            }
            case Run::Phase::steps:
            {
                const auto stillCurrent = guide.currentGoal() == run->goal;
                if (! walk.isRunning() || ! stillCurrent)
                {
                    juce::PopupMenu::dismissAllActiveMenus();
                    auto* entry = new juce::DynamicObject();
                    entry->setProperty("goal", goalId(run->goal));
                    entry->setProperty("result", stillCurrent ? "skippedByPreview" : "reached");
                    run->goals.add(juce::var(entry));
                    if (stillCurrent)
                        host.skip();
                    run->phase = Run::Phase::goal;
                    break;
                }
                if (walk.phase() == tutorial::Walkthrough::Phase::showing && walk.index() != run->shotStep)
                {
                    run->shotStep = walk.index();
                    const auto anchor = walk.anchor();
                    const auto [image, where] = capture(goalId(run->goal) + "-" + juce::String(walk.index() + 1), anchor);
                    auto* entry = new juce::DynamicObject();
                    entry->setProperty("goal", goalId(run->goal));
                    entry->setProperty("step", walk.index());
                    entry->setProperty("anchor", anchor);
                    entry->setProperty("found", ! anchor.isEmpty() && ! walk.anchorMissing());
                    if (const auto bounds = walk.bounds())
                        entry->setProperty("screen", juce::Array<juce::var> { bounds->getX(), bounds->getY(), bounds->getWidth(), bounds->getHeight() });
                    entry->setProperty("window", where);
                    entry->setProperty("image", image);
                    run->steps.add(juce::var(entry));
                    host.next();
                }
                break;
            }
            case Run::Phase::finish:
            {
                capture("finished", {});
                auto* report = new juce::DynamicObject();
                report->setProperty("tutorial", tutorialId);
                report->setProperty("file", source.getFullPathName());
                report->setProperty("steps", run->steps);
                report->setProperty("goals", run->goals);
                writeReport(juce::var(report));
                host.stop();
                self->tutorialPreviewRunning = false;
                if (done)
                    done();
                return;
            }
        }
        juce::Timer::callAfterDelay(250, [tick] { (*tick)(); });
    };
    juce::Timer::callAfterDelay(400, [tick] { (*tick)(); });
}

void MainComponent::setTutorialLanguage(const juce::String& language)
{
    if (tutorialManager != nullptr)
        tutorialManager->setLanguage(language);
    if (tutorialHost != nullptr)
        tutorialHost->setKeyLanguage(language);
}

//==============================================================================
// --tutorial-anchors and --tutorial-verify
namespace
{
void writePng(const juce::File& file, const juce::Image& image)
{
    file.deleteFile();
    juce::FileOutputStream stream(file);
    juce::PNGImageFormat().writeImageToStream(image, stream);
}

/** A position of the desktop (scaled by Desktop's global scale factor, like every component
    position) in the window's own coordinates, which do not know that factor. */
juce::Point<float> peerPosition(juce::ComponentPeer& peer, juce::Point<int> screen)
{
    return peer.globalToLocal(screen.toFloat() * juce::Desktop::getInstance().getGlobalScaleFactor());
}

/** Closes menus and every window but the main one (windows opened by a route). */
void closeExtraWindows(juce::Component* mainWindow)
{
    juce::PopupMenu::dismissAllActiveMenus();
    auto& desktop = juce::Desktop::getInstance();
    juce::Array<juce::Component::SafePointer<juce::DocumentWindow>> windows;
    for (int index = 0; index < desktop.getNumComponents(); ++index)
        if (auto* window = dynamic_cast<juce::DocumentWindow*>(desktop.getComponent(index)); window != nullptr && window != mainWindow && window->isVisible())
            windows.add(window);
    for (auto& window : windows)
        if (window != nullptr)
            window->closeButtonPressed();
}

/** A real click (or double click) at a screen position: the pointer moves there,
    then the window under it gets the press and release, as from the mouse. */
bool clickAt(juce::Point<int> screen, bool twice)
{
    auto* target = juce::Desktop::getInstance().findComponentAt(screen);
    if (target == nullptr || target->getPeer() == nullptr)
        return false;
    juce::Desktop::setMousePosition(screen);
    auto* peer = target->getPeer();
    const auto local = peerPosition(*peer, screen);
    const auto send = [&](juce::ModifierKeys buttons)
    {
        // What the platform code sets for a real button: menus read it to tell a press from a release.
        juce::ModifierKeys::currentModifiers = juce::ModifierKeys::currentModifiers.withoutMouseButtons().withFlags(buttons.getRawFlags());
        peer->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, local, buttons, juce::MouseInputSource::defaultPressure,
                               juce::MouseInputSource::defaultOrientation, juce::Time::currentTimeMillis());
    };
    send({});
    for (int click = 0; click < (twice ? 2 : 1); ++click)
    {
        send(juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier));
        send({});
    }
    return true;
}

template <class Type>
Type* findIn(juce::Component* host)
{
    if (host == nullptr)
        return nullptr;
    if (auto* found = dynamic_cast<Type*>(host))
        return found;
    for (auto* child : host->getChildren())
        if (auto* found = findIn<Type>(child))
            return found;
    return nullptr;
}

juce::var screenArray(juce::Rectangle<int> area)
{
    return juce::Array<juce::var> { area.getX(), area.getY(), area.getWidth(), area.getHeight() };
}
} // namespace

void MainComponent::auditTutorialAnchors(const juce::File& folder, std::function<void(bool)> done)
{
    folder.createDirectory();
    fitWindowForTutorialRun();
    // A project with every kind of track: the track anchors are looked for on each.
    arrangementController.newProject();
    const auto drumTrack = arrangementController.addDrumTrack();
    const auto midiTrack = arrangementController.addMidiTrack();
    arrangementController.addReturnTrack();
    // Song parts with chords, the same parts on the drum track, a MIDI clip with an organ:
    // the anchors of the editors that need them (catalog revision 3) are looked for too.
    arrangementController.perform("Anker", [drumTrack](daw::ArrangementState& state)
    {
        std::vector<daw::ChordSection> parts;
        std::vector<daw::DrumSection> drums;
        int first = 0;
        for (const auto* name : { "Intro", "Strophe", "Refrain" })
        {
            daw::ChordSection part;
            part.name = name;
            part.firstBar = first;
            part.bars = 4;
            part.text = "G | D | Em | C";
            parts.push_back(part);
            daw::DrumSection drum;
            drum.name = name;
            drum.firstBar = first;
            drum.bars = 4;
            if (const auto* track = state.findTrack(drumTrack); track != nullptr && ! track->patterns.empty())
                drum.groove = track->patterns.front().name;
            drums.push_back(drum);
            first += 4;
        }
        daw::harmony::setSections(state, std::move(parts));
        if (const auto index = state.trackIndex(drumTrack); index >= 0)
            daw::grooves::setSections(state, index, std::move(drums));
    });
    arrangementController.insertMidiClip(midiTrack, 0, 4);
    arrangementController.setTrackInstrument(midiTrack, daw::Organ::settingsFor(daw::Organ::rockPresetId()));

    struct Probe
    {
        juce::String anchor, value, label, kind;   // anchor: the concrete name
        std::vector<juce::String> route;
        bool required = true;
        juce::String shownWhen;
    };
    auto probes = std::make_shared<std::vector<Probe>>();
    for (const auto& spec : tutorial::Catalog::instance().anchors())
    {
        if (spec.id == "app.tutorialSidebar")
            continue; // looked at with a running tutorial, at the end
        // Anchors that show only in a state the user makes are reported, not required.
        const auto required = spec.shownWhen.isEmpty();
        if (spec.keys.empty())
        {
            probes->push_back({ spec.id, {}, {}, {}, spec.route, required, spec.shownWhen });
            continue;
        }
        const auto& key = spec.keys.front();
        if (key.kind == tutorial::KeySpec::Kind::track)
        {
            // Required on the first track of the kinds that have the control (audio unless the catalog says
            // otherwise); on the other kinds only reported.
            const auto kinds = spec.trackKinds.isEmpty() ? juce::StringArray { "audio" } : spec.trackKinds;
            juce::StringArray seen;
            for (const auto& track : arrangementController.state().tracks)
            {
                const juce::String kind = track.isReturn() ? "return" : track.drums ? "drum" : track.hasInstrument() ? "midi" : "audio";
                probes->push_back({ spec.id + "/" + track.id.toString(), track.id.toString(), track.name, kind, spec.route,
                                    required && kinds.contains(kind) && ! seen.contains(kind), spec.shownWhen });
                seen.addIfNotAlreadyThere(kind);
            }
        }
        else
            for (const auto& value : key.kind == tutorial::KeySpec::Kind::text ? spec.examples : key.choices)
                probes->push_back({ spec.id + "/" + value, value, value, {}, spec.route, required, spec.shownWhen });
    }

    struct Run
    {
        size_t index = 0;
        int missing = 0, shots = 0;
        double since = 0.0;
        bool routed = false;
        juce::Array<juce::var> results;
    };
    auto run = std::make_shared<Run>();
    juce::Component::SafePointer<MainComponent> self(this);
    tutorialPreviewRunning = true;
    auto tick = std::make_shared<std::function<void()>>();
    *tick = [self, run, probes, tick, folder, done]
    {
        if (self == nullptr)
            return;
        auto& anchors = tutorial::anchors();
        const auto now = juce::Time::getMillisecondCounterHiRes();
        if (run->index < probes->size())
        {
            const auto& probe = (*probes)[run->index];
            if (! run->routed)
            {
                closeExtraWindows(self->getTopLevelComponent());
                self->setView(View::rig);
                for (const auto& action : probe.route)
                    tutorial::actions().run(action);
                run->routed = true;
                run->since = now;
            }
            const auto found = anchors.find(probe.anchor);
            if (found.has_value() || now - run->since > tutorial::Walkthrough::anchorTimeoutMs)
            {
                auto* entry = new juce::DynamicObject();
                entry->setProperty("anchor", probe.anchor.upToFirstOccurrenceOf("/", false, false));
                if (probe.value.isNotEmpty())
                    entry->setProperty("value", probe.label);
                if (probe.kind.isNotEmpty())
                    entry->setProperty("trackKind", probe.kind);
                entry->setProperty("found", found.has_value());
                entry->setProperty("required", probe.required);
                if (probe.shownWhen.isNotEmpty())
                    entry->setProperty("shownWhen", probe.shownWhen);
                if (found.has_value())
                {
                    entry->setProperty("screen", screenArray(found->screen));
                    entry->setProperty("ms", juce::roundToInt(now - run->since));
                }
                else if (probe.required)
                {
                    ++run->missing;
                    const auto name = "anchor-missing-" + juce::String(++run->shots).paddedLeft('0', 2) + ".png";
                    writePng(folder.getChildFile(name), self->createComponentSnapshot(self->getLocalBounds(), true, 1.0f));
                    entry->setProperty("image", name);
                }
                run->results.add(juce::var(entry));
                ++run->index;
                run->routed = false;
            }
            juce::Timer::callAfterDelay(60, [tick] { (*tick)(); });
            return;
        }

        // The sidebar: with a tutorial running.
        closeExtraWindows(self->getTopLevelComponent());
        tutorial::Tutorial probeTutorial;
        probeTutorial.id = "anchor-audit";
        probeTutorial.title = "Anker";
        tutorial::Goal goal;
        goal.id = "g";
        goal.title = "Ziel";
        goal.done = tutorial::when::never();
        probeTutorial.goals.push_back(std::move(goal));
        self->tutorialHost->start(std::move(probeTutorial));
        const auto sidebar = anchors.find("app.tutorialSidebar");
        auto* entry = new juce::DynamicObject();
        entry->setProperty("anchor", "app.tutorialSidebar");
        entry->setProperty("found", sidebar.has_value());
        entry->setProperty("required", true);
        run->results.add(juce::var(entry));
        if (! sidebar.has_value())
            ++run->missing;
        self->tutorialHost->stop();
        self->tutorialPreviewRunning = false;

        auto* report = new juce::DynamicObject();
        report->setProperty("catalog", tutorial::Catalog::revision);
        report->setProperty("missing", run->missing);
        report->setProperty("anchors", run->results);
        folder.getChildFile("anchors.json").replaceWithText(juce::JSON::toString(juce::var(report)));
        if (done)
            done(run->missing == 0);
    };
    juce::Timer::callAfterDelay(400, [tick] { (*tick)(); });
}

void MainComponent::verifyTutorial(const juce::File& folder, const juce::File& tutorialFile, std::function<void(bool)> done)
{
    using Kind = tutorial::SolutionStep::Kind;
    if (scanningPlugins || ! tutorialRunSearchedPlugins)
    {
        // A goal may need a bundled plugin (the Ton Tuner, Supermassive): search first.
        searchPluginsForTutorialRun([self = juce::Component::SafePointer<MainComponent>(this), folder, tutorialFile, done]
        {
            if (self != nullptr)
                self->verifyTutorial(folder, tutorialFile, done);
        });
        return;
    }
    folder.createDirectory();
    const auto source = tutorialFile != juce::File() ? tutorialFile : defaultAssetsDirectory().getParentDirectory().getChildFile("tutorials").getChildFile("rundgang.tutorial.json");
    auto loaded = tutorial::loadTutorialForApp(source, tutorial::Catalog::instance(), tutorialManager->language());
    const auto writeReport = [folder](const juce::var& report) { folder.getChildFile("verify.json").replaceWithText(juce::JSON::toString(report)); };
    if (! loaded.ok())
    {
        writeReport(tutorial::checkReport(source, loaded));
        if (done)
            done(false);
        return;
    }
    fitWindowForTutorialRun();
    tutorialPreviewRunning = true;
    setView(View::rig);
    // As the user would start it: with its practice project and sound.
    if (! enterPractice(*loaded.tutorial, false))
    {
        tutorialPreviewRunning = false;
        if (done)
            done(false);
        return;
    }
    // Extras in the output folder, not in the user's documents.
    tutorialExtrasRoot = folder.getChildFile(uiText("Tutorial-Dateien"));
    provideTutorialExtras(*loaded.tutorial);
    const auto tutorialId = loaded.tutorial->id;
    tutorialHost->start(std::move(*loaded.tutorial));

    struct Run
    {
        enum class Phase { goal, steps, settle, finish };
        Phase phase = Phase::goal;
        int goal = -1, failures = 0;
        size_t step = 0;
        double since = 0.0, waitUntil = 0.0;
        double lookingSince = 0.0; // since when the current step's anchor is looked for (0: not yet)
        juce::StringArray stepErrors;
        juce::Array<juce::var> goals;
    };
    auto run = std::make_shared<Run>();
    juce::Component::SafePointer<MainComponent> self(this);
    for (int index = 0; index < tutorialHost->tutorialGuide().numGoals(); ++index)
        if (tutorialHost->tutorialGuide().state(index) == tutorial::Guide::GoalState::reached)
        {
            auto* entry = new juce::DynamicObject();
            entry->setProperty("goal", tutorialHost->tutorialGuide().tutorial().goals[static_cast<size_t>(index)].id);
            entry->setProperty("result", "trueAtStart");
            run->goals.add(juce::var(entry));
        }

    auto tick = std::make_shared<std::function<void()>>();
    *tick = [self, run, tick, folder, source, tutorialId, writeReport, done]
    {
        if (self == nullptr)
            return;
        auto& host = *self->tutorialHost;
        host.update();
        const auto& guide = host.tutorialGuide();
        const auto now = juce::Time::getMillisecondCounterHiRes();
        const auto record = [&](const juce::String& result)
        {
            const auto& goal = guide.tutorial().goals[static_cast<size_t>(run->goal)];
            auto* entry = new juce::DynamicObject();
            entry->setProperty("goal", goal.id);
            entry->setProperty("result", result);
            entry->setProperty("steps", static_cast<int>(goal.solution.size()));
            if (! run->stepErrors.isEmpty())
                entry->setProperty("problems", run->stepErrors);
            const auto image = "verify-" + juce::String(run->goal + 1).paddedLeft('0', 2) + "-" + goal.id + ".png";
            writePng(folder.getChildFile(image), self->createComponentSnapshot(self->getLocalBounds(), true, 1.0f));
            entry->setProperty("image", image);
            run->goals.add(juce::var(entry));
        };
        switch (run->phase)
        {
            case Run::Phase::goal:
            {
                closeExtraWindows(self->getTopLevelComponent());
                run->goal = guide.currentGoal();
                if (run->goal < 0)
                {
                    run->phase = Run::Phase::finish;
                    break;
                }
                run->step = 0;
                run->stepErrors.clear();
                run->waitUntil = 0.0;
                run->lookingSince = 0.0;
                if (guide.tutorial().goals[static_cast<size_t>(run->goal)].confirmed)
                {
                    // Reached by "Weiter": press it.
                    host.confirm();
                    record("reached");
                    run->phase = Run::Phase::goal;
                    break;
                }
                if (guide.tutorial().goals[static_cast<size_t>(run->goal)].solution.empty())
                {
                    record("noSolution");
                    host.skip();
                    break;
                }
                run->phase = Run::Phase::steps;
                break;
            }
            case Run::Phase::steps:
            {
                const auto& goal = guide.tutorial().goals[static_cast<size_t>(run->goal)];
                // The last step's wait counts too ("wait" at the end), unless the goal is reached already.
                if (guide.currentGoal() == run->goal && now < run->waitUntil)
                    break;
                if (guide.currentGoal() != run->goal || run->step >= goal.solution.size())
                {
                    run->phase = Run::Phase::settle;
                    run->since = now;
                    break;
                }
                const auto& step = goal.solution[run->step];
                const auto context = guide.context(*self->tutorialProbe);
                auto anchor = step.anchor.isEmpty() ? juce::String() : context.concreteAnchor(step.anchor);
                auto& anchors = tutorial::anchors();
                std::optional<tutorial::Anchors::Found> found;
                if (anchor.isNotEmpty())
                {
                    // A track further down is scrolled into view first.
                    if (anchor.containsChar('/'))
                        tutorial::actions().run("reveal:" + anchor);
                    found = anchors.find(anchor);
                    if (! found.has_value())
                    {
                        // Brought on screen by its route (once), then waited for.
                        if (run->lookingSince == 0.0)
                        {
                            if (const auto* spec = tutorial::Catalog::instance().anchor(step.anchor.id))
                                for (const auto& action : spec->route)
                                    tutorial::actions().run(action);
                            run->lookingSince = now;
                        }
                        if (now - run->lookingSince < tutorial::Walkthrough::anchorTimeoutMs)
                            break;
                        run->stepErrors.add("step " + juce::String(static_cast<int>(run->step) + 1) + ": anchor not on screen: " + anchor);
                        self->audioEngine.diagnosticLog().log(Logger::Level::debug, "[Verify] " + goal.id + ": not on screen: " + anchor
                            + (tutorial::anchors().openMenu() != nullptr ? " (a menu is open)" : " (no menu open)"));
                        ++run->step;
                        run->waitUntil = 0.0;
                        run->lookingSince = 0.0;
                        break;
                    }
                }
                auto ok = true;
                auto settle = 250;
                switch (step.kind)
                {
                    case Kind::click:
                    case Kind::doubleClick:
                        {
                            // Which control the press reaches (in the log: an overlay in the way shows here).
                            const auto point = found->screen.getCentre();
                            auto* under = juce::Desktop::getInstance().findComponentAt(point);
                            if (under != nullptr)
                                if (auto* top = under->getTopLevelComponent())
                                    under = top->getComponentAt(top->getLocalPoint(nullptr, point));
                            self->audioEngine.diagnosticLog().log(Logger::Level::debug, "[Verify] " + goal.id + " step " + juce::String(static_cast<int>(run->step) + 1) + ": click "
                                + anchor + " at " + point.toString() + " on " + (under != nullptr ? juce::String(typeid(*under).name()) + " \"" + under->getName() + "\"" : juce::String("nothing")));
                        }
                        ok = clickAt(found->screen.getCentre(), step.kind == Kind::doubleClick);
                        if (! ok) // another window covers the point, or it is off the screen
                        {
                            const auto* window = self->getTopLevelComponent();
                            const auto outside = window != nullptr && ! window->getScreenBounds().contains(found->screen.getCentre());
                            anchor << (outside ? " (outside the app's window at " : " (no window of the app at ") << found->screen.getCentre().toString() << ")";
                        }
                        settle = 400;
                        break;
                    case Kind::type:
                        if (auto* editor = findIn<juce::TextEditor>(found->host))
                        {
                            editor->grabKeyboardFocus();
                            editor->setText(step.text, true);
                            if (step.enter)
                                editor->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
                        }
                        else if (auto* label = findIn<juce::Label>(found->host))
                            label->setText(step.text, juce::sendNotificationSync);
                        else
                            ok = false;
                        break;
                    case Kind::select:
                        if (auto* box = findIn<juce::ComboBox>(found->host))
                        {
                            ok = false;
                            for (int item = 0; item < box->getNumItems(); ++item)
                                if (box->getItemText(item) == step.text)
                                {
                                    box->setSelectedItemIndex(item, juce::sendNotificationSync);
                                    ok = true;
                                }
                        }
                        else
                            ok = false;
                        break;
                    case Kind::set:
                        if (auto* slider = findIn<juce::Slider>(found->host))
                            slider->setValue(step.value, juce::sendNotificationSync);
                        else
                            ok = false;
                        break;
                    case Kind::key:
                    {
                        // A control of the app with the focus gets the key as from the keyboard
                        // (text fields, then up to the shortcuts); otherwise the shortcuts get it.
                        auto* focused = juce::Component::getCurrentlyFocusedComponent();
                        if (focused != nullptr && self->isParentOf(focused) && focused->getPeer() != nullptr)
                            ok = focused->getPeer()->handleKeyPress(step.key.toKeyPress());
                        else
                            ok = self->commandManager.getKeyMappings()->keyPressed(step.key.toKeyPress(), self.getComponent());
                        break;
                    }
                    case Kind::action: ok = tutorial::actions().run(step.action); break;
                    case Kind::post: tutorial::post(step.event); break;
                    case Kind::playInput:
                        ok = host.playInput != nullptr && host.playInput(step.file, false);
                        settle = juce::jmax(settle, step.ms);
                        break;
                    case Kind::wait: settle = step.ms; break;
                    case Kind::drop:
                    {
                        // As if dragged from the extras' folder: the window under the anchor gets the files
                        // through JUCE's own drop handling (the drop target under that point takes them).
                        const auto& extras = guide.tutorial().extras;
                        ok = false;
                        if (juce::isPositiveAndBelow(step.extra, static_cast<int>(extras.size())))
                        {
                            const auto file = self->tutorialExtrasFolder(tutorialId).getChildFile(extras[static_cast<size_t>(step.extra)].file.getFileName());
                            const auto point = found->screen.getCentre();
                            // The anchor's own window, not what lies on top of it there (the walkthrough's bubble
                            // over the middle of a large list would swallow the drop).
                            auto* target = found->host != nullptr ? found->host : juce::Desktop::getInstance().findComponentAt(point);
                            if (auto* peer = target != nullptr ? target->getPeer() : nullptr; peer != nullptr && file.exists())
                            {
                                juce::ComponentPeer::DragInfo info;
                                info.files.add(file.getFullPathName());
                                info.position = peerPosition(*peer, point).roundToInt();
                                peer->handleDragMove(info);
                                ok = peer->handleDragDrop(info);
                            }
                        }
                        settle = 1000;
                        break;
                    }
                }
                if (! ok)
                    run->stepErrors.add("step " + juce::String(static_cast<int>(run->step) + 1) + " did nothing" + (anchor.isNotEmpty() ? ": " + anchor : juce::String()));
                ++run->step;
                run->lookingSince = 0.0;
                run->waitUntil = now + settle;
                break;
            }
            case Run::Phase::settle:
            {
                const auto reached = guide.state(run->goal) == tutorial::Guide::GoalState::reached;
                if (! reached && now - run->since < 3000.0)
                    break;
                if (host.stopInput)
                    host.stopInput();
                record(reached ? "reached" : "notReached");
                if (! reached)
                {
                    ++run->failures;
                    host.skip();
                }
                run->phase = Run::Phase::goal;
                break;
            }
            case Run::Phase::finish:
            {
                closeExtraWindows(self->getTopLevelComponent());
                auto* report = new juce::DynamicObject();
                report->setProperty("tutorial", tutorialId);
                report->setProperty("file", source.getFullPathName());
                report->setProperty("failures", run->failures);
                report->setProperty("goals", run->goals);
                writeReport(juce::var(report));
                host.stop();
                self->tutorialPreviewRunning = false;
                if (done)
                    done(run->failures == 0);
                return;
            }
        }
        juce::Timer::callAfterDelay(100, [tick] { (*tick)(); });
    };
    juce::Timer::callAfterDelay(600, [tick] { (*tick)(); });
}

//==============================================================================
// --tutorial-build-projects: the practice projects of A2-A9, built with the app's own
// logic and saved with all their files (docs/Tutorial.md, "Übungsprojekte").
namespace
{
/** The song the practice projects share: "Abendlicht", 96 BPM, 4/4, G major, 20 bars. */
struct SongPart
{
    const char* name;
    int firstBar, bars;
    const char* chords;
    float level; // dynamics after A3: the verse quieter, the chorus stronger
};
constexpr SongPart songParts[] {
    { "Intro", 0, 4, "G | D | Em | C", 0.6f },
    { "Strophe", 4, 8, "G | D | Em | C | G | D | Em | C", 0.42f },
    { "Refrain", 12, 8, "C | D | G | Em | C | D | G | G", 0.85f },
};
constexpr double songTempo = 96.0;
constexpr int songBars = 20, refrainBar = 12, compBar = 16;
const char* const songProject = "Abendlicht.tonproj";
/** The friendly sound saved with every project: a Vox AC15 at the edge of breakup. */
const char* const songAmp = "vox-ac15";
const char* const songAmpConfiguration = "jon-ar-2";
/** The capture is quiet: turned up so that a guitar at the interface's usual level (peaks
    around -8 dBFS) comes out about as loud as it goes in. */
constexpr float songAmpOutputDb = 13.0f;

/** A recording as the app writes it, but as FLAC (16 bit): the projects ship with the app. */
bool writeRecording(const juce::File& file, const juce::AudioBuffer<float>& audio, double rate)
{
    file.deleteFile();
    file.getParentDirectory().createDirectory();
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
    const auto options = juce::AudioFormatWriterOptions {}.withSampleRate(rate).withNumChannels(audio.getNumChannels()).withBitsPerSample(16);
    auto writer = stream != nullptr ? flac.createWriterFor(stream, options) : nullptr;
    return writer != nullptr && writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
}

/** samples long: cut or padded with silence, mono. */
juce::AudioBuffer<float> monoOfLength(const daw::AudioData& data, int samples)
{
    juce::AudioBuffer<float> result(1, samples);
    result.clear();
    const auto count = std::min(samples, static_cast<int>(data.length()));
    for (int channel = 0; channel < data.numChannels(); ++channel)
        result.addFrom(0, 0, data.samples, channel, 0, count, 1.0f / static_cast<float>(data.numChannels()));
    return result;
}

/** What the rig makes of a dry recording, sample for sample beside it (its latency taken out). */
juce::AudioBuffer<float> throughChain(daw::TrackProcessor& chain, const juce::AudioBuffer<float>& dry, int block)
{
    const auto length = dry.getNumSamples();
    juce::AudioBuffer<float> out(2, length);
    out.clear();
    std::vector<float> mono(static_cast<size_t>(block)), left(static_cast<size_t>(block)), right(static_cast<size_t>(block));
    for (int read = 0, written = -std::max(0, chain.latencySamples()); written < length; read += block, written += block)
    {
        for (int i = 0; i < block; ++i)
            mono[static_cast<size_t>(i)] = read + i < length ? dry.getSample(0, read + i) : 0.0f;
        chain.process(mono.data(), left.data(), right.data(), block);
        for (int i = 0; i < block; ++i)
            if (const auto at = written + i; at >= 0 && at < length)
            {
                out.setSample(0, at, left[static_cast<size_t>(i)]);
                out.setSample(1, at, right[static_cast<size_t>(i)]);
            }
    }
    return out;
}
} // namespace

void MainComponent::buildTutorialProjects(const juce::File& folder, const juce::File& media, std::function<void(bool, juce::var)> done)
{
    auto& controller = arrangementController;
    auto problems = std::make_shared<juce::StringArray>();
    const auto log = [this](const juce::String& line) { audioEngine.diagnosticLog().log(Logger::Level::info, "[TutorialBuild] " + line); };
    const auto fail = [log, done](const juce::String& why)
    {
        log(why);
        auto* report = new juce::DynamicObject();
        report->setProperty("ok", false);
        report->setProperty("error", why);
        done(false, juce::var(report));
    };
    fitWindowForTutorialRun();
    setView(View::arrangement);

    // The sound: the amp's defaults, effects off, the curated amp with its recommended cabinet.
    const CuratedAmpModel* amp = nullptr;
    for (const auto& model : curatedAmpLibrary.models())
        if (model.ampId == songAmp && model.configurationId == songAmpConfiguration)
            amp = &model;
    if (amp == nullptr)
        return fail("curated amp missing: " + juce::String(songAmp) + "/" + songAmpConfiguration);
    applySoundState(SoundState::defaults());
    applyCuratedModel(*amp);
    auto friendly = captureSoundState();
    friendly.outputGainDb = songAmpOutputDb;
    applySoundState(friendly);
    const auto sound = captureSoundState();
    if (sound.namId.isEmpty() || sound.irId.isEmpty() || sound.irBypassed)
        return fail("the song's sound has no amp model or cabinet");

    const auto bar = [this](int index) { return static_cast<juce::int64>(std::llround(arrangementController.grid().samplesPerBar() * index)); };
    // Saved as "Projekt mit allen Dateien speichern unter …" does, in <folder>/<tutorial>/uebung/,
    // in the arrangement at bar 1, zoomed to the whole song.
    const auto save = [this, folder, bar, log, problems](const juce::String& tutorialId)
    {
        auto& controller = arrangementController;
        const auto target = folder.getChildFile(tutorialId).getChildFile("uebung").getChildFile(songProject);
        target.getParentDirectory().deleteRecursively();
        setView(View::arrangement);
        controller.stop();
        controller.locate(0);
        arrangementView.performCommand(nam::ui::commands::zoomFit);
        // zoomFit shows at least 8 bars over the whole timeline; a tutorial's sidebar takes part of it.
        auto view = arrangementView.projectView();
        const auto shown = static_cast<double>(std::max(controller.state().endSample(), bar(8)));
        const auto wanted = static_cast<double>(std::max(controller.state().endSample(), bar(songBars + 1)));
        const auto width = shown * 1.05 / static_cast<double>(view.getProperty("zoom"));
        view.setProperty("zoom", wanted * 1.05 / std::max(200.0, width - tutorial::TutorialSidebar::baseWidth), nullptr);
        view.setProperty("viewStart", 0.0, nullptr);
        arrangementView.restoreProjectView(view);
        if (const auto result = controller.saveAs(target, true); result.failed())
            problems->add(tutorialId + ": " + result.getErrorMessage());
        else
            log("saved " + target.getFullPathName());
    };

    // akkorde (A2): an empty project, the tempo set.
    controller.newProject();
    controller.setTempo(songTempo, 4, 4);
    save("akkorde");

    // band (A3): the chords in their parts, as the chord progression editor writes them.
    std::vector<daw::ChordSection> sections;
    for (const auto& part : songParts)
    {
        daw::ChordSection section;
        section.name = part.name;
        section.firstBar = part.firstBar;
        section.bars = part.bars;
        section.text = part.chords;
        section.key = daw::harmony::keyName({ 7, daw::harmony::Mode::ionian });
        sections.push_back(section);
    }
    controller.perform(uiText("Akkordfolgen"), [&sections](daw::ArrangementState& state) { daw::harmony::setSections(state, sections); });
    // The two empty tracks of a new project would only be in the way.
    for (const auto& track : std::vector<daw::Track>(controller.state().tracks))
        if (track.clips.empty() && ! track.hasInstrument() && ! track.isReturn())
            controller.removeTrack(track.id);
    save("band");

    // takes (A4): the whole band from the jam track dialog, the verse quieter and the chorus
    // stronger, the loop on the chorus.
    {
        nam::ui::JamTrackPanel panel(controller, arrangementView.createSpaceEffect, arrangementView.createGuitarSound);
        panel.show(0, 2, -1);
        auto wanted = panel.request();
        if (wanted.bpm > 0.0)
            log("the jam track dialog proposes " + juce::String(wanted.bpm) + " BPM; the song keeps its tempo");
        wanted.bpm = 0.0;
        wanted.chordSections.clear();
        wanted.rock.clean = false; // the takes of this lesson are made for the two rhythm guitars
        if (wanted.band && wanted.rock.guitars && arrangementView.createGuitarSound)
        {
            wanted.rock.guitarLeft = arrangementView.createGuitarSound(0);
            wanted.rock.guitarRight = arrangementView.createGuitarSound(1);
        }
        if (controller.createJamTrack(wanted).empty())
            return fail("the jam track made no tracks");
    }
    controller.perform(uiText("Dynamik des Songteils"), [](daw::ArrangementState& state)
    {
        for (auto& section : state.chordSections)
            for (const auto& part : songParts)
                if (section.name == part.name)
                    section.level = section.levelEnd = part.level;
    });
    controller.setLoop(true, bar(refrainBar), bar(refrainBar + 8));
    save("takes");
    // groove (A7), midi (A9): the same without the loop.
    controller.setLoop(false, 0, 0);
    save("groove");
    save("midi");

    // mischen (A5): the guitar recorded over the band - the song once, the chorus three times
    // in the loop (takes) and comped. Recordings of the rig keep their dry original beside
    // what was heard, so the track can be thawed.
    const auto work = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundry-tutorial-build");
    work.deleteRecursively();
    if (const auto result = controller.saveAs(work.getChildFile(songProject)); result.failed())
        return fail(result.getErrorMessage());
    const auto rate = controller.state().sampleRate;
    const auto load = [rate, &fail](const juce::File& file) -> std::shared_ptr<daw::AudioData>
    {
        juce::String error;
        auto data = daw::loadAudioFile(file, rate, error);
        if (data == nullptr)
            fail(file.getFullPathName() + ": " + (error.isNotEmpty() ? error : juce::String("missing")));
        return data;
    };
    const auto full = load(media.getChildFile("song-guitar-full.wav"));
    if (full == nullptr)
        return;
    const auto refrainLength = static_cast<int>(bar(8));
    juce::AudioBuffer<float> refrainPasses(1, refrainLength * 3);
    for (int take = 0; take < 3; ++take)
    {
        const auto pass = load(media.getChildFile("song-guitar-refrain-take" + juce::String(take + 1) + ".wav"));
        if (pass == nullptr)
            return;
        refrainPasses.copyFrom(0, take * refrainLength, monoOfLength(*pass, refrainLength), 0, 0, refrainLength);
    }
    auto recordings = std::make_shared<std::vector<std::pair<juce::String, juce::AudioBuffer<float>>>>();
    recordings->emplace_back("Gitarre 19-02-10", monoOfLength(*full, static_cast<int>(bar(refrainBar))));
    recordings->emplace_back("Gitarre 19-06-45", refrainPasses);

    // The rig's chain as a track's chain is made (MainComponent::applyTrackSound).
    constexpr int block = 512;
    auto chain = std::make_shared<RigChain>();
    chain->prepare(rate, block);
    chain->applyEffectState(sound);
    chain->setNamPedal(sound.namPedalPath, sound.namPedalBypassed, sound.namPedalInputDb, sound.namPedalOutputDb);
    if (const auto* item = namLibrary.find(juce::Uuid(sound.namId)); item != nullptr)
        chain->loadNamAsync(item->linkedFile);
    if (const auto* item = irLibrary.find(juce::Uuid(sound.irId)); item != nullptr)
        chain->loadIr(item->linkedFile);
    chain->setLayout(sound.layout);

    juce::Component::SafePointer<MainComponent> self(this);
    auto waited = std::make_shared<int>(0);
    auto poll = std::make_shared<std::function<void()>>();
    *poll = [self, poll, waited, chain, recordings, sound, rate, work, folder, bar, save, log, fail, problems, done]
    {
        if (self == nullptr)
            return;
        // Models and cabinets load in the background; silence keeps the chain going meanwhile.
        std::vector<float> silence(block), left(block), right(block);
        for (int i = 0; i < 20; ++i)
        {
            std::fill(silence.begin(), silence.end(), 0.0f);
            chain->process(silence.data(), left.data(), right.data(), block);
        }
        const auto ready = ! chain->isLoading() && chain->activeNamName().isNotEmpty() && chain->activeIrName().isNotEmpty();
        if (! ready && ++*waited < 200)
        {
            juce::Timer::callAfterDelay(50, [poll] { (*poll)(); });
            return;
        }
        if (! ready)
            return fail("the amp model or cabinet did not load");
        auto& controller = self->arrangementController;
        const auto soundTree = sound.toValueTree();
        const auto key = daw::ArrangementController::soundKey(soundTree);
        const auto audio = work.getChildFile("Audio");
        const auto track = controller.addTrack("Gitarre", -1);
        std::vector<juce::Uuid> clips;
        for (size_t index = 0; index < recordings->size(); ++index)
        {
            const auto& [stem, dry] = (*recordings)[index];
            const auto printed = audio.getChildFile(stem + ".flac"), original = audio.getChildFile(stem + " DI.flac");
            if (! writeRecording(original, dry, rate) || ! writeRecording(printed, throughChain(*chain, dry, block), rate))
                return fail("cannot write " + printed.getFullPathName());
            juce::String error;
            const auto data = daw::loadAudioFile(printed, rate, error);
            if (data == nullptr)
                return fail(printed.getFullPathName() + ": " + error);
            // As a recording ends (ArrangementController::finishRecording): the chorus was played
            // three times round the loop, so its clip has three takes.
            const auto start = index == 0 ? juce::int64 { 0 } : bar(refrainBar);
            const auto loopEnd = index == 0 ? juce::int64 { 0 } : bar(refrainBar + 8);
            controller.perform(uiText("Aufnahme"), [&](daw::ArrangementState& state)
            {
                const auto trackIndex = state.trackIndex(track);
                for (auto& clip : daw::edit::clipsFromLoopRecording(printed, data, data->length(), start, start, loopEnd, 0, "Gitarre Take"))
                {
                    clip.dryFile = original;
                    clip.soundKey = key;
                    clips.push_back(daw::edit::insert(state, std::move(clip), trackIndex));
                }
                state.tracks[static_cast<size_t>(trackIndex)].recordedSound = soundTree;
            });
        }
        // Comped as in A4: the chorus cut in the middle, the second take before the cut (it goes
        // wrong right after it), the third after it, the cut smoothed with short fades.
        std::optional<juce::Uuid> second;
        controller.perform(uiText("Clip teilen"), [&](daw::ArrangementState& state) { second = daw::edit::split(state, clips.back(), bar(compBar)); });
        if (! second.has_value())
            return fail("the chorus clip could not be split");
        controller.selectTake(clips.back(), 1);
        controller.selectTake(*second, 2);
        const auto fade = static_cast<juce::int64>(rate * 0.03);
        controller.perform(uiText("Fade"), [&](daw::ArrangementState& state)
        {
            daw::edit::setFades(state, clips.front(), 0, fade); // the chorus' first stroke comes a little early
            daw::edit::setFades(state, clips.back(), 0, fade);
            daw::edit::setFades(state, *second, fade, 0);
        });
        save("mischen");
        save("schneller"); // the same stand: editing shortcuts
        save("leistung");  // the same stand: freezing

        // export (A6): balanced, a return track with a hall, the guitar sent into it.
        for (const auto& each : controller.state().tracks)
        {
            auto volume = each.mixer->volumeDb.load();
            if (each.accompaniment && each.accompaniment->style.layer == daw::AccompanimentStyle::Layer::guitar)
                volume = -9.0f; // the rhythm guitars make room for the recorded one
            else if (each.accompaniment && each.accompaniment->style.layer == daw::AccompanimentStyle::Layer::rockBass)
                volume = -4.0f;
            else if (each.drums)
                volume = -5.0f;
            else if (each.id == track)
                volume = -1.0f;
            each.mixer->volumeDb = volume;
        }
        controller.markDirty();
        if (controller.addReturnTrack() == juce::Uuid::null())
            return fail("no return track");
        controller.setSend(track, 0, 0.3f);
        save("export");
        save("projekte"); // the same stand: saving, opening, a new project

        // ueben (A8): an empty project, the tempo set.
        controller.newProject();
        controller.setTempo(songTempo, 4, 4);
        save("ueben");

        // What was saved, read back as a practice opens it.
        juce::Array<juce::var> stands;
        for (const auto* id : { "akkorde", "band", "takes", "groove", "midi", "mischen", "export", "ueben", "schneller", "leistung", "projekte" })
        {
            const auto file = folder.getChildFile(id).getChildFile("uebung").getChildFile(songProject);
            const juce::ScopedValueSetter<SessionRestore> asSaved(self->sessionRestore, SessionRestore::tutorial);
            if (const auto result = controller.openProject(file); result.failed())
            {
                problems->add(juce::String(id) + ": " + result.getErrorMessage());
                continue;
            }
            const auto& state = controller.state();
            auto* stand = new juce::DynamicObject();
            stand->setProperty("tutorial", juce::String(id));
            stand->setProperty("file", file.getRelativePathFrom(folder).replaceCharacter('\\', '/'));
            stand->setProperty("bpm", state.bpm);
            stand->setProperty("chords", static_cast<int>(state.chords.size()));
            juce::StringArray parts;
            for (const auto& section : state.chordSections)
                parts.add(section.name + " " + juce::String(section.firstBar + 1) + "-" + juce::String(section.firstBar + section.bars)
                          + (section.hasLevel() ? " level " + juce::String(section.level, 2) : juce::String()));
            stand->setProperty("parts", parts.joinIntoString(", "));
            const auto samplesPerBar = state.sampleRate * 60.0 / state.bpm * state.beatsPerBar * 4.0 / state.beatUnit;
            stand->setProperty("loop", state.loopEnabled ? "bars " + juce::String(static_cast<int>(std::llround(state.loopStart / samplesPerBar)) + 1) + "-"
                                                               + juce::String(static_cast<int>(std::llround(state.loopEnd / samplesPerBar)))
                                                         : juce::String("off"));
            juce::Array<juce::var> tracks;
            for (const auto& each : state.tracks)
            {
                const auto kind = each.isReturn() ? "return " + daw::returnName(each.returnSlot) : each.drums ? juce::String("drum") : each.midi ? juce::String("midi") : juce::String("audio");
                juce::String line = each.name + " (" + kind + ", " + juce::String(each.mixer->volumeDb.load(), 1) + " dB";
                if (const auto send = each.mixer->sendGain[0].load(); send > 0.0f)
                    line << ", send A " << juce::String(send, 2);
                if (each.restsOnPrints())
                    line << ", frozen recording";
                for (const auto& clip : each.clips)
                    if (! clip.isGenerated())
                    {
                        line << ", clip " << controller.grid().formatPosition(clip.start) << (clip.hasTakes() ? " take " + juce::String(clip.activeTake + 1) + "/" + juce::String(static_cast<int>(clip.takes.size())) : juce::String());
                        for (const auto& audioFile : { clip.file, clip.dryFile })
                            if (audioFile != juce::File() && ! (audioFile.existsAsFile() && audioFile.isAChildOf(file.getParentDirectory())))
                                problems->add(juce::String(id) + ": " + audioFile.getFullPathName() + " missing or outside");
                    }
                tracks.add(line + ")");
            }
            stand->setProperty("tracks", tracks);
            stand->setProperty("sound", self->projectHadSound);
            stands.add(juce::var(stand));
        }
        // As on another computer, where the library has other ids: every model of the tracks'
        // chains is found by its file, and the recordings keep their sound (thawing works).
        for (const auto* id : { "takes", "mischen", "export" })
        {
            const auto file = folder.getChildFile(id).getChildFile("uebung").getChildFile(songProject);
            auto text = file.loadFileAsString();
            juce::StringArray ids;
            std::function<void(const juce::ValueTree&)> collect = [&](const juce::ValueTree& node)
            {
                for (const auto* property : { "namId", "irId" })
                    if (const auto value = node.getProperty(property).toString(); value.isNotEmpty())
                        ids.addIfNotAlreadyThere(value);
                for (const auto& child : node)
                    collect(child);
            };
            if (const auto xml = juce::XmlDocument::parse(text))
                collect(juce::ValueTree::fromXml(*xml));
            for (const auto& each : ids)
                text = text.replace(each, juce::Uuid().toString());
            const auto copy = work.getChildFile("foreign").getChildFile(songProject);
            copy.getParentDirectory().createDirectory();
            copy.replaceWithText(text);
            const juce::ScopedValueSetter<SessionRestore> asSaved(self->sessionRestore, SessionRestore::tutorial);
            if (const auto result = controller.openProject(copy); result.failed())
            {
                problems->add(juce::String(id) + " (other computer): " + result.getErrorMessage());
                continue;
            }
            for (const auto& each : controller.state().tracks)
            {
                for (const auto& tree : { each.fx->settings, each.recordedSound })
                    if (tree.isValid())
                        for (const auto& [property, library] : { std::pair<const char*, LibraryManager*> { "namId", &self->namLibrary }, { "irId", &self->irLibrary } })
                            if (const auto value = tree.getProperty(property).toString(); value.isNotEmpty() && library->find(juce::Uuid(value)) == nullptr)
                                problems->add(juce::String(id) + " (other computer): " + each.name + " lost its " + property);
                if (each.recordedSound.isValid())
                    for (const auto& clip : each.clips)
                        if (clip.hasOriginal() && clip.soundKey != daw::ArrangementController::soundKey(each.recordedSound))
                            problems->add(juce::String(id) + " (other computer): a recording of " + each.name + " lost its sound");
            }
        }
        work.deleteRecursively();
        controller.newProject();
        for (const auto& problem : *problems)
            log(problem);
        auto* report = new juce::DynamicObject();
        report->setProperty("ok", problems->isEmpty());
        report->setProperty("problems", *problems);
        report->setProperty("projects", stands);
        done(problems->isEmpty(), juce::var(report));
    };
    juce::Timer::callAfterDelay(50, [poll] { (*poll)(); });
}
