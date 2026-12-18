#include "Catalog.h"

#include <algorithm>
#include <cmath>
#include <set>

#include <juce_audio_processors/juce_audio_processors.h>

#include "daw/Harmony.h"
#include "presets/ChainLayout.h"

namespace tutorial
{
namespace
{
const juce::StringArray views { "rig", "arrangement", "library" };
const juce::StringArray returnSlots { "A", "B", "C", "D" };
// Blocks with an on/off switch (the amp EQ has none).
const juce::StringArray libraryLists { "models", "irs" };
// Built-in blocks with controls of their own (rig.block.settings).
const juce::StringArray withSettings { "pitch", "compressor", "wah", "drive", "pedal", "amp", "ampEq", "ir", "geq", "autoWah", "chorus", "delay", "reverb" };
const juce::StringArray switchable { "pitch", "compressor", "wah", "drive", "pedal", "amp", "ir", "geq", "autoWah", "chorus", "delay", "reverb" };

/** The controls of the effect cards tutorials can point at ("rig.drive" …); EffectParameterPanel::control knows them. */
const std::vector<std::pair<juce::String, juce::StringArray>>& effectControls()
{
    static const std::vector<std::pair<juce::String, juce::StringArray>> controls {
        // "preset" (the card's list of presets) since revision 6.
        { "drive", { "type", "drive", "tone", "level", "mix", "preset" } },
        { "compressor", { "threshold", "ratio", "attack", "release", "knee", "makeup", "mix", "beforeAmp", "preset" } },
        { "wah", { "position", "heel", "toe", "q", "mix", "mouse", "preset" } },
        { "autoWah", { "sens", "attack", "release", "min", "max", "q", "mix", "preset" } },
        { "chorus", { "rate", "depth", "delay", "feedback", "mix", "preset" } },
        { "delay", { "time", "feedback", "mix", "lowCut", "highCut", "preset" } },
        { "reverb", { "size", "decay", "damping", "preDelay", "mix", "lowCut", "highCut", "preset" } } };
    return controls;
}

KeySpec trackKey() { return { "track", KeySpec::Kind::track, {}, text("Welche Spur (Objekt mit \"by\", siehe Spurauswahl).") }; }
KeySpec choiceKey(const juce::String& name, const juce::StringArray& choices, const juce::String& description)
{
    return { name, KeySpec::Kind::choice, choices, description };
}
KeySpec textKey(const juce::String& name, const juce::String& description) { return { name, KeySpec::Kind::text, {}, description }; }

std::optional<bool> blockOn(const SoundState& sound, const juce::String& block)
{
    if (block == "pitch") return ! sound.pitchBypassed;
    if (block == "compressor") return ! sound.compressorBypassed;
    if (block == "wah") return ! sound.pedalWahBypassed;
    if (block == "drive") return ! sound.driveBypassed;
    if (block == "pedal") return ! sound.namPedalBypassed;
    if (block == "amp") return ! sound.namBypassed;
    if (block == "ir") return ! sound.irBypassed;
    if (block == "geq") return ! sound.graphicEqBypassed;
    if (block == "autoWah") return ! sound.autoWahBypassed;
    if (block == "chorus") return ! sound.chorusBypassed;
    if (block == "delay") return ! sound.delayBypassed;
    if (block == "reverb") return ! sound.reverbBypassed;
    return std::nullopt;
}

/** Plugin blocks in the chain and beside it. */
template <typename Visit>
void forEachPlugin(const chain::Layout& layout, Visit visit)
{
    for (const auto* list : { &layout.serial, &layout.side })
        for (const auto& node : *list)
            if (node.kind == "vst3")
                visit(node);
}

bool isInstrument(const chain::Node& node)
{
    if (const auto xml = juce::parseXML(node.plugin.getProperty("descriptionXml").toString()))
    {
        juce::PluginDescription description;
        if (description.loadFromXml(*xml))
            return description.isInstrument;
    }
    return false;
}

juce::String values(std::initializer_list<double> numbers)
{
    juce::StringArray parts;
    for (const auto number : numbers)
        parts.add(juce::String(number, 3));
    return parts.joinIntoString(";");
}

juce::String trackKind(const daw::Track& track)
{
    return track.isReturn() ? "return" : track.drums ? "drum" : track.midi ? "midi" : "audio";
}

/** A query about one track: void when the track does not exist. */
QuerySpec trackQuery(const juce::String& id, ValueType type, const juce::String& description,
                     std::function<juce::var(const Context&, const daw::Track&, const Selection&)> read,
                     std::vector<KeySpec> extraKeys = {})
{
    QuerySpec spec { id, description, type, {}, { trackKey() }, {} };
    for (auto& key : extraKeys)
        spec.keys.push_back(std::move(key));
    spec.read = [read](const Context& context, const Selection& selection) -> juce::var
    {
        if (! selection.track.has_value())
            return {};
        const auto* track = context.track(*selection.track);
        return track != nullptr ? read(context, *track, selection) : juce::var();
    };
    return spec;
}
} // namespace

const juce::StringArray& Catalog::blocks()
{
    return chain::builtinKinds();
}

const Catalog& Catalog::instance()
{
    static const Catalog catalog;
    return catalog;
}

Catalog::Catalog()
{
    // Anchors ------------------------------------------------------------------
    const std::vector<juce::String> toRig { "view:rig" }, toArrangement { "view:arrangement" };
    const auto add = [this](juce::String id, juce::String place, juce::String description, std::vector<juce::String> route, std::vector<KeySpec> keys = {})
    {
        anchorSpecs.push_back({ std::move(id), std::move(description), std::move(place), std::move(keys), std::move(route) });
    };
    add("tabs.tab", "Kopfzeile", text("Ein Reiter der Ansichten."), {}, { choiceKey("tab", views, text("Welcher Reiter.")) });
    add("app.settings", "Kopfzeile", text("Knopf Einstellungen."), {});
    add("app.tutorial", "Kopfzeile", text("Knopf Tutorial."), {});
    add("app.tutorialSidebar", "Rechts", text("Die Tutorial-Sidebar."), {});

    add("chain.strip", "RIG", text("Die ganze Signalkette (sichtbarer Teil)."), toRig);
    add("chain.block", "RIG", text("Ein Block der Signalkette (Klick öffnet die Regler, die Leuchte schaltet)."), toRig,
        { choiceKey("block", blocks(), text("Welcher eingebaute Block.")) });
    add("chain.blockSwitch", "RIG", text("Die Leuchte eines Blocks: schaltet ihn ein und aus."), toRig,
        { choiceKey("block", switchable, text("Welcher Block mit Leuchte.")) });
    add("rig.amp", "RIG", text("Auswahl des Amps."), toRig);
    add("rig.configuration", "RIG", text("Auswahl der Amp-Konfiguration."), toRig);
    add("rig.ir", "RIG", text("Auswahl der Box/IR."), toRig);
    add("rig.sound", "RIG", text("Sound-Leiste (Sounds laden, speichern, A/B)."), toRig);
    add("rig.blockEditor", "RIG", text("Regler des angeklickten Blocks."), toRig);

    const std::pair<const char*, const char*> arrangementControls[] {
        { "arrangement.addTrack", "Knopf „+ Spur“." }, { "arrangement.play", "Play." }, { "arrangement.stop", "Stop." },
        { "arrangement.record", "REC." }, { "arrangement.loop", "Loop an/aus." }, { "arrangement.metronome", "Metronom." },
        { "arrangement.countIn", "Vorzähler." }, { "arrangement.tempo", "Tempo (BPM)." }, { "arrangement.signature", "Taktart." },
        { "arrangement.split", "Werkzeug Schere." }, { "arrangement.stretch", "Werkzeug Stretch." }, { "arrangement.undo", "Rückgängig." },
        { "arrangement.import", "Import." }, { "arrangement.export", "Export." }, { "arrangement.project", "Projekt-Knopf." },
        { "arrangement.timeline", "Spurfläche mit den Clips." }, { "arrangement.chords", "AKKORDE-Zeile." },
        { "arrangement.loopBar", "Loop-Leiste über den Spuren." }, { "arrangement.exportRange", "Export-Bereich unter den Spuren." } };
    for (const auto& [id, description] : arrangementControls)
        add(id, "ARRANGEMENT", text(description), toArrangement);
    for (auto& spec : anchorSpecs)
    {
        if (spec.id == "arrangement.loopBar")
            spec.shownWhen = text("der Loop eingeschaltet ist");
        else if (spec.id == "arrangement.exportRange")
            spec.shownWhen = text("im Export-Menü „Eigener Bereich“ gewählt ist");
    }

    const std::pair<const char*, const char*> trackControls[] {
        { "track.header", "Der ganze Spurkopf." }, { "track.arm", "Aufnahme scharf schalten." }, { "track.mute", "M (stumm)." },
        { "track.solo", "S (solo)." }, { "track.fx", "FX: Effekte der Spur." }, { "track.send", "SEND: Anteile zu den Return-Spuren." },
        { "track.input", "Quelle der Spur." }, { "track.volume", "Lautstärke." } };
    for (const auto& [id, description] : trackControls)
        add(id, "ARRANGEMENT, Spurkopf", text(description), toArrangement, { trackKey() });

    const std::vector<juce::String> toJamTrack { "view:arrangement", "open:jamTrack" };
    add("jamtrack.style", "Fenster Jam-Track", text("Auswahl des Stils."), toJamTrack);
    add("jamtrack.scope", "Fenster Jam-Track", text("Umfang: Nur Akkorde, Akkorde + Schlagzeug, Ganze Band."), toJamTrack);
    add("jamtrack.generate", "Fenster Jam-Track", text("Knopf „Erzeugen“."), toJamTrack);
    add("jamtrack.cancel", "Fenster Jam-Track", text("Knopf „Abbrechen“."), toJamTrack);
    add("jamtrack.option", "Fenster Jam-Track", text("Eine Einstellung eines Blocks (sichtbar, wenn seine Optionen offen sind, auch in „Stil ändern“ einer erzeugten Spur). "
                                                      "Einträge einer Auswahl: menu.entry."), toJamTrack,
        // "poly", "idea" and "rollIdea" (the composed riff: its polyrhythm, what it grows from, another one) since revision 8;
        // "solo" and "clean" (room for the player, the clean guitar of the quiet parts) since revision 9.
        { choiceKey("option", { "tonic", "scale", "length", "dynamics", "rollChords", "groove", "rollDrums", "playing", "riff",
                                "registration", "range", "colours", "swell", "rhythm", "poly", "idea", "rollIdea", "solo", "clean" }, text("Welche Einstellung.")) });
    anchorSpecs.back().shownWhen = text("die Optionen des Blocks offen sind (Klick auf die Plakette AKKORDE/SONGTEILE einer erzeugten Spur, oder „…“ eines Blocks)");

    const std::vector<juce::String> toAddTrackMenu { "view:arrangement", "menu:addTrack" },
                                    toExportMenu { "view:arrangement", "menu:export" },
                                    toProjectMenu { "view:arrangement", "menu:project" };
    const std::pair<const char*, const char*> addTrackItems[] {
        { "menu.addTrack.jamTrack", "Jam-Track erstellen …" }, { "menu.addTrack.audio", "Audiospur mit Live-Rig" },
        { "menu.addTrack.drum", "Drum-Spur" }, { "menu.addTrack.midi", "MIDI-Spur" }, { "menu.addTrack.return", "Return-Spur" } };
    for (const auto& [id, description] : addTrackItems)
        add(id, text("Menü „+ Spur“"), text("Eintrag „") + text(description) + text("“."), toAddTrackMenu);
    const std::pair<const char*, const char*> exportItems[] {
        { "menu.export.wholeSong", "Ganzer Song" }, { "menu.export.loopRange", "Loop-Bereich" },
        { "menu.export.customRange", "Eigener Bereich" }, { "menu.export.mix", "Mix exportieren …" },
        { "menu.export.stems", "Alle Spuren einzeln (Stems) …" }, { "menu.export.midi", "MIDI-Datei …" } };
    for (const auto& [id, description] : exportItems)
        add(id, text("Menü Export"), text("Eintrag „") + text(description) + text("“."), toExportMenu);
    const std::pair<const char*, const char*> projectItems[] {
        { "menu.project.new", "Neues Projekt" }, { "menu.project.open", "Projekt öffnen …" },
        { "menu.project.save", "Speichern" }, { "menu.project.saveAs", "Speichern unter …" } };
    for (const auto& [id, description] : projectItems)
        add(id, text("Menü Projekt"), text("Eintrag „") + text(description) + text("“."), toProjectMenu);

    // Revision 3: the rest of the rig, the plugin manager and the library -----------
    add("chain.add", "RIG", text("„+“ am Ende der Kette: Plugin oder MIDI-Werkzeug einfügen (auch neben die Kette)."), toRig);
    add("chain.addSide", "RIG", text("„+“ der unteren Reihe neben der Kette."), toRig);
    anchorSpecs.back().shownWhen = text("neben der Kette schon ein Block steht");
    add("chain.plugin", "RIG", text("Ein VST3-Block in der Kette oder daneben (Klick öffnet sein Fenster)."), toRig,
        { textKey("name", text("Name des Plugins, genau wie im Block.")) });
    anchorSpecs.back().shownWhen = text("ein Plugin dieses Namens in der Kette oder daneben steht");
    add("rig.ampKnob", "RIG, Amp-Karte", text("Ein Regler der Amp-Karte: INPUT, BASS, MID, TREBLE, OUTPUT."), toRig,
        { choiceKey("knob", { "input", "bass", "mid", "treble", "output" }, text("Welcher Regler.")) });
    for (const auto& [block, controls] : effectControls())
        add("rig." + block, "RIG, Block-Editor", text("Ein Regler oder Schalter im Editor des Blocks „") + block + text("“."),
            { "view:rig", "open:block:" + block }, { choiceKey("control", controls, text("Welcher Regler.")) });
    add("rig.pitch", "RIG, Block-Editor", text("Ein Schieberegler im Editor des PITCH-Blocks: Halbtöne oder Mix."), { "view:rig", "open:block:pitch" },
        { choiceKey("control", { "semitones", "mix" }, text("Welcher Regler.")) });
    add("rig.pitchQuick", "RIG, Block-Editor", text("Ein Schnellwahl-Knopf im Editor des PITCH-Blocks (stellt die Halbtöne ein, schaltet nicht ein)."),
        { "view:rig", "open:block:pitch" }, { choiceKey("interval", { "-24", "-12", "-7", "-5", "+5", "+7", "+12" }, text("Welches Intervall.")) });
    add("rig.soundSelector", "RIG, Sound-Leiste", text("Auswahl der Sounds: eigene Sounds und Werks-Sounds (komplette Rigs). Wählen lädt."), toRig);
    add("rig.soundSave", "RIG, Sound-Leiste", text("Knopf „Speichern“."), toRig);
    add("rig.soundMenu", "RIG, Sound-Leiste", text("Knopf „…“: Speichern unter, Umbenennen, Löschen."), toRig);
    add("rig.soundAB", "RIG, Sound-Leiste", text("Knopf A oder B (zwei Sounds im schnellen Vergleich)."), toRig,
        { choiceKey("side", { "A", "B" }, text("Welcher Knopf.")) });

    const std::vector<juce::String> toChainMenu { "view:rig", "menu:chainAdd" };
    add("menu.chainAdd.effect", text("Menü „+“ der Kette"), text("Untermenü „Effekt / Audio → MIDI“: in die Kette einfügen."), toChainMenu);
    add("menu.chainAdd.beside", text("Menü „+“ der Kette"), text("Untermenü „Neben die Kette“: Effekt in die untere Reihe (hört die Gitarre, nicht im Ausgang)."), toChainMenu);
    add("menu.chainAdd.instrument", text("Menü „+“ der Kette"), text("Untermenü „Instrument“ (kommt neben die Kette)."), toChainMenu);
    add("menu.chainAdd.rescan", text("Menü „+“ der Kette"), text("Eintrag „VST3-Plugins neu suchen“."), toChainMenu);
    add("menu.chainAdd.manage", text("Menü „+“ der Kette"), text("Eintrag „Plugins verwalten / importieren …“."), toChainMenu);
    add("menu.chainAdd.plugin", text("Menü „+“ der Kette, Untermenü"), text("Ein Plugin im offenen Untermenü, nach Namen."), {},
        { textKey("name", text("Name des Plugins (Anfang des Eintrags).")) });
    anchorSpecs.back().shownWhen = text("ein Untermenü des „+“ offen ist");
    add("menu.block.toSide", text("Kontextmenü eines Blocks"), text("Eintrag „Neben die Kette stellen“."), {});
    anchorSpecs.back().shownWhen = text("das Kontextmenü (Rechtsklick) eines Plugin-Blocks in der Kette offen ist");
    add("menu.block.toChain", text("Kontextmenü eines Blocks"), text("Eintrag „In die Kette (ans Ende) stellen“."), {});
    anchorSpecs.back().shownWhen = text("das Kontextmenü (Rechtsklick) eines Plugin-Blocks neben der Kette offen ist");
    add("menu.sound.saveAs", text("Menü „…“ der Sound-Leiste"), text("Eintrag „Speichern unter …“."), { "view:rig", "menu:sound" });

    const std::vector<juce::String> toPluginManager { "open:pluginManager" };
    add("plugins.manager", text("Fenster Einstellungen, Plugins"), text("Die Plugin-Verwaltung."), toPluginManager);
    add("plugins.import", text("Fenster Einstellungen, Plugins"), text("Knopf „Plugin-Datei importieren …“ (Plugins lassen sich auch hierher ziehen)."), toPluginManager);
    add("plugins.addFolder", text("Fenster Einstellungen, Plugins"), text("Knopf „Ordner hinzufügen …“."), toPluginManager);
    add("plugins.rescan", text("Fenster Einstellungen, Plugins"), text("Knopf „Alle neu suchen“."), toPluginManager);
    add("plugins.list", text("Fenster Einstellungen, Plugins"), text("Liste der gefundenen Plugins (Fehlerhafte rot oben)."), toPluginManager);

    const std::vector<juce::String> toLibrary { "view:library" };
    add("library.list", "BIBLIOTHEK", text("Eine Liste der Bibliothek: NAM-Modelle oder Boxen (IRs). Dateien hierher ziehen importiert sie."), toLibrary,
        { choiceKey("list", libraryLists, text("Welche Liste.")) });
    add("library.search", "BIBLIOTHEK", text("Suchfeld einer Liste (Name, Tag oder Datei)."), toLibrary,
        { choiceKey("list", libraryLists, text("Welche Liste.")) });
    add("library.import", "BIBLIOTHEK", text("Knopf „Importieren“ (wirkt auf die zuletzt angeklickte Liste)."), toLibrary);
    add("library.rename", "BIBLIOTHEK", text("Knopf „Umbenennen“ (markierter Eintrag)."), toLibrary);
    add("library.tags", "BIBLIOTHEK", text("Knopf „Tags“ (markierter Eintrag)."), toLibrary);
    const std::vector<juce::String> toImportMenu { "view:library", "menu:libraryImport" };
    add("menu.libraryImport.files", text("Menü „Importieren“"), text("Eintrag „Dateien importieren …“."), toImportMenu);
    add("menu.libraryImport.folder", text("Menü „Importieren“"), text("Eintrag „Ordner importieren …“."), toImportMenu);
    add("dialog.text", text("Namensdialog"), text("Textfeld des offenen Namensdialogs (Sound speichern unter, Umbenennen, Tags)."), {});
    anchorSpecs.back().shownWhen = text("ein Namensdialog offen ist");
    add("dialog.ok", text("Namensdialog"), text("Knopf „OK“ des offenen Namensdialogs (auch der Clip-Eigenschaften)."), {});
    anchorSpecs.back().shownWhen = text("ein Namensdialog offen ist");

    // Queries ------------------------------------------------------------------
    const auto query = [this](juce::String id, ValueType type, juce::String description,
                              std::function<juce::var(const Context&, const Selection&)> read, std::vector<KeySpec> keys = {}, juce::StringArray choices = {})
    {
        querySpecs.push_back({ std::move(id), std::move(description), type, std::move(choices), std::move(keys), std::move(read) });
    };
    query("view", ValueType::choice, text("Die Ansicht."), [](const Context& c, const Selection&) { return juce::var(c.view()); }, {}, views);
    query("rig.amp", ValueType::text, text("Id des gewählten Amps."), [](const Context& c, const Selection&) { return juce::var(c.sound().ampId); });
    query("rig.configuration", ValueType::text, text("Id der Amp-Konfiguration."), [](const Context& c, const Selection&) { return juce::var(c.sound().configurationId); });
    query("rig.model", ValueType::text, text("Id des NAM-Modells."), [](const Context& c, const Selection&) { return juce::var(c.sound().namId); });
    query("rig.ir", ValueType::text, text("Id der Box/IR."), [](const Context& c, const Selection&) { return juce::var(c.sound().irId); });
    query("rig.block.on", ValueType::boolean, text("Der Block ist eingeschaltet."),
          [](const Context& c, const Selection& s) -> juce::var
          {
              const auto on = blockOn(c.sound(), s.value("block"));
              return on.has_value() ? juce::var(*on) : juce::var();
          },
          { choiceKey("block", switchable, text("Welcher Block.")) });
    query("rig.chain.order", ValueType::text, text("Die Blöcke der Kette in Reihenfolge, mit Komma getrennt (Ids)."),
          [](const Context& c, const Selection&)
          {
              juce::StringArray ids;
              for (const auto& node : c.sound().layout.serial)
                  ids.add(node.id);
              return juce::var(ids.joinIntoString(","));
          });
    query("rig.chain.plugin", ValueType::boolean, text("Ein VST3-Block dieses Namens steht in der Kette."),
          [](const Context& c, const Selection& s)
          {
              const auto name = s.value("name");
              for (const auto* list : { &c.sound().layout.serial, &c.sound().layout.side })
                  for (const auto& node : *list)
                      if (node.kind == "vst3" && node.name == name)
                          return juce::var(true);
              return juce::var(false);
          },
          { textKey("name", text("Name des Plugins, genau wie angezeigt.")) });

    query("transport.playing", ValueType::boolean, text("Wiedergabe oder Aufnahme läuft."), [](const Context& c, const Selection&) { return juce::var(c.transport().playing); });
    query("transport.recording", ValueType::boolean, text("Aufnahme läuft."), [](const Context& c, const Selection&) { return juce::var(c.transport().recording); });
    query("transport.freeRecording", ValueType::boolean, text("Freie Aufnahme (erster Loop im leeren Projekt) läuft."),
          [](const Context& c, const Selection&) { return juce::var(c.transport().freeRecording); });
    query("transport.bar", ValueType::number, text("Takt der Abspielposition (1 = erster Takt, mit Bruchteil)."),
          [](const Context& c, const Selection&)
          {
              const auto& state = c.arrangement();
              const auto samplesPerBar = state.sampleRate * 60.0 / juce::jmax(1.0, state.bpm) * state.beatsPerBar * 4.0 / juce::jmax(1, state.beatUnit);
              return juce::var(1.0 + static_cast<double>(c.transport().position) / juce::jmax(1.0, samplesPerBar));
          });
    query("transport.tempo", ValueType::number, text("Tempo in BPM."), [](const Context& c, const Selection&) { return juce::var(c.arrangement().bpm); });
    query("transport.loop", ValueType::boolean, text("Loop ist an und gesetzt."),
          [](const Context& c, const Selection&) { return juce::var(c.arrangement().loopEnabled && c.arrangement().hasLoop()); });
    query("project.hasFile", ValueType::boolean, text("Das Projekt ist als Datei gespeichert."), [](const Context& c, const Selection&) { return juce::var(c.transport().hasProjectFile); });
    query("project.unsaved", ValueType::boolean, text("Es gibt ungesicherte Änderungen."), [](const Context& c, const Selection&) { return juce::var(c.transport().unsaved); });
    query("project.blank", ValueType::boolean, text("Nichts aufgenommen, importiert oder geschrieben (keine Clips, keine Akkorde)."),
          [](const Context& c, const Selection&) { return juce::var(c.arrangement().isBlank()); });
    query("tracks.count", ValueType::number, text("Anzahl der Spuren dieser Art."),
          [](const Context& c, const Selection& s)
          {
              const auto kind = s.value("kind");
              int count = 0;
              for (const auto& track : c.arrangement().tracks)
                  if (kind == "all" || trackKind(track) == kind)
                      ++count;
              return juce::var(count);
          },
          { choiceKey("kind", { "all", "audio", "drum", "midi", "return" }, text("Welche Spuren.")) });
    querySpecs.push_back([]
    {
        QuerySpec spec { "track.exists", text("Die Spur gibt es."), ValueType::boolean, {}, { trackKey() }, {} };
        spec.read = [](const Context& c, const Selection& s) { return juce::var(s.track.has_value() && c.track(*s.track) != nullptr); };
        return spec;
    }());
    querySpecs.push_back(trackQuery("track.armed", ValueType::boolean, text("Die Spur ist scharf geschaltet."),
                                    [](const Context&, const daw::Track& t, const Selection&) { return juce::var(t.armed); }));
    querySpecs.push_back(trackQuery("track.muted", ValueType::boolean, text("Die Spur ist stumm."),
                                    [](const Context&, const daw::Track& t, const Selection&) { return juce::var(t.mixer->muted.load()); }));
    querySpecs.push_back(trackQuery("track.clips", ValueType::number, text("Anzahl der Clips der Spur."),
                                    [](const Context&, const daw::Track& t, const Selection&) { return juce::var(static_cast<int>(t.clips.size())); }));
    querySpecs.push_back(trackQuery("track.maxTakes", ValueType::number, text("Die meisten Takes eines Clips der Spur (0 ohne Clips, 1 ohne Takes)."),
                                    [](const Context&, const daw::Track& t, const Selection&)
                                    {
                                        int most = 0;
                                        for (const auto& clip : t.clips)
                                            most = juce::jmax(most, juce::jmax(1, static_cast<int>(clip.takes.size())));
                                        return juce::var(most);
                                    }));
    querySpecs.push_back(trackQuery("track.send", ValueType::number, text("SEND-Anteil der Spur zur Return-Spur (0 = aus, 1 = voll)."),
                                    [](const Context&, const daw::Track& t, const Selection& s)
                                    {
                                        const auto slot = returnSlots.indexOf(s.value("return"));
                                        return slot >= 0 ? juce::var(static_cast<double>(t.mixer->sendGain[static_cast<size_t>(slot)].load())) : juce::var();
                                    },
                                    { choiceKey("return", returnSlots, text("Welche Return-Spur.")) }));
    querySpecs.push_back(trackQuery("track.frozen", ValueType::boolean, text("Die Spur ist eingefroren."),
                                    [](const Context& c, const daw::Track& t, const Selection&) { return juce::var(t.isFrozen(c.arrangement())); }));
    querySpecs.push_back(trackQuery("track.thawed", ValueType::boolean, text("Die Spur ist aufgetaut (spielt ihre trockenen Originale durch die Kette)."),
                                    [](const Context&, const daw::Track& t, const Selection&) { return juce::var(t.originals); }));
    query("chords.count", ValueType::number, text("Anzahl der Akkorde in der AKKORDE-Zeile."),
          [](const Context& c, const Selection&) { return juce::var(static_cast<int>(c.arrangement().chords.size())); });
    query("sections.count", ValueType::number, text("Anzahl der Songteile."),
          [](const Context& c, const Selection&) { return juce::var(static_cast<int>(c.arrangement().chordSections.size())); });
    query("export.rangeSet", ValueType::boolean, text("Ein eigener Export-Bereich ist gesetzt."),
          [](const Context& c, const Selection&) { return juce::var(c.arrangement().hasExportRange()); });
    query("reamp.active", ValueType::boolean, text("Re-Amping läuft (eine Spur speist das Live-Rig)."),
          [](const Context& c, const Selection&) { return juce::var(c.arrangement().reampTrack() != nullptr); });
    query("system.audioInput", ValueType::boolean, text("Ein Audiogerät ist offen und liefert Eingang."),
          [](const Context& c, const Selection&) { return juce::var(c.app.audioInput()); });
    query("plugins.available", ValueType::boolean, text("Die Plugin-Suche kennt ein VST3-Plugin dieses Namens."),
          [](const Context& c, const Selection& s) { return juce::var(c.app.hasPlugin(s.value("name"))); },
          { textKey("name", text("Name des Plugins.")) });

    // Revision 3 ------------------------------------------------------------------
    query("rig.block.settings", ValueType::text,
          text("Die Einstellungen eines eingebauten Blocks als Text (nicht sein Schalter). Mit changed: ein Regler des Blocks wurde verändert, auf jedem Weg. ampEq = BASS, MID, TREBLE; amp = INPUT, OUTPUT, AMP PUSH."),
          [](const Context& c, const Selection& s) -> juce::var
          {
              const auto settings = blockSettings(c.sound(), s.value("block"));
              return settings.isNotEmpty() ? juce::var(settings) : juce::var();
          },
          { choiceKey("block", withSettings, text("Welcher Block.")) });
    query("rig.wah.mouse", ValueType::boolean, text("Das Wah-Pedal folgt der Maus (Taste W oder Schalter im Wah-Editor)."),
          [](const Context& c, const Selection&) { return juce::var(c.sound().pedalWahMouse); });
    query("rig.pitch.semitones", ValueType::number, text("Halbtöne des PITCH-Blocks (z. B. -1 = einen Halbton tiefer)."),
          [](const Context& c, const Selection&) { return juce::var(static_cast<double>(c.sound().pitchSemitones)); });
    query("rig.rig", ValueType::text, text("Id des geladenen kompletten Rigs (Werks-Sound); leer, wenn keins."),
          [](const Context& c, const Selection&) { return juce::var(c.sound().rigId); });
    query("rig.plugin.position", ValueType::choice, text("Wo ein VST3-Block dieses Namens steht: vor dem Amp, hinter dem Amp, neben der Kette oder nirgends."),
          [](const Context& c, const Selection& s) { return juce::var(pluginPosition(c.sound().layout, s.value("name"))); },
          { textKey("name", text("Name des Plugins, genau wie angezeigt.")) }, { "none", "beforeAmp", "afterAmp", "beside" });
    query("rig.plugin.open", ValueType::boolean, text("Das Fenster eines VST3-Blocks dieses Namens ist offen."),
          [](const Context& c, const Selection& s) { return juce::var(c.app.rigExtras().openPluginWindows.contains(s.value("name"))); },
          { textKey("name", text("Name des Plugins, genau wie angezeigt.")) });
    query("rig.plugins", ValueType::number, text("Anzahl der VST3-Blöcke in der Kette und daneben."),
          [](const Context& c, const Selection& s)
          {
              const auto kind = s.value("kind");
              int count = 0;
              forEachPlugin(c.sound().layout, [&](const chain::Node& node)
              {
                  if (kind == "all" || (kind == "instrument") == isInstrument(node))
                      ++count;
              });
              return juce::var(count);
          },
          { choiceKey("kind", { "all", "effect", "instrument" }, text("Welche Plugins.")) });
    query("plugins.count", ValueType::number, text("Anzahl der VST3-Plugins, die die Plugin-Suche kennt (mit increased: ein neues ist dazugekommen)."),
          [](const Context& c, const Selection&) { return juce::var(c.app.rigExtras().knownPlugins); });
    query("sounds.count", ValueType::number, text("Anzahl der eigenen Sounds."),
          [](const Context& c, const Selection&) { return juce::var(c.app.rigExtras().ownSounds); });
    const auto libraryList = [](const LibraryState& library, const juce::String& list) { return list == "irs" ? library.irs : library.models; };
    query("library.count", ValueType::number, text("Anzahl der Einträge einer Liste der Bibliothek."),
          [libraryList](const Context& c, const Selection& s) { return juce::var(libraryList(c.app.library(), s.value("list")).count); },
          { choiceKey("list", libraryLists, text("Welche Liste.")) });
    query("library.shown", ValueType::number, text("Anzahl der Einträge, die die Suche einer Liste durchlässt."),
          [libraryList](const Context& c, const Selection& s) { return juce::var(libraryList(c.app.library(), s.value("list")).shown); },
          { choiceKey("list", libraryLists, text("Welche Liste.")) });
    query("library.search", ValueType::text, text("Suchtext einer Liste (leer: keine Suche)."),
          [libraryList](const Context& c, const Selection& s) { return juce::var(libraryList(c.app.library(), s.value("list")).search); },
          { choiceKey("list", libraryLists, text("Welche Liste.")) });
    query("library.active", ValueType::choice, text("Die Liste, auf die die Knöpfe unter der Bibliothek wirken (zuletzt angeklickt)."),
          [](const Context& c, const Selection&) { return juce::var(c.app.library().active); }, {}, libraryLists);

    // Actions -------------------------------------------------------------------
    actionSpecs.push_back({ "view", text("Ansicht wechseln."), { choiceKey("view", views, text("Welche Ansicht.")) }, "view", {} });
    actionSpecs.push_back({ "openWindow", text("Fenster im Arrangement öffnen (Spur-FX: ausgewählte Audiospur, sonst erste Audiospur, sonst ausgewählte Spur – für eine bestimmte Spur besser auf ihr FX klicken; Piano-Roll: erster MIDI-Clip der ausgewählten bzw. ersten MIDI-Spur; Orgel: ausgewählte bzw. erste MIDI-Spur mit Orgel)."),
                            { choiceKey("window", { "jamTrack", "progressionEditor", "drumArrangement", "drumMachine", "trackFx", "pianoRoll", "organ" }, text("Welches Fenster.")) }, "open", {} });
    actionSpecs.push_back({ "closeWindow", text("Fenster schließen (settings: die Einstellungen mit der Plugin-Verwaltung)."),
                            { choiceKey("window", { "jamTrack", "progressionEditor", "drumArrangement", "drumMachine", "trackFx", "pianoRoll", "organ", "settings" }, text("Welches Fenster.")) }, "close", {} });
    actionSpecs.push_back({ "openBlock", text("Regler eines Kettenblocks öffnen (wechselt ins RIG)."),
                            { choiceKey("block", blocks(), text("Welcher Block.")) }, "open", "block:" });
    actionSpecs.push_back({ "openMenu", text("Menü öffnen, wenn noch keines offen ist (trackHeader: Kontextmenü der ausgewählten Spur, sonst der ersten; "
                                             "eine Spur wählt man mit einem Klick auf ihren Spurkopf)."),
                            { choiceKey("menu", { "addTrack", "export", "project", "trackHeader", "clip" }, text("Welches Menü (clip: Kontextmenü des ausgewählten Clips, seit Revision 6).")) }, "menu", {} });
    actionSpecs.push_back({ "openPluginManager", text("Plugin-Verwaltung öffnen (Einstellungen, Seite Plugins)."), {}, "open", "pluginManager" });
    actionSpecs.push_back({ "showExtras", text("Den Ordner mit den Beigaben des Tutorials (Feld „extras“) im Dateimanager zeigen; nur in einer Datei mit Beigaben. "
                                               "Bei --tutorial-verify und --tutorial-preview werden sie nur bereitgestellt."), {}, "show", "extras" });

    // Events --------------------------------------------------------------------
    eventSpecs.push_back({ "sound.savedAs", text("Sound unter neuem Namen gespeichert."), {} });
    eventSpecs.push_back({ "sound.ab", text("A/B gewechselt."), {} });
    eventSpecs.push_back({ "rig.parameter", text("Ein Regler im Block-Editor wurde geändert."), {} });
    eventSpecs.push_back({ "freeLoop", text("Die freie Aufnahme hat ihren Loop geschlossen."), {} });
    eventSpecs.push_back({ "window.opened", text("Ein Fenster wurde geöffnet."),
                           { choiceKey("window", { "trackFx", "pianoRoll", "jamTrack", "progressionEditor", "drumArrangement", "drumMachine", "organ", "shortcuts" },
                                       text("Welches Fenster (shortcuts: die Übersicht der Tastenkürzel, seit Revision 6).")) } });
    eventSpecs.push_back({ "export.done", text("Ein Export ist fertig geschrieben."),
                           { choiceKey("export", { "mix", "stems", "track", "midi" }, text("Was exportiert wurde.")) } });
    eventSpecs.push_back({ "rig.blockParameter", text("Ein Regler eines eingebauten Blocks wurde mit der Maus verändert (Block-Editor oder Amp-Karte)."),
                           { choiceKey("block", withSettings, text("Welcher Block.")) } });
    eventSpecs.push_back({ "rig.blockMoved", text("Ein Block wurde an eine andere Stelle der Kette gezogen."), {} });
    eventSpecs.push_back({ "sound.loaded", text("Ein Sound wurde aus der Auswahl geladen: ein eigener oder ein Werks-Sound (komplettes Rig)."),
                           { choiceKey("kind", { "own", "rig" }, text("Welche Art Sound.")) } });
    eventSpecs.push_back({ "plugins.added", text("Die Plugin-Suche hat ein neues VST3-Plugin gefunden (Import, Ordner oder Alle neu suchen)."), {} });
    eventSpecs.push_back({ "library.imported", text("Dateien wurden in eine Liste der Bibliothek importiert (Dialog, Ordner oder Ablegen)."),
                           { choiceKey("list", libraryLists, text("Welche Liste.")) } });
    eventSpecs.push_back({ "library.importedFolder", text("Ein ganzer Ordner wurde in die Bibliothek importiert."), {} });
    eventSpecs.push_back({ "library.renamed", text("Ein Eintrag der Bibliothek wurde umbenannt."),
                           { choiceKey("list", libraryLists, text("Welche Liste.")) } });
    eventSpecs.push_back({ "library.tagged", text("Die Tags eines Eintrags der Bibliothek wurden geändert."),
                           { choiceKey("list", libraryLists, text("Welche Liste.")) } });

    addArrangementRevision3();
    addRevision4();
    addRevision5();
    addRevision6();
    addRevision7();
}

// Revision 4: view filters (they change what a list offers, never project or sound) --
void Catalog::addRevision4()
{
    actionSpecs.push_back({ "showOnlyAmpsWithConfigurations",
                            text("Die Amp-Auswahl im RIG bietet nur Amps mit mehreren Konfigurationen an (und den gewählten), "
                                 "damit ein Ziel „andere Konfiguration“ mit jedem Amp lösbar ist. Gilt bis zum Ende des Tutorials."),
                            {}, "filter", "ampsWithConfigurations" });
    actionSpecs.push_back({ "hideLibraryLikeExtras",
                            text("Blendet Einträge der Bibliothek (Listen und Auswahlfelder im RIG) aus, deren Datei einer Beigabe des Tutorials "
                                 "gleicht, bis der Nutzer diese Datei importiert: Dann kommt der Eintrag wieder, statt dass ein zweiter entsteht. "
                                 "Gilt bis zum Ende des Tutorials; nur in einer Datei mit Beigaben."),
                            {}, "hide", "libraryLikeExtras" });
}

// Revision 5: edits in the window of a VST3 block ----------------------------------
void Catalog::addRevision5()
{
    eventSpecs.push_back({ "rig.pluginParameter", text("Im Fenster eines VST3-Blocks der Kette wurde etwas verstellt: ein Regler, ein Preset oder der eigene Aufbau des Plugins."),
                           { textKey("name", text("Name des Plugins, genau wie angezeigt.")) } });
}

namespace
{
template <typename Spec>
const Spec* findIn(const std::vector<Spec>& specs, const juce::String& id)
{
    for (const auto& spec : specs)
        if (spec.id == id)
            return &spec;
    return nullptr;
}
} // namespace

const AnchorSpec* Catalog::anchor(const juce::String& id) const { return findIn(anchorSpecs, id); }
const QuerySpec* Catalog::query(const juce::String& id) const { return findIn(querySpecs, id); }
const ActionSpec* Catalog::action(const juce::String& id) const { return findIn(actionSpecs, id); }
const EventSpec* Catalog::event(const juce::String& id) const { return findIn(eventSpecs, id); }

juce::String blockSettings(const SoundState& s, const juce::String& block)
{
    if (block == "pitch") return values({ s.pitchSemitones, s.pitchMix, s.pitchFormantPreserved ? 1.0 : 0.0, s.pitchHighQuality ? 1.0 : 0.0, s.pitchAnalogOctave ? 1.0 : 0.0 });
    if (block == "compressor") return values({ s.compressorThresholdDb, s.compressorRatio, s.compressorAttackMs, s.compressorReleaseMs, s.compressorKneeDb, s.compressorMakeupDb, s.compressorMix });
    if (block == "wah") return values({ s.pedalWahPosition, s.pedalWahHeelHz, s.pedalWahToeHz, s.pedalWahQ, s.pedalWahMix });
    if (block == "drive") return values({ static_cast<double>(s.driveType), s.driveAmount, s.driveTone, s.driveWarmth, s.drivePresence, s.driveSustain, s.driveBias, s.driveLevel, s.driveMix });
    if (block == "pedal") return s.namPedalPath + ";" + values({ s.namPedalInputDb, s.namPedalOutputDb });
    if (block == "amp") return values({ s.inputGainDb, s.outputGainDb, s.namInputTrimDb });
    if (block == "ampEq") return values({ s.bassDb, s.midDb, s.trebleDb });
    if (block == "ir") return s.irId.isNotEmpty() ? s.irId : juce::String("-");
    if (block == "geq")
    {
        juce::StringArray bands;
        for (const auto band : s.graphicEqDb)
            bands.add(juce::String(band, 3));
        return bands.joinIntoString(";");
    }
    if (block == "autoWah") return values({ s.autoWahSensitivity, s.autoWahAttackMs, s.autoWahReleaseMs, s.autoWahMinimumHz, s.autoWahMaximumHz, s.autoWahQ, s.autoWahMix, s.autoWahUpward ? 1.0 : 0.0 });
    if (block == "chorus") return values({ s.chorusRateHz, s.chorusDepthMs, s.chorusDelayMs, s.chorusFeedback, s.chorusMix });
    if (block == "delay") return values({ s.delayTimeMs, s.delayFeedback, s.delayMix, s.delayLowCutHz, s.delayHighCutHz });
    if (block == "reverb") return values({ s.reverbSize, s.reverbDecay, s.reverbDamping, s.reverbPreDelayMs, s.reverbMix, s.reverbLowCutHz, s.reverbHighCutHz });
    return {};
}

juce::String pluginPosition(const chain::Layout& layout, const juce::String& name)
{
    for (const auto& node : layout.side)
        if (node.kind == "vst3" && node.name == name)
            return "beside";
    const auto amp = layout.serialIndex("amp");
    for (size_t index = 0; index < layout.serial.size(); ++index)
        if (const auto& node = layout.serial[index]; node.kind == "vst3" && node.name == name)
            return static_cast<int>(index) < amp ? "beforeAmp" : "afterAmp";
    return "none";
}

juce::String Catalog::runtimeAction(const ActionSpec& spec, const Selection& selection)
{
    const auto value = spec.keys.empty() ? juce::String() : selection.value(spec.keys.front().name);
    return spec.verb + ":" + spec.prefix + value;
}

juce::String Catalog::runtimeEvent(const EventSpec& spec, const Selection& selection)
{
    if (spec.keys.empty())
        return spec.id;
    return spec.id + ":" + selection.value(spec.keys.front().name);
}
// Revision 3: the arrangement tutorials (A1 ... A9) ------------------------------
// Kept as one block so that additions of other areas merge cleanly.
namespace
{
/** Samples per bar of the arrangement. */
double samplesPerBar(const daw::ArrangementState& state)
{
    return state.sampleRate * 60.0 / juce::jmax(1.0, state.bpm) * state.beatsPerBar * 4.0 / juce::jmax(1, state.beatUnit);
}

/** The song part of this name (case and surrounding spaces ignored), or null. */
const daw::ChordSection* sectionNamed(const daw::ArrangementState& state, const juce::String& name)
{
    for (const auto& section : state.chordSections)
        if (section.name.trim().equalsIgnoreCase(name.trim()))
            return &section;
    return nullptr;
}

const daw::DrumSection* drumSectionNamed(const daw::Track& track, const juce::String& name)
{
    for (const auto& section : track.drumSections)
        if (section.name.trim().equalsIgnoreCase(name.trim()))
            return &section;
    return nullptr;
}

/** A short text that changes whenever the input changes (for "changed"). */
juce::String fingerprint(const juce::String& content) { return juce::String::toHexString(content.hashCode64()); }

bool followsSong(const daw::Track& track)
{
    return (track.accompaniment.has_value() && track.accompaniment->linked) || (track.drumFollow.has_value() && track.drumFollow->linked);
}

SoundState trackSound(const daw::Track& track)
{
    if (track.fx->settings.isValid())
        if (auto sound = SoundState::fromValueTree(track.fx->settings))
            return *sound;
    return SoundState::defaults();
}

juce::String clipKind(const daw::Clip& clip) { return clip.isPattern() ? "drum" : clip.isMidi() ? "midi" : "audio"; }
} // namespace

void Catalog::addArrangementRevision3()
{
    // Anchors ------------------------------------------------------------------
    const auto add = [this](juce::String id, juce::String place, juce::String description, std::vector<juce::String> route,
                            std::vector<KeySpec> keys = {}, juce::String shownWhen = {}, juce::StringArray examples = {}, juce::StringArray trackKinds = {})
    {
        AnchorSpec spec { std::move(id), std::move(description), std::move(place), std::move(keys), std::move(route) };
        spec.shownWhen = std::move(shownWhen);
        spec.examples = std::move(examples);
        spec.trackKinds = std::move(trackKinds);
        anchorSpecs.push_back(std::move(spec));
    };
    const std::vector<juce::String> toArrangement { "view:arrangement" };
    // Song parts and clips may lie outside the visible part of the timeline: the route then shows the whole song.
    const std::vector<juce::String> toWholeSong { "view:arrangement", "zoom:fit" };
    actionSpecs.push_back({ "showWholeSong", text("Das ganze Projekt in die Spurfläche einpassen (wie die Lupe „Alles zeigen“; ändert nur die Ansicht)."),
                            {}, "zoom", "fit" });
    const juce::StringArray songParts { "Intro", "Strophe", "Refrain" };
    const auto partKey = [] { return textKey("name", text("Name des Songteils, z. B. „Refrain“ (Groß- und Kleinschreibung egal).")); };

    add("arrangement.zoomIn", "ARRANGEMENT", text("Hineinzoomen (Lupe +)."), toArrangement);
    add("arrangement.zoomOut", "ARRANGEMENT", text("Herauszoomen (Lupe −)."), toArrangement);
    add("arrangement.zoomFit", "ARRANGEMENT", text("Alles zeigen."), toArrangement);
    add("arrangement.loopLane", "ARRANGEMENT", text("Loop-Spur über den Spuren: ziehen setzt den Loop, Doppelklick legt ihn auf den Songteil darunter."), toArrangement);
    add("loopLane.section", "ARRANGEMENT", text("Die Loop-Spur über einem Songteil: Doppelklick legt den Loop genau auf diesen Teil."), toWholeSong,
        { partKey() }, {}, songParts);
    add("loopBar.count", "ARRANGEMENT, Loop-Leiste", text("Eine Taktzahl hinter „zählt als“: Der Loop zählt so viele Takte, das Tempo folgt."), toArrangement,
        { choiceKey("bars", { "1", "2", "3", "4", "6", "8", "12", "16", "24", "32" }, text("Wie viele Takte.")) },
        text("ein Loop gesetzt ist, dessen Tempo noch frei ist: nach einer freien Aufnahme, oder wenn das Projekt nur Audio enthält "
             "(dann auch bei einem gezogenen oder per Doppelklick gesetzten Loop; nur sinnvolle Taktzahlen stehen da)"));
    add("chords.bar", "ARRANGEMENT, AKKORDE-Zeile", text("Ein Takt der AKKORDE-Zeile: Klick, Akkord tippen, Enter (Tab: nächster Takt)."), toWholeSong,
        { choiceKey("bar", { "1", "2", "3", "4" }, text("Welcher Takt (vom Songanfang, wenn er zu sehen ist).")) });
    add("chords.section", "ARRANGEMENT, AKKORDE-Zeile", text("Ein Songteil im Streifen über den Akkorden: Klick öffnet sein Menü (Dynamik), ziehen verschiebt."), toWholeSong,
        { partKey() }, {}, songParts);
    const std::pair<const char*, const char*> dynamics[] {
        { "menu.section.verySoft", "Sehr leise" }, { "menu.section.soft", "Leise" }, { "menu.section.medium", "Mittel" },
        { "menu.section.loud", "Laut" }, { "menu.section.full", "Volle Kraft" } };
    for (const auto& [id, entry] : dynamics)
        add(id, text("Menü eines Songteils"), text("Eintrag „") + text(entry) + text("“ (Dynamik des Songteils)."), {}, {},
            text("das Menü eines Songteils offen ist (Klick auf den Songteil in der AKKORDE-Zeile)"));
    add("send.amount", text("SEND-Fenster einer Spur"), text("Regler des Anteils zu einer Return-Spur, in dB (−60 = aus; „set“ mit dB-Wert)."), {},
        { choiceKey("return", { "A", "B", "C", "D" }, text("Welche Return-Spur (Platz).")) },
        text("das SEND-Fenster einer Spur offen ist (Klick auf SEND im Spurkopf)"));
    add("menu.take.next", text("Take-Menü eines Clips"), text("Eintrag „Nächster Take“ (gilt für die ausgewählten Clips)."), {}, {},
        text("das Take-Menü offen ist (Klick auf das Feld TAKE eines Clips)"));
    add("menu.take.previous", text("Take-Menü eines Clips"), text("Eintrag „Vorheriger Take“ (gilt für die ausgewählten Clips)."), {}, {},
        text("das Take-Menü offen ist (Klick auf das Feld TAKE eines Clips)"));
    add("menu.entry", text("Offenes Menü oder offene Auswahlliste"),
        text("Ein Eintrag des offenen Menüs, nach seinem Text: der Eintrag mit genau diesem Text, sonst der erste, der so beginnt "
             "(z. B. „Take 2“, ein Riff, „Rock“)."), {},
        { textKey("text", text("Text des Eintrags (ohne Tastenkürzel).")) }, text("ein Menü oder eine Auswahlliste offen ist"));
    add("menu.trackHeader.drumArrangement", text("Kontextmenü einer Drum-Spur"), text("Eintrag „Drum-Arrangement: Editor & Groove-Bibliothek …“."), {}, {},
        text("das Kontextmenü (Rechtsklick) im Spurkopf einer Drum-Spur offen ist"));
    add("menu.trackHeader.reamp", text("Kontextmenü einer Spur"), text("Eintrag „Re-Amp: ins Live-Rig spielen“ (Audiospuren)."), {}, {},
        text("das Kontextmenü (Rechtsklick) im Spurkopf einer Audiospur offen ist"));
    add("menu.trackHeader.freeze", text("Kontextmenü einer Spur"), text("Eintrag „Spur eingefroren“ (Häkchen: einfrieren oder auftauen)."), {}, {},
        text("das Kontextmenü (Rechtsklick) im Spurkopf einer Spur mit Effekten oder Instrument offen ist"));
    add("menu.instrument.synth", text("Instrument-Menü einer MIDI-Spur"), text("Ein Klang des eingebauten Synths (Pad, Keys, Bass, Lead, Atmo, Swell, Sub, Glass)."), {},
        { choiceKey("preset", { "pad", "keys", "bass", "lead", "atmo", "swell", "sub", "glass" }, text("Welcher Klang.")) },
        text("das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll)"));
    add("menu.instrument.sampled", text("Instrument-Menü einer MIDI-Spur"), text("Ein gesampeltes Instrument: E-Gitarre (DI) oder E-Bass (Plektrum)."), {},
        { choiceKey("bank", { "guitar", "bass" }, text("Welches Instrument.")) },
        text("das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll)"));
    add("menu.instrument.organ", text("Instrument-Menü einer MIDI-Spur"), text("Eintrag „Zugriegel, Leslie und Zerre einstellen …“: Orgel wählen und ihren Editor öffnen."), {}, {},
        text("das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll)"));

    add("track.pan", "ARRANGEMENT, Spurkopf", text("Panorama."), toArrangement, { trackKey() });
    add("track.lane", "ARRANGEMENT, Spurfläche", text("Die Spur in der Spurfläche (Doppelklick in eine leere MIDI-Spur legt einen Clip an)."), toArrangement, { trackKey() });
    add("track.instrument", "ARRANGEMENT, Spurkopf", text("Instrument einer MIDI-Spur (öffnet das Instrument-Menü)."), toArrangement, { trackKey() }, {}, {}, { "midi" });
    add("track.drums", "ARRANGEMENT, Spurkopf", text("Drumcomputer einer Drum-Spur öffnen."), toArrangement, { trackKey() }, {}, {}, { "drum" });
    add("track.follow", "ARRANGEMENT, Spurkopf", text("Plakette AKKORDE/SONGTEILE einer erzeugten Spur: Klick ändert den Stil."), toArrangement, { trackKey() },
        text("die Spur den Akkorden oder Songteilen folgt (Jam-Track)"));
    add("track.thaw", "ARRANGEMENT, Spurkopf", text("Schneeflocke einer eingefrorenen Spur: Klick taut sie auf."), toArrangement, { trackKey() },
        text("die Spur eingefroren ist"));
    add("track.clip", "ARRANGEMENT, Spurfläche", text("Ein Clip der Spur: der ausgewählte, sonst der erste sichtbare. Ecken oben: Fades, Ränder: kürzen."), toWholeSong, { trackKey() },
        text("die Spur einen sichtbaren Clip hat"));
    add("track.fadeIn", "ARRANGEMENT, Spurfläche", text("Griff des Fade-In oben links am Clip der Spur (ausgewählter Clip, sonst der erste sichtbare): nach rechts ziehen."),
        toWholeSong, { trackKey() }, text("die Spur einen sichtbaren Clip hat"));
    add("track.fadeOut", "ARRANGEMENT, Spurfläche", text("Griff des Fade-Out oben rechts am Clip der Spur (ausgewählter Clip, sonst der erste sichtbare): nach links ziehen."),
        toWholeSong, { trackKey() }, text("die Spur einen sichtbaren Clip hat"));
    const auto clipPropsShown = text("die Clip-Eigenschaften offen sind (Doppelklick auf einen Audio-Clip oder Rechtsklick → Eigenschaften …)");
    add("clipProps.gain", text("Dialog Clip-Eigenschaften"), text("Feld „Gain (dB)“."), {}, {}, clipPropsShown);
    add("clipProps.stretch", text("Dialog Clip-Eigenschaften"), text("Feld „Time-Stretch (%)“ (100 = Originaltempo, 125 = länger und langsamer); „type“ ohne Enter, dann dialog.ok."), {}, {}, clipPropsShown);
    add("clipProps.pitch", text("Dialog Clip-Eigenschaften"), text("Feld „Transponieren (Halbtöne)“."), {}, {}, clipPropsShown);
    add("arrangement.pointer", "ARRANGEMENT", text("Werkzeug Zeiger (V): verschieben, kürzen, Fades."), toArrangement);
    add("track.take", "ARRANGEMENT, Spurfläche", text("Feld TAKE eines Clips der Spur (ausgewählter Clip, sonst der erste sichtbare mit Takes): Klick wählt einen Take."), toWholeSong, { trackKey() },
        text("ein Clip der Spur Takes hat (Loop-Aufnahme)"));

    const std::vector<juce::String> toProgression { "view:arrangement", "open:progressionEditor" };
    const std::pair<const char*, const char*> progression[] {
        { "progression.sections", "Liste der Songteile." }, { "progression.add", "Knopf „+ Songteil“." }, { "progression.name", "Name des Songteils." },
        { "progression.text", "Akkordfolge des Songteils (Takte mit | getrennt)." }, { "progression.bars", "Länge des Songteils in Takten." },
        { "progression.key", "Tonart (Grundton) der Bibliothek." }, { "progression.mode", "Tongeschlecht der Bibliothek." },
        { "progression.library", "Bibliothek der Akkordfolgen." }, { "progression.take", "Knopf „← In Songteil übernehmen“." },
        { "progression.close", "Knopf „Schließen“." } };
    for (const auto& [id, description] : progression)
        add(id, "Fenster Akkordfolgen", text(description), toProgression);
    add("progression.section", "Fenster Akkordfolgen", text("Ein Songteil in der Liste (Klick wählt ihn)."), toProgression, { partKey() }, {}, songParts);
    add("progression.from", "Fenster Akkordfolgen", text("Feld „Ab Takt“ des markierten Songteils (1 = Songanfang; „set“ mit der Taktnummer)."), toProgression);

    const std::vector<juce::String> toTrackFx { "view:arrangement", "open:trackFx" };
    const std::pair<const char*, const char*> trackFx[] {
        { "trackfx.chain", "Signalkette der Spur." }, { "trackfx.amp", "Auswahl des Amps." }, { "trackfx.configuration", "Auswahl der Amp-Konfiguration." },
        { "trackfx.ir", "Auswahl der Box/IR." }, { "trackfx.editor", "Regler des gewählten Blocks." }, { "trackfx.active", "Schalter „Effekte aktiv“." },
        { "trackfx.fromLiveRig", "Knopf „Live-Rig übernehmen“." } };
    for (const auto& [id, description] : trackFx)
        add(id, "Fenster Spur-Effekte", text(description), toTrackFx);
    add("trackfx.block", "Fenster Spur-Effekte", text("Ein Block der Kette der Spur (Klick zeigt seine Regler, die Leuchte schaltet)."), toTrackFx,
        { choiceKey("block", blocks(), text("Welcher eingebaute Block.")) });
    add("trackfx.blockSwitch", "Fenster Spur-Effekte", text("Die Leuchte eines Blocks der Kette der Spur: schaltet ihn ein und aus."), toTrackFx,
        { choiceKey("block", switchable, text("Welcher Block mit Leuchte.")) });

    const std::vector<juce::String> toDrumArrangement { "view:arrangement", "open:drumArrangement" };
    const std::pair<const char*, const char*> drumArrangement[] {
        { "drumarr.sections", "Liste der Abschnitte." }, { "drumarr.groove", "Groove des Abschnitts." }, { "drumarr.fill", "Fill des Abschnitts." },
        { "drumarr.fillEvery", "Wie oft der Fill kommt." }, { "drumarr.library", "Groove-Bibliothek." }, { "drumarr.style", "Stil-Filter der Bibliothek." },
        { "drumarr.asGroove", "Knopf: Muster der Bibliothek als Groove übernehmen." }, { "drumarr.asFill", "Knopf: Muster der Bibliothek als Fill übernehmen." },
        { "drumarr.close", "Knopf „Schließen“." } };
    for (const auto& [id, description] : drumArrangement)
        add(id, "Fenster Drum-Arrangement", text(description), toDrumArrangement);
    add("drumarr.section", "Fenster Drum-Arrangement", text("Ein Abschnitt in der Liste (Klick wählt ihn)."), toDrumArrangement,
        { textKey("name", text("Name des Abschnitts, z. B. „Refrain“ (Groß- und Kleinschreibung egal).")) }, {}, songParts);

    const std::vector<juce::String> toDrumMachine { "view:arrangement", "open:drumMachine" };
    const std::pair<const char*, const char*> drumMachine[] {
        { "drummachine.grid", "Raster der Schläge (Klick setzt oder löscht einen Schlag)." }, { "drummachine.patterns", "Auswahl der Pattern A–H." },
        { "drummachine.swing", "Swing." }, { "drummachine.humanise", "Knopf „Menschlich“." }, { "drummachine.source", "Klangquelle (Kit oder VST3-Instrument)." },
        { "drummachine.audition", "Pattern vorhören." }, { "drummachine.insert", "Pattern als Clip einfügen." } };
    for (const auto& [id, description] : drumMachine)
        add(id, "Fenster Drumcomputer", text(description), toDrumMachine);
    add("drummachine.arrangement", "Fenster Drumcomputer", text("Knopf „Drum-Arrangement …“: öffnet den Editor der Abschnitte mit der Groove-Bibliothek."), toDrumMachine);
    add("drummachine.more", "Fenster Drumcomputer", text("Auswahl „Weitere: …“: die Patterns nach H, etwa die Grooves des Songs aus dem Jam-Track."), toDrumMachine, {},
        text("die Spur mehr als acht Patterns hat (Schlagzeug aus dem Jam-Track)"));

    const std::vector<juce::String> toPianoRoll { "view:arrangement", "open:pianoRoll" };
    const std::pair<const char*, const char*> pianoRoll[] {
        { "pianoroll.grid", "Notenfläche (Klick setzt eine Note, ziehen verschiebt, rechter Rand ändert die Länge)." },
        { "pianoroll.velocity", "Anschlagstärken unter den Noten." }, { "pianoroll.snap", "Raster." },
        { "pianoroll.quantize", "Knopf „Quantisieren“." }, { "pianoroll.instrument", "Instrument der Spur (öffnet das Instrument-Menü)." } };
    for (const auto& [id, description] : pianoRoll)
        add(id, "Fenster Piano-Roll", text(description), toPianoRoll);

    const std::vector<juce::String> toOrgan { "view:arrangement", "open:organ" };
    const std::pair<const char*, const char*> organ[] {
        { "organ.preset", "Registrierung (fertige Einstellungen)." }, { "organ.drawbars", "Zugriegel der vollen Registrierung." },
        { "organ.softDrawbars", "Zugriegel der leisen Registrierung." }, { "organ.rotary", "Leslie (Rotor)." } };
    for (const auto& [id, description] : organ)
        add(id, "Fenster Orgel", text(description), toOrgan);

    // Queries ------------------------------------------------------------------
    const auto query = [this](juce::String id, ValueType type, juce::String description,
                              std::function<juce::var(const Context&, const Selection&)> read, std::vector<KeySpec> keys = {}, juce::StringArray choices = {})
    {
        querySpecs.push_back({ std::move(id), std::move(description), type, std::move(choices), std::move(keys), std::move(read) });
    };
    query("transport.metronome", ValueType::boolean, text("Das Metronom ist an."), [](const Context& c, const Selection&) { return juce::var(c.transport().metronome); });
    query("transport.countIn", ValueType::boolean, text("Der Vorzähler ist an."), [](const Context& c, const Selection&) { return juce::var(c.transport().countIn); });
    query("transport.loopRecording", ValueType::boolean, text("Aufnahme im Loop läuft (jede Runde wird ein Take)."),
          [](const Context& c, const Selection&) { return juce::var(c.transport().loopRecording); });
    query("transport.signature", ValueType::text, text("Taktart, z. B. „4/4“."),
          [](const Context& c, const Selection&) { return juce::var(juce::String(c.arrangement().beatsPerBar) + "/" + juce::String(c.arrangement().beatUnit)); });
    query("transport.loopStart", ValueType::number, text("Anfang des Loops als Takt (1 = erster Takt, mit Bruchteil); nichts ohne Loop."),
          [](const Context& c, const Selection&)
          {
              const auto& state = c.arrangement();
              return state.hasLoop() ? juce::var(1.0 + static_cast<double>(state.loopStart) / samplesPerBar(state)) : juce::var();
          });
    query("transport.loopBars", ValueType::number, text("Länge des Loops in Takten (mit Bruchteil); nichts ohne Loop."),
          [](const Context& c, const Selection&)
          {
              const auto& state = c.arrangement();
              return state.hasLoop() ? juce::var(static_cast<double>(state.loopEnd - state.loopStart) / samplesPerBar(state)) : juce::var();
          });
    query("transport.loopSection", ValueType::text, text("Name des Songteils, mit dem sich der eingeschaltete Loop genau deckt; leer, wenn keiner."),
          [](const Context& c, const Selection&)
          {
              const auto& state = c.arrangement();
              if (! state.loopEnabled || ! state.hasLoop())
                  return juce::var(juce::String());
              const auto bar = samplesPerBar(state);
              for (const auto& section : state.chordSections)
                  if (std::abs(static_cast<double>(state.loopStart) - section.firstBar * bar) < bar * 0.01
                      && std::abs(static_cast<double>(state.loopEnd) - (section.firstBar + section.bars) * bar) < bar * 0.01)
                      return juce::var(section.name);
              return juce::var(juce::String());
          });
    query("chords.text", ValueType::text, text("Die AKKORDE-Zeile als Text („1 G | 2 D | …“, Takt und Akkord): ändert sich mit jedem Akkord."),
          [](const Context& c, const Selection&)
          {
              juce::StringArray parts;
              for (const auto& chord : c.arrangement().chords)
                  parts.add(juce::String(chord.bar + 1.0, chord.bar == std::floor(chord.bar) ? 0 : 1) + " " + chord.name);
              return juce::var(parts.joinIntoString(" | "));
          });
    query("sections.names", ValueType::text, text("Die Namen der Songteile in ihrer Reihenfolge, mit Komma getrennt."),
          [](const Context& c, const Selection&)
          {
              juce::StringArray names;
              for (const auto& section : c.arrangement().chordSections)
                  names.add(section.name);
              return juce::var(names.joinIntoString(","));
          });
    query("sections.progressions", ValueType::number, text("Anzahl verschiedener Akkordfolgen unter den Songteilen (leere zählen nicht)."),
          [](const Context& c, const Selection&)
          {
              juce::StringArray distinct;
              for (const auto& section : c.arrangement().chordSections)
                  if (const auto compact = section.text.removeCharacters(" \t"); compact.isNotEmpty())
                      distinct.addIfNotAlreadyThere(compact);
              return juce::var(distinct.size());
          });
    const auto sectionQuery = [&query](juce::String id, ValueType type, juce::String description, std::function<juce::var(const daw::ChordSection*)> read)
    {
        query(std::move(id), type, std::move(description),
              [read](const Context& c, const Selection& s) { return read(sectionNamed(c.arrangement(), s.value("name"))); },
              { textKey("name", text("Name des Songteils (Groß- und Kleinschreibung egal).")) });
    };
    sectionQuery("section.exists", ValueType::boolean, text("Es gibt einen Songteil dieses Namens."),
                 [](const daw::ChordSection* section) { return juce::var(section != nullptr); });
    sectionQuery("section.filled", ValueType::boolean, text("Es gibt einen Songteil dieses Namens, und er hat eine Akkordfolge."),
                 [](const daw::ChordSection* section) { return juce::var(section != nullptr && section->text.trim().isNotEmpty()); });
    sectionQuery("section.chords", ValueType::text, text("Die Akkordfolge des Songteils („G | D | Em | C“); nichts, wenn es ihn nicht gibt."),
                 [](const daw::ChordSection* section) { return section != nullptr ? juce::var(section->text) : juce::var(); });
    sectionQuery("section.bars", ValueType::number, text("Länge des Songteils in Takten; nichts, wenn es ihn nicht gibt."),
                 [](const daw::ChordSection* section) { return section != nullptr ? juce::var(section->bars) : juce::var(); });
    sectionQuery("section.level", ValueType::number,
                 text("Dynamik des Songteils an seinem Anfang, 0 (kaum etwas) … 1 (volle Kraft); ohne Vorgabe 0,5. Menü: sehr leise 0,22, leise 0,42, mittel 0,6, laut 0,85, volle Kraft 1."),
                 [](const daw::ChordSection* section) { return section != nullptr ? juce::var(static_cast<double>(section->hasLevel() ? section->level : 0.5f)) : juce::var(); });

    const auto countTracks = [](const Context& c, const std::function<bool(const daw::Track&)>& wanted)
    {
        int count = 0;
        for (const auto& track : c.arrangement().tracks)
            count += wanted(track) ? 1 : 0;
        return juce::var(count);
    };
    query("tracks.linked", ValueType::number, text("Anzahl der Spuren, die den Akkorden oder Songteilen folgen (Jam-Track, nicht von Hand gelöst)."),
          [countTracks](const Context& c, const Selection&) { return countTracks(c, followsSong); });
    query("tracks.muted", ValueType::number, text("Anzahl der stummen Spuren."),
          [countTracks](const Context& c, const Selection&) { return countTracks(c, [](const daw::Track& t) { return t.mixer->muted.load(); }); });
    query("tracks.soloed", ValueType::number, text("Anzahl der Spuren auf Solo."),
          [countTracks](const Context& c, const Selection&) { return countTracks(c, [](const daw::Track& t) { return t.mixer->soloed.load(); }); });
    query("band.style", ValueType::text, text("Stil der Begleitung: „rock“ (Gitarren, Bass, Orgel), „atmosphere“ (Flächen, Synth-Bass) oder leer ohne Begleitspur."),
          [](const Context& c, const Selection&)
          {
              auto any = false;
              for (const auto& track : c.arrangement().tracks)
                  if (track.accompaniment.has_value())
                  {
                      if (track.accompaniment->style.isRock())
                          return juce::var("rock");
                      any = true;
                  }
              return juce::var(any ? "atmosphere" : "");
          });
    query("band.groove", ValueType::text, text("Stil der Grooves der ersten Drum-Spur aus dem Jam-Track (z. B. „Rock“); leer ohne."),
          [](const Context& c, const Selection&)
          {
              for (const auto& track : c.arrangement().tracks)
                  if (track.drumFollow.has_value())
                      return juce::var(track.drumFollow->genre);
              return juce::var(juce::String());
          });
    query("band.sound", ValueType::text,
          text("Kennzeichen aller Stil-Einstellungen der erzeugten Spuren (Stil, Lage, Färbung, Rhythmus, Grooves): ändert sich, wenn ein Stil geändert oder neu gewürfelt wird."),
          [](const Context& c, const Selection&)
          {
              juce::String all;
              for (const auto& track : c.arrangement().tracks)
              {
                  if (track.accompaniment.has_value())
                  {
                      const auto& style = track.accompaniment->style;
                      all << static_cast<int>(style.layer) << ',' << style.range << ',' << style.colour << ',' << style.rhythm << ',' << style.take << ',' << style.riff << ';';
                  }
                  if (track.drumFollow.has_value())
                      all << track.drumFollow->genre << ',' << track.drumFollow->variant << ';';
              }
              if (c.arrangement().idea != daw::JamIdea {})
                  all << c.arrangement().idea.seed << ',' << c.arrangement().idea.poly << ',' << c.arrangement().idea.solo << ';'; // the composed riff's idea
              return juce::var(fingerprint(all));
          });
    query("clips.count", ValueType::number, text("Anzahl der Clips im Projekt (audio: Aufnahmen und Importe, midi: MIDI-Clips, drum: Pattern-Clips)."),
          [](const Context& c, const Selection& s)
          {
              const auto kind = s.value("kind");
              int count = 0;
              for (const auto& track : c.arrangement().tracks)
                  for (const auto& clip : track.clips)
                      count += kind == "all" || clipKind(clip) == kind ? 1 : 0;
              return juce::var(count);
          },
          { choiceKey("kind", { "all", "audio", "midi", "drum" }, text("Welche Clips.")) });
    query("arrangement.zoom", ValueType::number, text("Zoom der Spurfläche in Punkten pro Sekunde (größer = näher heran)."),
          [](const Context& c, const Selection&)
          {
              const auto zoom = c.app.arrangementZoom();
              return zoom > 0.0 ? juce::var(zoom) : juce::var();
          });
    query("export.scope", ValueType::choice, text("Was exportiert wird: der ganze Song, der Loop-Bereich oder ein eigener Bereich."),
          [](const Context& c, const Selection&)
          {
              const auto& state = c.arrangement();
              if (! state.hasExportRange())
                  return juce::var("song");
              return juce::var(state.hasLoop() && state.exportStart == state.loopStart && state.exportEnd == state.loopEnd ? "loop" : "custom");
          },
          {}, { "song", "loop", "custom" });
    query("project.name", ValueType::text, text("Name der Projektdatei ohne Endung; leer, wenn das Projekt keine Datei hat."),
          [](const Context& c, const Selection&)
          {
              const auto path = c.app.projectPath();
              return juce::var(path.isEmpty() ? juce::String() : juce::File(path).getFileNameWithoutExtension());
          });
    query("system.midiInput", ValueType::boolean, text("Ein MIDI-Eingang (Keyboard) ist angeschlossen."),
          [](const Context& c, const Selection&) { return juce::var(c.app.midiInput()); });

    const auto trackRead = [this](juce::String id, ValueType type, juce::String description,
                                  std::function<juce::var(const Context&, const daw::Track&, const Selection&)> read, std::vector<KeySpec> extraKeys = {})
    {
        querySpecs.push_back(trackQuery(std::move(id), type, std::move(description), std::move(read), std::move(extraKeys)));
    };
    trackRead("track.volume", ValueType::number, text("Lautstärke der Spur in dB (0 = unverändert)."),
              [](const Context&, const daw::Track& t, const Selection&) { return juce::var(static_cast<double>(t.mixer->volumeDb.load())); });
    trackRead("track.pan", ValueType::number, text("Panorama der Spur, −1 (links) … 1 (rechts)."),
              [](const Context&, const daw::Track& t, const Selection&) { return juce::var(static_cast<double>(t.mixer->pan.load())); });
    trackRead("track.soloed", ValueType::boolean, text("Die Spur ist auf Solo."),
              [](const Context&, const daw::Track& t, const Selection&) { return juce::var(t.mixer->soloed.load()); });
    trackRead("track.follows", ValueType::boolean, text("Die Spur folgt den Akkorden oder Songteilen (Jam-Track, nicht von Hand gelöst)."),
              [](const Context&, const daw::Track& t, const Selection&) { return juce::var(followsSong(t)); });
    trackRead("track.fx.active", ValueType::boolean, text("Die Effekte der Spur sind aktiv (Spur-FX)."),
              [](const Context&, const daw::Track& t, const Selection&) { return juce::var(t.fx->enabled.load()); });
    trackRead("track.fx.state", ValueType::text, text("Kennzeichen der Effektkette der Spur: ändert sich mit jeder Einstellung im Fenster Spur-Effekte."),
              [](const Context&, const daw::Track& t, const Selection&)
              { return juce::var(t.fx->settings.isValid() ? fingerprint(t.fx->settings.toXmlString()) : juce::String()); });
    trackRead("track.fx.blockOn", ValueType::boolean, text("Ein Block der Effektkette der Spur ist eingeschaltet (z. B. reverb für eine Hall-Return-Spur)."),
              [](const Context&, const daw::Track& t, const Selection& s)
              {
                  const auto on = blockOn(trackSound(t), s.value("block"));
                  return on.has_value() ? juce::var(*on) : juce::var();
              },
              { choiceKey("block", switchable, text("Welcher Block.")) });
    trackRead("track.fx.plugin", ValueType::boolean, text("In der Effektkette der Spur steht ein VST3-Plugin dieses Namens."),
              [](const Context&, const daw::Track& t, const Selection& s)
              {
                  const auto sound = trackSound(t);
                  for (const auto* list : { &sound.layout.serial, &sound.layout.side })
                      for (const auto& node : *list)
                          if (node.kind == "vst3" && node.name == s.value("name"))
                              return juce::var(true);
                  return juce::var(false);
              },
              { textKey("name", text("Name des Plugins, genau wie angezeigt.")) });
    trackRead("track.activeTakes", ValueType::text, text("Die gewählten Takes der Clips mit Takes, von links nach rechts („2,1“); leer ohne Takes."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  juce::StringArray takes;
                  for (const auto& clip : t.clips)
                      if (clip.hasTakes())
                          takes.add(juce::String(clip.activeTake + 1));
                  return juce::var(takes.joinIntoString(","));
              });
    trackRead("track.takeVariety", ValueType::number, text("Wie viele verschiedene Takes in den Clips der Spur gewählt sind (2 = aus zwei Durchgängen zusammengesetzt)."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  std::set<int> distinct;
                  for (const auto& clip : t.clips)
                      if (clip.hasTakes())
                          distinct.insert(clip.activeTake);
                  return juce::var(static_cast<int>(distinct.size()));
              });
    trackRead("track.longestFade", ValueType::number, text("Längster Fade (Ein- oder Ausblenden) eines Clips der Spur in Millisekunden; Loop-Aufnahmen bringen 3 ms mit."),
              [](const Context& c, const daw::Track& t, const Selection&)
              {
                  juce::int64 longest = 0;
                  for (const auto& clip : t.clips)
                      longest = std::max({ longest, clip.fadeIn, clip.fadeOut });
                  return juce::var(1000.0 * static_cast<double>(longest) / juce::jmax(1.0, c.arrangement().sampleRate));
              });
    trackRead("track.clipLayout", ValueType::text, text("Lage und Länge aller Clips der Spur: ändert sich beim Verschieben, Kürzen, Strecken und Teilen."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  juce::String layout;
                  for (const auto& clip : t.clips)
                      layout << juce::String(clip.start) << ':' << juce::String(clip.length) << ':' << juce::String(clip.offset, 1) << ';';
                  return juce::var(layout);
              });
    trackRead("track.maxStretch", ValueType::number, text("Stärkste Streckung eines Audio-Clips der Spur (1 = Original, 1,25 = ein Viertel langsamer)."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  auto most = 1.0;
                  for (const auto& clip : t.clips)
                      if (! clip.isGenerated())
                          most = std::max(most, clip.stretchRatio);
                  return juce::var(most);
              });
    trackRead("track.noteCount", ValueType::number, text("Anzahl der Noten in den MIDI-Clips der Spur."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  int count = 0;
                  for (const auto& clip : t.clips)
                      if (clip.isMidi())
                          count += static_cast<int>(clip.notes->size());
                  return juce::var(count);
              });
    trackRead("track.notes", ValueType::text, text("Die Noten der MIDI-Clips der Spur: ändert sich beim Setzen, Verschieben, Verlängern, Quantisieren und mit der Anschlagstärke."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  juce::String all;
                  for (const auto& clip : t.clips)
                      if (clip.isMidi())
                          for (const auto& note : *clip.notes)
                              all << note.pitch << '@' << juce::String(note.start, 4) << '+' << juce::String(note.length, 4) << '/' << note.velocity << ';';
                  return juce::var(all);
              });
    trackRead("track.instrument", ValueType::text,
              text("Instrument einer MIDI- oder Drum-Spur: synth, organ, guitar, builtin (eingebautes Schlagzeug), kit oder vst3; nichts bei Audiospuren."),
              [](const Context&, const daw::Track& t, const Selection&)
              { return t.hasInstrument() ? juce::var(t.instrument->settings.getProperty("type").toString()) : juce::var(); });
    trackRead("track.sound", ValueType::text, text("Kennzeichen der Instrument-Einstellungen (Instrument, Klang, Kit, Zugriegel …): ändert sich mit jeder Wahl."),
              [](const Context&, const daw::Track& t, const Selection&)
              { return t.hasInstrument() ? juce::var(fingerprint(t.instrument->settings.toXmlString())) : juce::var(); });
    trackRead("track.drawbars", ValueType::text, text("Zugriegel der Orgel (volle Registrierung, neun Ziffern 0–8); nichts ohne Orgel."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  const auto& settings = t.instrument->settings;
                  return t.midi && settings.getProperty("type").toString() == "organ" ? juce::var(settings.getProperty("drawbars").toString()) : juce::var();
              });
    trackRead("track.drumSections", ValueType::text,
              text("Die Abschnitte des Drum-Arrangements („Name=Groove/Fill/alle n Takte; …“): ändert sich mit jedem Groove, Fill und Abschnitt."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  juce::StringArray parts;
                  for (const auto& section : t.drumSections)
                      parts.add(section.name + "=" + section.groove + "/" + section.fill + "/" + juce::String(section.fillEvery));
                  return juce::var(parts.joinIntoString("; "));
              });
    const auto drumSectionKey = [] { return textKey("name", text("Name des Abschnitts im Drum-Arrangement (Groß- und Kleinschreibung egal).")); };
    trackRead("track.drumGroove", ValueType::text, text("Groove (Name des Patterns) eines Abschnitts im Drum-Arrangement; leer = Pause; nichts ohne den Abschnitt."),
              [](const Context&, const daw::Track& t, const Selection& s)
              {
                  const auto* section = drumSectionNamed(t, s.value("name"));
                  return section != nullptr ? juce::var(section->groove) : juce::var();
              },
              { drumSectionKey() });
    trackRead("track.drumFillEvery", ValueType::number,
              text("Fill eines Abschnitts im Drum-Arrangement: alle n Takte; 0 = nur im letzten Takt, −1 = kein Fill; nichts ohne den Abschnitt."),
              [](const Context&, const daw::Track& t, const Selection& s)
              {
                  const auto* section = drumSectionNamed(t, s.value("name"));
                  return section != nullptr ? juce::var(section->fill.isEmpty() ? -1 : section->fillEvery) : juce::var();
              },
              { drumSectionKey() });
    trackRead("track.patterns", ValueType::text, text("Kennzeichen der Pattern einer Drum-Spur (Schläge, Länge, Swing): ändert sich mit jedem gesetzten Schlag."),
              [](const Context&, const daw::Track& t, const Selection&)
              {
                  juce::String all;
                  for (const auto& pattern : t.patterns)
                  {
                      all << pattern.name << ',' << pattern.steps << ',' << juce::String(pattern.swing, 3) << ':';
                      for (const auto& lane : pattern.velocity)
                          for (int step = 0; step < pattern.steps; ++step)
                              all << juce::String::toHexString(static_cast<int>(lane[static_cast<size_t>(step)])) << '.';
                      all << ';';
                  }
                  return juce::var(fingerprint(all));
              });
    trackRead("track.humanise", ValueType::boolean, text("Die Drum-Spur spielt „Menschlich“ (kleine Schwankungen in Zeit und Stärke)."),
              [](const Context&, const daw::Track& t, const Selection&) { return juce::var(t.humanise); });

    // Actions: openWindow and closeWindow also know pianoRoll and organ (above).

    // Events --------------------------------------------------------------------
    eventSpecs.push_back({ "transport.started", text("Wiedergabe oder Aufnahme hat begonnen, gleich wie (Play, Leertaste, REC)."), {} });
    eventSpecs.push_back({ "transport.stopped", text("Wiedergabe oder Aufnahme ist angehalten."), {} });
    eventSpecs.push_back({ "loop.counted", text("Hinter „zählt als“ wurde eine Taktzahl gewählt; das Tempo ist angepasst."), {} });
    eventSpecs.push_back({ "clip.edited", text("Ein Clip wurde mit der Maus bearbeitet (Ziehen beendet); stretch auch über „Time-Stretch (%)“ der Clip-Eigenschaften."),
                           { choiceKey("edit", { "move", "trim", "stretch", "fade" }, text("Was: verschoben, gekürzt, gestreckt, Fade gezogen.")) } });
    eventSpecs.push_back({ "track.solo", text("Solo einer Spur wurde umgeschaltet."), {} });
    eventSpecs.push_back({ "pianoRoll.quantized", text("In der Piano-Roll wurde quantisiert."), {} });
    eventSpecs.push_back({ "project.saved", text("Das Projekt wurde gespeichert (auch unter neuem Namen)."), {} });
    eventSpecs.push_back({ "project.savedAs", text("Das Projekt wurde unter einem neuen Namen gespeichert."), {} });
    eventSpecs.push_back({ "import.done", text("Ein Import ist fertig: die Datei liegt als Clip im Projekt."), {} });
}

// Revision 6: the further tutorials (signal paths, effects, jam track, editing, projects, freezing) --
juce::String chainEndpoint(const chain::Layout& layout, const juce::String& name)
{
    if (name == chain::input || name == chain::output || name == chain::keys || chain::isBuiltin(name))
        return name;
    if (name == "lastSide")
        return layout.side.empty() ? juce::String() : layout.side.back().id;
    for (const auto* list : { &layout.serial, &layout.side })
        for (const auto& node : *list)
            if (node.kind == "vst3" && node.name == name)
                return node.id;
    return {};
}

namespace
{
KeySpec endpointKey(const juce::String& name, const juce::String& description)
{
    return textKey(name, description + text(" Ein eingebauter Block (amp, ir, reverb …), input (die trockene Gitarre), output (der Ausgang), "
                                            "keys (die MIDI-Keyboards), lastSide (der zuletzt neben die Kette gestellte Block) oder der Name eines Plugins."));
}
} // namespace

void Catalog::addRevision6()
{
    const auto add = [this](juce::String id, juce::String place, juce::String description, std::vector<juce::String> route,
                            std::vector<KeySpec> keys = {}, juce::String shownWhen = {})
    {
        AnchorSpec spec { std::move(id), std::move(description), std::move(place), std::move(keys), std::move(route) };
        spec.shownWhen = std::move(shownWhen);
        anchorSpecs.push_back(std::move(spec));
    };
    const auto query = [this](juce::String id, ValueType type, juce::String description,
                              std::function<juce::var(const Context&, const Selection&)> read, std::vector<KeySpec> keys = {}, juce::StringArray choices = {})
    {
        querySpecs.push_back({ std::move(id), std::move(description), type, std::move(choices), std::move(keys), std::move(read) });
    };
    const std::vector<juce::String> toRig { "view:rig" }, toArrangement { "view:arrangement" };

    // Anchors ------------------------------------------------------------------
    add("chain.end", "RIG", text("IN oder OUT der Signalkette: Klick öffnet sein Menü (OUT: Pegel der Kette in den Ausgang, Verbindungen)."), toRig,
        { choiceKey("end", { "input", "output" }, text("input = IN (die Gitarre), output = OUT (der Ausgang).")) });
    add("connections.level", text("Fenster Verbindungen"), text("Pegel der ersten Audio-Verbindung im Fenster „Verbindungen und Pegel“ (dB, −60 = aus; „set“ mit dB-Wert)."), {}, {},
        text("das Fenster „Verbindungen und Pegel …“ eines Blocks offen ist (Rechtsklick auf den Block)"));
    add("rig.geq", "RIG, Block-Editor", text("Im Editor des GRAPHIC EQ: die Vorgaben (preset) oder der Schieber eines Bandes (dB, „set“ mit dB-Wert)."),
        { "view:rig", "open:block:geq" },
        { choiceKey("control", { "preset", "31", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k" }, text("Vorgaben oder welches Band (Hz).")) });
    const std::vector<juce::String> toPedal { "view:rig", "open:block:pedal" };
    add("pedal.model", text("Fenster NAM-Pedal"), text("Auswahl des Pedal-Modells (mitgelieferte und importierte Captures)."), toPedal);
    add("pedal.on", text("Fenster NAM-Pedal"), text("Schalter ON des NAM-Pedals."), toPedal);
    add("menu.project.saveAll", text("Menü Projekt"), text("Eintrag „Projekt mit allen Dateien speichern unter …“."), { "view:arrangement", "menu:project" });
    add("track.name", "ARRANGEMENT, Spurkopf", text("Name der Spur im Spurkopf: Klick wählt die Spur (für ihr Kontextmenü und Tastenkürzel), Doppelklick benennt um."),
        toArrangement, { trackKey() });
    add("app.shortcuts", "Kopfzeile", text("Knopf Tastenkürzel (Übersicht aller Befehle, frei belegbar; auch F1)."), {});
    const std::vector<juce::String> toJamTrack { "view:arrangement", "open:jamTrack" };
    add("jamtrack.scopeChoice", "Fenster Jam-Track", text("Ein Knopf des Umfangs: Nur Akkorde, Akkorde + Schlagzeug, Ganze Band bzw. Alle Flächen."), toJamTrack,
        { choiceKey("scope", { "chords", "chordsDrums", "all" }, text("Welcher Umfang (all = Ganze Band oder Alle Flächen).")) });
    const juce::StringArray jamBlocks { "chords", "drums", "bass", "guitars", "organ", "pad", "subBass", "shimmer", "space" };
    add("jamtrack.block", "Fenster Jam-Track", text("Der Schalter eines Bausteins (Akkordfolge würfeln, Schlagzeug, E-Bass, Rhythmusgitarren, Orgel, Pad, Sub-Bass, Shimmer, Raum)."),
        toJamTrack, { choiceKey("block", jamBlocks, text("Welcher Baustein.")) },
        text("der Baustein zum gewählten Stil gehört (Rock-Band: E-Bass, Rhythmusgitarren, Orgel; Sphärisch: Pad, Sub-Bass, Shimmer, Raum)"));
    add("jamtrack.more", "Fenster Jam-Track", text("Knopf „Anpassen“ eines Bausteins: klappt seine Einstellungen auf (jamtrack.option)."),
        toJamTrack, { choiceKey("block", jamBlocks, text("Welcher Baustein.")) },
        text("der Baustein zum gewählten Stil gehört und Einstellungen hat"));

    // Queries ------------------------------------------------------------------
    query("rig.side", ValueType::number, text("Anzahl der Blöcke neben der Kette (untere Reihe: Plugins, Instrumente, MIDI-Werkzeuge)."),
          [](const Context& c, const Selection&) { return juce::var(static_cast<int>(c.sound().layout.side.size())); });
    query("rig.link", ValueType::boolean,
          text("Es gibt eine zusätzliche Audio-Verbindung (Kurve) von einem Block zu einem anderen; nichts, wenn es einen der beiden nicht gibt."),
          [](const Context& c, const Selection& s) -> juce::var
          {
              const auto& layout = c.sound().layout;
              const auto from = chainEndpoint(layout, s.value("from")), to = chainEndpoint(layout, s.value("to"));
              if (from.isEmpty() || to.isEmpty())
                  return {};
              return juce::var(std::any_of(layout.links.begin(), layout.links.end(),
                                           [&](const chain::Link& link) { return ! link.midi && link.from == from && link.to == to; }));
          },
          { endpointKey("from", text("Woher die Verbindung kommt.")), endpointKey("to", text("Wohin sie geht.")) });
    query("rig.chainLevel", ValueType::number, text("Pegel der Kette in den Ausgang in dB (0 = normal, −60 = aus: nur die Verbindungen sind zu hören)."),
          [](const Context& c, const Selection&) { return juce::var(static_cast<double>(c.sound().layout.chainLevelDb)); });
    query("rig.routing", ValueType::text,
          text("Kennzeichen der Signalwege: Blöcke neben der Kette, alle Verbindungen mit ihrem Pegel, Pegel der Kette. Ändert sich mit jeder Verbindung und jedem Pegel."),
          [](const Context& c, const Selection&)
          {
              const auto& layout = c.sound().layout;
              juce::String all;
              for (const auto& node : layout.side)
                  all << node.id << ',';
              all << '|';
              for (const auto& link : layout.links)
                  all << link.from << '>' << link.to << (link.midi ? "m" : "") << '=' << juce::String(link.gainDb, 1) << ';';
              all << '|' << juce::String(layout.chainLevelDb, 1);
              return juce::var(fingerprint(all));
          });
    query("clips.selected", ValueType::number, text("Anzahl der ausgewählten Clips im Arrangement."),
          [](const Context& c, const Selection&) { return juce::var(c.app.selectedClips()); });
    querySpecs.push_back(trackQuery("track.clipProps", ValueType::text,
                                    text("Kennzeichen der Clip-Eigenschaften der Spur (Gain, Transponieren, Time-Stretch jedes Clips): ändert sich mit jeder Änderung in den Clip-Eigenschaften."),
                                    [](const Context&, const daw::Track& t, const Selection&)
                                    {
                                        juce::String all;
                                        for (const auto& clip : t.clips)
                                            all << values({ clip.gainDb, clip.pitchSemitones, clip.stretchRatio }) << '/';
                                        return juce::var(fingerprint(all));
                                    }));
    query("tracks.frozen", ValueType::number, text("Anzahl der eingefrorenen Spuren (spielen eine fertige Datei statt Instrument und Effekten)."),
          [](const Context& c, const Selection&)
          {
              int count = 0;
              for (const auto& track : c.arrangement().tracks)
                  count += track.isFrozen(c.arrangement()) ? 1 : 0;
              return juce::var(count);
          });

    // Actions -------------------------------------------------------------------
    actionSpecs.push_back({ "openChainMenu", text("Das Kontextmenü eines Blocks der Signalkette öffnen, wie ein Rechtsklick (wechselt ins RIG)."),
                            { endpointKey("block", text("Welcher Block.")) }, "menu", "chainBlock:" });

    // Events --------------------------------------------------------------------
    eventSpecs.push_back({ "project.opened", text("Ein Projekt wurde über „Projekt öffnen …“ geöffnet."), {} });
}
} // namespace tutorial

namespace tutorial
{
void Catalog::addRevision7()
{
    anchorSpecs.push_back({ "arrangement.keyTip", text("Die Tonart an der Abspielposition mit dem Pentatonik-Tipp (Moll-Pentatonik derselben Töne, Bund auf der tiefen E-Saite); "
                                                       "leuchtet beim Tonartwechsel während der Wiedergabe dreimal auf, Klick öffnet den Akkordfolgen-Editor."),
                            "ARRANGEMENT", {}, { "view:arrangement" } });
    static const juce::StringArray modes { "ionian", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian", "harmonicMinor", "melodicMinor", "none" };
    const auto keyHere = [](const Context& c)
    {
        const auto& state = c.arrangement();
        const auto bar = static_cast<double>(c.transport().position) / juce::jmax(1.0, daw::TimeGrid::of(state).samplesPerBar());
        return daw::harmony::keyAtBar(state.chordSections, bar);
    };
    querySpecs.push_back({ "key.mode", text("Die Tonart (Modus) an der Abspielposition, wie sie über den Spuren steht; none, wenn die Songteile keine nennen."),
                           ValueType::choice, modes, {},
                           [keyHere](const Context& c, const Selection&)
                           {
                               const auto key = keyHere(c);
                               return juce::var(key ? modes[static_cast<int>(key->mode)] : juce::String("none"));
                           } });
    querySpecs.push_back({ "key.name", text("Die Tonart an der Abspielposition als Text, z. B. „D Dorisch“; leer, wenn die Songteile keine nennen."),
                           ValueType::text, {}, {},
                           [keyHere](const Context& c, const Selection&)
                           {
                               const auto key = keyHere(c);
                               return juce::var(key ? daw::harmony::keyName(*key) : juce::String());
                           } });
    querySpecs.push_back({ "song.keys", text("Wie viele verschiedene Tonarten die Songteile nennen (2 oder mehr: der Song wechselt die Tonart)."),
                           ValueType::number, {}, {},
                           [](const Context& c, const Selection&) { return juce::var(daw::harmony::keyCount(c.arrangement().chordSections)); } });
    eventSpecs.push_back({ "key.changed", text("Beim Abspielen hat die Tonart gewechselt: Die Anzeige über den Spuren zeigt die neue und leuchtet dreimal auf."), {} });
}
} // namespace tutorial
