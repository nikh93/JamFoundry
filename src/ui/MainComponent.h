#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "ui/components/AmberTheme.h"
#include "ui/components/Icons.h"
#include "ui/components/HeaderControls.h"
#include "ui/components/AudioMeter.h"
#include "ui/components/RotaryParameterControl.h"
#include "ui/diagnostics/DiagnosticsPanel.h"
#include "library/NamLibrary.h"
#include "library/IRLibrary.h"
#include "presets/PresetManager.h"
#include "ui/presets/PresetManagementComponent.h"
#include "ui/effects/EffectParameterPanel.h"
#include "ui/library/LibraryBrowser.h"
#include "library/CuratedAmpLibrary.h"
#include "library/RigLibrary.h"
#include "library/ModelFolder.h"
#include "ui/plugins/NamPedalPanel.h"
#include "ui/plugins/PluginManagerComponent.h"
#include "ui/plugins/PluginOfferBar.h"
#include "audio/plugins/PluginCatalog.h"
#include "audio/plugins/WindowsPluginBridge.h"
#include "ui/arrangement/ArrangementView.h"
#include "ui/arrangement/TrackFxComponent.h"
#include "ui/effects/PitchShiftComponent.h"
#include "ui/arrangement/DrumMachineComponent.h"
#include "audio/plugins/PluginInstrument.h"
#include "audio/plugins/Vst3Slot.h"
#include "daw/ArrangementController.h"
#include "daw/Synth.h"
#include "ui/shortcuts/Shortcuts.h"
#include "ui/rig/SignalChainStrip.h"
#include "ui/rig/AmpImagePanel.h"
#include "library/AmpImageStore.h"
#include "library/AmpImageFetcher.h"
#include "ui/onboarding/SetupWizard.h"
#include "ui/onboarding/IntroAnimation.h"
#include "update/Updater.h"
#include "ui/tutorial/Checkpoints.h"
#include "ui/tutorial/TutorialHost.h"
#include "ui/tutorial/TutorialManager.h"

namespace automation { class McpProtocol; }

class MainComponent final : public juce::Component, public juce::FileDragAndDropTarget, public juce::ApplicationCommandTarget,
                            private juce::Timer, private juce::ChangeListener
{
public:
    MainComponent();
    ~MainComponent() override;

    AppSettings& appSettings() noexcept { return audioEngine.appSettings(); }

    void paint(juce::Graphics&) override;
    void resized() override;
    /** Writes snapshots of every view and window into the folder, then calls done. */
    void exportDesignPreviews(const juce::File&, std::function<void()> done);
    /** --device-test: see AudioEngine::runDeviceSwitchTest. */
    void runDeviceSwitchTest(std::function<void(int failures)> done) { audioEngine.runDeviceSwitchTest(std::move(done)); }
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;
    /** The settings window (macOS: "Einstellungen …" in the app menu). */
    void openSettings() { showSettings(0); }
    /** Opens a .tonproj (e.g. passed on the command line) in the arrangement view. */
    void openProject(const juce::File&);
    /** True on the very first start, and after an assistant that was not finished. */
    [[nodiscard]] bool needsSetup();
    /** Opens the setup assistant over the window. The first run loads the clean Fender amp to measure and play with. */
    void startSetup(bool firstRun);
    /** An ordinary start: the logo is forged in two seconds and flies to its place. */
    void playStartIntro();
    /** --setup-preview: runs the assistant on simulated devices and writes a picture of every step
        into the folder, then calls done. The closing animation is --intro-preview's. */
    void exportSetupPreviews(const juce::File&, std::function<void()> done);
    /** --intro-preview: opens the assistant as on a first start, presses "Einrichtung überspringen",
        writes the closing animation at its key moments, lets it end and writes the app as it is
        then (intro-end.png), then calls done. */
    void exportIntroPreviews(const juce::File&, std::function<void()> done);
    /** Starts a tutorial of the tutorial manager (--tutorial=<id>); false if there is
        none with this id, it is broken or its requirements are not met (a message says why). */
    bool startTutorial(const juce::String& id);
    /** Opens a tutorial file for this session and starts it (--tutorial=<file>, menu). */
    bool startTutorialFile(const juce::File&);
    /** Imports tutorial files or packages (*.tutorial.json, *.tutorial.zip) one
        after another into the user's tutorial folder (menu, dropped files):
        checked completely first, a broken one is refused with its problems. */
    void importTutorials(juce::Array<juce::File>);
    /** --tutorial-preview: runs a tutorial file (or the Rundgang) on simulated devices,
        shows every goal's walkthrough step by step and writes a picture of each step
        (tutorial-NN-….png) and report.json, then calls done. */
    void exportTutorialPreviews(const juce::File& folder, const juce::File& tutorialFile, std::function<void()> done);
    /** The language tutorials are shown in, where they have a translation (--tutorial-language). */
    void setTutorialLanguage(const juce::String&);
    /** --tutorial-anchors: opens every catalog anchor (with each value and on a
        test project with every kind of track) through its route and writes
        anchors.json; done(true) if all of them showed. */
    void auditTutorialAnchors(const juce::File& folder, std::function<void(bool)> done);
    /** --tutorial-verify: runs every goal's solution with synthetic clicks and keys
        on simulated devices and writes verify.json (and a picture per goal);
        done(true) if every goal was reached by its own solution. */
    void verifyTutorial(const juce::File& folder, const juce::File& tutorialFile, std::function<void(bool)> done);
    /** Checks and previews know the plugins as a fresh install would: one full plugin search
        (plugins next to the app, standard folders) before the first run, then calls then. */
    void searchPluginsForTutorialRun(std::function<void()> then);
    /** Checks and previews: the window as large as 1440 x 900, but inside the screen's work area. */
    void fitWindowForTutorialRun();
    /** --tutorial-build-projects: builds the practice projects of A2-A9 (the song "Abendlicht")
        with the app's own logic and saves each with all its files to
        <folder>/<tutorial>/uebung/Abendlicht.tonproj; the guitar recordings are made from the
        dry takes in media. done gets whether all went well and a report. */
    void buildTutorialProjects(const juce::File& folder, const juce::File& media, std::function<void(bool, juce::var)> done);

    /** The tools of the MCP interface for agents (--mcp, docs/Automation.md; MainComponentAutomation.cpp). */
    void addAutomationTools(automation::McpProtocol&);

    // juce::ApplicationCommandTarget: every keyboard shortcut is a command (see ui/shortcuts).
    juce::ApplicationCommandTarget* getNextCommandTarget() override { return nullptr; }
    void getAllCommands(juce::Array<juce::CommandID>&) override;
    void getCommandInfo(juce::CommandID, juce::ApplicationCommandInfo&) override;
    bool perform(const InvocationInfo&) override;

private:
    void configureMainControls();
    void configureCuratedSelectors();
    void applyCuratedModel(const CuratedAmpModel& model);
    void configureRigs();
    void loadRig(int index);
    void stashSoundForAB();
    void refreshBlockEditor();
    juce::File defaultAssetsDirectory() const;
    juce::File drumKitsDirectory() const;
    juce::File guitarBanksDirectory() const;
    void registerBundledDefaults();
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void setUpCommands();
    void saveKeyMappings(juce::ValueTree& uiState);
    void showShortcuts();
    /** Mouse as wah pedal: the vertical position on the screen moves the pedal. */
    void followMouseWithWah();
    void toggleMouseWah();
    [[nodiscard]] SoundState captureSoundState(bool includePlugins = true);
    /** Program, device, rig and project as text, for a problem report. */
    [[nodiscard]] juce::String problemReportState();
    void applySoundState(const SoundState& state);
    void configurePresetBrowser();
    void persistPresetState();
    void setLoadedPreset(const juce::Uuid& id);
    void switchAB(bool useA);
    void showAudioSettings();
    void finishSetup(bool completed);
    /** Writes the live rig and whether the amp picture is open, so the next start shows them as they are. */
    void saveRigState();
    /** The closing animation is over: the app takes over again. */
    void introFinished();
    /** The assistant turns into the app while the logo is forged. */
    void playIntro(const juce::Image& assistant, juce::Rectangle<int> assistantCard,
                   nam::ui::IntroAnimation::Style = nam::ui::IntroAnimation::Style::full);
    void showSettings(int page);
    void adoptLinkedModels();
    void chooseFfmpeg();
    void ensurePluginManager();
    juce::String audioSummary() const;
    void updateAudioChip();
    /** Lays out the live rig below the top bar: sound bar, signal chain, amp, source, effects.
        The area is in the rig's own (unscaled) coordinates, see rigScale. */
    void layoutRig(juce::Rectangle<int> area);

    // The amp's picture (from TONE3000, or chosen by hand), folded out of the amp card.
    struct AmpIdentity { juce::String key, name, pageUrl; };
    /** Positions of everything on the amp card, with the picture folded or open. */
    struct AmpCardLayout
    {
        juce::Rectangle<float> picture, caption, amp, arrow, configuration, cabinet, inputMeter, outputMeter;
        std::array<juce::Rectangle<float>, 5> knobs; // INPUT, BASS, MID, TREBLE, OUTPUT
        std::vector<juce::Line<float>> dividers;
        bool stacked = false;                        // the knobs sit in two rows
    };
    [[nodiscard]] static AmpCardLayout ampCardLayout(juce::Rectangle<int> card, bool pictureOpen);
    /** Places the amp card's controls between the folded and the open layout (ampImageReveal). */
    void layoutAmpCard();
    void setAmpImageShown(bool shown, bool animate = true);
    void animateAmpImage();
    [[nodiscard]] AmpIdentity ampIdentityFor(const juce::File& namFile) const;
    [[nodiscard]] AmpIdentity currentAmpIdentity() const;
    [[nodiscard]] std::vector<AmpIdentity> allAmpIdentities() const;
    /** Queues a lookup for every amp that has neither a picture nor a "not found". */
    void startAmpImageLookup(bool evenIfSwitchedOff = false);
    void retryAmpImages();
    void handleAmpImageResult(const AmpImageFetcher::Result&);
    /** Shows the current amp's picture, or why there is none. */
    void refreshAmpImage();
    void showAmpImageMenu();
    void chooseAmpImage();
    [[nodiscard]] juce::String ampImageSummary() const;
    [[nodiscard]] juce::File tone3000SessionFile();
    void setTone3000Session(const tone3000::Session&);
    void connectTone3000();
    void tone3000SignInChanged();
    void configureArrangement();
    /** Tutorials: the anchors and actions of the main window, and the menu of tutorials. */
    void configureTutorials();
    void showTutorialMenu();
    void showTutorialProblems(const juce::String& title, const juce::StringArray& lines);
    /** Before a tutorial with a practice project or sound: keeps the user's own,
        then opens the practice. False (with a message) if it cannot. */
    bool enterPractice(const tutorial::Tutorial&, bool resumed);
    /** Back to the user's project and sound (the practice project is kept for a
        begun tutorial and removed for a finished one). */
    void leavePractice(bool finished);
    [[nodiscard]] juce::File practiceFolder(const juce::String& tutorialId);
    void tutorialEnded(const tutorial::Tutorial&, bool finished);
    /** Something was recorded in the open practice and is still in it: offered for saving at the end. */
    [[nodiscard]] bool practiceHasRecording(const juce::String& tutorialId);
    /** At the end of a finished tutorial with recordings: "save as project?", then `then`. */
    void offerKeepingPractice(const juce::String& tutorialTitle, std::function<void()> then);
    /** The question "Zurück zu meinem Projekt" / "Später" at the end of a tutorial in a practice. */
    void askLeavingPractice(bool finished);
    /** After "next tutorial" in a practice: "Weiter zum nächsten Tutorial?" with "Ja, weiter"
        (the default) or "Zurück zu meinem Projekt"; the finished practice is left either way. */
    void askNextTutorial(const juce::String& next);
    /** The rest of startTutorial once it is clear where the run goes on: another tutorial
        ends, the practice opens, the run begins (`begun`: it goes on from `resume`). */
    bool launchTutorial(tutorial::Tutorial, const tutorial::Progress& resume, bool begun);
    [[nodiscard]] juce::File practiceProjectFile(const tutorial::Tutorial&);
    /** The state of the practice now, kept as the way back from a goal reached or the start. */
    void makeCheckpoint(const juce::String& goal, const tutorial::Progress&);
    /** "Zurück zum letzten Ziel": asks, then restores the newest checkpoint (or the one before it). */
    void goBackInTutorial();
    /** "Tutorial neu beginnen": asks (if there is something to lose), drops the run and its checkpoints, starts anew. */
    void restartTutorial(const juce::String& id);
    /** At the start: the tutorial that ran when the app closed is offered once more. */
    void offerTutorialResume();
    void showHandbookSection(const juce::String& section);
    void offerTutorialAfterSetup();
    void reloadTutorialFiles();
    void setTutorialTextScale(float);
    /** Where imported tutorials live: <settings folder>/tutorials. */
    [[nodiscard]] juce::File tutorialUserFolder();
    /** Where a tutorial's extras are put for the user: Documents/JamFoundry/Tutorial-Dateien/<author.id>.<id>
        (with --tutorial-verify and --tutorial-preview in their output folder). */
    [[nodiscard]] juce::File tutorialExtrasFolder(const juce::String& tutorialId);
    /** Copies a tutorial's extras into their folder; a failure is logged and returned. */
    juce::Result provideTutorialExtras(const tutorial::Tutorial&);
    /** Copies the running tutorial's extras and shows one (an index into its extras) or, with -1,
        their folder in the file manager; with --tutorial-verify and --tutorial-preview it only copies. */
    bool showTutorialExtra(int extra);
    /** Removes an imported tutorial after asking. */
    void removeImportedTutorial(const juce::String& id);
    // The project keeps the live sound and the view (ArrangementController's session hooks).
    /** "Session": the live sound with the files of its models, the view and the arrangement's view. */
    juce::ValueTree captureProjectSession();
    void restoreProjectSession(const juce::ValueTree&);
    /** Before a project is read: the models of its track chains, named by the library ids of
        the computer it was saved on, get the ids they have here (found by their files). */
    void localiseProjectModels(juce::ValueTree& project);
    /** A saved sound with its models found on this computer: by library id,
        else by the shipped file, else by the file it was saved with; what
        cannot be found is named in `missing`. */
    std::optional<SoundState> soundFromProject(const juce::ValueTree& soundNode, juce::StringArray& missing);
    /** The live sound changed since the project was opened or last checked: the project has unsaved changes. */
    void checkProjectSound();
    /** How an opened project's session is restored: on start-up the last live
        sound and view stay; a tutorial's start state also restores the view (rig, arrangement …). */
    enum class SessionRestore { normal, startup, tutorial };
    SessionRestore sessionRestore = SessionRestore::normal;
    /** Whether the last opened project had a saved sound. */
    bool projectHadSound = false;
    juce::ValueTree projectSoundSeen;
    /** Starting another tutorial: the running one ends without asking about its practice. */
    bool switchingTutorial = false;
    struct PracticeReturn
    {
        juce::String tutorialId;
        juce::File project;            // the user's project (may not exist: it was empty)
        std::optional<SoundState> sound;
        juce::File keptAs;             // the practice saved by the user at the end (left like the practice)
    };
    std::optional<PracticeReturn> practiceReturn;
    /** Tutorial action "filter:ampsWithConfigurations" (R1): the amp choice offers only amps
        with several configurations (and the one playing). Until the tutorial ends. */
    bool ampsWithConfigurationsOnly = false;
    /** Tutorial action "hide:libraryLikeExtras" (B1): library entries with the same file as an
        extra of the tutorial, hidden until the user imports that file. Until the tutorial ends. */
    juce::Array<juce::Uuid> hiddenLibraryItems;
    /** Names and tags of those entries before the tutorial: the practice renames and tags them,
        its end puts them back (the library is as it was). */
    struct LibraryEntryBefore { juce::Uuid id; bool nam = true; juce::String name; juce::StringArray tags; };
    std::vector<LibraryEntryBefore> practiceLibraryEntries;
    void hideLibraryItemsLikeExtras();
    [[nodiscard]] juce::File revealedLibraryRecord(const juce::String& tutorialId);
    void endTutorialViewFilters();
    [[nodiscard]] bool isHiddenLibraryFile(const juce::File&) const;
    [[nodiscard]] bool isHiddenCuratedModel(const CuratedAmpModel&) const;
    /** The jump-back points of the running tutorial's practice (none in the user's own project). */
    std::unique_ptr<tutorial::Checkpoints> checkpoints;
    juce::StringArray checkpointedGoals;
    bool offerTutorialAfterIntro = false;
    bool tutorialOfferSuppressed = false;
    /** Main views, chosen with the tabs in the header. */
    enum class View { rig, arrangement, library };
    void setView(View);
    void setArrangementVisible(bool visible) { setView(visible ? View::arrangement : View::rig); }
    void applyGraphicEq(bool bypassed, const std::array<float, 10>& bands);
    void showPedal();
    /** Applies an edited signal chain to the live rig. */
    void applyLayout(const chain::Layout&);
    [[nodiscard]] nam::ui::SignalChainStrip::Block describeBlock(const chain::Node&);
    void openPluginEditor(const juce::String& blockId);
    /** Closes plugin windows of blocks that are gone (or all). */
    void closePluginEditors(bool all);
    // The signal chain strip: blocks in processing order, LED = on/off, click = editor.
    void updateChainStrip();
    void toggleChainBlock(const juce::String& id);
    void openChainBlock(const juce::String& id, bool openWindows = true);
    /** In --tutorial-verify and --tutorial-preview imports go next to the extras in the output folder,
        not into the user's model folder. */
    [[nodiscard]] ModelFolder modelFolder() const
    {
        return ModelFolder(tutorialExtrasRoot != juce::File() ? tutorialExtrasRoot.getSiblingFile("Modelle") : modelFolderRoot);
    }
    void importModels(const juce::Array<juce::File>& selection, bool nam, bool loadIntoRig = true);
    void importModelFiles(bool nam, std::function<void()> done = {});
    void fillModelSelectors();
    void refreshModelSelectors();
    void showAmpSelection(const SoundState&);
    void showLibrarySelection(const SoundState&);
    void chooseModelFolder();
    void syncModelFolder();
    /** Scans plugin files (each in a child process) into the catalog; no files: everything. */
    void scanPlugins(const juce::StringArray& files, std::function<void()> done);
    /** Scans the plugin files the catalog does not know yet (at every start, so an update's or
        installer's new plugins show up); offers missing recommended plugins (Supermassive) in a bar. */
    void checkRecommendedPlugins();
    void savePluginCatalog();
    void showPluginManager();
    void openInstrumentEditor(const juce::Uuid& trackId);
    /** Instrument of a drum or MIDI track: a VST3 instrument, or null for the built-in one. */
    juce::Result setInstrumentSource(const juce::Uuid& trackId, const juce::PluginDescription* description);
    /** The instrument menu of a MIDI track (synth presets, VST3 instruments, plugin window). */
    juce::ValueTree spaceReverbSettings();
    /** The amp and cabinet of a rock accompaniment guitar (0 left, 1 right); invalid if the bundled models are gone. */
    juce::ValueTree rockGuitarSettings(int side);
    void showInstrumentMenu(const juce::Uuid& trackId, juce::Component& target);
    void openOrganEditor(const juce::Uuid& trackId);
    [[nodiscard]] nam::ui::TrackFxComponent::Sources trackFxSources();
    void applyTrackSound(RigChain& chain, const SoundState& sound);
    [[nodiscard]] std::vector<juce::Component*> rigComponents();

    AudioEngine audioEngine;
    daw::ArrangementController arrangementController { audioEngine.arrangement(), audioEngine.deviceManager(),
                                                       [this] { return audioEngine.rigLatencySamples(); } };
    nam::ui::ArrangementView arrangementView { arrangementController };
    juce::File modelFolderRoot;
    std::shared_ptr<juce::FileChooser> modelChooser;
    PluginCatalog pluginCatalog;
    std::unique_ptr<nam::ui::PluginManagerComponent> pluginManager;
    std::map<juce::String, std::unique_ptr<juce::DocumentWindow>> pluginEditors; // by chain block
    juce::ThreadPool pluginScanPool { juce::ThreadPoolOptions {}.withThreadName("Plugin scan").withNumberOfThreads(1) };
    bool scanningPlugins = false;
    std::map<juce::Uuid, std::unique_ptr<juce::DocumentWindow>> instrumentEditors;
    bool arrangementVisible = false;
    View view = View::rig;
    nam::ui::SignalChainStrip chainStrip;
    juce::Viewport chainViewport;
    nam::ui::SegmentedTabs tabs;
    NamPedalPanel pedalPanel { audioEngine };
    std::unique_ptr<juce::DocumentWindow> pedalWindow;
    juce::ApplicationCommandManager commandManager;
    juce::TimedCallback wahMouseTimer { [this] { followMouseWithWah(); } };
    float lastMouseWah = -1.0f;
    std::unique_ptr<juce::DocumentWindow> shortcutWindow; // after commandManager: it edits its key mappings
    NamLibrary namLibrary;
    IRLibrary irLibrary;
    PresetManager presetManager;
    nam::ui::PresetManagementComponent presetBrowser;
    nam::ui::EffectParameterPanel effectParameters;
    nam::ui::LibraryBrowser namBrowser { namLibrary, "NAM-BIBLIOTHEK" };
    nam::ui::LibraryBrowser irBrowser { irLibrary, "IR-BIBLIOTHEK" };
    // One row of actions for both library lists; it acts on the list last clicked.
    juce::TextButton libraryImport, libraryRename { "Umbenennen" }, libraryTags { "Tags" }, libraryRelink, libraryDelete { "Entfernen" };
    nam::ui::LibraryBrowser* activeLibrary = &namBrowser;
    juce::Rectangle<int> libraryActionRow;
    void updateLibraryActions();
    CuratedAmpLibrary curatedAmpLibrary;
    RigLibrary rigLibrary;
    juce::Uuid loadedPreset;
    SoundState currentSound;
    ABState abState;
    bool abInitialised = false;
    juce::Label status;
    juce::Label latency;
    /** Audio device summary in the top bar; a click opens the settings. */
    nam::ui::StatusChip audioChip;
    nam::ui::IconButton settingsButton { nam::ui::Icon::gear };
    nam::ui::IconButton shortcutsButton { nam::ui::Icon::keyboard };
    nam::ui::IconButton tutorialButton { nam::ui::Icon::info, "Tutorial" };
    juce::ComboBox ampSelector;
    juce::ComboBox irSelector; // the cabinet IR, beside amp and configuration
    juce::Array<juce::Uuid> userModelIds, irSelectorIds;
    static constexpr int firstUserModelId = 5000, importEntryId = 9001;
    juce::ComboBox configurationSelector;
    juce::Label liveHint;
    // Editors of the chain blocks that are not effect cards; the panel on the right shows one at a time.
    nam::ui::PitchShiftComponent pitchEditor;
    nam::ui::GraphicEqComponent graphicEqEditor;
    juce::String editedBlock { "drive" };
    juce::ToggleButton namEnabled { "NAM" };
    juce::ToggleButton irEnabled { "IR" };
    juce::TextButton diagnosticsToggle { "Diagnose" };
    juce::ToggleButton wahEnabled { "Auto-Wah" };
    juce::ToggleButton chorusEnabled { "Chorus" };
    juce::ToggleButton delayEnabled { "Delay" };
    juce::ToggleButton reverbEnabled { "Reverb" };
    nam::ui::RotaryParameterControl inputGain { "INPUT" };
    nam::ui::RotaryParameterControl bass { "BASS" };
    nam::ui::RotaryParameterControl mid { "MID" };
    nam::ui::RotaryParameterControl treble { "TREBLE" };
    nam::ui::RotaryParameterControl outputGain { "OUTPUT" };
    nam::ui::AudioMeter inputMeter { &audioEngine.inputPeakSource() };
    nam::ui::AudioMeter outputMeter { &audioEngine.outputPeakSource() };
    /** Live mode: what arrives from the guitar and what leaves the rig. */
    nam::ui::LevelHistory levelHistory { &audioEngine.inputPeakSource(), &audioEngine.outputPeakSource() };
    // Before the panel that shows its buttons.
    nam::ui::ProblemReporter problemReporter { audioEngine,
        { [this] { return problemReportState(); },
          [this]
          {
              juce::StringArray names;
              for (const auto& track : arrangementController.state().tracks)
                  names.add(track.name);
              return names;
          } },
        this };
    nam::ui::ProblemCaptureOverlay captureOverlay { problemReporter };
    nam::ui::PluginOfferBar pluginOffer;
    nam::ui::DiagnosticsPanel diagnosticsPanel {
        [this] { return audioEngine.performanceSnapshot(); },
        [this] { return audioEngine.recentLogEntries(); }
    };
    // Before the settings window, whose update page listens to it.
    std::unique_ptr<update::Updater> updater;
    std::unique_ptr<juce::DocumentWindow> settingsWindow;
    std::shared_ptr<juce::FileChooser> namChooser;
    std::shared_ptr<juce::FileChooser> irChooser;
    nam::ui::StudioLookAndFeel lookAndFeel;
    // Painted surfaces of the current layout (empty while their view is hidden).
    juce::Rectangle<int> topBar, statusBar, soundBar, chainCard, ampCard, sourceCard;
    juce::Rectangle<int> brandArea, selectorArrow, ampCaption;
    /** On large windows the whole rig is drawn enlarged instead of leaving empty margins. */
    float rigScale = 1.0f;
    struct AmpDivider { juce::Line<float> line; float alpha; };
    std::vector<AmpDivider> ampDividers; // between INPUT | tone | OUTPUT, or between the two rows of knobs
    float ampCaptionAlpha = 1.0f;        // the caption fades while the picture unfolds past it
    AmpImageStore ampImages { audioEngine.appSettings().settingsFile().getSiblingFile("amp-images") };
    AmpImageFetcher ampImageFetcher;
    Tone3000SignIn tone3000SignIn;
    tone3000::Session tone3000Session;
    std::unique_ptr<juce::AlertWindow> tone3000Prompt;
    nam::ui::AmpImagePanel ampImagePanel;
    juce::String shownAmpImageState;     // what the panel currently shows: amp key and lookup state
    juce::StringArray ampImagesUnreachable; // lookups that failed for lack of a connection in this session
    bool ampImagesAuto = true;           // look up missing pictures on start
    bool ampImageShown = false;          // unfolded
    bool unfoldAmpImageAfterIntro = false; // the first-run assistant opens the picture once its animation ends
    float ampImageReveal = 0.0f, ampImageVelocity = 0.0f;
    bool ampImageAnimating = false;
    double ampImageLastFrame = 0.0;
    std::shared_ptr<juce::FileChooser> ampImageChooser;
    juce::VBlankAttachment ampImageFrames { this, [this] { animateAmpImage(); } };
    juce::String chainHint;
    juce::TextButton chainHelp { "?" }; // the chain's gestures as a tooltip instead of a permanent line
    juce::StringArray curatedAmpIds;
    juce::StringArray curatedConfigurationIds;
    // On the desktop (no parent), so tooltips also work in the separate windows.
    juce::TooltipWindow tooltips { nullptr, 500 };
    // Overlays over the whole window; they go before the engine does.
    std::unique_ptr<nam::ui::SetupWizard> setupWizard;
    std::unique_ptr<nam::ui::IntroAnimation> intro;
    bool brandHidden = false; // while the intro's flying logo has not landed in the top bar
    // Last: the tutorial reads everything above and goes first.
    std::unique_ptr<tutorial::TutorialManager> tutorialManager;
    bool tutorialPreviewRunning = false;
    /** Set by --tutorial-verify and --tutorial-preview: extras go there instead of the documents folder. */
    juce::File tutorialExtrasRoot;
    /** The plugin search before a tutorial ran in this session (once is enough). */
    bool tutorialRunSearchedPlugins = false;
    /** Plugins the tutorial probe was asked for and the catalog does not know. */
    juce::StringArray tutorialMissingPlugins;
    std::shared_ptr<juce::FileChooser> tutorialChooser;
    std::shared_ptr<juce::FileChooser> practiceChooser;
    std::unique_ptr<tutorial::AppProbe> tutorialProbe;
    /** The live sound as tutorials read it: with the amp card's knobs and the pedal as they are now. */
    SoundState tutorialSound;
    std::unique_ptr<tutorial::TutorialHost> tutorialHost;
    std::unique_ptr<tutorial::UsageLog> tutorialUsage;
    std::unique_ptr<juce::DocumentWindow> handbookWindow;
    std::optional<AudioEngine::SourceMode> sourceBeforeListening;
    /** Checks the tutorial files once a second while a tutorial runs (hot reload). */
    struct FilePoller final : juce::Timer
    {
        explicit FilePoller(MainComponent& owner) : app(owner) { startTimer(1000); }
        void timerCallback() override { app.reloadTutorialFiles(); }
        MainComponent& app;
    };
    std::unique_ptr<FilePoller> tutorialPoller;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
