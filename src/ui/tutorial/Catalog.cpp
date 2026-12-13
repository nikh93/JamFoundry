#include "Catalog.h"

#include <cmath>

#include <juce_audio_processors/juce_audio_processors.h>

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
        { "drive", { "type", "drive", "tone", "level", "mix" } },
        { "compressor", { "threshold", "ratio", "attack", "release", "knee", "makeup", "mix", "beforeAmp" } },
        { "wah", { "position", "heel", "toe", "q", "mix", "mouse" } },
        { "autoWah", { "sens", "attack", "release", "min", "max", "q", "mix" } },
        { "chorus", { "rate", "depth", "delay", "feedback", "mix" } },
        { "delay", { "time", "feedback", "mix", "lowCut", "highCut" } },
        { "reverb", { "size", "decay", "damping", "preDelay", "mix", "lowCut", "highCut" } } };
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
    add("dialog.ok", text("Namensdialog"), text("Knopf „OK“ des offenen Namensdialogs."), {});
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
    actionSpecs.push_back({ "openWindow", text("Fenster im Arrangement öffnen (Spur-FX: ausgewählte bzw. erste Audiospur)."),
                            { choiceKey("window", { "jamTrack", "progressionEditor", "drumArrangement", "drumMachine", "trackFx" }, text("Welches Fenster.")) }, "open", {} });
    actionSpecs.push_back({ "closeWindow", text("Fenster schließen."),
                            { choiceKey("window", { "jamTrack", "progressionEditor", "drumArrangement" }, text("Welches Fenster.")) }, "close", {} });
    actionSpecs.push_back({ "openBlock", text("Regler eines Kettenblocks öffnen (wechselt ins RIG)."),
                            { choiceKey("block", blocks(), text("Welcher Block.")) }, "open", "block:" });
    actionSpecs.push_back({ "openMenu", text("Menü öffnen, wenn noch keines offen ist."),
                            { choiceKey("menu", { "addTrack", "export", "project" }, text("Welches Menü.")) }, "menu", {} });
    actionSpecs.push_back({ "openPluginManager", text("Plugin-Verwaltung öffnen (Einstellungen, Seite Plugins)."), {}, "open", "pluginManager" });
    actionSpecs.push_back({ "showExtras", text("Den Ordner mit den Beigaben des Tutorials (Feld „extras“) im Dateimanager zeigen; nur in einer Datei mit Beigaben. "
                                               "Bei --tutorial-verify und --tutorial-preview werden sie nur bereitgestellt."), {}, "show", "extras" });

    // Events --------------------------------------------------------------------
    eventSpecs.push_back({ "sound.savedAs", text("Sound unter neuem Namen gespeichert."), {} });
    eventSpecs.push_back({ "sound.ab", text("A/B gewechselt."), {} });
    eventSpecs.push_back({ "rig.parameter", text("Ein Regler im Block-Editor wurde geändert."), {} });
    eventSpecs.push_back({ "freeLoop", text("Die freie Aufnahme hat ihren Loop geschlossen."), {} });
    eventSpecs.push_back({ "window.opened", text("Ein Fenster wurde geöffnet."),
                           { choiceKey("window", { "trackFx", "pianoRoll", "jamTrack", "progressionEditor", "drumArrangement", "drumMachine" }, text("Welches Fenster.")) } });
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
} // namespace tutorial
