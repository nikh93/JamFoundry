# Tutorial-Katalog (Format 1)

Erzeugt von `JamFoundry --tutorial-schema`. Nicht von Hand ändern: Quelle ist `src/ui/tutorial/Catalog.cpp`.

Katalog-Revision: **9** (Feld `catalog` einer Datei).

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
| `jamtrack.option` | `option`: tonic, scale, length, dynamics, rollChords, groove, rollDrums, playing, riff, registration, range, colours, swell, rhythm, poly, idea, rollIdea, solo, clean | Fenster Jam-Track | Eine Einstellung eines Blocks (sichtbar, wenn seine Optionen offen sind, auch in „Stil ändern“ einer erzeugten Spur). Einträge einer Auswahl: menu.entry. Nur sichtbar, wenn die Optionen des Blocks offen sind (Klick auf die Plakette AKKORDE/SONGTEILE einer erzeugten Spur, oder „…“ eines Blocks). |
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
| `rig.drive` | `control`: type, drive, tone, level, mix, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „drive“. |
| `rig.compressor` | `control`: threshold, ratio, attack, release, knee, makeup, mix, beforeAmp, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „compressor“. |
| `rig.wah` | `control`: position, heel, toe, q, mix, mouse, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „wah“. |
| `rig.autoWah` | `control`: sens, attack, release, min, max, q, mix, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „autoWah“. |
| `rig.chorus` | `control`: rate, depth, delay, feedback, mix, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „chorus“. |
| `rig.delay` | `control`: time, feedback, mix, lowCut, highCut, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „delay“. |
| `rig.reverb` | `control`: size, decay, damping, preDelay, mix, lowCut, highCut, preset | RIG, Block-Editor | Ein Regler oder Schalter im Editor des Blocks „reverb“. |
| `rig.pitch` | `control`: semitones, mix | RIG, Block-Editor | Ein Schieberegler im Editor des PITCH-Blocks: Halbtöne oder Mix. |
| `rig.pitchQuick` | `interval`: -24, -12, -7, -5, +5, +7, +12 | RIG, Block-Editor | Ein Schnellwahl-Knopf im Editor des PITCH-Blocks (stellt die Halbtöne ein, schaltet nicht ein). |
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
| `dialog.ok` | – | Namensdialog | Knopf „OK“ des offenen Namensdialogs (auch der Clip-Eigenschaften). Nur sichtbar, wenn ein Namensdialog offen ist. |
| `arrangement.zoomIn` | – | ARRANGEMENT | Hineinzoomen (Lupe +). |
| `arrangement.zoomOut` | – | ARRANGEMENT | Herauszoomen (Lupe −). |
| `arrangement.zoomFit` | – | ARRANGEMENT | Alles zeigen. |
| `arrangement.loopLane` | – | ARRANGEMENT | Loop-Spur über den Spuren: ziehen setzt den Loop, Doppelklick legt ihn auf den Songteil darunter. |
| `loopLane.section` | `name`: Text | ARRANGEMENT | Die Loop-Spur über einem Songteil: Doppelklick legt den Loop genau auf diesen Teil. |
| `loopBar.count` | `bars`: 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 | ARRANGEMENT, Loop-Leiste | Eine Taktzahl hinter „zählt als“: Der Loop zählt so viele Takte, das Tempo folgt. Nur sichtbar, wenn ein Loop gesetzt ist, dessen Tempo noch frei ist: nach einer freien Aufnahme, oder wenn das Projekt nur Audio enthält (dann auch bei einem gezogenen oder per Doppelklick gesetzten Loop; nur sinnvolle Taktzahlen stehen da). |
| `chords.bar` | `bar`: 1, 2, 3, 4 | ARRANGEMENT, AKKORDE-Zeile | Ein Takt der AKKORDE-Zeile: Klick, Akkord tippen, Enter (Tab: nächster Takt). |
| `chords.section` | `name`: Text | ARRANGEMENT, AKKORDE-Zeile | Ein Songteil im Streifen über den Akkorden: Klick öffnet sein Menü (Dynamik), ziehen verschiebt. |
| `menu.section.verySoft` | – | Menü eines Songteils | Eintrag „Sehr leise“ (Dynamik des Songteils). Nur sichtbar, wenn das Menü eines Songteils offen ist (Klick auf den Songteil in der AKKORDE-Zeile). |
| `menu.section.soft` | – | Menü eines Songteils | Eintrag „Leise“ (Dynamik des Songteils). Nur sichtbar, wenn das Menü eines Songteils offen ist (Klick auf den Songteil in der AKKORDE-Zeile). |
| `menu.section.medium` | – | Menü eines Songteils | Eintrag „Mittel“ (Dynamik des Songteils). Nur sichtbar, wenn das Menü eines Songteils offen ist (Klick auf den Songteil in der AKKORDE-Zeile). |
| `menu.section.loud` | – | Menü eines Songteils | Eintrag „Laut“ (Dynamik des Songteils). Nur sichtbar, wenn das Menü eines Songteils offen ist (Klick auf den Songteil in der AKKORDE-Zeile). |
| `menu.section.full` | – | Menü eines Songteils | Eintrag „Volle Kraft“ (Dynamik des Songteils). Nur sichtbar, wenn das Menü eines Songteils offen ist (Klick auf den Songteil in der AKKORDE-Zeile). |
| `send.amount` | `return`: A, B, C, D | SEND-Fenster einer Spur | Regler des Anteils zu einer Return-Spur, in dB (−60 = aus; „set“ mit dB-Wert). Nur sichtbar, wenn das SEND-Fenster einer Spur offen ist (Klick auf SEND im Spurkopf). |
| `menu.take.next` | – | Take-Menü eines Clips | Eintrag „Nächster Take“ (gilt für die ausgewählten Clips). Nur sichtbar, wenn das Take-Menü offen ist (Klick auf das Feld TAKE eines Clips). |
| `menu.take.previous` | – | Take-Menü eines Clips | Eintrag „Vorheriger Take“ (gilt für die ausgewählten Clips). Nur sichtbar, wenn das Take-Menü offen ist (Klick auf das Feld TAKE eines Clips). |
| `menu.entry` | `text`: Text | Offenes Menü oder offene Auswahlliste | Ein Eintrag des offenen Menüs, nach seinem Text: der Eintrag mit genau diesem Text, sonst der erste, der so beginnt (z. B. „Take 2“, ein Riff, „Rock“). Nur sichtbar, wenn ein Menü oder eine Auswahlliste offen ist. |
| `menu.trackHeader.drumArrangement` | – | Kontextmenü einer Drum-Spur | Eintrag „Drum-Arrangement: Editor & Groove-Bibliothek …“. Nur sichtbar, wenn das Kontextmenü (Rechtsklick) im Spurkopf einer Drum-Spur offen ist. |
| `menu.trackHeader.reamp` | – | Kontextmenü einer Spur | Eintrag „Re-Amp: ins Live-Rig spielen“ (Audiospuren). Nur sichtbar, wenn das Kontextmenü (Rechtsklick) im Spurkopf einer Audiospur offen ist. |
| `menu.trackHeader.freeze` | – | Kontextmenü einer Spur | Eintrag „Spur eingefroren“ (Häkchen: einfrieren oder auftauen). Nur sichtbar, wenn das Kontextmenü (Rechtsklick) im Spurkopf einer Spur mit Effekten oder Instrument offen ist. |
| `menu.instrument.synth` | `preset`: pad, keys, bass, lead, atmo, swell, sub, glass | Instrument-Menü einer MIDI-Spur | Ein Klang des eingebauten Synths (Pad, Keys, Bass, Lead, Atmo, Swell, Sub, Glass). Nur sichtbar, wenn das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll). |
| `menu.instrument.sampled` | `bank`: guitar, bass | Instrument-Menü einer MIDI-Spur | Ein gesampeltes Instrument: E-Gitarre (DI) oder E-Bass (Plektrum). Nur sichtbar, wenn das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll). |
| `menu.instrument.organ` | – | Instrument-Menü einer MIDI-Spur | Eintrag „Zugriegel, Leslie und Zerre einstellen …“: Orgel wählen und ihren Editor öffnen. Nur sichtbar, wenn das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll). |
| `track.pan` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Panorama. |
| `track.lane` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Die Spur in der Spurfläche (Doppelklick in eine leere MIDI-Spur legt einen Clip an). |
| `track.instrument` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Instrument einer MIDI-Spur (öffnet das Instrument-Menü). |
| `track.drums` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Drumcomputer einer Drum-Spur öffnen. |
| `track.follow` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Plakette AKKORDE/SONGTEILE einer erzeugten Spur: Klick ändert den Stil. Nur sichtbar, wenn die Spur den Akkorden oder Songteilen folgt (Jam-Track). |
| `track.thaw` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Schneeflocke einer eingefrorenen Spur: Klick taut sie auf. Nur sichtbar, wenn die Spur eingefroren ist. |
| `track.clip` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Ein Clip der Spur: der ausgewählte, sonst der erste sichtbare. Ecken oben: Fades, Ränder: kürzen. Nur sichtbar, wenn die Spur einen sichtbaren Clip hat. |
| `track.fadeIn` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Griff des Fade-In oben links am Clip der Spur (ausgewählter Clip, sonst der erste sichtbare): nach rechts ziehen. Nur sichtbar, wenn die Spur einen sichtbaren Clip hat. |
| `track.fadeOut` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Griff des Fade-Out oben rechts am Clip der Spur (ausgewählter Clip, sonst der erste sichtbare): nach links ziehen. Nur sichtbar, wenn die Spur einen sichtbaren Clip hat. |
| `clipProps.gain` | – | Dialog Clip-Eigenschaften | Feld „Gain (dB)“. Nur sichtbar, wenn die Clip-Eigenschaften offen sind (Doppelklick auf einen Audio-Clip oder Rechtsklick → Eigenschaften …). |
| `clipProps.stretch` | – | Dialog Clip-Eigenschaften | Feld „Time-Stretch (%)“ (100 = Originaltempo, 125 = länger und langsamer); „type“ ohne Enter, dann dialog.ok. Nur sichtbar, wenn die Clip-Eigenschaften offen sind (Doppelklick auf einen Audio-Clip oder Rechtsklick → Eigenschaften …). |
| `clipProps.pitch` | – | Dialog Clip-Eigenschaften | Feld „Transponieren (Halbtöne)“. Nur sichtbar, wenn die Clip-Eigenschaften offen sind (Doppelklick auf einen Audio-Clip oder Rechtsklick → Eigenschaften …). |
| `arrangement.pointer` | – | ARRANGEMENT | Werkzeug Zeiger (V): verschieben, kürzen, Fades. |
| `track.take` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Feld TAKE eines Clips der Spur (ausgewählter Clip, sonst der erste sichtbare mit Takes): Klick wählt einen Take. Nur sichtbar, wenn ein Clip der Spur Takes hat (Loop-Aufnahme). |
| `progression.sections` | – | Fenster Akkordfolgen | Liste der Songteile. |
| `progression.add` | – | Fenster Akkordfolgen | Knopf „+ Songteil“. |
| `progression.name` | – | Fenster Akkordfolgen | Name des Songteils. |
| `progression.text` | – | Fenster Akkordfolgen | Akkordfolge des Songteils (Takte mit | getrennt). |
| `progression.bars` | – | Fenster Akkordfolgen | Länge des Songteils in Takten. |
| `progression.key` | – | Fenster Akkordfolgen | Tonart (Grundton) der Bibliothek. |
| `progression.mode` | – | Fenster Akkordfolgen | Tongeschlecht der Bibliothek. |
| `progression.library` | – | Fenster Akkordfolgen | Bibliothek der Akkordfolgen. |
| `progression.take` | – | Fenster Akkordfolgen | Knopf „← In Songteil übernehmen“. |
| `progression.close` | – | Fenster Akkordfolgen | Knopf „Schließen“. |
| `progression.section` | `name`: Text | Fenster Akkordfolgen | Ein Songteil in der Liste (Klick wählt ihn). |
| `progression.from` | – | Fenster Akkordfolgen | Feld „Ab Takt“ des markierten Songteils (1 = Songanfang; „set“ mit der Taktnummer). |
| `trackfx.chain` | – | Fenster Spur-Effekte | Signalkette der Spur. |
| `trackfx.amp` | – | Fenster Spur-Effekte | Auswahl des Amps. |
| `trackfx.configuration` | – | Fenster Spur-Effekte | Auswahl der Amp-Konfiguration. |
| `trackfx.ir` | – | Fenster Spur-Effekte | Auswahl der Box/IR. |
| `trackfx.editor` | – | Fenster Spur-Effekte | Regler des gewählten Blocks. |
| `trackfx.active` | – | Fenster Spur-Effekte | Schalter „Effekte aktiv“. |
| `trackfx.fromLiveRig` | – | Fenster Spur-Effekte | Knopf „Live-Rig übernehmen“. |
| `trackfx.block` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, ampEq, geq, autoWah, chorus, delay, reverb | Fenster Spur-Effekte | Ein Block der Kette der Spur (Klick zeigt seine Regler, die Leuchte schaltet). |
| `trackfx.blockSwitch` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, geq, autoWah, chorus, delay, reverb | Fenster Spur-Effekte | Die Leuchte eines Blocks der Kette der Spur: schaltet ihn ein und aus. |
| `drumarr.sections` | – | Fenster Drum-Arrangement | Liste der Abschnitte. |
| `drumarr.groove` | – | Fenster Drum-Arrangement | Groove des Abschnitts. |
| `drumarr.fill` | – | Fenster Drum-Arrangement | Fill des Abschnitts. |
| `drumarr.fillEvery` | – | Fenster Drum-Arrangement | Wie oft der Fill kommt. |
| `drumarr.library` | – | Fenster Drum-Arrangement | Groove-Bibliothek. |
| `drumarr.style` | – | Fenster Drum-Arrangement | Stil-Filter der Bibliothek. |
| `drumarr.asGroove` | – | Fenster Drum-Arrangement | Knopf: Muster der Bibliothek als Groove übernehmen. |
| `drumarr.asFill` | – | Fenster Drum-Arrangement | Knopf: Muster der Bibliothek als Fill übernehmen. |
| `drumarr.close` | – | Fenster Drum-Arrangement | Knopf „Schließen“. |
| `drumarr.section` | `name`: Text | Fenster Drum-Arrangement | Ein Abschnitt in der Liste (Klick wählt ihn). |
| `drummachine.grid` | – | Fenster Drumcomputer | Raster der Schläge (Klick setzt oder löscht einen Schlag). |
| `drummachine.patterns` | – | Fenster Drumcomputer | Auswahl der Pattern A–H. |
| `drummachine.swing` | – | Fenster Drumcomputer | Swing. |
| `drummachine.humanise` | – | Fenster Drumcomputer | Knopf „Menschlich“. |
| `drummachine.source` | – | Fenster Drumcomputer | Klangquelle (Kit oder VST3-Instrument). |
| `drummachine.audition` | – | Fenster Drumcomputer | Pattern vorhören. |
| `drummachine.insert` | – | Fenster Drumcomputer | Pattern als Clip einfügen. |
| `drummachine.arrangement` | – | Fenster Drumcomputer | Knopf „Drum-Arrangement …“: öffnet den Editor der Abschnitte mit der Groove-Bibliothek. |
| `drummachine.more` | – | Fenster Drumcomputer | Auswahl „Weitere: …“: die Patterns nach H, etwa die Grooves des Songs aus dem Jam-Track. Nur sichtbar, wenn die Spur mehr als acht Patterns hat (Schlagzeug aus dem Jam-Track). |
| `pianoroll.grid` | – | Fenster Piano-Roll | Notenfläche (Klick setzt eine Note, ziehen verschiebt, rechter Rand ändert die Länge). |
| `pianoroll.velocity` | – | Fenster Piano-Roll | Anschlagstärken unter den Noten. |
| `pianoroll.snap` | – | Fenster Piano-Roll | Raster. |
| `pianoroll.quantize` | – | Fenster Piano-Roll | Knopf „Quantisieren“. |
| `pianoroll.instrument` | – | Fenster Piano-Roll | Instrument der Spur (öffnet das Instrument-Menü). |
| `organ.preset` | – | Fenster Orgel | Registrierung (fertige Einstellungen). |
| `organ.drawbars` | – | Fenster Orgel | Zugriegel der vollen Registrierung. |
| `organ.softDrawbars` | – | Fenster Orgel | Zugriegel der leisen Registrierung. |
| `organ.rotary` | – | Fenster Orgel | Leslie (Rotor). |
| `chain.end` | `end`: input, output | RIG | IN oder OUT der Signalkette: Klick öffnet sein Menü (OUT: Pegel der Kette in den Ausgang, Verbindungen). |
| `connections.level` | – | Fenster Verbindungen | Pegel der ersten Audio-Verbindung im Fenster „Verbindungen und Pegel“ (dB, −60 = aus; „set“ mit dB-Wert). Nur sichtbar, wenn das Fenster „Verbindungen und Pegel …“ eines Blocks offen ist (Rechtsklick auf den Block). |
| `rig.geq` | `control`: preset, 31, 63, 125, 250, 500, 1k, 2k, 4k, 8k, 16k | RIG, Block-Editor | Im Editor des GRAPHIC EQ: die Vorgaben (preset) oder der Schieber eines Bandes (dB, „set“ mit dB-Wert). |
| `pedal.model` | – | Fenster NAM-Pedal | Auswahl des Pedal-Modells (mitgelieferte und importierte Captures). |
| `pedal.on` | – | Fenster NAM-Pedal | Schalter ON des NAM-Pedals. |
| `menu.project.saveAll` | – | Menü Projekt | Eintrag „Projekt mit allen Dateien speichern unter …“. |
| `track.name` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Name der Spur im Spurkopf: Klick wählt die Spur (für ihr Kontextmenü und Tastenkürzel), Doppelklick benennt um. |
| `app.shortcuts` | – | Kopfzeile | Knopf Tastenkürzel (Übersicht aller Befehle, frei belegbar; auch F1). |
| `jamtrack.scopeChoice` | `scope`: chords, chordsDrums, all | Fenster Jam-Track | Ein Knopf des Umfangs: Nur Akkorde, Akkorde + Schlagzeug, Ganze Band bzw. Alle Flächen. |
| `jamtrack.block` | `block`: chords, drums, bass, guitars, organ, pad, subBass, shimmer, space | Fenster Jam-Track | Der Schalter eines Bausteins (Akkordfolge würfeln, Schlagzeug, E-Bass, Rhythmusgitarren, Orgel, Pad, Sub-Bass, Shimmer, Raum). Nur sichtbar, wenn der Baustein zum gewählten Stil gehört (Rock-Band: E-Bass, Rhythmusgitarren, Orgel; Sphärisch: Pad, Sub-Bass, Shimmer, Raum). |
| `jamtrack.more` | `block`: chords, drums, bass, guitars, organ, pad, subBass, shimmer, space | Fenster Jam-Track | Knopf „Anpassen“ eines Bausteins: klappt seine Einstellungen auf (jamtrack.option). Nur sichtbar, wenn der Baustein zum gewählten Stil gehört und Einstellungen hat. |
| `arrangement.keyTip` | – | ARRANGEMENT | Die Tonart an der Abspielposition mit dem Pentatonik-Tipp (Moll-Pentatonik derselben Töne, Bund auf der tiefen E-Saite); leuchtet beim Tonartwechsel während der Wiedergabe dreimal auf, Klick öffnet den Akkordfolgen-Editor. |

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
| `transport.metronome` | boolean | – | Das Metronom ist an. |
| `transport.countIn` | boolean | – | Der Vorzähler ist an. |
| `transport.loopRecording` | boolean | – | Aufnahme im Loop läuft (jede Runde wird ein Take). |
| `transport.signature` | text | – | Taktart, z. B. „4/4“. |
| `transport.loopStart` | number | – | Anfang des Loops als Takt (1 = erster Takt, mit Bruchteil); nichts ohne Loop. |
| `transport.loopBars` | number | – | Länge des Loops in Takten (mit Bruchteil); nichts ohne Loop. |
| `transport.loopSection` | text | – | Name des Songteils, mit dem sich der eingeschaltete Loop genau deckt; leer, wenn keiner. |
| `chords.text` | text | – | Die AKKORDE-Zeile als Text („1 G | 2 D | …“, Takt und Akkord): ändert sich mit jedem Akkord. |
| `sections.names` | text | – | Die Namen der Songteile in ihrer Reihenfolge, mit Komma getrennt. |
| `sections.progressions` | number | – | Anzahl verschiedener Akkordfolgen unter den Songteilen (leere zählen nicht). |
| `section.exists` | boolean | `name`: Text | Es gibt einen Songteil dieses Namens. |
| `section.filled` | boolean | `name`: Text | Es gibt einen Songteil dieses Namens, und er hat eine Akkordfolge. |
| `section.chords` | text | `name`: Text | Die Akkordfolge des Songteils („G | D | Em | C“); nichts, wenn es ihn nicht gibt. |
| `section.bars` | number | `name`: Text | Länge des Songteils in Takten; nichts, wenn es ihn nicht gibt. |
| `section.level` | number | `name`: Text | Dynamik des Songteils an seinem Anfang, 0 (kaum etwas) … 1 (volle Kraft); ohne Vorgabe 0,5. Menü: sehr leise 0,22, leise 0,42, mittel 0,6, laut 0,85, volle Kraft 1. |
| `tracks.linked` | number | – | Anzahl der Spuren, die den Akkorden oder Songteilen folgen (Jam-Track, nicht von Hand gelöst). |
| `tracks.muted` | number | – | Anzahl der stummen Spuren. |
| `tracks.soloed` | number | – | Anzahl der Spuren auf Solo. |
| `band.style` | text | – | Stil der Begleitung: „rock“ (Gitarren, Bass, Orgel), „atmosphere“ (Flächen, Synth-Bass) oder leer ohne Begleitspur. |
| `band.groove` | text | – | Stil der Grooves der ersten Drum-Spur aus dem Jam-Track (z. B. „Rock“); leer ohne. |
| `band.sound` | text | – | Kennzeichen aller Stil-Einstellungen der erzeugten Spuren (Stil, Lage, Färbung, Rhythmus, Grooves): ändert sich, wenn ein Stil geändert oder neu gewürfelt wird. |
| `clips.count` | number | `kind`: all, audio, midi, drum | Anzahl der Clips im Projekt (audio: Aufnahmen und Importe, midi: MIDI-Clips, drum: Pattern-Clips). |
| `arrangement.zoom` | number | – | Zoom der Spurfläche in Punkten pro Sekunde (größer = näher heran). |
| `export.scope` | choice: song, loop, custom | – | Was exportiert wird: der ganze Song, der Loop-Bereich oder ein eigener Bereich. |
| `project.name` | text | – | Name der Projektdatei ohne Endung; leer, wenn das Projekt keine Datei hat. |
| `system.midiInput` | boolean | – | Ein MIDI-Eingang (Keyboard) ist angeschlossen. |
| `track.volume` | number | `track`: Spurauswahl | Lautstärke der Spur in dB (0 = unverändert). |
| `track.pan` | number | `track`: Spurauswahl | Panorama der Spur, −1 (links) … 1 (rechts). |
| `track.soloed` | boolean | `track`: Spurauswahl | Die Spur ist auf Solo. |
| `track.follows` | boolean | `track`: Spurauswahl | Die Spur folgt den Akkorden oder Songteilen (Jam-Track, nicht von Hand gelöst). |
| `track.fx.active` | boolean | `track`: Spurauswahl | Die Effekte der Spur sind aktiv (Spur-FX). |
| `track.fx.state` | text | `track`: Spurauswahl | Kennzeichen der Effektkette der Spur: ändert sich mit jeder Einstellung im Fenster Spur-Effekte. |
| `track.fx.blockOn` | boolean | `track`: Spurauswahl; `block`: pitch, compressor, wah, drive, pedal, amp, ir, geq, autoWah, chorus, delay, reverb | Ein Block der Effektkette der Spur ist eingeschaltet (z. B. reverb für eine Hall-Return-Spur). |
| `track.fx.plugin` | boolean | `track`: Spurauswahl; `name`: Text | In der Effektkette der Spur steht ein VST3-Plugin dieses Namens. |
| `track.activeTakes` | text | `track`: Spurauswahl | Die gewählten Takes der Clips mit Takes, von links nach rechts („2,1“); leer ohne Takes. |
| `track.takeVariety` | number | `track`: Spurauswahl | Wie viele verschiedene Takes in den Clips der Spur gewählt sind (2 = aus zwei Durchgängen zusammengesetzt). |
| `track.longestFade` | number | `track`: Spurauswahl | Längster Fade (Ein- oder Ausblenden) eines Clips der Spur in Millisekunden; Loop-Aufnahmen bringen 3 ms mit. |
| `track.clipLayout` | text | `track`: Spurauswahl | Lage und Länge aller Clips der Spur: ändert sich beim Verschieben, Kürzen, Strecken und Teilen. |
| `track.maxStretch` | number | `track`: Spurauswahl | Stärkste Streckung eines Audio-Clips der Spur (1 = Original, 1,25 = ein Viertel langsamer). |
| `track.noteCount` | number | `track`: Spurauswahl | Anzahl der Noten in den MIDI-Clips der Spur. |
| `track.notes` | text | `track`: Spurauswahl | Die Noten der MIDI-Clips der Spur: ändert sich beim Setzen, Verschieben, Verlängern, Quantisieren und mit der Anschlagstärke. |
| `track.instrument` | text | `track`: Spurauswahl | Instrument einer MIDI- oder Drum-Spur: synth, organ, guitar, builtin (eingebautes Schlagzeug), kit oder vst3; nichts bei Audiospuren. |
| `track.sound` | text | `track`: Spurauswahl | Kennzeichen der Instrument-Einstellungen (Instrument, Klang, Kit, Zugriegel …): ändert sich mit jeder Wahl. |
| `track.drawbars` | text | `track`: Spurauswahl | Zugriegel der Orgel (volle Registrierung, neun Ziffern 0–8); nichts ohne Orgel. |
| `track.drumSections` | text | `track`: Spurauswahl | Die Abschnitte des Drum-Arrangements („Name=Groove/Fill/alle n Takte; …“): ändert sich mit jedem Groove, Fill und Abschnitt. |
| `track.drumGroove` | text | `track`: Spurauswahl; `name`: Text | Groove (Name des Patterns) eines Abschnitts im Drum-Arrangement; leer = Pause; nichts ohne den Abschnitt. |
| `track.drumFillEvery` | number | `track`: Spurauswahl; `name`: Text | Fill eines Abschnitts im Drum-Arrangement: alle n Takte; 0 = nur im letzten Takt, −1 = kein Fill; nichts ohne den Abschnitt. |
| `track.patterns` | text | `track`: Spurauswahl | Kennzeichen der Pattern einer Drum-Spur (Schläge, Länge, Swing): ändert sich mit jedem gesetzten Schlag. |
| `track.humanise` | boolean | `track`: Spurauswahl | Die Drum-Spur spielt „Menschlich“ (kleine Schwankungen in Zeit und Stärke). |
| `rig.side` | number | – | Anzahl der Blöcke neben der Kette (untere Reihe: Plugins, Instrumente, MIDI-Werkzeuge). |
| `rig.link` | boolean | `from`: Text; `to`: Text | Es gibt eine zusätzliche Audio-Verbindung (Kurve) von einem Block zu einem anderen; nichts, wenn es einen der beiden nicht gibt. |
| `rig.chainLevel` | number | – | Pegel der Kette in den Ausgang in dB (0 = normal, −60 = aus: nur die Verbindungen sind zu hören). |
| `rig.routing` | text | – | Kennzeichen der Signalwege: Blöcke neben der Kette, alle Verbindungen mit ihrem Pegel, Pegel der Kette. Ändert sich mit jeder Verbindung und jedem Pegel. |
| `clips.selected` | number | – | Anzahl der ausgewählten Clips im Arrangement. |
| `track.clipProps` | text | `track`: Spurauswahl | Kennzeichen der Clip-Eigenschaften der Spur (Gain, Transponieren, Time-Stretch jedes Clips): ändert sich mit jeder Änderung in den Clip-Eigenschaften. |
| `tracks.frozen` | number | – | Anzahl der eingefrorenen Spuren (spielen eine fertige Datei statt Instrument und Effekten). |
| `key.mode` | choice: ionian, dorian, phrygian, lydian, mixolydian, aeolian, locrian, harmonicMinor, melodicMinor, none | – | Die Tonart (Modus) an der Abspielposition, wie sie über den Spuren steht; none, wenn die Songteile keine nennen. |
| `key.name` | text | – | Die Tonart an der Abspielposition als Text, z. B. „D Dorisch“; leer, wenn die Songteile keine nennen. |
| `song.keys` | number | – | Wie viele verschiedene Tonarten die Songteile nennen (2 oder mehr: der Song wechselt die Tonart). |

## Aktionen

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `view` | `view`: rig, arrangement, library | Ansicht wechseln. |
| `openWindow` | `window`: jamTrack, progressionEditor, drumArrangement, drumMachine, trackFx, pianoRoll, organ | Fenster im Arrangement öffnen (Spur-FX: ausgewählte Audiospur, sonst erste Audiospur, sonst ausgewählte Spur – für eine bestimmte Spur besser auf ihr FX klicken; Piano-Roll: erster MIDI-Clip der ausgewählten bzw. ersten MIDI-Spur; Orgel: ausgewählte bzw. erste MIDI-Spur mit Orgel). |
| `closeWindow` | `window`: jamTrack, progressionEditor, drumArrangement, drumMachine, trackFx, pianoRoll, organ, settings | Fenster schließen (settings: die Einstellungen mit der Plugin-Verwaltung). |
| `openBlock` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, ampEq, geq, autoWah, chorus, delay, reverb | Regler eines Kettenblocks öffnen (wechselt ins RIG). |
| `openMenu` | `menu`: addTrack, export, project, trackHeader, clip | Menü öffnen, wenn noch keines offen ist (trackHeader: Kontextmenü der ausgewählten Spur, sonst der ersten; eine Spur wählt man mit einem Klick auf ihren Spurkopf). |
| `openPluginManager` | – | Plugin-Verwaltung öffnen (Einstellungen, Seite Plugins). |
| `showExtras` | – | Den Ordner mit den Beigaben des Tutorials (Feld „extras“) im Dateimanager zeigen; nur in einer Datei mit Beigaben. Bei --tutorial-verify und --tutorial-preview werden sie nur bereitgestellt. |
| `showWholeSong` | – | Das ganze Projekt in die Spurfläche einpassen (wie die Lupe „Alles zeigen“; ändert nur die Ansicht). |
| `showOnlyAmpsWithConfigurations` | – | Die Amp-Auswahl im RIG bietet nur Amps mit mehreren Konfigurationen an (und den gewählten), damit ein Ziel „andere Konfiguration“ mit jedem Amp lösbar ist. Gilt bis zum Ende des Tutorials. |
| `hideLibraryLikeExtras` | – | Blendet Einträge der Bibliothek (Listen und Auswahlfelder im RIG) aus, deren Datei einer Beigabe des Tutorials gleicht, bis der Nutzer diese Datei importiert: Dann kommt der Eintrag wieder, statt dass ein zweiter entsteht. Gilt bis zum Ende des Tutorials; nur in einer Datei mit Beigaben. |
| `openChainMenu` | `block`: Text | Das Kontextmenü eines Blocks der Signalkette öffnen, wie ein Rechtsklick (wechselt ins RIG). |

## Ereignisse

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `sound.savedAs` | – | Sound unter neuem Namen gespeichert. |
| `sound.ab` | – | A/B gewechselt. |
| `rig.parameter` | – | Ein Regler im Block-Editor wurde geändert. |
| `freeLoop` | – | Die freie Aufnahme hat ihren Loop geschlossen. |
| `window.opened` | `window`: trackFx, pianoRoll, jamTrack, progressionEditor, drumArrangement, drumMachine, organ, shortcuts | Ein Fenster wurde geöffnet. |
| `export.done` | `export`: mix, stems, track, midi | Ein Export ist fertig geschrieben. |
| `rig.blockParameter` | `block`: pitch, compressor, wah, drive, pedal, amp, ampEq, ir, geq, autoWah, chorus, delay, reverb | Ein Regler eines eingebauten Blocks wurde mit der Maus verändert (Block-Editor oder Amp-Karte). |
| `rig.blockMoved` | – | Ein Block wurde an eine andere Stelle der Kette gezogen. |
| `sound.loaded` | `kind`: own, rig | Ein Sound wurde aus der Auswahl geladen: ein eigener oder ein Werks-Sound (komplettes Rig). |
| `plugins.added` | – | Die Plugin-Suche hat ein neues VST3-Plugin gefunden (Import, Ordner oder Alle neu suchen). |
| `library.imported` | `list`: models, irs | Dateien wurden in eine Liste der Bibliothek importiert (Dialog, Ordner oder Ablegen). |
| `library.importedFolder` | – | Ein ganzer Ordner wurde in die Bibliothek importiert. |
| `library.renamed` | `list`: models, irs | Ein Eintrag der Bibliothek wurde umbenannt. |
| `library.tagged` | `list`: models, irs | Die Tags eines Eintrags der Bibliothek wurden geändert. |
| `transport.started` | – | Wiedergabe oder Aufnahme hat begonnen, gleich wie (Play, Leertaste, REC). |
| `transport.stopped` | – | Wiedergabe oder Aufnahme ist angehalten. |
| `loop.counted` | – | Hinter „zählt als“ wurde eine Taktzahl gewählt; das Tempo ist angepasst. |
| `clip.edited` | `edit`: move, trim, stretch, fade | Ein Clip wurde mit der Maus bearbeitet (Ziehen beendet); stretch auch über „Time-Stretch (%)“ der Clip-Eigenschaften. |
| `track.solo` | – | Solo einer Spur wurde umgeschaltet. |
| `pianoRoll.quantized` | – | In der Piano-Roll wurde quantisiert. |
| `project.saved` | – | Das Projekt wurde gespeichert (auch unter neuem Namen). |
| `project.savedAs` | – | Das Projekt wurde unter einem neuen Namen gespeichert. |
| `import.done` | – | Ein Import ist fertig: die Datei liegt als Clip im Projekt. |
| `rig.pluginParameter` | `name`: Text | Im Fenster eines VST3-Blocks der Kette wurde etwas verstellt: ein Regler, ein Preset oder der eigene Aufbau des Plugins. |
| `project.opened` | – | Ein Projekt wurde über „Projekt öffnen …“ geöffnet. |
| `key.changed` | – | Beim Abspielen hat die Tonart gewechselt: Die Anzeige über den Spuren zeigt die neue und leuchtet dreimal auf. |
