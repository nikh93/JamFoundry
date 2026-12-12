# Tutorials erstellen

Das Tutorial-Fundament liegt in `src/ui/tutorial/` (Namespace `tutorial`). Ein Tutorial besteht
aus Zielen. Die App prüft laufend, welche Ziele erreicht sind. Kommt der Nutzer nicht weiter,
gibt es Tipps und eine Vorführung („Zeig es mir“). Dabei leuchten die Bedienelemente der Reihe
nach auf, und nötige Ansichten, Fenster und Menüs gehen von selbst auf.

Die Quest-Vorschläge stehen in `docs/Tutorial-Quests-v1.md`.

**Grundregel:** Ein Tutorial ändert nie Projekt- oder Sound-Daten. Aktionen dürfen nur
navigieren: Ansicht wechseln, Fenster, Menüs und Block-Editoren öffnen oder schließen. Die
eigentliche Handlung macht immer der Nutzer.

## Begriffe

```
Tutorial ── id, Titel, Einleitung, Abschlusstext, prepare (Aktionen beim Start)
 └─ Goal (Zwischenziel) ── id, Titel, Text, done (Bedingung), optional, beginsWhenCurrent
     ├─ tips: Texte, einer pro Klick auf „Tipp“
     └─ walkthrough: Folge von Hints („Zeig es mir“)
         └─ Hint ── anchor, caption, before (Aktionen), advance, until, skipIf, holdMs
```

| Datei | Inhalt |
|---|---|
| `TutorialModel.h` | Datentypen, `Probe` (Lesesicht auf die App), `Context`, Bedingungen `when::…` |
| `Guide.h` | `Guide` (Ziele, Tipps) und `Walkthrough` (Vorführung als Zustandsautomat); ohne Oberfläche, getestet in `tests/TutorialTests.cpp` |
| `Tutorials.cpp` | eingebaute Tutorials (`builtinTutorials()`); vorerst nur der „Rundgang“ |
| `Anchors.h` | Registry der Anker und Aktionen, Ereignisse mit `tutorial::post` |
| `Spotlight.h` | Schleier, leuchtender Ring und Sprechblase über dem Fenster des Ankers |
| `TutorialSidebar.h` | Sidebar rechts (angedockt oder schwebend, einklappbar) |
| `TutorialHost.h` | Verbindung zur App, gehört `MainComponent` |

## Ziele

- Bei jedem Tick (10 Hz) prüft der Guide das aktuelle Ziel und alle späteren. Was schon erfüllt
  ist, wird sofort abgehakt, auch wenn der Nutzer es vor dem Tutorial getan hat. Erledigt bleibt
  erledigt.
- `optional = true`: Das Ziel hält den Ablauf nicht auf. Wird ein späteres Ziel erreicht, gilt
  es als übersprungen, lässt sich aber noch nachträglich erreichen.
- `beginsWhenCurrent = true`: Die Bedingung merkt sich ihre Startwerte erst, wenn das Ziel an der
  Reihe ist, nicht schon beim Start des Tutorials. Nötig für „eine Spur mehr als vorher“, wenn ein
  früheres Ziel selbst Spuren anlegt.
- „Überspringen“ markiert das Ziel als übersprungen und geht weiter. Auch ein übersprungenes Ziel
  wird noch abgehakt, wenn seine Bedingung später gilt.

## Bedingungen

Eine `Condition` besteht aus `begin` (merkt sich beim Start des Ziels oder Schritts Werte) und
`test`. Bausteine:

| Baustein | Wahr, wenn |
|---|---|
| `when::state(f)` | `f(ctx)` wahr ist |
| `when::changed(select)` | `select(ctx)` anders ist als beim Start des Ziels |
| `when::event(id, n)` | das Ereignis seit dem Start des Ziels mindestens `n`-mal kam |
| `when::showing(anchor)` | der Anker gerade auf dem Bildschirm ist (z. B. ein offenes Fenster) |
| `when::all({…})`, `when::any({…})` | alle bzw. eine der Bedingungen gilt |
| `when::never()` | nie (Ziel nur über „Überspringen“) |

Der `Context` liest die App nur: `view()` (`"rig"`, `"arrangement"`, `"library"`), `sound()`,
`arrangement()` (`daw::ArrangementState`), `transport()` (läuft, nimmt auf, frei, Position,
Projektdatei, ungesichert), `isShowing(anchor)`, `events(id)`.

```cpp
// Eine Return-Spur mehr als beim Start des Ziels.
const auto returnTracks = [](const Context& c) {
    return std::count_if(c.arrangement().tracks.begin(), c.arrangement().tracks.end(),
                         [](const auto& t) { return t.returnSlot >= 0; });
};
goal.done = when::changed(returnTracks);

// Fenster einmal geöffnet und wieder zu.
goal.done = when::all({ when::event("window.opened:jamTrack"),
                        when::state([](const Context& c) { return ! c.isShowing("jamtrack.generate"); }) });
```

## Vorführung (Hints)

Ein Hint lässt einen Anker aufleuchten und zeigt eine Sprechblase. Vorher führt er seine
`before`-Aktionen aus. Dann wartet er bis zu 3 s auf den Anker, weil Fenster verzögert aufgehen.
Erscheint der Anker nicht, steht die Sprechblase nur in der Sidebar.

| `advance` | Weiter, wenn |
|---|---|
| `Advance::click` | der Nutzer in die Fläche des Ankers klickt (der Klick wirkt normal in der App) |
| `Advance::condition` | `until` wahr wird |
| `Advance::next` | „Weiter“ in der Sprechblase oder der Sidebar gedrückt wird |
| `Advance::time` | `holdMs` vergangen sind |

- `skipIf`: Ist das schon wahr, wenn der Schritt an die Reihe kommt, entfällt der Schritt.
- Wird das Ziel erreicht, endet die Vorführung sofort.
- Klicks auf Menüeinträge erkennt das Tutorial nicht. Dafür nimmt man
  `Advance::condition` mit einer Zustandsbedingung.

## Anker

Anker sind Namen für Bedienelemente. Ein Bauteil registriert sie selbst, meist im Konstruktor.
Der Eintrag verschwindet von allein, wenn das Bauteil zerstört wird (SafePointer).

```cpp
tutorial::anchors().add("jamtrack.generate", okButton);
// Gezeichnete Flächen: Provider liefert das Rechteck zu "name/teil" in Koordinaten des Bauteils.
tutorial::anchors().add("chain", chainStrip, [this](const juce::String& block) { … });
```

Gibt es denselben Namen mehrfach, gilt der zuletzt registrierte, der sichtbar ist.
`menu:<Text>` lässt den Menüeintrag leuchten, dessen Text (bis zum Tab) so heißt oder so
beginnt. Das wirkt in jedem offenen Menü, ob es das Tutorial geöffnet hat oder der Nutzer.

Vorhandene Anker:

- App: `tabs/rig`, `tabs/arrangement`, `tabs/library`, `app.settings`, `app.tutorial`,
  `tutorial.sidebar`
- Rig: `chain/<Block-id>` (z. B. `chain/drive`, `chain/reverb`), `rig.amp`,
  `rig.configuration`, `rig.ir`, `rig.sound`, `rig.blockEditor`
- Arrangement: `arrangement.addTrack`, `.play`, `.stop`, `.record`, `.loop`, `.metronome`,
  `.countIn`, `.tempo`, `.signature`, `.split`, `.stretch`, `.undo`, `.import`, `.export`,
  `.project`, `.timeline`, `.chords`, `.loopBar`, `.exportRange`
- Jam-Track-Fenster: `jamtrack.style`, `jamtrack.scope`, `jamtrack.generate`, `jamtrack.cancel`

## Aktionen

Form `verb:argument`. Ein Bauteil registriert sein Verb mit `tutorial::actions().add(verb, *this,
handler)`. Der Handler gibt `true` zurück, wenn er das Argument kennt.

| Aktion | Wirkung |
|---|---|
| `view:rig`, `view:arrangement`, `view:library` | Ansicht wechseln |
| `open:block:<id>` | Editor eines Kettenblocks öffnen |
| `open:jamTrack`, `open:progressionEditor`, `open:drumArrangement`, `open:drumMachine`, `open:trackFx` | Fenster im Arrangement öffnen |
| `close:jamTrack`, `close:progressionEditor`, `close:drumArrangement` | Fenster schließen |
| `menu:addTrack`, `menu:export`, `menu:project` | Menü öffnen, falls noch keines offen ist |

## Ereignisse

Mit `tutorial::post("id")` meldet ein Bauteil, was sich nicht am Zustand ablesen lässt. Läuft
kein Tutorial, tut der Aufruf nichts.

| Ereignis | Wann |
|---|---|
| `sound.savedAs` | Sound unter neuem Namen gespeichert |
| `sound.ab` | A/B gewechselt |
| `rig.parameter` | Regler im Block-Editor geändert |
| `freeLoop` | freie Aufnahme hat ihren Loop geschlossen |
| `window.opened:<name>` | `trackFx`, `pianoRoll`, `jamTrack`, `progressionEditor`, `drumArrangement`, `drumMachine` |
| `export.mix`, `export.stems`, `export.track`, `export.midi` | Export fertig geschrieben |

Fehlt ein Ereignis, gehört eine Zeile `tutorial::post(…)` an die passende Stelle.

## Ausprobieren

- Knopf „Tutorial“ oben rechts: Menü mit allen eingebauten Tutorials.
- `JamFoundry.exe --tutorial=<id>` startet ein Tutorial direkt.
- `JamFoundry.exe --tutorial-preview="<Ordner>"` spielt den Rundgang auf simuliertem Interface
  durch, schreibt `tutorial-NN-….png` und beendet sich. Wie die anderen Vorschau-Schalter
  schreibt er die echten Einstellungen neu: vorher sichern.

## Grenzen

- Native Dateidialoge und modale Fenster bekommen kein Spotlight, nur den Text in der Sidebar.
- Der Fortschritt gilt nur für die laufende Sitzung.
- Tutorials sind C++-Code. Ein Speicherformat kommt mit den Quests.
