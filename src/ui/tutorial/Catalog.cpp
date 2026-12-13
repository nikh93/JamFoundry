#include "Catalog.h"

#include <cmath>

#include "presets/ChainLayout.h"

namespace tutorial
{
namespace
{
const juce::StringArray views { "rig", "arrangement", "library" };
const juce::StringArray returnSlots { "A", "B", "C", "D" };
// Blocks with an on/off switch (the amp EQ has none).
const juce::StringArray switchable { "pitch", "compressor", "wah", "drive", "pedal", "amp", "ir", "geq", "autoWah", "chorus", "delay", "reverb" };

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
