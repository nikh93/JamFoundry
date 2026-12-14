#include "ArrangementView.h"
#include "ui/shortcuts/KeyNames.h"
#include "DrumMachineComponent.h"

#include "daw/DawText.h"
#include "daw/MidiExport.h"
#include "ui/components/AmberTheme.h"
#include "ui/components/ExplainedMenuItem.h"
#include "ui/shortcuts/Shortcuts.h"
#include "ui/tutorial/Anchors.h"

namespace nam::ui
{
namespace
{
using Theme = AmberTheme;
using daw::text;

struct SnapChoice { const char* name; double bars; };
const SnapChoice snapChoices[] { { "Raster aus", 0.0 }, { "1 Takt", 1.0 }, { "1/2", 0.5 }, { "1/4", 0.25 }, { "1/8", 0.125 }, { "1/16", 0.0625 }, { "1/32", 0.03125 } };
struct SignatureChoice { int beats; int unit; };
const SignatureChoice signatures[] { { 2, 4 }, { 3, 4 }, { 4, 4 }, { 5, 4 }, { 6, 8 }, { 7, 8 }, { 12, 8 } };

juce::String formatTime(juce::int64 samples, double rate)
{
    const auto seconds = std::max(0.0, static_cast<double>(samples) / rate);
    const auto minutes = static_cast<int>(seconds / 60.0);
    return juce::String(minutes).paddedLeft('0', 2) + ":" + juce::String(seconds - minutes * 60.0, 3).paddedLeft('0', 6);
}

// The tracks of a MIDI export, one tick box each, all ticked; scrolls when there are many.
class MidiTrackPicker final : public juce::Component
{
public:
    MidiTrackPicker(const daw::ArrangementState& state, const std::vector<int>& indices)
    {
        for (const auto index : indices)
        {
            const auto& track = state.tracks[static_cast<size_t>(index)];
            auto box = std::make_unique<juce::ToggleButton>(track.name + (track.drums ? text("  (Drums, Kanal 10)") : juce::String()));
            box->setToggleState(true, juce::dontSendNotification);
            list.addAndMakeVisible(*box);
            boxes.push_back({ track.id, std::move(box) });
        }
        const auto rows = static_cast<int>(boxes.size());
        list.setSize(width - (rows > visibleRows ? viewport.getScrollBarThickness() : 0), rowHeight * rows);
        auto area = list.getLocalBounds();
        for (auto& entry : boxes)
            entry.second->setBounds(area.removeFromTop(rowHeight));
        viewport.setViewedComponent(&list, false);
        viewport.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport);
        setSize(width, rowHeight * std::min(rows, visibleRows));
    }

    [[nodiscard]] std::vector<juce::Uuid> chosen() const
    {
        std::vector<juce::Uuid> ids;
        for (const auto& [id, box] : boxes)
            if (box->getToggleState())
                ids.push_back(id);
        return ids;
    }

    void resized() override { viewport.setBounds(getLocalBounds()); }

private:
    static constexpr int rowHeight = 26, visibleRows = 12, width = 360;
    juce::Viewport viewport;
    juce::Component list;
    std::vector<std::pair<juce::Uuid, std::unique_ptr<juce::ToggleButton>>> boxes;
};
} // namespace

class ArrangementView::HeaderColumn final : public juce::Component
{
public:
    explicit HeaderColumn(ArrangementView& v) : view(v)
    {
        addTrackButton.setTooltip(keys::localise(text("Spur hinzufügen: Audio, Drums, Eingang oder Return (Strg+T = Audiospur)")));
        addTrackButton.onClick = [this] { view.showAddTrackMenu(addTrackButton); };
        addAndMakeVisible(addTrackButton);
        tutorial::anchors().add("arrangement.addTrack", addTrackButton);
    }

    juce::Component& addButton() noexcept { return addTrackButton; }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Theme::panel().darker(0.15f));
        auto top = getLocalBounds().removeFromTop(TimelineComponent::rulerHeight);
        g.setColour(Theme::panel());
        g.fillRect(top);
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.drawHorizontalLine(top.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));
        g.setColour(Theme::subduedText());
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("SPUREN  " + juce::String(view.controller.state().tracks.size()), top.reduced(12, 0), juce::Justification::centredLeft);
        if (view.controller.state().tracks.empty())
        {
            g.setColour(Theme::subduedText().withAlpha(0.6f));
            g.setFont(juce::FontOptions(13.0f));
            g.drawFittedText(text("Doppelklick hier oder „+ Spur“\nlegt eine Spur an."),
                             getLocalBounds().withTrimmedTop(TimelineComponent::rulerHeight + 16).reduced(12, 0).removeFromTop(40),
                             juce::Justification::centredTop, 2);
        }
    }

    void resized() override
    {
        addTrackButton.setBounds(getLocalBounds().removeFromTop(TimelineComponent::rulerHeight).removeFromRight(84).reduced(6, 4));
    }

    void mouseDoubleClick(const juce::MouseEvent& event) override
    {
        if (event.y > TimelineComponent::rulerHeight)
            view.controller.addTrack({}, -1);
    }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override
    {
        view.timeline.mouseWheelMove(event.getEventRelativeTo(&view.timeline), wheel);
    }

private:
    ArrangementView& view;
    IconButton addTrackButton { Icon::plus, "Spur" };
};

ArrangementView::ArrangementView(daw::ArrangementController& c) : controller(c)
{
    headerColumn = std::make_unique<HeaderColumn>(*this);
    addAndMakeVisible(*headerColumn);
    addAndMakeVisible(timeline);
    addAndMakeVisible(exportRange);
    addAndMakeVisible(chordBar);
    addAndMakeVisible(keyTip);
    keyTip.onClick = [this]
    {
        const auto bar = static_cast<int>(static_cast<double>(controller.engine().position()) / controller.grid().samplesPerBar());
        openProgressionEditor(std::max(0, bar));
    };
    addChildComponent(loopBar);
    timeline.onLoopCue = [this](TimelineComponent::LoopCue kind, int value) { loopBar.cue(kind, value); };
    controller.onFreeLoop = [this](int bars, double bpm) { loopBar.freeLoopFound(bars, bpm); tutorial::post("freeLoop"); };
    controller.onImported = [] { tutorial::post("import.done"); };
    chordBar.onAccompaniment = [this] { openJamTrack(); };
    chordBar.onOpenEditor = [this](int bar) { openProgressionEditor(bar); };
    for (auto* bar : { &horizontal, &vertical })
    {
        bar->setAutoHide(false);
        bar->setColour(juce::ScrollBar::thumbColourId, Theme::amber().withAlpha(0.4f));
        bar->setColour(juce::ScrollBar::trackColourId, Theme::panel().darker(0.2f));
        bar->addListener(this);
        addAndMakeVisible(*bar);
    }

    record.setIconColour(Theme::record());
    record.setColour(juce::TextButton::buttonOnColourId, Theme::record());
    record.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    play.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff6fbf73));
    play.setIconColour(juce::Colour(0xff8fd694));
    toStart.setTooltip(keys::localise("Zum Anfang (Pos1)"));
    play.setTooltip("Abspielen / Stoppen (Leertaste)");
    stopButton.setTooltip(text("Stopp – zweimal: zurück zum Anfang"));
    record.setTooltip(text("Aufnahme auf allen scharfen Spuren (F9). Ohne scharfe Spur wird die ausgewählte Spur verwendet. "
                           "Leeres Projekt ohne Klick: Tempo und Takte richten sich nach dem ersten Loop."));
    loop.setTooltip(keys::localise(text("Loop an/aus (Strg+L). Der Bereich liegt in der Loop-Spur über dem Taktlineal: dort ziehen, verschieben, Enden ändern. "
                         "Umschalt+L legt ihn auf die ausgewählten Clips.")));
    metronome.setTooltip(text("Metronom (Klick). Aus und noch nichts aufgenommen: Das Tempo ergibt sich aus der ersten Aufnahme."));
    countIn.setTooltip(text("Ein Takt Vorzähler vor der Aufnahme (entfällt, solange das Tempo frei ist)"));
    undo.setTooltip(keys::localise(text("Rückgängig (Strg+Z)")));
    redo.setTooltip(keys::localise("Wiederholen (Strg+Y / Strg+Umschalt+Z)"));
    pointerTool.setTooltip(keys::localise(text("Zeiger (V): verschieben, Kanten ziehen = kürzen, Strg+Kante = Time-Stretch, Strg+Ziehen = kopieren, Ecken oben = Fades, Alt = ohne Raster")));
    splitTool.setTooltip(text("Schere (C): Klick teilt den Clip"));
    stretchTool.setTooltip(text("Stretch (T): Kanten ziehen = Time-Stretch mit Rubber Band"));
    zoomIn.setTooltip(keys::localise("Hineinzoomen (Strg+Mausrad / Strg++)"));
    zoomOut.setTooltip(keys::localise("Herauszoomen (Strg+Mausrad / Strg+-)"));
    zoomFit.setTooltip(text("Ganzes Projekt zeigen"));
    importButton.setTooltip(keys::localise(text("Audio oder Video importieren (Strg+I) – auch per Drag & Drop auf die Timeline")));
    exportButton.setTooltip(text("Mix, Stems, einzelne Spuren oder MIDI exportieren – im Bereich des Export-Balkens unten"));
    projectButton.setTooltip(text("Projekt: Neu, Öffnen, Speichern, Speichern unter …"));

    for (auto* button : { &toStart, &play, &stopButton, &record, &loop, &metronome, &countIn, &pointerTool, &splitTool, &stretchTool,
                          &zoomOut, &zoomIn, &zoomFit, &undo, &redo, &importButton, &exportButton, &projectButton })
    {
        button->setWantsKeyboardFocus(false);
        addAndMakeVisible(*button);
    }
    for (auto* button : { &pointerTool, &splitTool, &stretchTool })
    {
        button->setClickingTogglesState(true);
        button->setRadioGroupId(4711);
    }
    pointerTool.setToggleState(true, juce::dontSendNotification);
    // Related buttons join into segmented groups.
    const auto group = [](std::initializer_list<juce::Button*> buttons)
    {
        const auto count = static_cast<int>(buttons.size());
        int index = 0;
        for (auto* button : buttons)
        {
            button->setConnectedEdges((index > 0 ? juce::Button::ConnectedOnLeft : 0) | (index < count - 1 ? juce::Button::ConnectedOnRight : 0));
            ++index;
        }
    };
    group({ &toStart, &play, &stopButton, &record });
    group({ &loop, &metronome, &countIn });
    group({ &pointerTool, &splitTool, &stretchTool });
    group({ &zoomOut, &zoomIn, &zoomFit });
    group({ &undo, &redo });

    toStart.onClick = [this] { controller.locate(0); };
    play.onClick = [this] { controller.togglePlay(); };
    stopButton.onClick = [this] { controller.stop(); };
    record.onClick = [this] { controller.toggleRecord(timeline.selectedTrack()); };
    loop.onClick = [this]
    {
        const auto& state = controller.state();
        if (controller.isRecordingFree())
        {
            controller.toggleRecord(timeline.selectedTrack()); // closes the free loop: it plays on
            return;
        }
        if (state.loopEnabled)
        {
            controller.setLoop(false, state.loopStart, state.loopEnd); // the range stays for next time
            return;
        }
        // Switching on never moves a range that is in view. Without one (or with it out of sight):
        // the selected clips, else the song part at the playhead, else four bars from there.
        const auto [viewFrom, viewTo] = timeline.visibleRange();
        if (state.hasLoop() && state.loopEnd > viewFrom && state.loopStart < viewTo)
            controller.setLoop(true, state.loopStart, state.loopEnd);
        else
            timeline.loopSelection();
    };
    metronome.onClick = [this] { controller.engine().setMetronome(! controller.engine().isMetronomeOn()); controller.markDirty(); updateTransportButtons(); };
    countIn.onClick = [this] { controller.setCountIn(! controller.isCountInEnabled()); controller.markDirty(); updateTransportButtons(); };
    pointerTool.onClick = [this] { timeline.setTool(TimelineComponent::Tool::pointer); };
    splitTool.onClick = [this] { timeline.setTool(TimelineComponent::Tool::split); };
    stretchTool.onClick = [this] { timeline.setTool(TimelineComponent::Tool::stretch); };
    zoomIn.onClick = [this] { timeline.zoomBy(0.5, static_cast<float>(timeline.getWidth()) * 0.5f); };
    zoomOut.onClick = [this] { timeline.zoomBy(2.0, static_cast<float>(timeline.getWidth()) * 0.5f); };
    zoomFit.onClick = [this] { timeline.zoomToFit(); };
    undo.onClick = [this] { controller.undo(); };
    redo.onClick = [this] { controller.redo(); };
    exportBar.setColour(juce::ProgressBar::foregroundColourId, Theme::amber());
    exportBar.setColour(juce::ProgressBar::backgroundColourId, Theme::well());
    cancelExportButton.setButtonText(text("Abbrechen"));
    cancelExportButton.setTooltip(text("Export abbrechen – angefangene Dateien werden gelöscht"));
    cancelExportButton.onClick = [this] { controller.cancelExport(); };
    addChildComponent(exportBar);
    addChildComponent(cancelExportButton);
    importButton.onClick = [this] { chooseImport(); };
    exportButton.onClick = [this] { showExportMenu(); };
    projectButton.onClick = [this] { showProjectMenu(); };

    position.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 19.0f, juce::Font::bold));
    position.setColour(juce::Label::textColourId, Theme::amberBright());
    position.setJustificationType(juce::Justification::centred);
    position.setTooltip("Position in Takt.Schlag.Sechzehntel");
    clock.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
    clock.setColour(juce::Label::textColourId, Theme::subduedText());
    clock.setJustificationType(juce::Justification::centred);
    clock.setTooltip("Position in Minuten:Sekunden");
    for (auto* label : { &position, &clock })
    {
        label->setInterceptsMouseClicks(false, false);
        addAndMakeVisible(*label);
    }

    bpm.setEditable(true, true, false);
    bpm.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    bpm.setColour(juce::Label::outlineColourId, Theme::outline());
    bpm.setColour(juce::Label::backgroundColourId, Theme::well());
    bpm.onDragStart = [this] { tempoDragOrigin = std::round(controller.state().bpm); controller.beginGesture(); };
    bpm.onDragSteps = [this](int steps)
    {
        controller.updateGesture([&](daw::ArrangementState& state) { state.bpm = juce::jlimit(20.0, 300.0, tempoDragOrigin + steps); });
        stateChanged();
    };
    bpm.onDragEnd = [this]
    {
        // One undo step for the whole drag, through the normal tempo change.
        const auto target = controller.state().bpm;
        const auto beats = controller.state().beatsPerBar;
        const auto unit = controller.state().beatUnit;
        controller.cancelGesture();
        if (std::abs(target - controller.state().bpm) > 0.001)
            controller.setTempo(target, beats, unit);
        stateChanged();
    };
    bpm.onWheel = [this](int direction)
    {
        const auto& state = controller.state();
        controller.setTempo(std::round(state.bpm) + direction, state.beatsPerBar, state.beatUnit);
        stateChanged();
    };
    bpm.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::bold));
    bpm.setColour(juce::Label::textColourId, Theme::text());
    bpm.setJustificationType(juce::Justification::centred);
    bpm.setTooltip(text("Tempo: klicken und tippen, nach oben/unten ziehen oder Mausrad. "
                        "AUTO: Noch ist nichts aufgenommen und der Klick ist aus – die erste Aufnahme bestimmt Tempo und Takte. "
                        "Ein getipptes Tempo oder der Klick legen es fest."));
    bpm.onTextChange = [this]
    {
        const auto value = bpm.getText().getDoubleValue();
        const auto& state = controller.state();
        if (value >= 20.0 && value <= 300.0)
            controller.setTempo(value, state.beatsPerBar, state.beatUnit);
        stateChanged();
    };
    for (auto* label : { &bpmLabel, &masterLabel })
    {
        label->setColour(juce::Label::textColourId, Theme::subduedText());
        label->setFont(juce::FontOptions(11.5f, juce::Font::bold));
        label->setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(*label);
    }
    addAndMakeVisible(bpm);

    for (size_t index = 0; index < std::size(signatures); ++index)
        signature.addItem(juce::String(signatures[index].beats) + "/" + juce::String(signatures[index].unit), static_cast<int>(index) + 1);
    signature.setTooltip("Taktart");
    signature.setColour(juce::ComboBox::backgroundColourId, Theme::well());
    signature.onChange = [this]
    {
        const auto index = signature.getSelectedItemIndex();
        if (index >= 0 && (signatures[index].beats != controller.state().beatsPerBar || signatures[index].unit != controller.state().beatUnit))
            controller.setTempo(controller.state().bpm, signatures[index].beats, signatures[index].unit);
    };
    addAndMakeVisible(signature);

    for (size_t index = 0; index < std::size(snapChoices); ++index)
        snap.addItem(snapChoices[index].name, static_cast<int>(index) + 1);
    snap.setSelectedItemIndex(3, juce::dontSendNotification);
    snap.setTooltip(keys::localise(text("Raster zum Einrasten (Alt beim Ziehen = frei)")));
    snap.onChange = [this] { timeline.setSnapDivision(snapChoices[std::max(0, snap.getSelectedItemIndex())].bars); timeline.repaint(); };
    addAndMakeVisible(snap);

    master.setRange(-60.0, 6.0, 0.1);
    master.setSkewFactorFromMidPoint(-12.0);
    master.setDoubleClickReturnValue(true, 0.0);
    master.setPopupDisplayEnabled(true, true, nullptr);
    master.textFromValueFunction = [](double v) { return juce::String(v, 1) + " dB"; };
    master.setTooltip(text("Lautstärke der Arrangement-Wiedergabe (das Live-Rig regelt OUTPUT)"));
    master.onValueChange = [this] { controller.engine().setMasterGainDb(static_cast<float>(master.getValue())); controller.markDirty(); };
    addAndMakeVisible(master);


    timeline.addNewTrackItems = [this](juce::PopupMenu& menu) { addNewTrackItems(menu); };
    timeline.onViewChanged = [this] { layoutHeaders(); updateScrollBars(); };
    timeline.onOpenDrums = [this](const juce::Uuid& id, int pattern) { openDrumMachine(id, pattern); };
    timeline.onOpenDrumArrangement = [this](const juce::Uuid& id, int bar) { openDrumArrangement(id, bar); };
    timeline.onOpenPianoRoll = [this](const juce::Uuid& id) { openPianoRoll(id); };
    timeline.onSelectionChanged = [this] { for (auto& header : headers) header->repaint(); stateChanged(); };

    controller.onChanged = [this] { stateChanged(); };
    controller.onMessage = [this](const juce::String& message) { status(message); };
    configureTutorials();
    setWantsKeyboardFocus(true);
    stateChanged();
    startTimerHz(30);
}

void ArrangementView::configureTutorials()
{
    auto& anchors = tutorial::anchors();
    const std::pair<const char*, juce::Component*> controls[] {
        { "arrangement.play", &play }, { "arrangement.stop", &stopButton }, { "arrangement.record", &record },
        { "arrangement.loop", &loop }, { "arrangement.metronome", &metronome }, { "arrangement.countIn", &countIn },
        { "arrangement.tempo", &bpm }, { "arrangement.signature", &signature }, { "arrangement.split", &splitTool },
        { "arrangement.stretch", &stretchTool }, { "arrangement.undo", &undo }, { "arrangement.import", &importButton },
        { "arrangement.export", &exportButton }, { "arrangement.project", &projectButton }, { "arrangement.timeline", &timeline },
        { "arrangement.chords", &chordBar }, { "arrangement.loopBar", &loopBar }, { "arrangement.exportRange", &exportRange },
        { "arrangement.zoomIn", &zoomIn }, { "arrangement.zoomOut", &zoomOut }, { "arrangement.zoomFit", &zoomFit },
        { "arrangement.pointer", &pointerTool }, { "arrangement.keyTip", &keyTip } };
    for (const auto& [name, control] : controls)
        anchors.add(name, *control);
    anchors.addMenuItem("menu.trackHeader.drumArrangement", *this, text("Drum-Arrangement: Editor"));
    anchors.addMenuItem("menu.trackHeader.reamp", *this, text("Re-Amp: ins Live-Rig spielen"));
    anchors.addMenuItem("menu.trackHeader.freeze", *this, text("Spur eingefroren"), true);

    // Menu entries by id; the text is the start of the entry as the menus above write it.
    struct MenuEntry { const char* id; const char* text; bool exact; };
    const MenuEntry menuEntries[] {
        { "menu.addTrack.jamTrack", "Jam-Track erstellen", false }, { "menu.addTrack.audio", "Audiospur mit Live-Rig", false },
        { "menu.addTrack.drum", "Drum-Spur", false }, { "menu.addTrack.midi", "MIDI-Spur", false },
        { "menu.addTrack.return", "Return-Spur", false },
        { "menu.export.wholeSong", "Ganzer Song", true }, { "menu.export.loopRange", "Loop-Bereich", false },
        { "menu.export.customRange", "Eigener Bereich", false }, { "menu.export.mix", "Mix exportieren", false },
        { "menu.export.stems", "Alle Spuren einzeln", false }, { "menu.export.midi", "MIDI-Datei", false },
        { "menu.project.new", "Neues Projekt", true }, { "menu.project.open", "Projekt öffnen", false },
        { "menu.project.save", "Speichern", true }, { "menu.project.saveAs", "Speichern unter", false },
        { "menu.project.saveAll", "Projekt mit allen Dateien speichern unter", false } };
    for (const auto& entry : menuEntries)
        anchors.addMenuItem(entry.id, *this, text(entry.text), entry.exact);

    const auto firstTrack = [this](auto&& wanted) -> juce::Uuid
    {
        for (const auto& track : controller.state().tracks)
            if (wanted(track))
                return track.id;
        return {};
    };
    auto& actions = tutorial::actions();
    actions.add("zoom", *this, [this](const juce::String& how)
    {
        if (how != "fit")
            return false;
        timeline.zoomToFit();
        return true;
    });
    actions.add("open", *this, [this, firstTrack](const juce::String& target)
    {
        if (target == "jamTrack")
        {
            if (accompanimentWindow == nullptr || ! accompanimentWindow->isVisible())
                openJamTrack();
            return true;
        }
        if (target == "progressionEditor")
        {
            if (progressionWindow == nullptr || ! progressionWindow->isVisible())
                openProgressionEditor(0);
            return true;
        }
        const auto drums = firstTrack([](const daw::Track& track) { return track.drums; });
        if (target == "drumArrangement" && ! drums.isNull())
        {
            openDrumArrangement(drums, 0);
            return true;
        }
        if (target == "drumMachine" && ! drums.isNull())
        {
            openDrumMachine(drums, 0);
            return true;
        }
        // Track FX: the selected audio track, else the first audio track, else the selected track.
        const auto& tracks = controller.state().tracks;
        const auto selectedIndex = selectedTrackIndex();
        const auto isAudio = [](const daw::Track& track) { return ! track.hasInstrument() && ! track.isReturn(); };
        const auto* selectedTrack = juce::isPositiveAndBelow(selectedIndex, static_cast<int>(tracks.size())) ? &tracks[static_cast<size_t>(selectedIndex)] : nullptr;
        auto audio = selectedTrack != nullptr && isAudio(*selectedTrack) ? selectedTrack->id : firstTrack(isAudio);
        if (audio.isNull() && selectedTrack != nullptr)
            audio = selectedTrack->id;
        if (target == "trackFx" && ! audio.isNull())
        {
            openTrackFx(audio);
            return true;
        }
        if (target == "pianoRoll")
        {
            // The first MIDI clip of the selected MIDI track, else of the first MIDI track with one.
            const auto firstMidiClip = [](const daw::Track& track) -> juce::Uuid
            {
                for (const auto& clip : track.clips)
                    if (clip.isMidi())
                        return clip.id;
                return juce::Uuid::null();
            };
            auto clip = juce::isPositiveAndBelow(selectedIndex, static_cast<int>(tracks.size())) ? firstMidiClip(tracks[static_cast<size_t>(selectedIndex)]) : juce::Uuid::null();
            for (const auto& track : tracks)
                if (clip.isNull() && track.midi)
                    clip = firstMidiClip(track);
            if (clip.isNull())
                return false;
            openPianoRoll(clip);
            return true;
        }
        return false;
    });
    actions.add("menu", *this, [this](const juce::String& target)
    {
        if (target != "addTrack" && target != "export" && target != "project" && target != "trackHeader" && target != "clip")
            return false;
        if (tutorial::anchors().openMenu() != nullptr)
            return true; // the user opened it already (the click a walkthrough asked for)
        if (target == "clip")
            return timeline.openSelectedClipMenu();
        if (target == "trackHeader")
        {
            // The context menu of the selected track, else of the first track.
            const auto& tracks = controller.state().tracks;
            const auto index = selectedTrackIndex();
            const auto trackId = juce::isPositiveAndBelow(index, static_cast<int>(tracks.size())) ? tracks[static_cast<size_t>(index)].id
                                 : ! tracks.empty() ? tracks.front().id : juce::Uuid::null();
            for (auto& header : headers)
                if (header != nullptr && ! trackId.isNull() && header->trackId() == trackId)
                {
                    timeline.revealTrack(controller.state().trackIndex(trackId));
                    header->showMenu();
                    return true;
                }
            return false;
        }
        if (target == "addTrack") showAddTrackMenu(headerColumn->addButton());
        else if (target == "export") showExportMenu();
        else showProjectMenu();
        return true;
    });
    // Not in the catalog: --tutorial-verify shows the track an anchor names ("track.mute/<uuid>") before it clicks.
    actions.add("reveal", *this, [this](const juce::String& anchor)
    {
        const auto key = anchor.fromFirstOccurrenceOf("/", false, false);
        const auto index = key.isNotEmpty() ? controller.state().trackIndex(juce::Uuid(key)) : -1;
        if (index < 0 || ! timeline.isShowing())
            return false;
        timeline.revealTrack(index);
        return true;
    });
    actions.add("close", *this, [this](const juce::String& target)
    {
        if (target == "jamTrack") accompanimentWindow.reset();
        else if (target == "progressionEditor") progressionWindow.reset();
        else if (target == "drumArrangement") drumArrangementWindow.reset();
        else if (target == "trackFx") fxWindows.clear();
        else if (target == "drumMachine") drumWindows.clear();
        else if (target == "pianoRoll") pianoWindows.clear();
        else return false;
        return true;
    });
}

namespace
{
class FxWindow final : public juce::DocumentWindow
{
public:
    explicit FxWindow(std::unique_ptr<juce::Component> editor)
        : DocumentWindow(daw::text("Spur-Effekte"), AmberTheme::surface(), closeButton)
    {
        setUsingNativeTitleBar(true);
        setContentOwned(editor.release(), true);
        setResizable(true, false);
        setResizeLimits(940, 760, 1800, 1300);
        centreWithSize(getWidth(), getHeight());
    }
    void parentHierarchyChanged() override { DocumentWindow::parentHierarchyChanged(); nam::ui::useDarkTitleBar(*this); }
    void closeButtonPressed() override { setVisible(false); }
};

/** The content of a window that follows a component which sizes itself (the jam-track panel grows when a
    block's options are opened). Keeps the window on its screen: it moves up when it grows past the bottom,
    and where the screen is too low for all of it, the content scrolls. */
class FitOnScreen final : public juce::Component, private juce::ComponentListener
{
public:
    explicit FitOnScreen(std::unique_ptr<juce::Component> owned) : content(std::move(owned))
    {
        viewport.setViewedComponent(content.get(), false);
        viewport.setScrollBarsShown(true, false); // vertical only, and only when needed
        addAndMakeVisible(viewport);
        content->addComponentListener(this);
        fit();
    }
    ~FitOnScreen() override { content->removeComponentListener(this); }

    void resized() override { viewport.setBounds(getLocalBounds()); }

    /** Sizes this to the content, at most as high as the screen allows, and moves the window into the screen. */
    void fit()
    {
        auto* window = findParentComponentOfClass<juce::ResizableWindow>();
        const auto frame = frameOf(window);
        const auto user = screenArea(window);
        const auto wanted = content->getBounds();
        const auto room = std::max(200, user.getHeight() - frame.getTopAndBottom());
        const auto scrolls = wanted.getHeight() > room;
        setSize(wanted.getWidth() + (scrolls ? viewport.getScrollBarThickness() : 0), std::min(wanted.getHeight(), room));
        if (window == nullptr || ! window->isOnDesktop())
            return;
        // The window has followed (it sizes itself to its content); now its outer frame goes inside the screen.
        auto outer = frame.addedTo(window->getBounds());
        if (outer.getBottom() > user.getBottom())
            outer.setY(user.getBottom() - outer.getHeight());
        if (outer.getRight() > user.getRight())
            outer.setX(user.getRight() - outer.getWidth());
        outer.setPosition(std::max(outer.getX(), user.getX()), std::max(outer.getY(), user.getY()));
        const auto topLeft = outer.getPosition() + juce::Point<int>(frame.getLeft(), frame.getTop());
        if (topLeft != window->getPosition())
            window->setTopLeftPosition(topLeft);
    }

private:
    void componentMovedOrResized(juce::Component&, bool, bool wasResized) override
    {
        if (wasResized)
            fit();
    }

    static juce::BorderSize<int> frameOf(juce::Component* window)
    {
        if (window != nullptr)
            if (auto* peer = window->getPeer(); peer != nullptr)
                if (const auto frame = peer->getFrameSizeIfPresent(); frame.has_value())
                    return *frame;
        return { 32, 0, 0, 0 }; // not on screen yet: room for a title bar
    }

    static juce::Rectangle<int> screenArea(juce::Component* window)
    {
        const auto& displays = juce::Desktop::getInstance().getDisplays();
        const auto* display = window != nullptr && window->isOnDesktop() ? displays.getDisplayForRect(window->getScreenBounds())
                                                                         : displays.getPrimaryDisplay();
        return display != nullptr ? display->userArea : juce::Rectangle<int>(0, 0, 1280, 800);
    }

    std::unique_ptr<juce::Component> content;
    juce::Viewport viewport;
};
} // namespace

void ArrangementView::openTrackFx(const juce::Uuid& trackId)
{
    tutorial::post("window.opened:trackFx");
    if (! createTrackFxEditor || controller.state().findTrack(trackId) == nullptr)
        return;
    // Recreate the editor each time so it reflects the current chain.
    fxWindows[trackId] = std::make_unique<FxWindow>(createTrackFxEditor(trackId));
    fxWindows[trackId]->setVisible(true);
    fxWindows[trackId]->toFront(true);
}

void ArrangementView::openPianoRoll(const juce::Uuid& clipId)
{
    tutorial::post("window.opened:pianoRoll");
    const auto* clip = controller.state().findClip(clipId);
    if (clip == nullptr || ! clip->isMidi())
        return;
    if (auto existing = pianoWindows.find(clipId); existing != pianoWindows.end())
    {
        existing->second->setVisible(true);
        existing->second->toFront(true);
        return;
    }
    PianoRollComponent::Host host;
    host.showInstrumentMenu = [this](const juce::Uuid& trackId, juce::Component& target) { if (showInstrumentMenu) showInstrumentMenu(trackId, target); };
    auto window = std::make_unique<FxWindow>(std::make_unique<PianoRollComponent>(controller, clipId, std::move(host)));
    window->setName(daw::text("Piano-Roll"));
    window->setResizeLimits(700, 420, 2400, 1600);
    window->centreWithSize(1100, 620);
    window->setVisible(true);
    window->toFront(true);
    pianoWindows[clipId] = std::move(window);
}

void ArrangementView::openJamTrack(int onlyBlock, const juce::Uuid& editTrack)
{
    tutorial::post("window.opened:jamTrack");
    auto panel = std::make_unique<JamTrackPanel>(controller, createSpaceEffect, createGuitarSound);
    const auto editing = controller.state().findTrack(editTrack) != nullptr;
    if (editing)
        panel->editTrack(editTrack);
    else if (onlyBlock >= 0)
        panel->showOnly(static_cast<JamTrackPanel::Block>(onlyBlock));
    panel->onDone = [this] { juce::MessageManager::callAsync([safe = juce::Component::SafePointer<ArrangementView>(this)] { if (safe != nullptr) safe->accompanimentWindow.reset(); }); };
    // The window follows the panel, which grows when a block's options are opened, and stays on the screen.
    auto holder = std::make_unique<FitOnScreen>(std::move(panel));
    auto* fitted = holder.get();
    const auto size = holder->getBounds();
    auto window = std::make_unique<FxWindow>(std::move(holder));
    window->setName(daw::text(editing ? "Stil ändern" : "Jam-Track erstellen"));
    window->setResizeLimits(200, 200, 4000, 4000); // not by hand, but free to follow the panel
    window->setResizable(false, false);
    window->centreWithSize(size.getWidth(), size.getHeight());
    window->setTopLeftPosition(window->getX(), std::max(40, window->getY() - 120));
    window->setVisible(true);
    fitted->fit(); // now that the window's frame is known
    window->toFront(true);
    accompanimentWindow = std::move(window);
}

void ArrangementView::openProgressionEditor(int bar)
{
    tutorial::post("window.opened:progressionEditor");
    auto editor = std::make_unique<ChordProgressionEditor>(controller, bar);
    editor->onReroll = [this] { openJamTrack(JamTrackPanel::chords); };
    editor->onClose = [this] { juce::MessageManager::callAsync([safe = juce::Component::SafePointer<ArrangementView>(this)] { if (safe != nullptr) safe->progressionWindow.reset(); }); };
    const auto size = editor->getBounds();
    auto window = std::make_unique<FxWindow>(std::move(editor));
    window->setName(daw::text("Akkordfolgen"));
    window->setResizeLimits(size.getWidth(), size.getHeight(), size.getWidth() + 600, size.getHeight() + 400);
    window->centreWithSize(size.getWidth(), size.getHeight());
    window->setVisible(true);
    window->toFront(true);
    progressionWindow = std::move(window);
}

void ArrangementView::openDrumArrangement(const juce::Uuid& trackId, int bar)
{
    tutorial::post("window.opened:drumArrangement");
    const auto* track = controller.state().findTrack(trackId);
    if (track == nullptr || ! track->drums)
        return;
    auto editor = std::make_unique<DrumArrangementEditor>(controller, trackId, bar);
    editor->onReroll = [this, trackId] { openJamTrack(-1, trackId); };
    editor->onClose = [this] { juce::MessageManager::callAsync([safe = juce::Component::SafePointer<ArrangementView>(this)] { if (safe != nullptr) safe->drumArrangementWindow.reset(); }); };
    const auto size = editor->getBounds();
    auto window = std::make_unique<FxWindow>(std::move(editor));
    window->setName(daw::text("Drum-Arrangement"));
    window->setResizeLimits(size.getWidth(), size.getHeight(), size.getWidth() + 600, size.getHeight() + 400);
    window->centreWithSize(size.getWidth(), size.getHeight());
    window->setVisible(true);
    window->toFront(true);
    drumArrangementWindow = std::move(window);
}

void ArrangementView::openDrumMachine(const juce::Uuid& trackId, int pattern)
{
    tutorial::post("window.opened:drumMachine");
    if (! createDrumEditor || controller.state().findTrack(trackId) == nullptr)
        return;
    if (auto existing = drumWindows.find(trackId); existing != drumWindows.end())
        if (auto* machine = dynamic_cast<DrumMachineComponent*>(existing->second->getContentComponent()))
        {
            machine->selectPattern(pattern);
            existing->second->setVisible(true);
            existing->second->toFront(true);
            return;
        }
    auto window = std::make_unique<FxWindow>(createDrumEditor(trackId, pattern));
    window->setName(daw::text("Drumcomputer"));
    window->setResizeLimits(1080, 480, 1800, 1200);
    window->setVisible(true);
    window->toFront(true);
    drumWindows[trackId] = std::move(window);
}

ArrangementView::~ArrangementView()
{
    stopTimer();
    fxWindows.clear();
    drumWindows.clear();
    pianoWindows.clear();
    accompanimentWindow.reset();
    progressionWindow.reset();
    drumArrangementWindow.reset();
    controller.onChanged = nullptr;
    controller.onMessage = nullptr;
}

//==============================================================================
juce::ValueTree ArrangementView::saveState() const
{
    juce::ValueTree state("arrangementView");
    state.setProperty("project", controller.projectFile().getFullPathName(), nullptr);
    state.setProperty("snap", snap.getSelectedItemIndex(), nullptr);
    state.setProperty("zoom", timeline.samplesPerPixel(), nullptr);
    state.setProperty("trackHeight", timeline.trackHeight(), nullptr);
    state.setProperty("exportFormat", static_cast<int>(exportFormat), nullptr);
    state.setProperty("exportDirectory", lastExportDirectory.getFullPathName(), nullptr);
    state.setProperty("ffmpeg", daw::codecs::findFfmpeg().getFullPathName(), nullptr);
    state.setProperty("loopHints", loopBar.hintsShown(), nullptr);
    return state;
}

juce::ValueTree ArrangementView::projectView() const
{
    juce::ValueTree view("ArrangementView");
    view.setProperty("position", controller.engine().position(), nullptr);
    view.setProperty("zoom", timeline.samplesPerPixel(), nullptr);
    view.setProperty("viewStart", timeline.viewStart(), nullptr);
    view.setProperty("trackHeight", timeline.trackHeight(), nullptr);
    view.setProperty("snap", snap.getSelectedItemIndex(), nullptr);
    const auto& tracks = controller.state().tracks;
    if (const auto index = timeline.selectedTrack(); index >= 0 && index < static_cast<int>(tracks.size()))
        view.setProperty("selectedTrack", tracks[static_cast<size_t>(index)].id.toString(), nullptr);
    return view;
}

void ArrangementView::restoreProjectView(const juce::ValueTree& view)
{
    if (! view.hasType("ArrangementView"))
        return;
    projectViewRestored = true;
    if (view.hasProperty("snap"))
        snap.setSelectedItemIndex(juce::jlimit(0, static_cast<int>(std::size(snapChoices)) - 1, static_cast<int>(view.getProperty("snap"))), juce::sendNotificationSync);
    if (view.hasProperty("trackHeight"))
        timeline.setTrackHeight(view.getProperty("trackHeight"));
    if (const auto zoom = static_cast<double>(view.getProperty("zoom", 0.0)); zoom > 0.0)
        timeline.zoomBy(zoom / timeline.samplesPerPixel(), 0.0f);
    if (view.hasProperty("viewStart"))
        timeline.setViewStart(std::max(0.0, static_cast<double>(view.getProperty("viewStart"))));
    if (const auto index = controller.state().trackIndex(juce::Uuid(view.getProperty("selectedTrack").toString())); index >= 0)
        timeline.selectTrack(index);
    controller.engine().setPosition(std::max<juce::int64>(0, static_cast<juce::int64>(view.getProperty("position", 0))));
    timeline.repaint();
}

void ArrangementView::restoreState(const juce::ValueTree& state)
{
    if (! state.isValid())
        return;
    if (const auto ffmpeg = juce::File(state.getProperty("ffmpeg").toString()); ffmpeg.existsAsFile())
        daw::codecs::setFfmpegOverride(ffmpeg);
    snap.setSelectedItemIndex(juce::jlimit(0, static_cast<int>(std::size(snapChoices)) - 1, static_cast<int>(state.getProperty("snap", 3))), juce::sendNotificationSync);
    timeline.setTrackHeight(state.getProperty("trackHeight", 92));
    const auto zoom = static_cast<double>(state.getProperty("zoom", 400.0));
    timeline.zoomBy(zoom / timeline.samplesPerPixel(), 0.0f);
    exportFormat = static_cast<daw::codecs::ExportFormat>(static_cast<int>(state.getProperty("exportFormat", 1)));
    lastExportDirectory = juce::File(state.getProperty("exportDirectory").toString());
    loopBar.setHintsShown(state.getProperty("loopHints", true));
    if (const auto project = juce::File(state.getProperty("project").toString()); project.existsAsFile())
    {
        if (const auto result = controller.openProject(project); result.failed())
            status(result.getErrorMessage());
    }
    stateChanged();
}

void ArrangementView::autosave()
{
    if (beforeAutosave)
        beforeAutosave();
    const auto& state = controller.state();
    const auto hasContent = state.endSample() > 0;
    if (controller.hasUnsavedChanges() && (hasContent || controller.projectFile().existsAsFile()))
        if (const auto result = controller.save(); result.failed())
            status(result.getErrorMessage());
}

//==============================================================================
void ArrangementView::stateChanged()
{
    const auto& state = controller.state();
    timeline.stateChanged();
    rebuildHeaders();
    if (! bpm.isBeingEdited())
        bpm.setText(juce::String(state.bpm, std::abs(state.bpm - std::round(state.bpm)) < 0.005 ? 0 : 1), juce::dontSendNotification);
    for (size_t index = 0; index < std::size(signatures); ++index)
        if (signatures[index].beats == state.beatsPerBar && signatures[index].unit == state.beatUnit)
            signature.setSelectedItemIndex(static_cast<int>(index), juce::dontSendNotification);
    if (! master.isMouseButtonDown())
        master.setValue(controller.engine().masterGainDb(), juce::dontSendNotification);
    undo.setEnabled(controller.canUndo());
    redo.setEnabled(controller.canRedo());
    undo.setTooltip(keys::localise(controller.canUndo() ? text("Rückgängig: ") + controller.undoDescription() + " (Strg+Z)" : text("Rückgängig (Strg+Z)")));
    updateProjectName();
    updateTransportButtons();
    updateScrollBars();
}

void ArrangementView::updateProjectName()
{
    auto name = controller.projectFile().getFileNameWithoutExtension();
    if (name.isEmpty())
        name = text("Neues Projekt");
    projectButton.setButtonText(name + (controller.hasUnsavedChanges() ? text(" \xe2\x80\xa2") : juce::String()));
    headerColumn->repaint();
}

void ArrangementView::rebuildHeaders()
{
    const auto& tracks = controller.state().tracks;
    bool same = headers.size() == tracks.size();
    for (size_t index = 0; same && index < tracks.size(); ++index)
        same = headers[index]->trackId() == tracks[index].id;
    if (! same)
    {
        // Reuse headers by track id so editors and drags survive reordering.
        std::vector<std::unique_ptr<TrackHeaderComponent>> next;
        for (const auto& track : tracks)
        {
            auto existing = std::find_if(headers.begin(), headers.end(), [&](const auto& h) { return h != nullptr && h->trackId() == track.id; });
            if (existing != headers.end())
                next.push_back(std::move(*existing));
            else
            {
                auto header = std::make_unique<TrackHeaderComponent>(controller, track.id);
                header->onSelect = [this](const juce::Uuid& id) { timeline.selectTrack(controller.state().trackIndex(id)); };
                header->onExportTrack = [this](const juce::Uuid& id) { exportTo(false, id); };
                // FX selects its track: reopening the track FX (menu, tutorial route) shows the same track.
                header->onOpenFx = [this](const juce::Uuid& id) { timeline.selectTrack(controller.state().trackIndex(id)); openTrackFx(id); };
                header->onOpenDrums = [this](const juce::Uuid& id) { openDrumMachine(id, 0); };
                header->onInstrumentMenu = [this](const juce::Uuid& id, juce::Component& target) { if (showInstrumentMenu) showInstrumentMenu(id, target); };
                header->onEditAccompaniment = [this](const juce::Uuid& id) { openJamTrack(-1, id); };
                header->onOpenDrumArrangement = [this](const juce::Uuid& id) { openDrumArrangement(id, 0); };
                headerColumn->addAndMakeVisible(*header);
                next.push_back(std::move(header));
            }
        }
        headers = std::move(next); // headers of removed tracks are destroyed here
        for (auto* windows : { &fxWindows, &drumWindows })
            for (auto it = windows->begin(); it != windows->end();)
                it = controller.state().findTrack(it->first) == nullptr ? windows->erase(it) : std::next(it);
        // Piano rolls belong to clips.
        for (auto it = pianoWindows.begin(); it != pianoWindows.end();)
            it = controller.state().findClip(it->first) == nullptr ? pianoWindows.erase(it) : std::next(it);
    }
    const auto inputs = controller.availableInputs();
    for (size_t index = 0; index < tracks.size(); ++index)
        headers[index]->refresh(tracks[index], inputs, static_cast<int>(index) == timeline.selectedTrack());
    layoutHeaders();
}

void ArrangementView::layoutHeaders()
{
    const auto height = timeline.trackHeight();
    for (size_t index = 0; index < headers.size(); ++index)
    {
        const auto top = TimelineComponent::rulerHeight + static_cast<int>(index) * height - timeline.scrollY();
        headers[index]->setBounds(0, top, headerColumn->getWidth(), height);
        headers[index]->setVisible(top + height > TimelineComponent::rulerHeight && top < headerColumn->getHeight());
    }
}

void ArrangementView::updateScrollBars()
{
    const auto visibleSamples = timeline.getWidth() * timeline.samplesPerPixel();
    horizontal.setRangeLimits(0.0, std::max(timeline.contentLengthSamples(), timeline.viewStart() + visibleSamples), juce::dontSendNotification);
    horizontal.setCurrentRange(timeline.viewStart(), visibleSamples, juce::dontSendNotification);
    const auto visibleHeight = std::max(1, timeline.getHeight() - TimelineComponent::rulerHeight);
    vertical.setRangeLimits(0.0, std::max(timeline.contentHeight(), visibleHeight), juce::dontSendNotification);
    vertical.setCurrentRange(timeline.scrollY(), visibleHeight, juce::dontSendNotification);
}

void ArrangementView::scrollBarMoved(juce::ScrollBar* bar, double newRangeStart)
{
    if (bar == &horizontal)
        timeline.setViewStart(newRangeStart);
    else
        timeline.setScrollY(static_cast<int>(newRangeStart));
}

void ArrangementView::updateTransportButtons()
{
    auto& engine = controller.engine();
    play.setToggleState(engine.isPlaying(), juce::dontSendNotification);
    record.setToggleState(engine.isRecording(), juce::dontSendNotification);
    loop.setToggleState(controller.state().loopEnabled, juce::dontSendNotification);
    metronome.setToggleState(engine.isMetronomeOn(), juce::dontSendNotification);
    countIn.setToggleState(controller.isCountInEnabled(), juce::dontSendNotification);
}

void ArrangementView::timerCallback()
{
    auto& engine = controller.engine();
    const auto grid = controller.grid();
    position.setText(grid.formatPosition(engine.position()), juce::dontSendNotification);
    clock.setText(formatTime(engine.position(), grid.sampleRate), juce::dontSendNotification);
    updateTransportButtons();
    // The key at the play position: lights up when the song plays into another key.
    {
        const auto bar = static_cast<double>(engine.position()) / juce::jmax(1.0, grid.samplesPerBar());
        if (keyTip.show(daw::harmony::keyAtBar(controller.state().chordSections, bar), engine.isPlaying()))
            tutorial::post("key.changed");
    }
    // Tutorials hear of every start and stop, whichever way it came (button, key, menu).
    if (const auto playing = engine.isPlaying(); playing != tutorialSawPlaying)
    {
        tutorialSawPlaying = playing;
        tutorial::post(playing ? "transport.started" : "transport.stopped");
    }
    // The loop bar folds out and in with the loop; the tempo reads AUTO while the first recording will set it.
    if (const auto height = loopBar.update(); height != loopBarHeight)
    {
        loopBarHeight = height;
        resized();
    }
    if (controller.isRecordingFree())
        loopBar.repaint();
    if (const auto free = controller.isTempoFree(); free != tempoShownFree)
    {
        tempoShownFree = free;
        bpmLabel.setText(free ? "AUTO" : "BPM", juce::dontSendNotification);
        bpmLabel.setColour(juce::Label::textColourId, free ? Theme::amber() : Theme::subduedText());
        bpm.setColour(juce::Label::textColourId, free ? Theme::subduedText() : Theme::text());
    }
    for (auto& header : headers)
        header->updateMeter();
    if (engine.isPlaying() || controller.pendingWork() > 0 || controller.isInGesture())
    {
        if (followEnabled)
            timeline.followPlayhead();
        timeline.repaint();
        updateScrollBars();
    }
    // The export range of a loaded project or after undo: its bar shows only for a range of its own.
    if (const auto has = controller.state().hasExportRange(); has != (exportScope != ExportScope::song))
        exportScope = has ? ExportScope::custom : ExportScope::song;
    if (exportRange.isVisible() != (exportScope == ExportScope::custom))
        resized();
    exportRange.update();
    chordBar.update();
    // Export progress replaces Import/Export while it runs.
    const auto progress = controller.exportProgress();
    const auto exportRunning = progress >= 0.0;
    if (exportBar.isVisible() != exportRunning)
    {
        exportBar.setVisible(exportRunning);
        cancelExportButton.setVisible(exportRunning);
        importButton.setVisible(! exportRunning);
        exportButton.setVisible(! exportRunning);
        resized(); // the key display makes room for the progress bar
    }
    if (exportRunning)
    {
        const auto converting = controller.exportConverting();
        exportFraction = converting ? -1.0 : progress; // -1: the bar moves without a value
        exportBar.setTextToDisplay(converting ? text("Konvertiere …") : text("Export ") + juce::String(juce::roundToInt(progress * 100.0)) + " %");
    }
    if (engine.isRecording())
        record.setAlpha((juce::Time::getMillisecondCounter() / 400) % 2 == 0 ? 1.0f : 0.55f);
    else
        record.setAlpha(1.0f);
}

//==============================================================================
void ArrangementView::paint(juce::Graphics& g)
{
    g.fillAll(Theme::background());
    const auto bar = getLocalBounds().removeFromTop(toolbarHeight);
    g.setColour(Theme::panel());
    g.fillRect(bar);
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.drawHorizontalLine(bar.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));
    // Thin divider between the transport row and the edit row.
    g.setColour(juce::Colours::white.withAlpha(0.04f));
    g.drawHorizontalLine(bar.getY() + 48, 8.0f, static_cast<float>(getWidth() - 8));

    if (! displayArea.isEmpty())
    {
        const auto display = displayArea.toFloat();
        g.setColour(Theme::well());
        AmberTheme::fillRounded(g, display, 7.0f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        AmberTheme::strokeRounded(g, display.reduced(0.5f), 7.0f, 1.0f);
        // Separators between position, tempo and time signature.
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        for (auto* component : { static_cast<juce::Component*>(&bpmLabel), static_cast<juce::Component*>(&signature) })
            g.drawVerticalLine(component->getX() - 7, display.getY() + 7.0f, display.getBottom() - 7.0f);
    }
}

void ArrangementView::resized()
{
    auto area = getLocalBounds();
    auto bar = area.removeFromTop(toolbarHeight).reduced(10, 0);
    auto row = bar.removeFromTop(48).withSizeKeepingCentre(bar.getWidth(), 36);
    const auto place = [&row](juce::Component& component, int width, int gap = 0)
    {
        component.setBounds(row.removeFromLeft(width));
        row.removeFromLeft(gap);
    };

    // Transport row: project | transport | display | loop, click, count-in ... master | shortcuts
    const auto compact = getWidth() < 1180;
    place(projectButton, compact ? 128 : 180, 14);
    place(toStart, 40);
    place(play, 46);
    place(stopButton, 40);
    place(record, 46, 14);

    displayArea = row.removeFromLeft(compact ? 338 : 378);
    row.removeFromLeft(14);
    {
        auto display = displayArea.reduced(10, 3);
        position.setBounds(display.removeFromLeft(compact ? 70 : 84));
        clock.setBounds(display.removeFromLeft(compact ? 78 : 90).translated(0, 1));
        display.removeFromLeft(14);
        auto tempo = display.removeFromLeft(compact ? 70 : 84);
        bpmLabel.setBounds(tempo.removeFromLeft(36));
        bpm.setBounds(tempo);
        display.removeFromLeft(14);
        signature.setBounds(display.withSizeKeepingCentre(display.getWidth(), 26));
    }
    place(loop, 40);
    place(metronome, 40);
    place(countIn, 40, 14);

    master.setBounds(row.removeFromRight(juce::jlimit(60, 160, row.getWidth() - 52)));
    masterLabel.setBounds(row.removeFromRight(52));

    // Edit row: tools | snap | zoom | undo, redo ... import, export
    row = bar.withSizeKeepingCentre(bar.getWidth(), 30);
    place(pointerTool, 40);
    place(splitTool, 40);
    place(stretchTool, 40, 14);
    place(snap, 116, 14);
    place(zoomOut, 36);
    place(zoomIn, 36);
    place(zoomFit, 36, 14);
    place(undo, 38);
    place(redo, 38, 14);
    exportButton.setBounds(row.removeFromRight(96));
    row.removeFromRight(6);
    importButton.setBounds(row.removeFromRight(96));
    // The key and its pentatonic fill the room between; while an export runs, its progress bar reaches into it.
    const auto exporting = exportBar.isVisible();
    keyTip.setBounds(row.withTrimmedRight(exporting ? 132 : 12).withWidth(juce::jmin(row.getWidth() - (exporting ? 132 : 12), 520)));
    keyTip.setVisible(keyTip.getWidth() >= 180);
    cancelExportButton.setBounds(exportButton.getBounds());
    exportBar.setBounds(importButton.getBounds().withLeft(importButton.getX() - 120).reduced(0, 3));

    horizontal.setBounds(area.removeFromBottom(12).withTrimmedLeft(headerWidth).withTrimmedRight(12));
    exportRange.setVisible(exportScope == ExportScope::custom);
    if (exportRange.isVisible())
        exportRange.setBounds(area.removeFromBottom(24).withTrimmedRight(12));
    loopBar.setVisible(loopBarHeight > 0);
    loopBar.setBounds(area.removeFromTop(loopBarHeight));
    chordBar.setBounds(area.removeFromTop(ChordTrackBar::preferredHeight).withTrimmedRight(12));
    vertical.setBounds(area.removeFromRight(12).withTrimmedTop(TimelineComponent::rulerHeight));
    headerColumn->setBounds(area.removeFromLeft(headerWidth));
    timeline.setBounds(area);
    layoutHeaders();
    updateScrollBars();
}

void ArrangementView::previewLoop(bool shown)
{
    const auto& state = controller.state();
    if (shown)
    {
        loopBeforePreview = std::make_tuple(state.loopEnabled, state.loopStart, state.loopEnd);
        const auto bar = controller.grid().samplesPerBar();
        controller.setLoop(true, static_cast<juce::int64>(std::llround(bar * 2.0)), static_cast<juce::int64>(std::llround(bar * 6.0)));
        loopBar.cue(TimelineComponent::LoopCue::ranged, 0);
    }
    else
        controller.setLoop(std::get<0>(loopBeforePreview), std::get<1>(loopBeforePreview), std::get<2>(loopBeforePreview));
    loopBar.openNow();
    loopBarHeight = loopBar.update();
    resized();
}

void ArrangementView::visibilityChanged()
{
    if (isShowing())
        timeline.grabKeyboardFocus();
}

bool ArrangementView::performCommand(juce::CommandID id)
{
    namespace cmd = commands;
    const auto selected = timeline.selectedTrack();
    const auto* track = selected >= 0 && selected < static_cast<int>(controller.state().tracks.size())
                      ? &controller.state().tracks[static_cast<size_t>(selected)] : nullptr;
    const auto needTrack = [this, track]
    {
        if (track == nullptr)
            status(text("Erst eine Spur auswählen (Klick auf den Spurkopf)."));
        return track != nullptr;
    };
    switch (id)
    {
        case cmd::playStop: controller.togglePlay(); return true;
        case cmd::record: controller.toggleRecord(selected); return true;
        case cmd::toStart: controller.locate(0); return true;
        case cmd::loop: loop.triggerClick(); return true;
        case cmd::loopSelection: timeline.loopSelection(); return true;
        case cmd::loopNext: controller.shiftLoop(1); return true;
        case cmd::loopPrevious: controller.shiftLoop(-1); return true;
        case cmd::loopDouble: controller.scaleLoop(2.0); return true;
        case cmd::loopHalve: controller.scaleLoop(0.5); return true;
        case cmd::metronome: metronome.triggerClick(); return true;
        case cmd::countIn: countIn.triggerClick(); return true;
        case cmd::undo: controller.undo(); return true;
        case cmd::redo: controller.redo(); return true;
        case cmd::split: timeline.splitAtPlayhead(); return true;
        case cmd::duplicate: timeline.duplicateSelection(); return true;
        case cmd::nextTake: timeline.stepTakes(1); return true;
        case cmd::previousTake: timeline.stepTakes(-1); return true;
        case cmd::copy: timeline.copySelection(); return true;
        case cmd::cut: timeline.cutSelection(); return true;
        case cmd::paste: timeline.paste(); return true;
        case cmd::selectAll: timeline.selectAll(); return true;
        case cmd::deleteSelection: timeline.deleteSelection(); return true;
        case cmd::cancel: controller.cancelGesture(); return true;
        case cmd::pointerTool: pointerTool.setToggleState(true, juce::sendNotificationSync); return true;
        case cmd::splitTool: splitTool.setToggleState(true, juce::sendNotificationSync); return true;
        case cmd::stretchTool: stretchTool.setToggleState(true, juce::sendNotificationSync); return true;
        case cmd::zoomIn: timeline.zoomBy(0.5, static_cast<float>(timeline.getWidth()) * 0.5f); return true;
        case cmd::zoomOut: timeline.zoomBy(2.0, static_cast<float>(timeline.getWidth()) * 0.5f); return true;
        case cmd::zoomFit: timeline.zoomToFit(); return true;
        case cmd::follow: followEnabled = ! followEnabled; status(followEnabled ? "Mitlaufen an" : "Mitlaufen aus"); return true;
        case cmd::newTrack: controller.addTrack({}, -1); return true;
        case cmd::newDrumTrack: openDrumMachine(controller.addDrumTrack(), 0); return true;
        case cmd::newReturnTrack: controller.addReturnTrack(); return true;
        case cmd::freezeTrack: if (needTrack()) controller.freezeTrack(track->id); return true;
        case cmd::unfreezeTrack: if (needTrack()) controller.unfreezeTrack(track->id); return true;
        case cmd::flattenTrack: if (needTrack()) controller.flattenTrack(track->id); return true;
        case cmd::trackFx: if (needTrack()) openTrackFx(track->id); return true;
        case cmd::trackSends:
            if (needTrack())
                for (auto& header : headers)
                    if (header->trackId() == track->id)
                        header->showSends();
            return true;
        case cmd::save: saveProject(false); return true;
        case cmd::saveAs: saveProject(true); return true;
        case cmd::open: openProject(); return true;
        case cmd::import: chooseImport(); return true;
        case cmd::exportAudio: showExportMenu(); return true;
        default: return false;
    }
}

//==============================================================================
void ArrangementView::chooseImport()
{
    chooser = std::make_shared<juce::FileChooser>("Audio oder Video importieren", lastExportDirectory, daw::codecs::importWildcard());
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
        [safe = juce::Component::SafePointer<ArrangementView>(this)](const juce::FileChooser& fileChooser)
        {
            if (safe == nullptr)
                return;
            juce::Array<juce::File> files;
            for (const auto& file : fileChooser.getResults())
                if (file.existsAsFile())
                    files.add(file);
            if (! files.isEmpty())
                safe->controller.importFiles(files, files.size() == 1 ? safe->timeline.selectedTrack() : -1, safe->controller.engine().position());
            safe->chooser.reset();
        });
}

void ArrangementView::showExportMenu()
{
    juce::PopupMenu formats;
    for (const auto& info : daw::codecs::exportFormats())
        formats.addItem(info.name, true, info.format == exportFormat, [this, format = info.format] { exportFormat = format; status(text("Exportformat: ") + daw::codecs::infoFor(format).name); });

    juce::PopupMenu menu;
    const auto& state = controller.state();
    const auto hasLoop = state.loopEnd > state.loopStart;
    menu.addSectionHeader(text("Format: ") + daw::codecs::infoFor(exportFormat).name);
    menu.addSectionHeader(text("Bereich"));
    menu.addItem(text("Ganzer Song"), true, exportScope == ExportScope::song, [this]
    {
        exportScope = ExportScope::song;
        controller.setExportRange(0, 0);
        resized();
    });
    menu.addItem(hasLoop ? text("Loop-Bereich  ") + controller.grid().formatPosition(state.loopStart) + text(" – ") + controller.grid().formatPosition(state.loopEnd)
                         : text("Loop-Bereich (kein Loop gesetzt)"),
                 hasLoop, exportScope == ExportScope::loop, [this]
    {
        exportScope = ExportScope::loop;
        controller.setExportRange(controller.state().loopStart, controller.state().loopEnd);
        resized();
    });
    menu.addItem(text("Eigener Bereich – Balken unter den Spuren"), true, exportScope == ExportScope::custom, [this]
    {
        exportScope = ExportScope::custom;
        if (! controller.state().hasExportRange()) // starts as the whole song, then the ends are dragged
            controller.setExportRange(0, std::max<juce::int64>(1, controller.state().endSample()));
        resized();
    });
    menu.addSeparator();
    addExplainedItem(menu, text("Mix exportieren …"),
                     text("Alle Spuren zusammen in einer Datei, so wie du sie hörst: mit Effekten, Returns, Mute/Solo und Master-Lautstärke. "
                          "Zum Anhören und Teilen, zum Hochladen oder als Vorlage fürs Mastering."),
                     [this] { exportTo(false); });
    addExplainedItem(menu, text("Alle Spuren einzeln (Stems) …"),
                     text("Jede Spur als eigene Datei, mit Effekten, Lautstärke und Pan (ohne Mute/Solo), Returns einzeln. "
                          "Alle gleich lang ab demselben Start: in einer anderen DAW an Takt 1 legen und weitermischen, abmischen lassen oder remixen."),
                     [this] { exportTo(true); });
    addExplainedItem(menu, text("MIDI-Datei (MIDI- und Drum-Spuren) …"),
                     text("Die Noten der MIDI- und Drum-Spuren mit Tempo und Taktart, aber ohne Klang – den macht das Instrument am Ziel (Drums auf Kanal 10, General MIDI). "
                          "Für andere DAWs, eigene Synths und Drum-Plugins oder Notenprogramme."),
                     [this] { exportMidi(); });
    if (const auto track = timeline.selectedTrack(); track >= 0 && track < static_cast<int>(controller.state().tracks.size()))
        addExplainedItem(menu, text("Ausgewählte Spur \"") + controller.state().tracks[static_cast<size_t>(track)].name + text("\" …"),
                         text("Nur diese Spur als Datei, mit Effekten, Lautstärke und Pan; Mute/Solo zählen nicht. "
                              "Um sie in ein anderes Projekt zu übernehmen oder als Sample oder Backing-Track zu nutzen."),
                         [this, id = controller.state().tracks[static_cast<size_t>(track)].id] { exportTo(false, id); });
    menu.addSeparator();
    menu.addSubMenu("Format", formats);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&exportButton));
}

void ArrangementView::exportTo(bool stems, const juce::Uuid& singleTrack)
{
    // "Loop-Bereich" means the loop as it is now.
    if (exportScope == ExportScope::loop && controller.state().loopEnd > controller.state().loopStart)
        controller.setExportRange(controller.state().loopStart, controller.state().loopEnd);
    const auto& info = daw::codecs::infoFor(exportFormat);
    const auto directory = lastExportDirectory.isDirectory() ? lastExportDirectory : controller.projectFile().getParentDirectory();
    auto suggestion = controller.projectFile().getFileNameWithoutExtension();
    if (const auto index = controller.state().trackIndex(singleTrack); index >= 0)
        suggestion = controller.state().tracks[static_cast<size_t>(index)].name;
    const auto title = stems ? text("Ordner für die Stems wählen") : text("Export speichern als");
    chooser = std::make_shared<juce::FileChooser>(title, stems ? directory : directory.getChildFile(suggestion + "." + info.extension),
                                                  stems ? "*" : juce::String("*.") + info.extension);
    const auto browserFlags = stems ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories
                             : juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting;
    chooser->launchAsync(browserFlags, [safe = juce::Component::SafePointer<ArrangementView>(this), stems, singleTrack](const juce::FileChooser& fileChooser)
    {
        if (safe == nullptr)
            return;
        const auto target = fileChooser.getResult();
        safe->chooser.reset();
        if (target == juce::File())
            return;
        safe->lastExportDirectory = stems ? target : target.getParentDirectory();
        safe->status(text("Exportiere … ") + target.getFileName());
        safe->controller.exportAudio(target, safe->exportFormat, stems, [safe, target, stems, singleTrack](juce::Result result)
        {
            if (safe != nullptr)
            {
                safe->status(result.wasOk() ? text("Export fertig: ") + target.getFullPathName() : result.getErrorMessage());
                if (result.wasOk())
                    tutorial::post(singleTrack.isNull() ? (stems ? "export.done:stems" : "export.done:mix") : "export.done:track");
            }
        }, singleTrack);
    });
}

void ArrangementView::exportMidi()
{
    // "Loop-Bereich" means the loop as it is now.
    if (exportScope == ExportScope::loop && controller.state().loopEnd > controller.state().loopStart)
        controller.setExportRange(controller.state().loopStart, controller.state().loopEnd);
    const auto& state = controller.state();
    const auto found = daw::midiexport::candidates(state);
    juce::String warning;
    if (! found.notExportable.empty())
    {
        juce::StringArray names;
        for (const auto index : found.notExportable)
            names.add(text("„") + state.tracks[static_cast<size_t>(index)].name + text("“"));
        warning = (found.notExportable.size() == 1 ? text("Diese Spur enthält Audio und kann nicht als MIDI exportiert werden: ")
                                                   : text("Diese Spuren enthalten Audio und können nicht als MIDI exportiert werden: "))
                + names.joinIntoString(", ") + ".";
    }
    if (found.exportable.empty())
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, text("MIDI exportieren"),
                                               text("Keine Spur enthält MIDI- oder Drum-Clips.") + (warning.isEmpty() ? juce::String() : "\n\n" + warning));
        return;
    }

    auto picker = std::make_shared<MidiTrackPicker>(state, found.exportable);
    auto* window = new juce::AlertWindow(text("MIDI exportieren"),
                                         (warning.isEmpty() ? juce::String() : warning + "\n\n") + text("Welche Spuren sollen in die MIDI-Datei?"),
                                         warning.isEmpty() ? juce::MessageBoxIconType::NoIcon : juce::MessageBoxIconType::WarningIcon, this);
    window->addCustomComponent(picker.get());
    window->addButton(text("Exportieren …"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Abbrechen", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    window->enterModalState(true, juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer<ArrangementView>(this), window, picker](int result)
    {
        auto chosen = picker->chosen();
        window->removeCustomComponent(0);
        if (safe == nullptr || result != 1)
            return;
        if (chosen.empty())
            safe->status(text("MIDI-Export: keine Spur angehakt."));
        else
            safe->chooseMidiFile(std::move(chosen));
    }), true);
}

void ArrangementView::chooseMidiFile(std::vector<juce::Uuid> trackIds)
{
    const auto directory = lastExportDirectory.isDirectory() ? lastExportDirectory : controller.projectFile().getParentDirectory();
    chooser = std::make_shared<juce::FileChooser>(text("MIDI-Datei speichern als"),
                                                  directory.getChildFile(controller.projectFile().getFileNameWithoutExtension() + ".mid"), "*.mid");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<ArrangementView>(this), trackIds = std::move(trackIds)](const juce::FileChooser& fileChooser)
        {
            if (safe == nullptr)
                return;
            auto target = fileChooser.getResult();
            safe->chooser.reset();
            if (target == juce::File())
                return;
            if (! target.hasFileExtension(".mid;.midi"))
                target = target.withFileExtension(".mid");
            safe->lastExportDirectory = target.getParentDirectory();
            const auto result = daw::midiexport::write(safe->controller.state(), trackIds, target);
            safe->status(result.wasOk() ? text("MIDI-Export fertig: ") + target.getFullPathName() : result.getErrorMessage());
            if (result.wasOk())
                tutorial::post("export.done:midi");
        });
}

void ArrangementView::showProjectMenu()
{
    juce::PopupMenu menu;
    menu.addItem("Neues Projekt", [this]
    {
        autosave();
        controller.newProject();
        status(text("Neues Projekt – wird beim ersten Speichern bzw. bei der ersten Aufnahme angelegt."));
    });
    menu.addItem(keys::localise(text("Projekt öffnen …\tStrg+O")), [this] { openProject(); });
    menu.addItem(keys::localise("Speichern\tStrg+S"), [this] { saveProject(false); });
    menu.addItem(keys::localise(text("Speichern unter …\tStrg+Umschalt+S")), [this] { saveProject(true); });
    menu.addItem(text("Projekt mit allen Dateien speichern unter …"), [this] { saveProject(true, true); });
    menu.addSeparator();
    menu.addItem(text("Projektordner öffnen"), [this] { controller.projectFile().getParentDirectory().startAsProcess(); });
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&projectButton));
}

void ArrangementView::showAddTrackMenu(juce::Component& target)
{
    juce::PopupMenu menu;
    menu.addItem(text("Jam-Track erstellen … (Akkorde, Schlagzeug, Band)"), [this] { openJamTrack(); });
    menu.addSeparator();
    menu.addSectionHeader(text("Neue Spur"));
    addNewTrackItems(menu);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&target));
}

void ArrangementView::addNewTrackItems(juce::PopupMenu& menu)
{
    menu.addItem(keys::localise(text("Audiospur mit Live-Rig (bearbeitet)\tStrg+T")), [this] { controller.addTrack({}, -1); });
    for (const auto& input : controller.availableInputs())
        if (input.channel >= 0)
            menu.addItem(text("Audiospur mit ") + input.name + text(" (trocken)"), [this, channel = input.channel] { controller.addTrack({}, channel); });
    menu.addItem(text("Drum-Spur (Drumcomputer)"), [this] { openDrumMachine(controller.addDrumTrack(), 0); });
    menu.addItem(text("MIDI-Spur (Synth, Vital …)"), [this] { controller.addMidiTrack(); });
    menu.addSeparator();
    menu.addItem(text("Return-Spur (Send-Effekt: Hall, Delay …)"), daw::edit::makeReturnTrack(controller.state()).has_value(), false,
                 [this] { controller.addReturnTrack(); });
}

void ArrangementView::openProject()
{
    chooser = std::make_shared<juce::FileChooser>(text("Projekt öffnen"), controller.projectFile().getParentDirectory().getParentDirectory(), "*.tonproj");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<ArrangementView>(this)](const juce::FileChooser& fileChooser)
        {
            if (safe == nullptr)
                return;
            const auto file = fileChooser.getResult();
            safe->chooser.reset();
            if (! file.existsAsFile())
                return;
            safe->autosave();
            safe->projectViewRestored = false;
            const auto result = safe->controller.openProject(file);
            safe->status(result.wasOk() ? text("Projekt geöffnet: ") + file.getFileNameWithoutExtension() : result.getErrorMessage());
            if (result.wasOk())
                tutorial::post("project.opened");
            if (! safe->projectViewRestored)
                safe->timeline.zoomToFit(); // saved by an older version: the whole song
        });
}

void ArrangementView::saveProject(bool forceChooser, bool collectAll)
{
    if (! forceChooser)
    {
        const auto result = controller.save();
        status(result.wasOk() ? "Gespeichert: " + controller.projectFile().getFullPathName() : result.getErrorMessage());
        if (result.wasOk())
            tutorial::post("project.saved");
        stateChanged();
        return;
    }
    chooser = std::make_shared<juce::FileChooser>(collectAll ? text("Projekt mit allen Dateien speichern unter") : text("Projekt speichern unter"),
                                                  controller.projectFile(), "*.tonproj");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<ArrangementView>(this), collectAll](const juce::FileChooser& fileChooser)
        {
            if (safe == nullptr)
                return;
            auto file = fileChooser.getResult();
            safe->chooser.reset();
            if (file == juce::File())
                return;
            // Each project gets its own folder with an Audio subfolder.
            if (file.getParentDirectory().getFileName() != file.getFileNameWithoutExtension())
                file = file.getParentDirectory().getChildFile(file.getFileNameWithoutExtension()).getChildFile(file.getFileName());
            const auto outside = safe->controller.filesOutsideProject().size();
            const auto result = safe->controller.saveAs(file, collectAll);
            if (result.wasOk())
            {
                tutorial::post("project.saved");
                tutorial::post("project.savedAs");
            }
            auto message = result.wasOk() ? "Gespeichert: " + safe->controller.projectFile().getFullPathName() : result.getErrorMessage();
            if (result.wasOk() && collectAll && outside > 0)
                message << text(" – ") << outside << text(" importierte Datei(en) ins Projekt kopiert.");
            else if (result.wasOk() && ! safe->controller.filesOutsideProject().isEmpty())
                message << text(" – Hinweis: importierte Dateien liegen außerhalb des Projektordners („Projekt mit allen Dateien speichern unter …“ kopiert sie hinein).");
            safe->status(message);
            safe->stateChanged();
        });
}

} // namespace nam::ui
