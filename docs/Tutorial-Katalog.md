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
| `arrangement.zoomIn` | – | ARRANGEMENT | Hineinzoomen (Lupe +). |
| `arrangement.zoomOut` | – | ARRANGEMENT | Herauszoomen (Lupe −). |
| `arrangement.zoomFit` | – | ARRANGEMENT | Alles zeigen. |
| `arrangement.loopLane` | – | ARRANGEMENT | Loop-Spur über den Spuren: ziehen setzt den Loop, Doppelklick legt ihn auf den Songteil darunter. |
| `loopLane.section` | `name`: Text | ARRANGEMENT | Die Loop-Spur über einem Songteil: Doppelklick legt den Loop genau auf diesen Teil. |
| `loopBar.count` | `bars`: 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 | ARRANGEMENT, Loop-Leiste | Eine Taktzahl hinter „zählt als“: Der Loop zählt so viele Takte, das Tempo folgt. Nur sichtbar, wenn eine freie Aufnahme ihren Loop geschlossen hat (nur sinnvolle Taktzahlen stehen da). |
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
| `menu.instrument.organ` | – | Instrument-Menü einer MIDI-Spur | Eintrag „Zugriegel, Leslie und Zerre einstellen …“: Orgel wählen und ihren Editor öffnen. Nur sichtbar, wenn das Instrument-Menü einer MIDI-Spur offen ist (Knopf mit der Tastatur im Spurkopf oder in der Piano-Roll). |
| `track.pan` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Panorama. |
| `track.lane` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Die Spur in der Spurfläche (Doppelklick in eine leere MIDI-Spur legt einen Clip an). |
| `track.instrument` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Instrument einer MIDI-Spur (öffnet das Instrument-Menü). |
| `track.drums` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Drumcomputer einer Drum-Spur öffnen. |
| `track.follow` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Plakette AKKORDE/SONGTEILE einer erzeugten Spur: Klick ändert den Stil. Nur sichtbar, wenn die Spur den Akkorden oder Songteilen folgt (Jam-Track). |
| `track.thaw` | `track`: Spurauswahl | ARRANGEMENT, Spurkopf | Schneeflocke einer eingefrorenen Spur: Klick taut sie auf. Nur sichtbar, wenn die Spur eingefroren ist. |
| `track.clip` | `track`: Spurauswahl | ARRANGEMENT, SpurflÃ¤che | Ein Clip der Spur: der ausgewählte, sonst der erste sichtbare. Ecken oben: Fades, Ränder: kürzen. Nur sichtbar, wenn die Spur einen sichtbaren Clip hat. |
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
| `pianoroll.grid` | – | Fenster Piano-Roll | Notenfläche (Klick setzt eine Note, ziehen verschiebt, rechter Rand ändert die Länge). |
| `pianoroll.velocity` | – | Fenster Piano-Roll | Anschlagstärken unter den Noten. |
| `pianoroll.snap` | – | Fenster Piano-Roll | Raster. |
| `pianoroll.quantize` | – | Fenster Piano-Roll | Knopf „Quantisieren“. |
| `pianoroll.instrument` | – | Fenster Piano-Roll | Instrument der Spur (öffnet das Instrument-Menü). |
| `organ.preset` | – | Fenster Orgel | Registrierung (fertige Einstellungen). |
| `organ.drawbars` | – | Fenster Orgel | Zugriegel der vollen Registrierung. |
| `organ.softDrawbars` | – | Fenster Orgel | Zugriegel der leisen Registrierung. |
| `organ.rotary` | – | Fenster Orgel | Leslie (Rotor). |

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

## Aktionen

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `view` | `view`: rig, arrangement, library | Ansicht wechseln. |
| `openWindow` | `window`: jamTrack, progressionEditor, drumArrangement, drumMachine, trackFx, pianoRoll, organ | Fenster im Arrangement öffnen (Spur-FX: ausgewählte Audiospur, sonst erste Audiospur, sonst ausgewählte Spur – für eine bestimmte Spur besser auf ihr FX klicken; Piano-Roll: erster MIDI-Clip der ausgewählten bzw. ersten MIDI-Spur; Orgel: ausgewählte bzw. erste MIDI-Spur mit Orgel). |
| `closeWindow` | `window`: jamTrack, progressionEditor, drumArrangement, drumMachine, trackFx, pianoRoll, organ | Fenster schließen. |
| `openBlock` | `block`: pitch, compressor, wah, drive, pedal, amp, ir, ampEq, geq, autoWah, chorus, delay, reverb | Regler eines Kettenblocks öffnen (wechselt ins RIG). |
| `openMenu` | `menu`: addTrack, export, project | Menü öffnen, wenn noch keines offen ist. |
| `showExtras` | – | Den Ordner mit den Beigaben des Tutorials (Feld „extras“) im Dateimanager zeigen; nur in einer Datei mit Beigaben. Bei --tutorial-verify und --tutorial-preview werden sie nur bereitgestellt. |
| `showWholeSong` | – | Das ganze Projekt in die Spurfläche einpassen (wie die Lupe „Alles zeigen“; ändert nur die Ansicht). |

## Ereignisse

| Id | Schlüssel | Beschreibung |
|---|---|---|
| `sound.savedAs` | – | Sound unter neuem Namen gespeichert. |
| `sound.ab` | – | A/B gewechselt. |
| `rig.parameter` | – | Ein Regler im Block-Editor wurde geändert. |
| `freeLoop` | – | Die freie Aufnahme hat ihren Loop geschlossen. |
| `window.opened` | `window`: trackFx, pianoRoll, jamTrack, progressionEditor, drumArrangement, drumMachine, organ | Ein Fenster wurde geöffnet. |
| `export.done` | `export`: mix, stems, track, midi | Ein Export ist fertig geschrieben. |
| `transport.started` | – | Wiedergabe oder Aufnahme hat begonnen, gleich wie (Play, Leertaste, REC). |
| `transport.stopped` | – | Wiedergabe oder Aufnahme ist angehalten. |
| `loop.counted` | – | Hinter „zählt als“ wurde eine Taktzahl gewählt; das Tempo ist angepasst. |
| `clip.edited` | `edit`: move, trim, stretch, fade | Ein Clip wurde mit der Maus bearbeitet (Ziehen beendet). |
| `track.solo` | – | Solo einer Spur wurde umgeschaltet. |
| `pianoRoll.quantized` | – | In der Piano-Roll wurde quantisiert. |
| `project.saved` | – | Das Projekt wurde gespeichert (auch unter neuem Namen). |
| `project.savedAs` | – | Das Projekt wurde unter einem neuen Namen gespeichert. |
| `import.done` | – | Ein Import ist fertig: die Datei liegt als Clip im Projekt. |
