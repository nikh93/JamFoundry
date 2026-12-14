# JamFoundry

Gitarren-App für Windows, macOS und Linux: NAM-Amps, IRs, Effekte, VST3, Mehrspur-Arrangement mit
Drums, MIDI und Jam-Tracks. C++20, JUCE, CMake. Oberfläche und `PhasenDoku.txt` deutsch; Code,
Commits und README englisch.

## Bauen und prüfen (Windows)

- `tools\win\build.cmd [Ziele]` baut nach `build/` (Ninja + MSVC, RelWithDebInfo), Log
  `build\build.log`. `tools\win\test.cmd` baut und testet, Log `build\test.log`. Beide holen
  MSVC selbst (`D:\BuildTools`, sonst `JAMFOUNDRY_VCVARS`).
- Ziele: `JamFoundry`, `JamFoundryTests`, `TonTuner_VST3`, Hörproben als WAV `RockAudition`,
  `DriveAudition`.
- Programm: `build\JamFoundry_artefacts\RelWithDebInfo\JamFoundry.exe`, mit dem Projektordner
  als Arbeitsverzeichnis starten (sonst fehlt `resources/`).
- Sichtprüfung: `JamFoundry.exe --design-preview="<absoluter Ordner>"` schreibt PNGs aller
  Ansichten und beendet sich. Treiberwechsel: `--device-test` (`[DeviceTest]` im Log, Exit 1 bei
  Fehler).
- Assistent ohne Bildschirmübernahme (Messungen simuliert, das Interface öffnet trotzdem; beendet sich selbst):
  `--intro-preview="<Ordner>"` öffnet ihn wie beim ersten Start, drückt „Einrichtung überspringen“
  und schreibt die Schlussanimation (`intro-NN-…ms.png`) und die App danach (`intro-end.png`);
  `--setup-preview="<Ordner>"` schreibt nur die Seiten des Assistenten (`setup-*.png`).
- Tutorials (Datei per `--tutorial-file`, sonst der Rundgang): `--tutorial-preview="<Ordner>"`
  (Bilder je Schritt), `--tutorial-verify="<Ordner>"` (Lösungswege mit künstlicher Maus/Tastatur,
  Exit 1 bei Fehlern), `--tutorial-anchors="<Ordner>"` (jeder Katalog-Anker, Exit 1 bei Fehlern).
  Pakete ohne Fenster: `--tutorial-check` nimmt auch `*.tutorial.zip`, `--tutorial-pack="<Datei>"`
  schreibt `<autor>.<id>.tutorial.zip`, `--tutorial-import="<Paket>"` installiert in den echten Tutorial-Ordner.
- Diese Schalter schreiben die **echten Einstellungen** in `%APPDATA%\JamFoundry` neu: Ordner
  vorher sichern, danach zurückspielen. Ausnahme: mit `--profile="<Ordner>"` liegen Einstellungen,
  Log und Dokumente in diesem Ordner.
- App bedienen wie ein Mensch (MCP, `docs/Automation.md`): `JamFoundry.exe --mcp --mcp-port-file=<Datei>
  --profile=<Ordner> --simulated-audio` lauscht auf `http://127.0.0.1:<Port>/mcp` (Zustand, Bauteile,
  Klick, Tasten, Projekt, Sound, Bilder; `about` und `help` aus dem Handbuch). E2E-Szenarien `tests/e2e/*.e2e.json` laufen mit
  `python tools/mcp/e2e.py` (Bericht und Bilder in `build/e2e`); CI `.github/workflows/e2e.yml` auf allen
  drei Systemen. Neue Funktion mit Bedienung: ein Szenario dazu.

## macOS

- Auf einem Mac: `tools/mac/build.sh` baut, testet und legt `dist/JamFoundry.app` mit Ressourcen
  und Plugins an (`--universal`, `--no-tests`, `--no-plugins`). Einstellungen liegen dort in
  `~/Library/Application Support/JamFoundry`.
- Ohne Mac: `.github/workflows/release-macos.yml` läuft bei jedem Push auf `claude/**` und baut,
  testet, prüft das Laden der Plugins und legt Bilder der Ansichten als Artefakt ab. Mac-Code
  so prüfen (`gh api repos/{owner}/{repo}/actions/runs?branch=…`).
- Plattformpfade (Ressourcen, Plugins, Daten) nur über `src/config/AppPaths.h`; im Bundle liegen
  Ressourcen in `Contents/Resources`, Plugins in `Contents/PlugIns`.

## Wo was liegt

| Ordner | Inhalt |
|---|---|
| `src/audio` | `AudioEngine` (einziger Gerätecallback), `RigChain`/`ChainNodes`, NAM, IR; `effects/`, `plugins/` (VST3) |
| `src/daw` | Arrangement-Modell, -Engine, -Controller; `Harmony`, `Accompaniment` (Jam-Track, Band), `Drums`/`DrumStyles`, `Synth`, `GuitarSampler`, `Organ`, `TimeStretcher` |
| `src/ui` | `MainComponent`; `arrangement/`, `rig/`, `effects/`, `plugins/`, `components/` (`AmberTheme`, Widgets) |
| `src/library`, `presets`, `playback`, `config`, `diagnostics`, `tuner` | Bibliotheken, Presets und Kettenlayout, WAV, Einstellungen und Pfade, Log, Ton Tuner (VST3) |
| `src/automation` | MCP-Server (`McpServer`), Fenster-Automatisierung (`UiDriver`); die Werkzeuge in `src/ui/MainComponentAutomation.cpp` |
| `tests/` | ein Programm `JamFoundryTests`; `*Tests.cpp` nach Thema, `*Checks.h` eingebunden; `e2e/` Szenarien für `tools/mcp/e2e.py` |
| `resources/` | mitgelieferte Modelle, IRs, Drum- und Gitarren-Samples (110 MB) |
| `third_party/` | Submodule JUCE, NeuralAmpModelerCore, Rubber Band, setBfree – nicht ändern |

Doku, nur bei Bedarf: `docs/Arrangement.md` (Benutzerhandbuch, 54 KB), `docs/VST3-Rack.md`
(Signalkette, Routing), `docs/UI-Design.md` und `src/ui/components/README.md` (Gestaltung),
`docs/architecture.md` (Echtzeitregeln des Audiothreads), `docs/Problembericht.md` (Diagnose-Export:
`FlightRecorder`, `SystemProbe`, `ProblemReport` in `src/diagnostics`), `docs/Tutorial-Format.md`
(Tutorial-Dateien `resources/tutorials/*.tutorial.json`, Format 1, Pakete und Import; dazu erzeugt
`docs/tutorial-1.schema.json` und `docs/Tutorial-Katalog.md`), `docs/Tutorial-Quest-Plan.md` (welche Tutorials es geben soll, Ziele und Leitlinien), `docs/Tutorial.md` (App-Seite:
`src/ui/tutorial` und `src/ui/MainComponentTutorials.cpp`, Katalog erweitern, Anker, Aktionen, Ereignisse).

## Sparsam lesen

- Suchen nur in `src/`, `tests/`, `docs/`, nie im Projektstamm (`third_party/`, `build/`,
  `resources/`).
- Große Dateien nie ganz lesen, sondern Symbol oder Überschrift suchen und nur den Abschnitt:
  `docs/Arrangement.md`, `src/ui/MainComponent.cpp`, `src/daw/Accompaniment.cpp`,
  `src/daw/ArrangementController.cpp`, `tests/ArrangementTests.cpp`.
- Neue Quelldateien in `CMakeLists.txt` eintragen (Dateilisten von Hand, `DAW_SOURCES` gilt für
  App und Tests).
- Ändert sich Verhalten: den betroffenen Abschnitt von `docs/Arrangement.md` nachziehen.
- `PhasenDoku.txt`: nach jeder Phase unten anhängen, `Phase N abgeschlossen – Titel` und
  höchstens acht kurze Punkte (was sich für den Nutzer ändert, Grenzen, was geprüft und was nicht
  geprüft wurde). Keine Konstanten, Messreihen oder Testlisten.
