# Tutorials: Aufbau und Erweiterung

Tutorials sind JSON-Dateien im **Format 1**, genau beschrieben in `docs/Tutorial-Format.md`.
Diese Seite beschreibt die Seite der App: wie Dateien geladen und ausgeführt werden und wie man
der Datei neue Anker, Abfragen, Aktionen und Ereignisse zur Verfügung stellt.

- Mitgelieferte Tutorials: `resources/tutorials/*.tutorial.json` (bisher der „Rundgang“).
- Vertrag für Autoren: `docs/Tutorial-Format.md`, dazu erzeugt `docs/tutorial-1.schema.json` und
  `docs/Tutorial-Katalog.md`.
- Quest-Vorschläge (Inhalt, noch nicht umgesetzt): `docs/Tutorial-Quests-v1.md`.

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
| `TutorialHost.h` | Verbindung zur App, gehört `MainComponent`; meldet Fortschritt über `onProgress` |

Ablauf: `MainComponent::startTutorial(id)` → `TutorialManager::load` → bei Fehlern Dialog mit den
Befunden; sonst Voraussetzungen prüfen → `TutorialHost::start(tutorial, bereitsErreicht)`.

Der Loader ist streng und hat keine stillen Standardwerte. Was er liest, ist im Laufzeitmodell
immer eindeutig. Die Sprache der Datei (`baseline`, `requires`, `steps`, `say`) weicht nur in
diesen Namen vom C++ ab: `beginsWhenCurrent`, `needs`, `walkthrough`, `caption`.

## Den Katalog erweitern

Alles, was eine Datei nennen darf, steht in `Catalog::Catalog()` (`Catalog.cpp`). Ein neuer
Eintrag ändert das Format nicht. Danach:
1. `JamFoundry --tutorial-schema=docs` laufen lassen;
2. die beiden erzeugten Dateien mit einchecken (ein Test vergleicht sie mit dem Katalog).

### Anker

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
| `freeLoop` | freie Aufnahme schließt ihren Loop |
| `window.opened:<window>` | `open*`-Methoden in `ArrangementView` |
| `export.done:<mix\|stems\|track\|midi>` | Export fertig geschrieben |

## Ordner, Ersetzen, Fortschritt

- `TutorialManager::setFolders`: erst `resources/tutorials`, dann `tutorials` im Einstellungsordner.
- Eine gültige spätere Datei ersetzt eine frühere mit gleicher `id` (Warnung `replacesTutorial`).
  Eine fehlerhafte ersetzt nie und steht im Menü unter „Fehlerhafte Tutorial-Dateien“.
- Von Hand geöffnete Dateien (`addFile`) überleben `rescan`.
- Fortschritt (`Progress`): `TutorialHost::onProgress` meldet erreichte Ziel-Ids, gemerkte Spuren
  und „fertig“; `MainComponent`
  speichert sie (nicht während `--tutorial-preview`). Ein begonnenes Tutorial setzt fort, ein
  fertiges beginnt neu. „Fortschritt zurücksetzen“ im Tutorial-Menü löscht den Eintrag.

## Ausprobieren und prüfen

| Schalter | Zweck |
|---|---|
| `--tutorial-schema=<Ordner>` | Schema und Katalog-Doku schreiben |
| `--tutorial-check=<Datei oder Ordner> [--tutorial-report=<Datei>]` | Dateien prüfen, JSON-Bericht, Exit 1 bei Fehlern |
| `--tutorial-preview=<Ordner> [--tutorial-file=<Datei>]` | Tutorial auf simuliertem Interface vorführen, Bilder und `report.json` (schreibt die echten Einstellungen: vorher sichern) |
| `--tutorial=<id oder Datei>` | Tutorial direkt starten |

`report.json` der Vorschau zeigt je Schritt, ob der Anker gefunden wurde. Ein neuer Anker ist
erst fertig, wenn er dort mit `found: true` erscheint.

Tests: `tests/TutorialTests.cpp` (Logik, jeder Fehlercode mit Pfad, Katalog, Schema und Doku
aktuell, mitgelieferte Dateien gültig, Rundgang, Manager).

## Grenzen

- Native Dateidialoge und modale Fenster bekommen kein Spotlight, nur den Text in der Sidebar.
- Klicks auf Menüeinträge erkennt das Tutorial nicht als Klick. Dafür wartet der Schritt auf das
  Ziel (`goalDone`) oder eine Bedingung.
- Eine gemerkte Spur, die der Nutzer löscht, ist weg; Anker und Abfragen über sie gelten dann
  als nicht vorhanden.
