# Tutorial-Katalog (Format 1)

Erzeugt von `JamFoundry --tutorial-schema`. Nicht von Hand ändern: Quelle ist `src/ui/tutorial/Catalog.cpp`.

Katalog-Revision: **3** (Feld `catalog` einer Datei).

## Anker

| Id | Schlüssel | Ort | Beschreibung |
|---|---|---|---|
| `tabs.tab` | `tab`: rig, arrangement, library | Kopfzeile | Ein Reiter der Ansichten. |
| `app.settings` | – | Kopfzeile | Knopf Einstellungen. |
| `app.tutorial` | – | Kopfzeile | Knopf Tutorial. |
| `app.tutorialSidebar` | – | Rechts | Die Tutorial-Sidebar. |
| `chain.strip` | – | RIG | Die ganze Signalkette (sichtbarer Teil). |
| `chain.block` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, ampEq, geq, autoWah, chorus, delay, reverb | RIG | Ein Block der Signalkette (Klick öffnet die Regler, die Leuchte schaltet). |
| `chain.blockSwitch` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, geq, autoWah, chorus, delay, reverb | RIG | Die Leuchte eines Blocks: schaltet ihn ein und aus. |
| `rig.amp` | – | RIG | Auswahl des Amps. |
| `rig.configuration` | – | RIG | Auswahl der Amp-Konfiguration. |
| `rig.ir` | – | RIG | Auswahl der Box/IR. |
| `rig.sound` | – | RIG | Sound-Leiste (Sounds laden, speichern, A/B). |
| `rig.blockEditor` | – | RIG | Regler des angeklickten Blocks. |
| `arrangement.addTrack` | – | ARRANGEMENT | Knopf „+ Spur“. |
| `arrangement.play` | – | ARRANGEMENT | Play. |
| `arrangement.stop` | – | ARRANGEMENT | Stop. |
| `arrangement.record` | – | ARRANGEMENT | REC. |
| `arrangement.loop` | – | ARRANGEMENT | Loop an/aus. |
| `arrangement.metronome` | – | ARRANGEMENT | Metronom. |
| `arrangement.countIn` | – | ARRANGEMENT | Vorzähler. |
| `arrangement.tempo` | – | ARRANGEMENT | Tempo (BPM). |
| `arrangement.signature` | – | ARRANGEMENT | Taktart. |
| `arrangement.split` | – | ARRANGEMENT | Werkzeug Schere. |
| `arrangement.stretch` | – | ARRANGEMENT | Werkzeug Stretch. |
| `arrangement.undo` | – | ARRANGEMENT | Rückgängig. |
| `arrangement.import` | – | ARRANGEMENT | Import. |
| `arrangement.export` | – | ARRANGEMENT | Export. |
| `arrangement.project` | – | ARRANGEMENT | Projekt-Knopf. |
| `arrangement.timeline` | – | ARRANGEMENT | Spurfläche mit den Clips. |
| `arrangement.chords` | – | ARRANGEMENT | AKKORDE-Zeile. |
| `arrangement.loopBar` | – | ARRANGEMENT | Loop-Leiste über den Spuren. Nur sichtbar, wenn der Loop eingeschaltet ist. |
| `arrangement.exportRange` | – | ARRANGEMENT | Export-Bereich unter den Spuren. Nur sichtbar, wenn im Export-Menü „Eigener Bereich“ gewählt ist. |
| `track.header` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Der ganze Spurkopf. |
| `track.arm` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Aufnahme scharf schalten. |
| `track.mute` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | M (stumm). |
| `track.solo` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | S (solo). |
| `track.fx` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | FX: Effekte der Spur. |
| `track.send` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | SEND: Anteile zu den Return-Spuren. |
| `track.input` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Quelle der Spur. |
| `track.volume` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Lautstärke. |
| `jamtrack.style` | – | Fenster Jam-Track | Auswahl des Stils. |
| `jamtrack.scope` | – | Fenster Jam-Track | Umfang: Nur Akkorde, Akkorde + Schlagzeug, Ganze Band. |
| `jamtrack.generate` | – | Fenster Jam-Track | Knopf „Erzeugen“. |
| `jamtrack.cancel` | – | Fenster Jam-Track | Knopf „Abbrechen“. |
| `menu.addTrack.jamTrack` | – | Menü „+ Spur“ | Eintrag „Jam-Track erstellen …“. |
| `menu.addTrack.audio` | – | Menü „+ Spur“ | Eintrag „Audiospur mit Live-Rig“. |
| `menu.addTrack.drum` | – | Menü „+ Spur“ | Eintrag „Drum-Spur“. |
| `menu.addTrack.midi` | – | Menü „+ Spur“ | Eintrag „MIDI-Spur“. |
| `menu.addTrack.return` | – | Menü „+ Spur“ | Eintrag „Return-Spur“. |
| `menu.export.wholeSong` | – | Menü Export | Eintrag „Ganzer Song“. |
| `menu.export.loopRange` | – | Menü Export | Eintrag „Loop-Bereich“. |
| `menu.export.customRange` | – | Menü Export | Eintrag „Eigener Bereich“. |
| `menu.export.mix` | – | Menü Export | Eintrag „Mix exportieren …“. |
| `menu.export.stems` | – | Menü Export | Eintrag „Alle Spuren einzeln (Stems) …“. |
| `menu.export.midi` | – | Menü Export | Eintrag „MIDI-Datei …“. |
| `menu.project.new` | – | Menü Projekt | Eintrag „Neues Projekt“. |
| `menu.project.open` | – | Menü Projekt | Eintrag „Projekt öffnen …“. |
| `menu.project.save` | – | Menü Projekt | Eintrag „Speichern“. |
| `menu.project.saveAs` | – | Menü Projekt | Eintrag „Speichern unter …“. |

## Abfragen

| Id | Typ | Schlüssel | Beschreibung |
|---|---|---|---|
| `view` | choice: rig, arrangement, library | – | Die Ansicht. |
| `rig.amp` | text | – | Id des gewählten Amps. |
| `rig.configuration` | text | – | Id der Amp-Konfiguration. |
| `rig.model` | text | – | Id des NAM-Modells. |
| `rig.ir` | text | – | Id der Box/IR. |
| `rig.block.on` | boolean | `block`: pitch, compressor, wah, drive, pedal, amp, ir, geq, autoWah, chorus, delay, reverb | Der Block ist eingeschaltet. |
| `rig.chain.order` | text | – | Die Blöcke der Kette in Reihenfolge, mit Komma getrennt (Ids). |
| `rig.chain.plugin` | boolean | `name`: Text | Ein VST3-Block dieses Namens steht in der Kette. |
| `transport.playing` | boolean | – | Wiedergabe oder Aufnahme läuft. |
| `transport.recording` | boolean | – | Aufnahme läuft. |
| `transport.freeRecording` | boolean | – | Freie Aufnahme (erster Loop im leeren Projekt) läuft. |
| `transport.bar` | number | – | Takt der Abspielposition (1 = erster Takt, mit Bruchteil). |
| `transport.tempo` | number | – | Tempo in BPM. |
| `transport.loop` | boolean | – | Loop ist an und gesetzt. |
| `project.hasFile` | boolean | – | Das Projekt ist als Datei gespeichert. |
| `project.unsaved` | boolean | – | Es gibt ungesicherte Änderungen. |
| `project.blank` | boolean | – | Nichts aufgenommen, importiert oder geschrieben (keine Clips, keine Akkorde). |
| `tracks.count` | number | `kind`: all, audio, drum, midi, return | Anzahl der Spuren dieser Art. |
| `track.exists` | boolean | `track`: Spurauswahl | Die Spur gibt es. |
| `track.armed` | boolean | `track`: Spurauswahl | Die Spur ist scharf geschaltet. |
| `track.muted` | boolean | `track`: Spurauswahl | Die Spur ist stumm. |
| `track.clips` | number | `track`: Spurauswahl | Anzahl der Clips der Spur. |
| `track.maxTakes` | number | `track`: Spurauswahl | Die meisten Takes eines Clips der Spur (0 ohne Clips, 1 ohne Takes). |
| `track.send` | number | `track`: Spurauswahl; `return`: A, B, C, D | SEND-Anteil der Spur zur Return-Spur (0 = aus, 1 = voll). |
| `track.frozen` | boolean | `track`: Spurauswahl | Die Spur ist eingefroren. |
| `track.thawed` | boolean | `track`: Spurauswahl | Die Spur ist aufgetaut (spielt ihre trockenen Originale durch die Kette). |
| `chords.count` | number | – | Anzahl der Akkorde in der AKKORDE-Zeile. |
| `sections.count` | number | – | Anzahl der Songteile. |
| `export.rangeSet` | boolean | – | Ein eigener Export-Bereich ist gesetzt. |
| `reamp.active` | boolean | – | Re-Amping läuft (eine Spur speist das Live-Rig). |
| `system.audioInput` | boolean | – | Ein Audiogerät ist offen und liefert Eingang. |
| `plugins.available` | boolean | `name`: Text | Die Plugin-Suche kennt ein VST3-Plugin dieses Namens. |

## Aktionen

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `view` | `view`: rig, arrangement, library | Ansicht wechseln. |
| `openWindow` | `window`: jamTrack, progressionEditor, drumArrangement, drumMachine, trackFx | Fenster im Arrangement öffnen (Spur-FX: ausgewählte bzw. erste Audiospur). |
| `closeWindow` | `window`: jamTrack, progressionEditor, drumArrangement | Fenster schließen. |
| `openBlock` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, ampEq, geq, autoWah, chorus, delay, reverb | Regler eines Kettenblocks öffnen (wechselt ins RIG). |
| `openMenu` | `menu`: addTrack, export, project | Menü öffnen, wenn noch keines offen ist. |
| `showExtras` | – | Den Ordner mit den Beigaben des Tutorials (Feld „extras“) im Dateimanager zeigen; nur in einer Datei mit Beigaben. Bei --tutorial-verify und --tutorial-preview werden sie nur bereitgestellt. |

## Ereignisse

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `sound.savedAs` | – | Sound unter neuem Namen gespeichert. |
| `sound.ab` | – | A/B gewechselt. |
| `rig.parameter` | – | Ein Regler im Block-Editor wurde geändert. |
| `freeLoop` | – | Die freie Aufnahme hat ihren Loop geschlossen. |
| `window.opened` | `window`: trackFx, pianoRoll, jamTrack, progressionEditor, drumArrangement, drumMachine | Ein Fenster wurde geöffnet. |
| `export.done` | `export`: mix, stems, track, midi | Ein Export ist fertig geschrieben. |
