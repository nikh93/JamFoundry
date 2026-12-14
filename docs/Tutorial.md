# Tutorials: Aufbau und Erweiterung

Tutorials sind JSON-Dateien im **Format 1**, genau beschrieben in `docs/Tutorial-Format.md`.
Diese Seite beschreibt die Seite der App: wie Dateien geladen und ausgeführt werden und wie man
der Datei neue Anker, Abfragen, Aktionen und Ereignisse zur Verfügung stellt.

- Mitgelieferte Tutorials: `resources/tutorials/rundgang.tutorial.json` und `resources/tutorials/<id>/<id>.tutorial.json`
  (die 20 Tutorials des Quest-Plans, davon 6 im Kapitel „Weiterführend“, mit Medien, Beigaben und
  Übungsprojekten im selben Ordner).
- Vertrag für Autoren: `docs/Tutorial-Format.md`, dazu erzeugt `docs/tutorial-1.schema.json` und
  `docs/Tutorial-Katalog.md`.
- Quest-Plan (welche Tutorials es gibt und warum sie so aufgebaut sind): `docs/Tutorial-Quest-Plan.md`.
- Übungsprojekte neu erzeugen: `--tutorial-build-projects` (siehe „Ausprobieren und prüfen“); Audio der
  Tutorials: Konsolenziel `TutorialMedia` (`tests/TutorialMedia.cpp`).

**Grundregel:** Ein Tutorial ändert nie Projekt- oder Sound-Daten. Aktionen navigieren nur:
Ansicht wechseln, Fenster, Menüs und Block-Editoren öffnen oder schließen.

## Dateien (`src/ui/tutorial/`, Namespace `tutorial`)

| Datei | Inhalt |
|---|---|
| `Catalog.h` | Was Dateien benutzen dürfen: Anker, Abfragen, Aktionen, Ereignisse mit ihren Schlüsseln. Einzige Quelle für Loader, Schema und Katalog-Doku. |
| `TutorialFormat.h` | `parseTutorial`, `loadTutorial` (JSON → `Tutorial` + Befunde mit JSON-Pointer), `tutorialSchema()`, `tutorialReference()`, `checkReport()` |
| `TutorialManager.h` | Ordner durchsuchen, Ersetzen nach `id`, fehlerhafte Dateien, von Hand geöffnete Dateien, Fortschritt (`tutorial-progress.json`) |
| `TutorialModel.h` | Laufzeitmodell (`Tutorial`, `Goal`, `Hint`, `Condition`), `Probe` (Lesesicht auf die App), `Context`, Spurauswahl und Merker |
| `Guide.h` | `Guide` (Ziele, Tipps, Merker) und `Walkthrough` (Vorführung als Zustandsautomat); ohne Oberfläche |
| `Anchors.h` | Registry der Anker (Bauteile, gezeichnete Flächen, Menüeinträge) und Aktionen; Ereignisse mit `tutorial::post` |
| `Spotlight.h` | Schleier, Ring und Sprechblase über dem Fenster des Ankers |
| `TutorialSidebar.h` | Sidebar rechts (angedockt oder schwebend, einklappbar) |
| `Markup.h`, `RichText.h`, `GifDecoder.h` | Auszeichnung der Texte (Prüfung ohne Oberfläche), ihr Satz für Sidebar und Sprechblase, GIF-Dekoder |
| `TutorialHost.h` | Verbindung zur App, gehört `MainComponent`: Takt, Anstöße, Pause bei Dialogen, Hinweise, Hörbeispiele; meldet über `onProgress` und `onEnded` |
| `TutorialPackage.h` | Pakete (`<autor>.<id>.tutorial.zip` oder Tutorial-Datei mit Ordner): `readPackages` (entpacken, jedes Tutorial prüfen, Dateiliste; ein Archiv kann mehrere Tutorials und ein `package.json` enthalten), `writePackages`, `importPlan`, `installPackages` (ganz oder gar nicht) nach `tutorials/<autor>.<id>/`, `removeInstalled`, `provideExtras` (Beigaben in einen Ordner kopieren); ohne Oberfläche |
| `UsageLog.h` | Nutzungsprotokoll `tutorial-log.jsonl` im Einstellungsordner (JSON-Zeilen, höchstens 512 KB); kommt in den Problembericht |
| `src/ui/MainComponentTutorials.cpp` | Die App-Seite: Anker und Aktionen des Hauptfensters, Menü, Import und Entfernen (`importTutorials`, auch für abgelegte Dateien und das Startargument), Übung, Handbuch-Fenster, Angebot nach der Einrichtung, Neu laden, `--tutorial-preview`, `--tutorial-anchors`, `--tutorial-verify`, `--tutorial-build-projects` |

Ablauf: `MainComponent::startTutorial(id)` → `TutorialManager::load` → bei Fehlern Dialog mit den
Befunden; sonst Voraussetzungen prüfen → laufendes Tutorial beenden → `enterPractice` (Projekt und
Sound des Nutzers sichern, Übung öffnen) → `TutorialHost::start(tutorial, bereitsErreicht)`.
`onEnded` → `tutorialEnded` fragt nach der Rückkehr (`leavePractice`). Der Destruktor von
`MainComponent` speichert statt der Übung Projekt und Sound des Nutzers für den nächsten Start.

Der Loader ist streng und hat keine stillen Standardwerte. Was er liest, ist im Laufzeitmodell
immer eindeutig. Die Sprache der Datei (`baseline`, `requires`, `steps`, `say`) weicht nur in
diesen Namen vom C++ ab: `beginsWhenCurrent`, `needs`, `walkthrough`, `caption`.

## Den Katalog erweitern

Alles, was eine Datei nennen darf, steht in `Catalog::Catalog()` (`Catalog.cpp`). Ein neuer
Eintrag ändert das Format nicht. Danach:
1. `JamFoundry --tutorial-schema=docs` laufen lassen;
2. die beiden erzeugten Dateien mit einchecken (ein Test vergleicht sie mit dem Katalog).

### Anker

0. `Catalog::revision` um eins erhöhen (Dateien, die den Eintrag nutzen, nennen sie in `catalog`).
1. Eintrag im Katalog mit Id, Ort, Beschreibung, Weg (`route`) und höchstens einem Schlüssel:

   ```cpp
   add("arrangement.record", "ARRANGEMENT", text("REC."), toArrangement);
   add("chain.block", "RIG", text("Ein Block …"), toRig, { choiceKey("block", blocks(), text("Welcher Block.")) });
   ```

   Der Weg sind Aktionen, die den Anker auf den Bildschirm bringen. Sie laufen nur, wenn er fehlt.

2. Das Bauteil registriert den Anker unter derselben Id, meist im Konstruktor. Der Eintrag
   verschwindet von allein, wenn das Bauteil zerstört wird (SafePointer).

   ```cpp
   tutorial::anchors().add("arrangement.record", recordButton);
   // Ein Bauteil je Schlüsselwert (z. B. je Spur):
   tutorial::anchors().add("track.arm", arm, trackId.toString());
   // Gezeichnete Flächen: Provider liefert das Rechteck zum Schlüsselwert in Koordinaten des Bauteils.
   tutorial::anchors().add("chain.block", chainStrip, [this](const juce::String& block) { … });
   // Menüeinträge: Id und Anfang des Eintragstexts (exact = ganzer Text bis zum Tab).
   tutorial::anchors().addMenuItem("menu.project.save", *this, text("Speichern"), true);
   ```

   Gibt es dieselbe Id mit demselben Schlüssel mehrfach, gilt die zuletzt registrierte, die
   sichtbar ist.

3. Für `--tutorial-anchors`: Anker mit Textschlüssel nennen `examples` (Werte, die das Prüfprojekt
   hat: Songteile Intro/Strophe/Refrain auf Akkord- und Drum-Spur), Spuranker `trackKinds` (Arten,
   auf deren erster Spur er da sein muss; Standard `audio`). Anker mit `shownWhen` werden nur
   gemeldet, nicht verlangt.

Eindeutig wird ein Anker so: Eine Id meint eine Rolle, der Schlüssel genau ein Exemplar.
Spuren werden über ihre Uuid registriert; die Datei wählt sie über eine Spurauswahl, die
`Context::concreteAnchor` zur Laufzeit in `track.arm/<uuid>` übersetzt.

### Abfragen

```cpp
query("transport.tempo", ValueType::number, text("Tempo in BPM."),
      [](const Context& c, const Selection&) { return juce::var(c.arrangement().bpm); });
```

- Der Typ legt fest, welche Vergleiche und Werte die Datei schreiben darf.
- `read` gibt einen leeren `var` zurück, wenn das Subjekt fehlt (z. B. eine Spur); dann gilt
  kein Vergleich.
- Fehlt der `Probe` dafür ein Wert, bekommt sie eine neue virtuelle Methode (mit neutralem
  Standard für Tests), die `AppProbe` in `TutorialHost.cpp` liefert.

### Aktionen

- Katalog: `ActionSpec` mit Verb und Präfix. Zur Laufzeit wird daraus `verb:präfix+wert`, z. B.
  `openBlock` mit `block: drive` → `open:block:drive`.
- Ausgeführt wird über `tutorial::actions().add(verb, *this, handler)`. Das registriert
  `MainComponent` (`view`, `open:block:…`) bzw. `ArrangementView` (`open`, `close`, `menu`). Der
  Handler gibt `true` zurück, wenn er das Argument kennt.

### Ereignisse

Was sich nicht am Zustand ablesen lässt, meldet das Bauteil mit `tutorial::post("id")` bzw.
`tutorial::post("id:wert")` bei Ereignissen mit Schlüssel. Läuft kein Tutorial, tut der Aufruf nichts.

| Ereignis | Stelle |
|---|---|
| `sound.savedAs`, `sound.ab`, `rig.parameter` | `MainComponent` (Sound-Leiste, Block-Editor) |
| `rig.blockParameter:<block>` | `MainComponent`: Karten des Block-Editors (welcher Block, aus dem Vergleich von `tutorial::blockSettings` vorher/nachher), PITCH, GRAPHIC EQ, Regler der Amp-Karte (`amp`, `ampEq`) |
| `rig.blockMoved` | `MainComponent::applyLayout`: dieselben Blöcke der Kette in anderer Reihenfolge |
| `rig.pluginParameter:<Name>` | Fenster eines VST3-Blocks der Kette (`chainblocks::openPluginWindow`, Rückruf aus `MainComponent::openPluginEditor`): Parameter, Preset oder eigener Zustand des Plugins geändert, solange das Fenster offen ist; höchstens fünfmal je Sekunde, die ersten 0,6 s nach dem Öffnen zählen nicht |
| `sound.loaded:<own\|rig>` | Sound-Auswahl: eigener Sound (`onLoad`), Werks-Sound (`loadRig`) |
| `plugins.added` | `MainComponent::scanPlugins`: nach einer Suche kennt der Katalog ein Plugin mehr (Import, Ordner, Alle neu suchen) |
| `library.imported:<models\|irs>`, `library.importedFolder` | `MainComponent::importModels` (Dialog, Ordner, Ablegen, Import-Eintrag der Auswahlfelder) |
| `library.renamed:<list>`, `library.tagged:<list>` | Rückrufe der `LibraryBrowser` in `MainComponent` |
| `freeLoop` | freie Aufnahme schließt ihren Loop |
| `window.opened:<window>` | `open*`-Methoden in `ArrangementView`; `shortcuts` in `MainComponent::showShortcuts` |
| `export.done:<mix\|stems\|track\|midi>` | Export fertig geschrieben |
| `window.opened:organ` | `MainComponent::openOrganEditor` |
| `transport.started`, `transport.stopped` | Timer von `ArrangementView` (Wechsel von `isPlaying`) |
| `key.changed` | Timer von `ArrangementView`: Die Tonart-Anzeige (`KeyTipDisplay`) zeigt während der Wiedergabe eine andere Tonart und leuchtet auf |
| `loop.counted` | `LoopBar` („zählt als“, Tempo angepasst) |
| `clip.edited:<move\|trim\|stretch\|fade>` | `TimelineComponent::mouseUp` (Ziehen beendet); `stretch` auch beim OK der Clip-Eigenschaften |
| `track.solo` | SOLO im Spurkopf |
| `pianoRoll.quantized` | `PianoRollComponent::quantizeSelected` |
| `project.saved`, `project.savedAs` | `ArrangementView::saveProject` |
| `project.opened` | `ArrangementView::openProject` (nur bei Erfolg) |
| `import.done` | `ArrangementController::onImported` (Clip nach dem Laden eingefügt) |

## Startzustand: Projekt mit Sound und Ansicht

- `ArrangementController::setSessionHooks`: `save()` hängt den Baum `Session` an die
  Projektdatei, `openProject()` gibt ihn danach zurück (ungültig bei älteren Projekten).
- `MainComponent::captureProjectSession`: `Sound` (SoundState samt `namFile`/`irFile` und bei
  mitgelieferten Modellen `namShipped`/`irShipped` relativ zu `resources/`), `View` (`view`) und
  `ArrangementView::projectView()` (Position, Zoom, Scrollposition, Spurhöhe, Raster, Auswahl).
- `restoreProjectSession` je nach `sessionRestore`: `normal` lädt Sound und Arrangement-Ansicht,
  `startup` nur die Arrangement-Ansicht (der Sound vom Beenden bleibt), `tutorial` zusätzlich die
  Ansicht (Rig, Arrangement, Bibliothek). `soundFromProject` findet Modelle über Id, mitgelieferte
  Datei oder gespeicherten Pfad.
- Die Bibliotheks-Ids der Modelle sind je Rechner anders. `captureProjectSession` schreibt darum
  `Models` (je Id der Spur-Effekte und der `RecordedSound`s: Datei, bei mitgelieferten `shipped`);
  `ArrangementController::onOpening` ruft vor dem Lesen `localiseProjectModels`, das unbekannte
  Ids durch die hiesigen derselben Datei ersetzt (und den `soundKey` der Aufnahmen mitführt, damit
  sie sich unverändert wieder einfrieren lassen).
- `checkProjectSound` (4 Hz und vor jedem Autosave) markiert das Projekt als ungespeichert, wenn
  sich der Sound geändert hat.
- `enterPractice` merkt sich den Sound des Nutzers immer, sobald sich Projekt oder Sound ändern, und
  setzt ihn beim Verlassen zurück.

## Beigaben

- Katalog 4: `hideLibraryLikeExtras` (`hide:libraryLikeExtras`) blendet in beiden Bibliotheken die
  Einträge aus, deren Inhalt einer Beigabe gleicht (`MainComponent::hideLibraryItemsLikeExtras`,
  Filter `hiddenLibraryItems`, `LibraryBrowser::hides`). `importModels` zeigt importierte wieder und
  merkt sie in `tutorial-practice/<id>.revealed`, damit sie beim Fortsetzen sichtbar bleiben.
  `endTutorialViewFilters` stellt am Ende Namen und Tags wieder her. Dazu
  `showOnlyAmpsWithConfigurations` (`filter:ampsWithConfigurations`, nur Amps mit mehreren
  Konfigurationen in der Amp-Auswahl).
- `ModelFolder::identicalItem` findet beim Import einen Eintrag mit gleichem Inhalt; dann gibt es
  keine Kopie und keinen neuen Eintrag.

Dateien, die der Nutzer selbst importieren soll (`extras`, Spezifikation: `docs/Tutorial-Format.md`, 13a):
- Modell: `Tutorial::extras` (`Extra`: Datei, Beschriftung), `Goal::extras` (Indizes darauf). Der Loader
  liest `extras` vor `prepare` und den Zielen, damit diese sie nennen können; `showExtras` ohne Beigaben
  ist ein Fehler.
- `provideExtras` (`TutorialPackage.h`) kopiert flach nach Dateinamen; gleicher Inhalt bleibt liegen.
  `namedFiles` zählt die Beigaben mit, also nehmen Pakete sie mit.
- `MainComponent::tutorialExtrasFolder` (`Dokumente/JamFoundry/Tutorial-Dateien/<autor>.<id>`, bei
  `--tutorial-verify` und `--tutorial-preview` über `tutorialExtrasRoot` im Ausgabeordner),
  `provideTutorialExtras` (in `launchTutorial` und vor Vorschau und Prüfung), `showTutorialExtra`
  (kopiert erneut, dann `revealToUser` bzw. den Ordner öffnen; bei `tutorialPreviewRunning` nur kopieren).
- Die Aktion `show:extras` registriert `MainComponent`; die Knöpfe der Sidebar (`onExtra`) gehen über
  `TutorialHost::showExtra`.

## Aufnahmen der Übung behalten

- `ArrangementController::onRecorded` legt in der Übung die Marke `recorded` an (Audio, Loop, MIDI).
- `tutorialEnded` fragt bei einem fertigen Tutorial mit Marke und Clips `offerKeepingPractice`
  („Projekt speichern?“, `saveAs` mit allen Dateien), danach `askLeavingPractice`.
  `PracticeReturn::keptAs` merkt das gespeicherte Projekt, damit „Zurück“ auch von dort zurückführt.

## Tastennamen je Plattform

- `src/ui/shortcuts/KeyNames.h`: `keys::platform()` (Mac oder PC, einmal erkannt),
  `keys::localise` für Fließtext (Markup, Tooltips, Menüs), `describeKey` und `KeyCombo::caps`
  schreiben auf dem Mac Symbole in Apples Reihenfolge (⌃⌥⇧⌘). Tests setzen die Plattform mit
  `setPlatformForTesting`.

## Fortsetzen, Neu beginnen, Rücksprung

- `Progress` trägt den ganzen Durchgang (`skipped`, `added`, `currentGoal`, `tips`, `projectPath`);
  `progressToVar`/`progressFromVar` (`Checkpoints.h`) schreiben und lesen ihn, für das `run` der
  Fortschrittsdatei wie für die Rücksprungpunkte. `Probe::projectPath()` liefert den Pfad der
  Projektdatei (stabil über Neustarts, anders als `projectIdentity`).
- `TutorialManager::resumeOffer`/`setResumeOffer`/`clearResumeOffer`: das Feld `resume` der
  Fortschrittsdatei; `MainComponent::offerTutorialResume` fragt nach dem Intro.
- `MainComponent::startTutorial` prüft Übungsdatei und Projektpfad (Frage „Dieses Projekt öffnen /
  Hier neu beginnen“), dann `launchTutorial`. `restartTutorial` und `goBackInTutorial` hängen an den
  Sidebar-Knöpfen (`TutorialHost::onRestart`, `onGoBack`, `canGoBack`).
- `Checkpoints` (ohne Komponenten) führt `checkpoints/index.json`; die App schreibt das Projekt mit
  `ArrangementController::saveCopy` in den Ordner je Ziel und stellt es wieder her, indem sie es
  über die Projektdatei der Übung kopiert und öffnet.

## Ordner, Ersetzen, Fortschritt

- `TutorialManager::setFolders`: erst `resources/tutorials`, dann `tutorials` im Einstellungsordner
  (`MainComponent::tutorialUserFolder`); je Ordner die Dateien darin und eine Ebene darunter, wo
  importierte Tutorials als `<autor>.<id>/` liegen. Ordner mit `.` am Anfang (`.importing-<autor>.<id>` während
  eines Imports) werden übergangen.
- Import (`importTutorials`): `readPackage` in einen temporären Ordner → bei Fehlern Dialog, nichts
  kopiert → Rückfrage mit Titel, Autor, Dauer, Schwierigkeit und Beschreibung (bei gleicher Kennung mit beiden Versionen) → `installPackage` (erst `.importing-<autor>.<id>`
  füllen, dann gegen `<autor>.<id>` tauschen) → `rescan` → „Jetzt starten“. Protokoll: Ereignis `imported`.
  Spezifikation: `docs/Tutorial-Format.md`, Abschnitt 16.
- Doppelte Kennung in den Ordnern: die erste Datei bleibt, die spätere gilt als fehlerhaft (`duplicateTutorial`); der Autor `jamfoundry` außerhalb des ersten Ordners ebenso (`reservedAuthor`). Nur eine für die Sitzung geöffnete Datei ersetzt eine gleiche Kennung (Warnung `replacesTutorial`). Ist die geöffnete Fassung älter als die ersetzte, oder liegt in den Ordnern eine neuere Fassung unter derselben Kennung, die nicht gilt, warnt der Manager (`olderVersion`).
  Eine fehlerhafte ersetzt nie und steht im Menü unter „Fehlerhafte Tutorial-Dateien“.
- Von Hand geöffnete Dateien (`addFile`) überleben `rescan`.
- Fortschritt (`Progress`): `TutorialHost::onProgress` meldet erreichte Ziel-Ids, gemerkte Spuren
  und „fertig“; `MainComponent`
  speichert sie (nicht während `--tutorial-preview`). Ein begonnenes Tutorial setzt fort, ein
  fertiges beginnt neu. Datei: `{"format":1,"tutorials":{<autor>.<id>:{"run":{…},"completed":{"version","date"}}}}`;
  `run` ist der Durchgang (hier kommt später der volle Zustand hinein), `completed` bleibt davon
  getrennt (`completion`, `status`). `saveProgress` mit `finished` macht aus dem Durchgang den
  Abschluss; `resetRun` löscht nur den Durchgang, `resetProgress` beides („Fortschritt
  zurücksetzen“). `savedProgress`, `completion` und `status` verwerfen Gespeichertes einer Version
  unter `keepsProgressFrom`. Lesen: `readProgress` (nicht lesbar oder neueres `format` →
  `tutorial-progress.broken.json`; Dateien ohne `format` gehen durch `upgradeLegacyProgress`, dort
  hängen weitere Umschreibungen ein); Warnungen gehen an den Rückruf des Konstruktors (Log).
- Projektidentität (`Probe::projectIdentity`): `ArrangementController::projectGeneration`, steigt
  bei Neu und Öffnen, nicht bei Speichern unter.
- `MainComponent::startTutorial` lädt und prüft `requires`, erst dann endet ein laufendes Tutorial.
- `TutorialManager::poll` (jede Sekunde, solange ein Tutorial läuft) meldet geänderte Dateien, aber nur
  die für diese Sitzung geöffneten (`addFile`, samt Übersetzung; ohne solche Dateien tut es nichts,
  `watchesFiles`). Die Ordner überwacht es nicht, das Menü liest sie neu ein.
  `MainComponent::reloadTutorialFiles` startet das laufende neu, mit seinem Fortschritt und ohne
  `prepare` (`TutorialHost::start(…, runPrepare = false)`).
- `recommendedAfter`, `missingBefore` (liefert Ids), `offerAfterSetup` werten `after` und `offer` aus;
  `crossCheck` warnt bei unbekannten Ids, `afterCycle` und doppeltem Angebot.
- `Guide` prüft `requires` eines Ziels beim Start und noch einmal, wenn es an der Reihe ist.
  `Progress::skipped` (übersprungene nicht optionale Ziele) landet im Abschluss
  (`Completion::skipped`, `withSkipped()`); die Sidebar zeigt „Fertig!“ und die Titel.
- Der Anstoß „Tipp“ zählt ab `TutorialHost::lastInput`: globaler Maus-Listener, gedrückte Tasten
  (alle 100 ms abgefragt) und `noteInput()`.
- `setLanguage`: lädt Übersetzungen (`<name>.<sprache>.texts.json`), wo es sie gibt (`loadTutorialForApp`: sonst die Ausgangssprache der Datei); `TutorialHost::setKeyLanguage` stellt die Tastennamen der Sidebar auf die App-Sprache. Schlüssel von Fortschritt und Manager ist die vollständige Kennung `<author.id>.<id>`; Fortschritt ohne Autor wird beim ersten Lesen auf `jamfoundry.<id>` umgeschrieben (`migrateLegacyProgressKeys`).

## Ausprobieren und prüfen

| Schalter | Zweck |
|---|---|
| `--tutorial-schema=<Ordner>` | Schema und Katalog-Doku schreiben |
| `--tutorial-check=<Datei oder Ordner> [--tutorial-report=<Datei>]` | Dateien prüfen, JSON-Bericht, Exit 1 bei Fehlern |
| `--tutorial-preview=<Ordner> [--tutorial-file=<Datei>]` | Tutorial auf simuliertem Interface vorführen, Bilder und `report.json` (schreibt die echten Einstellungen: vorher sichern) |
| `--tutorial-verify=<Ordner> [--tutorial-file=<Datei>]` | Lösungswege mit künstlicher Maus und Tastatur ausführen, `verify.json`, Exit 1, wenn ein Ziel nicht erreicht wird |
| `--tutorial-anchors=<Ordner>` | Jeden Katalog-Anker mit jedem Wert über seinen Weg öffnen, `anchors.json`, Exit 1, wenn einer fehlt |
| `--tutorial-build-projects=<Ordner> --tutorial-build-media=<Ordner> [--tutorial-report=<Datei>]` | Die Übungsprojekte A2–A9 neu bauen (siehe unten), Bericht, Exit 1 bei Problemen (schreibt die echten Einstellungen) |
| `--tutorial-language=<sprache>` | Sprache für die Schalter oben |
| `--tutorial=<Kennung oder Datei>` | Tutorial direkt starten (Kennung: `autor.id`, z. B. `jamfoundry.rundgang`) |

Was Verify und Preview vorweg tun:
- Einmal alle Plugins suchen (wie nach einer Installation), damit `requires` auf mitgelieferte Plugins
  gilt. Entwickler-Builds legen dafür neben die Exe `plugins/` an: Ton Tuner, die Windows-Plugins aus
  `packaging/plugins/windows` und den **JamFoundry Test Synth** (CMake-Schalter
  `JAMFOUNDRY_DEV_PLUGINS`, Standard an; die Release-Workflows schalten ihn ab). Der Test Synth ist das
  Instrument für Lösungswege, die ein VST3-Instrument laden.
- Das Fenster hat immer die Aufteilung von 1440 × 900 (Sidebar angedockt); ist der Arbeitsbereich des
  Bildschirms kleiner, wird alles verkleinert gezeichnet, nichts ragt über den Bildschirm. Vor jedem
  Schritt mit einem Spuranker wird die Spur ins Bild gescrollt (Aktion `reveal`, nicht im Katalog).
- Jeder Klick steht im Log (`[Verify] <Ziel> step N: click <Anker> at <Punkt> on <Komponente>`), ebenso
  ein Anker, der nicht erschien: So sieht man, wenn etwas über dem Ziel liegt.
- Neue Projekte (Prüfprojekt der Anker, verlassene Übung) landen im Ausgabeordner unter `Projekte`.
- `system.midiInput` ist auf den simulierten Geräten immer falsch.
- Ein `wait` als letzter Schritt wird abgewartet, danach höchstens 3 s auf das Ziel.

Ein neuer Anker ist erst fertig, wenn `--tutorial-anchors` ihn findet. Ein Anker, der nur in einem
Zustand erscheint, den der Nutzer herstellt, bekommt `shownWhen` statt eines Wegs.

Ablegen (`drop`): `verifyTutorial` gibt die Beigabe aus dem Verify-Ordner der Beigaben dem Fenster
unter dem Anker über `ComponentPeer::handleDragMove`/`handleDragDrop`, also durch dieselbe
Ablage-Verteilung wie ein echtes Ziehen (das `FileDragAndDropTarget` unter dem Punkt nimmt sie an).
Namensdialoge (Sound speichern unter, Umbenennen, Tags) melden ihr Textfeld und „OK“ als
`dialog.text` und `dialog.ok`; Enter im Textfeld bestätigt nur bei echter Tastatur, der Lösungsweg
klickt deshalb `dialog.ok`.

Künstliche Klicks (`clickAt` in `MainComponentTutorials.cpp`) bewegen den Zeiger und geben dem
Fenster Drücken und Loslassen über `ComponentPeer::handleMouseEvent`. Sie setzen dabei
`ModifierKeys::currentModifiers`, sonst lösen Menüs nicht aus.

Tests: `tests/TutorialTests.cpp` (Logik, Rückfall und Projektwechsel, Protokoll, jeder Fehlercode
mit Pfad, Übersetzungen, Katalog, Schema und Doku aktuell, Handbuch-Abschnitte, mitgelieferte
Dateien gültig, Rundgang, Manager mit Reihenfolge, Angebot, Neu laden und Sprache).

## Übungsprojekte des Lieds (A2–A9)

A2 bis A9 spielen im selben Lied „Abendlicht“ (96 BPM, 4/4, G-Dur, Intro/Strophe/Refrain, 20 Takte).
Ihre Startzustände liegen in `resources/tutorials/<id>/uebung/Abendlicht.tonproj` (mit `Audio/`) für
`akkorde`, `band`, `takes`, `groove`, `midi`, `mischen`, `export` und `ueben`; `schneller` und
`leistung` bekommen denselben Stand wie `mischen`, `projekte` denselben wie `export`. Sie werden nicht
von Hand gebaut, sondern von `MainComponent::buildTutorialProjects` (`--tutorial-build-projects`)
mit der Logik der App: Akkordfolgen wie der Akkordfolgen-Editor (`harmony::setSections`),
„Ganze Band“ wie der Jam-Track-Dialog (`JamTrackPanel::request`), Dynamik wie das Menü der
Songteile, gespeichert mit `saveAs(…, collectAll)` samt Sound und Ansicht (Arrangement, Takt 1,
ganzes Lied). Die Gitarre in `mischen` und `export` entsteht wie eine Aufnahme des Rigs: aus
den trockenen Takes (`song-guitar-*.wav`, erzeugt von `TutorialMedia`) rechnet die Kette des
Sounds den gehörten Klang, beide liegen nebeneinander (FLAC, 16 Bit), der Refrain als
Loop-Aufnahme mit drei Takes, geteilt und gecomped. Eingefrorene Renders werden nicht
mitgespeichert. Am Ende liest der Schalter jedes Projekt wieder ein, auch als „anderer
Rechner“ mit fremden Bibliotheks-Ids. Neu bauen (aus dem Projektordner, über das Sperrskript):

    JamFoundry.exe --tutorial-build-projects=resources/tutorials --tutorial-build-media=<Ordner mit song-guitar-*.wav>

## Grenzen

- Native Dateidialoge und modale Fenster bekommen kein Spotlight; die Vorführung hält an, solange
  sie offen sind.
- Klicks auf Menüeinträge erkennt das Tutorial nicht als Klick. Dafür wartet der Schritt auf das
  Ziel (`goalDone`) oder eine Bedingung.
- Eine gemerkte Spur, die der Nutzer löscht, ist weg; Anker und Abfragen über sie gelten dann
  als nicht vorhanden. Mit `lostIf` wird das Ziel dann wieder offen.
- Hörbeispiele ersetzen die Datei im Dateiplayer der Quelle; danach gilt wieder die vorige Quelle.
  `asIs` schaltet im Audiothread (`AudioEngine::setFilePassesRig`) nur das Rig aus: Das Mono-Signal
  des Players geht unverändert auf beide Kanäle; ein atomarer Schalter, ohne Zuteilung.
- Videos öffnet die Sidebar nur mit `File::startAsProcess()` im Systemprogramm; eingebettet wird nichts.
- Beigaben zeigt die App im Dateimanager des Systems; dort gibt es kein Spotlight, und
  `--tutorial-verify` kann keine Datei von dort ins Programm ziehen.
- GIFs liest `GifDecoder` (alle Bilder voll komponiert, Grenzen in `GifDecoder.h`); die Sidebar spielt
  sie mit einem eigenen Takt (30 Hz) und hält ihn an, wenn pausiert, eingeklappt oder nicht sichtbar.
- Auszeichnung: `Markup` zerlegt und prüft Texte (reine Daten, mit Tests), `RichText` setzt sie für
  Sidebar und Sprechblase. Links der Sprechblase sind nur unterstrichen (die Ebene lässt Klicks durch).
  Die App öffnet Links nie ohne Rückfrage (`TutorialHost::openLink`).
