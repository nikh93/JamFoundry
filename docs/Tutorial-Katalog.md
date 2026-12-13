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
| `chain.add` | – | RIG | „+“ am Ende der Kette: Plugin oder MIDI-Werkzeug einfügen (auch neben die Kette). |
| `chain.addSide` | – | RIG | „+“ der unteren Reihe neben der Kette. Nur sichtbar, wenn neben der Kette schon ein Block steht. |
| `chain.plugin` | `name`: Text | RIG | Ein VST3-Block in der Kette oder daneben (Klick öffnet sein Fenster). Nur sichtbar, wenn ein Plugin dieses Namens in der Kette oder daneben steht. |
| `rig.ampKnob` | `knob`: input, bass, mid, treble, output | RIG, Amp-Karte | Ein Regler der Amp-Karte: INPUT, BASS, MID, TREBLE, OUTPUT. |
| `rig.drive` | `control`: type, drive, tone, level, mix | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „drive“. |
| `rig.compressor` | `control`: threshold, ratio, attack, release, knee, makeup, mix, beforeAmp | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „compressor“. |
| `rig.wah` | `control`: position, heel, toe, q, mix, mouse | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „wah“. |
| `rig.autoWah` | `control`: sens, attack, release, min, max, q, mix | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „autoWah“. |
| `rig.chorus` | `control`: rate, depth, delay, feedback, mix | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „chorus“. |
| `rig.delay` | `control`: time, feedback, mix, lowCut, highCut | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „delay“. |
| `rig.reverb` | `control`: size, decay, damping, preDelay, mix, lowCut, highCut | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „reverb“. |
| `rig.pitch` | `control`: semitones, mix | RIG, Block-Editor | Ein Schieberegler im Editor des PITCH-Blocks: Halbtöne oder Mix. |
| `rig.soundSelector` | – | RIG, Sound-Leiste | Auswahl der Sounds: eigene Sounds und Werks-Sounds (komplette Rigs). Wählen lädt. |
| `rig.soundSave` | – | RIG, Sound-Leiste | Knopf „Speichern“. |
| `rig.soundMenu` | – | RIG, Sound-Leiste | Knopf „…“: Speichern unter, Umbenennen, Löschen. |
| `rig.soundAB` | `side`: A, B | RIG, Sound-Leiste | Knopf A oder B (zwei Sounds im schnellen Vergleich). |
| `menu.chainAdd.effect` | – | Menü „+“ der Kette | Untermenü „Effekt / Audio → MIDI“: in die Kette einfügen. |
| `menu.chainAdd.beside` | – | Menü „+“ der Kette | Untermenü „Neben die Kette“: Effekt in die untere Reihe (hört die Gitarre, nicht im Ausgang). |
| `menu.chainAdd.instrument` | – | Menü „+“ der Kette | Untermenü „Instrument“ (kommt neben die Kette). |
| `menu.chainAdd.rescan` | – | Menü „+“ der Kette | Eintrag „VST3-Plugins neu suchen“. |
| `menu.chainAdd.manage` | – | Menü „+“ der Kette | Eintrag „Plugins verwalten / importieren …“. |
| `menu.chainAdd.plugin` | `name`: Text | Menü „+“ der Kette, Untermenü | Ein Plugin im offenen Untermenü, nach Namen. Nur sichtbar, wenn ein Untermenü des „+“ offen ist. |
| `menu.block.toSide` | – | Kontextmenü eines Blocks | Eintrag „Neben die Kette stellen“. Nur sichtbar, wenn das Kontextmenü (Rechtsklick) eines Plugin-Blocks in der Kette offen ist. |
| `menu.block.toChain` | – | Kontextmenü eines Blocks | Eintrag „In die Kette (ans Ende) stellen“. Nur sichtbar, wenn das Kontextmenü (Rechtsklick) eines Plugin-Blocks neben der Kette offen ist. |
| `menu.sound.saveAs` | – | Menü „…“ der Sound-Leiste | Eintrag „Speichern unter …“. |
| `plugins.manager` | – | Fenster Einstellungen, Plugins | Die Plugin-Verwaltung. |
| `plugins.import` | – | Fenster Einstellungen, Plugins | Knopf „Plugin-Datei importieren …“ (Plugins lassen sich auch hierher ziehen). |
| `plugins.addFolder` | – | Fenster Einstellungen, Plugins | Knopf „Ordner hinzufügen …“. |
| `plugins.rescan` | – | Fenster Einstellungen, Plugins | Knopf „Alle neu suchen“. |
| `plugins.list` | – | Fenster Einstellungen, Plugins | Liste der gefundenen Plugins (Fehlerhafte rot oben). |
| `library.list` | `list`: models, irs | BIBLIOTHEK | Eine Liste der Bibliothek: NAM-Modelle oder Boxen (IRs). Dateien hierher ziehen importiert sie. |
| `library.search` | `list`: models, irs | BIBLIOTHEK | Suchfeld einer Liste (Name, Tag oder Datei). |
| `library.import` | – | BIBLIOTHEK | Knopf „Importieren“ (wirkt auf die zuletzt angeklickte Liste). |
| `library.rename` | – | BIBLIOTHEK | Knopf „Umbenennen“ (markierter Eintrag). |
| `library.tags` | – | BIBLIOTHEK | Knopf „Tags“ (markierter Eintrag). |
| `menu.libraryImport.files` | – | Menü „Importieren“ | Eintrag „Dateien importieren …“. |
| `menu.libraryImport.folder` | – | Menü „Importieren“ | Eintrag „Ordner importieren …“. |
| `dialog.text` | – | Namensdialog | Textfeld des offenen Namensdialogs (Sound speichern unter, Umbenennen, Tags). Nur sichtbar, wenn ein Namensdialog offen ist. |
| `dialog.ok` | – | Namensdialog | Knopf „OK“ des offenen Namensdialogs. Nur sichtbar, wenn ein Namensdialog offen ist. |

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
| `rig.block.settings` | text | `block`: pitch, compressor, wah, drive, pedal, amp, ampEq, ir, geq, autoWah, chorus, delay, reverb | Die Einstellungen eines eingebauten Blocks als Text (nicht sein Schalter). Mit changed: ein Regler des Blocks wurde verändert, auf jedem Weg. ampEq = BASS, MID, TREBLE; amp = INPUT, OUTPUT, AMP PUSH. |
| `rig.wah.mouse` | boolean | – | Das Wah-Pedal folgt der Maus (Taste W oder Schalter im Wah-Editor). |
| `rig.pitch.semitones` | number | – | Halbtöne des PITCH-Blocks (z. B. -1 = einen Halbton tiefer). |
| `rig.rig` | text | – | Id des geladenen kompletten Rigs (Werks-Sound); leer, wenn keins. |
| `rig.plugin.position` | choice: none, beforeAmp, afterAmp, beside | `name`: Text | Wo ein VST3-Block dieses Namens steht: vor dem Amp, hinter dem Amp, neben der Kette oder nirgends. |
| `rig.plugin.open` | boolean | `name`: Text | Das Fenster eines VST3-Blocks dieses Namens ist offen. |
| `rig.plugins` | number | `kind`: all, effect, instrument | Anzahl der VST3-Blöcke in der Kette und daneben. |
| `plugins.count` | number | – | Anzahl der VST3-Plugins, die die Plugin-Suche kennt (mit increased: ein neues ist dazugekommen). |
| `sounds.count` | number | – | Anzahl der eigenen Sounds. |
| `library.count` | number | `list`: models, irs | Anzahl der Einträge einer Liste der Bibliothek. |
| `library.shown` | number | `list`: models, irs | Anzahl der Einträge, die die Suche einer Liste durchlässt. |
| `library.search` | text | `list`: models, irs | Suchtext einer Liste (leer: keine Suche). |
| `library.active` | choice: models, irs | – | Die Liste, auf die die Knöpfe unter der Bibliothek wirken (zuletzt angeklickt). |

## Aktionen

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `view` | `view`: rig, arrangement, library | Ansicht wechseln. |
| `openWindow` | `window`: jamTrack, progressionEditor, drumArrangement, drumMachine, trackFx | Fenster im Arrangement öffnen (Spur-FX: ausgewählte bzw. erste Audiospur). |
| `closeWindow` | `window`: jamTrack, progressionEditor, drumArrangement | Fenster schließen. |
| `openBlock` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, ampEq, geq, autoWah, chorus, delay, reverb | Regler eines Kettenblocks öffnen (wechselt ins RIG). |
| `openMenu` | `menu`: addTrack, export, project | Menü öffnen, wenn noch keines offen ist. |
| `openPluginManager` | – | Plugin-Verwaltung öffnen (Einstellungen, Seite Plugins). |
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
| `rig.blockParameter` | `block`: pitch, compressor, wah, drive, pedal, amp, ampEq, ir, geq, autoWah, chorus, delay, reverb | Ein Regler eines eingebauten Blocks wurde mit der Maus verändert (Block-Editor oder Amp-Karte). |
| `rig.blockMoved` | – | Ein Block wurde an eine andere Stelle der Kette gezogen. |
| `sound.loaded` | `kind`: own, rig | Ein Sound wurde aus der Auswahl geladen: ein eigener oder ein Werks-Sound (komplettes Rig). |
| `plugins.added` | – | Die Plugin-Suche hat ein neues VST3-Plugin gefunden (Import, Ordner oder Alle neu suchen). |
| `library.imported` | `list`: models, irs | Dateien wurden in eine Liste der Bibliothek importiert (Dialog, Ordner oder Ablegen). |
| `library.importedFolder` | – | Ein ganzer Ordner wurde in die Bibliothek importiert. |
| `library.renamed` | `list`: models, irs | Ein Eintrag der Bibliothek wurde umbenannt. |
| `library.tagged` | `list`: models, irs | Die Tags eines Eintrags der Bibliothek wurden geändert. |
