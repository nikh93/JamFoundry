# Testliste für einen echten Mac

Was der macOS-Runner von GitHub schon bei jedem Push prüft (Universal-Build, Unit-Tests, Laden
jedes mitgelieferten Plugins, Bilder der Ansichten und des Assistenten, DMG/ZIP), steht hier
nicht. Die Liste deckt ab, was nur mit Bildschirm, Maus, Audio-Interface und echtem macOS geht:
die offenen Punkte aus Phase 83–86 und die Stellen mit eigenem Mac-Code (`JUCE_MAC` in
`Main.cpp`, `AppPaths.h`, `AudioCodecs.cpp`, `Updater.cpp`, `PluginCatalog.cpp`,
`PluginManagerComponent.cpp`, `WindowChrome.cpp`, `SystemProbe.cpp`, `SimulatedDevices.cpp`).

**Vor dem Test:** `~/Library/Application Support/JamFoundry` sichern (die Vorschau-Schalter und
der Assistent schreiben die echten Einstellungen). Für einen echten „ersten Start“ den Ordner
danach leeren und am Ende zurückspielen.

**Geräte, wenn möglich:** ein Apple-Silicon-Mac (Pflicht), ein Intel-Mac (wenn vorhanden),
ein USB-Audio-Interface, kabelgebundene Kopfhörer am Mac, Bluetooth-Kopfhörer, ein
MIDI-Keyboard, ein zweiter Bildschirm, ein Benutzerkonto ohne Administratorrechte.

Kennzeichnung: **P** = Pflicht vor einem Release, **S** = sollte, **K** = kann.

## Für Agenten: zuerst die MCP-Schnittstelle

Ein Agent (Claude Code o. Ä.) bedient die App nicht über Bildschirm und Maus, sondern über den
eingebauten MCP-Server (`docs/Automation.md`): Zustand lesen, klicken, Tasten, Projekt, Sound,
Tutorials, Bilder, Log.

    /Applications/JamFoundry.app/Contents/MacOS/JamFoundry --mcp --mcp-port-file=/tmp/jf-port.json \
        --profile=/tmp/jf-profil
    claude mcp add --transport http jamfoundry http://127.0.0.1:<Port aus jf-port.json>/mcp

- Selbst gebaut: `dist/JamFoundry.app/Contents/MacOS/JamFoundry`. Das Bundle findet seine
  Ressourcen selbst, das Arbeitsverzeichnis ist egal.
- `--profile` lässt die echten Einstellungen in Ruhe (dann entfällt die Sicherung oben). Für
  Punkte, die gerade die echten Einstellungen prüfen (1.x, 4.3, 10.x), ohne `--profile` starten
  und den Ordner wie oben sichern.
- `--simulated-audio` nur für reine Bedienung. Für Abschnitt 2, 3, 7 und 8.2 weglassen, sonst
  testet man die simulierten Geräte statt Core Audio.
- Zuerst `about` (Version, Pfade, Audiogerät) und `get_state`. Fragen zur Bedienung beantwortet
  `help` aus dem Handbuch der installierten Version.
- Zum Aufwärmen: `python3 tools/mcp/e2e.py --app <Programm>` (Bericht in `build/e2e`). Dieselben
  Szenarien laufen auch in `.github/workflows/e2e.yml` auf macOS. Hier zeigen sie, dass Server
  und Eingaben auf diesem Mac funktionieren.

**Gut per MCP:** Funktionen in der App, z. B. 5.6 und 5.9 (`project` mit Pfaden statt
Dateidialog), 6.1 und 6.9 (Plugin-Fenster als Bild, Klicks per Koordinate), 8.1 und 8.3–8.6
(Ablauf und CPU-Anzeige, nicht den Klang), 9.1, 9.5, 9.6, 9.9–9.11 und 9.15 (`tutorial`,
`list_anchors`, Tasten mit `mod` = ⌘). Dazu die Kommandozeilen-Punkte 2.10, 9.8, 12.x.

**Nicht per MCP, sondern von Hand oder mit Ohren:** alles außerhalb der App (Gatekeeper,
Mikrofon-Dialog, Finder, „Audio-MIDI-Setup“, macOS-Menüleiste und ⌘, aus 4.2, Dock, Logic,
GarageBand), native Dateidialoge (5.10, 6.4), Geräte an- und abstecken, Ruhezustand,
Trackpad-Gesten, die echte fn-Taste (9.12), Browser, QuickTime und Finder (9.3, 9.4, 9.7) und
jedes „kein Knacksen“ oder „klingt wie“. Künstliche Eingaben gehen nur an die App, nicht an das
Betriebssystem. Mit `--mcp` starten Assistent und Intro nicht (1.7, 1.8 von Hand). Diese Punkte
als „Mensch nötig“ melden statt als „nicht geprüft“.

---

## 1. Installation und erster Start

| # | | Test | Erwartet |
|---|---|---|---|
| 1.1 | P | DMG aus dem Release-Artefakt öffnen, `JamFoundry` auf „Programme“ ziehen | Kopiert ohne Fehler; DMG enthält App, Link „Programme“, `LIESMICH.txt`, `Ton Tuner.component` |
| 1.2 | P | Erster Start aus „Programme“ | Gatekeeper-Meldung wie in `LIESMICH-Mac.txt` beschrieben; „Dennoch öffnen“ unter Datenschutz & Sicherheit funktioniert |
| 1.3 | S | Alternativ `xattr -dr com.apple.quarantine /Applications/JamFoundry.app` | App startet ohne Meldung |
| 1.4 | P | Mikrofon-Dialog beim ersten Start mit „Erlauben“ | Eingang des Interfaces kommt an (Pegelanzeige bewegt sich) |
| 1.5 | P | Mikrofon-Dialog mit „Nicht erlauben“, dann App benutzen | Kein Absturz; verständlicher Hinweis, dass kein Eingangssignal ankommt; nach Freigabe in den Systemeinstellungen und Neustart geht es |
| 1.6 | S | App direkt aus dem eingehängten DMG oder aus „Downloads“ starten (App Translocation) | Ressourcen (Modelle, IRs, Samples, Tutorials) und Plugins werden trotzdem gefunden |
| 1.7 | P | Einrichtungsassistent beim ersten Start komplett durchlaufen | Core-Audio-Seite mit Mac-Tipps; Messung der Puffergrößen läuft; App danach spielbereit |
| 1.8 | S | „Einrichtung überspringen“ | Schlussanimation, App mit Standardgerät |
| 1.9 | K | Start unter macOS 11 (älteste unterstützte Version) | App startet, keine fehlenden Symbole |

## 2. Audio (Core Audio)

| # | | Test | Erwartet |
|---|---|---|---|
| 2.1 | P | USB-Interface: Gitarre durch Amp-Modell (NAM) und IR spielen, 64/128/256 Samples | Kein Knacksen, Latenz wie gemessen, CPU-Anzeige plausibel |
| 2.2 | P | Gleiches auf Apple Silicon im Akkubetrieb und mit „Stromsparmodus“ | Kein Knacksen bei 128 Samples (Audio-Thread darf nicht auf Effizienzkerne fallen) |
| 2.3 | S | Gleiches auf Intel-Mac | Läuft nativ (nicht unter Rosetta); Last vergleichbar mit Windows |
| 2.4 | P | Eingebaute Lautsprecher + Mikrofon (ein Gerät im Assistenten) | Erscheint als ein Gerät, keine Rückkopplungsfalle ohne Hinweis |
| 2.5 | P | Interface während des Spielens abziehen und wieder anstecken | Kein Absturz, verständliche Meldung, danach wieder spielbar ohne Neustart (oder mit klarem Hinweis) |
| 2.6 | S | Abtastrate in „Audio-MIDI-Setup“ während des Betriebs von 48 auf 44,1 kHz ändern | App folgt oder meldet es; Tonhöhe und Tempo der Arrangements stimmen |
| 2.7 | S | Ruhezustand (Deckel zu) während laufender Wiedergabe, wieder aufwecken | Audio läuft weiter oder startet sauber neu |
| 2.8 | S | AirPods/Bluetooth-Kopfhörer als Ausgang | Warnung „zu langsam zum Spielen“ wie im LIESMICH |
| 2.9 | K | Software-Gerät (BlackHole, Loopback) installiert | Steht im Assistenten zuletzt |
| 2.10 | P | `JamFoundry --device-test` aus dem Terminal (`/Applications/JamFoundry.app/Contents/MacOS/JamFoundry`) | `[DeviceTest]` im Log, Exit 0 |
| 2.11 | S | Kabelmessung (Latenz) im Assistenten mit Loopback-Kabel am Interface | Gemessener Wert plausibel, Ausgleich bei der Aufnahme stimmt |

## 3. Aggregat-Geräte (Phase 84)

| # | | Test | Erwartet |
|---|---|---|---|
| 3.1 | P | Im Assistenten „Kopfhörer an anderem Gerät?“ → Knopf öffnet „Audio-MIDI-Setup“ | Programm öffnet sich |
| 3.2 | P | Aggregat-Gerät nach Anleitung anlegen (Interface zuerst, Mac-Kopfhörer zuletzt, Driftkorrektur an), „Neu suchen“ | Neues Gerät wird gefunden und ausgewählt, Eintrag „Aggregat · Ein- und Ausgang getrennt“ |
| 3.3 | P | Spielen mit dem Aggregat-Gerät | Ton kommt auf den Kopfhörern (letztes Ausgangspaar); kein Knacksen über mehrere Minuten |
| 3.4 | S | „Ausgang wechseln“ | Ton geht auf die ersten Ausgänge (Interface) |
| 3.5 | S | Reihenfolge im Aggregat-Gerät umdrehen | Verhalten entspricht der dokumentierten Grenze (Reihenfolge entscheidet) |
| 3.6 | S | Menünamen in der Anleitung mit der installierten macOS-Version vergleichen (13, 14, 15, 26) | Texte stimmen mit „Audio-MIDI-Setup“ überein |
| 3.7 | S | Kabelmessung mit Aggregat-Gerät | Hinweis, dass hier nichts gemessen wird |

## 4. Fenster, Menü, Tastatur, Darstellung

| # | | Test | Erwartet |
|---|---|---|---|
| 4.1 | P | Dunkle Titelleiste, Fenster verschieben, Größe ändern, Grenzen 1020 × 860 | Titelleiste dunkel; Mindestgröße greift |
| 4.2 | P | App-Menü → „Einstellungen …“ und ⌘, | Einstellungen öffnen sich |
| 4.3 | P | ⌘Q, rotes Schließen-Feld, „Beenden“ im Dock | App beendet sauber, Fenstergröße und -lage beim nächsten Start wieder da |
| 4.4 | P | Tastenkürzel aus der Kürzelübersicht (⌘Z, ⇧⌘Z, ⌘S, Leertaste, …) | Alle wirken; Übersicht, Tooltips und Menüs zeigen ⌘ ⌥ ⇧ |
| 4.5 | S | Vollbild (grüner Knopf), Fenster auf zweiten Bildschirm mit anderer Auflösung/Retina | Darstellung scharf, Layout passt, kein Flackern |
| 4.6 | S | Systemweit „Hell“ eingestellt | App bleibt im eigenen dunklen Design, lesbar |
| 4.7 | S | Trackpad: Zwei-Finger-Scrollen, Pinch-Zoom im Arrangement, Rechtsklick (Ctrl-Klick, Zwei-Finger-Tipp) | Funktioniert wie Mausrad/Rechtsklick unter Windows |
| 4.8 | K | Mission Control / Fensterwechsel mit ⌘Tab während Wiedergabe | Audio läuft ungestört |
| 4.9 | K | Bilder aus dem CI-Artefakt `JamFoundry-macos-previews` mit der laufenden App vergleichen | Keine abweichenden Schriften, abgeschnittenen Texte oder Umlaute |

## 5. Dateien und Finder

| # | | Test | Erwartet |
|---|---|---|---|
| 5.1 | P | Doppelklick auf `.tonproj` im Finder bei geschlossener App | App startet und öffnet das Projekt |
| 5.2 | P | Doppelklick auf `.tonproj` bei laufender App | Projekt öffnet sich im laufenden Fenster, keine zweite Instanz |
| 5.3 | S | Doppelklick / „Öffnen mit“ auf `*.tutorial.json` oder `*.tutorial.zip` | Tutorial wird importiert |
| 5.4 | P | Projekt von Windows (mit NAM-Modellen, IRs, VST3 wie BYOD/Dragonfly) auf dem Mac öffnen | Modelle, IRs und Plugins werden wiedergefunden, Klang identisch |
| 5.5 | S | Umgekehrt: Projekt vom Mac auf Windows öffnen | Wie 5.4 |
| 5.6 | P | Audio-Import M4A (AAC) und ALAC ohne FFmpeg, dazu WAV, MP3, FLAC | Import klappt, Länge und Tonhöhe stimmen |
| 5.7 | S | Dateinamen mit Umlauten, Leerzeichen, auf iCloud-Drive-Ordner und externem Laufwerk | Speichern und Laden funktionieren |
| 5.8 | S | Ziehen aus dem Finder: Audiodatei ins Arrangement, Modell/IR in die Bibliothek, `.vst3` in die Plugin-Verwaltung | Wird angenommen |
| 5.9 | P | Export (WAV) eines Arrangements | Datei hörbar, gleicher Klang wie in der App |
| 5.10 | S | Dateidialoge (Öffnen, Speichern, Ordner wählen) | Native Mac-Dialoge, Startordner sinnvoll |

## 6. Plugins

| # | | Test | Erwartet |
|---|---|---|---|
| 6.1 | P | Mitgelieferte Plugins (Ton Tuner, BYOD, Dragonfly Hall/Room/Plate/ER, TONE3000) in die Kette laden, Editor öffnen, Regler bewegen | Editor erscheint, Ton ändert sich, kein Absturz beim Schließen |
| 6.2 | P | Ohne Supermassive starten: Leiste „Plugins installieren“ unter der oberen Leiste; Knopf öffnet valhalladsp.com/demos-downloads im Browser, die Leiste sagt, dass Supermassive ganz unten steht; dort den Mac-Installer laden und installieren; zurück in der App „Neu suchen“ | Leiste erscheint ~1 s nach dem Start; nach „Neu suchen“ ist Supermassive in der Plugin-Liste und die Leiste weg; „Atmo-Hall“ der Begleitung nimmt es statt Dragonfly |
| 6.2a | P | „Später“ in der Leiste, App beenden und neu starten | Leiste verschwindet sofort und erscheint beim nächsten Start wieder |
| 6.2b | S | Supermassive bei geschlossener App installieren, dann App starten | Keine Leiste; Supermassive wird beim Start still nachgesucht und steht danach in der Plugin-Liste |
| 6.2c | S | Supermassive nur nach `~/Library/Audio/Plug-Ins/VST3` installieren (Benutzerordner) | Wird ebenso erkannt |
| 6.3 | S | Fremdes VST3 aus dem Internet (mit Quarantäne-Attribut) nach `~/Library/Audio/Plug-Ins/VST3` | Scan meldet es klar, falls Gatekeeper blockiert; App stürzt nicht ab |
| 6.4 | S | „VST3-Plugin importieren“: `.vst3`-Bundle im Dialog auswählen | Bundle-Ordner ist als Ganzes wählbar |
| 6.5 | S | Ein Plugin, das beim Scan abstürzt (falls verfügbar) | Scan läuft im eigenen Prozess, App bleibt stehen, Plugin als fehlerhaft markiert |
| 6.6 | P | Ton Tuner als Audio Unit: `Ton Tuner.component` nach `~/Library/Audio/Plug-Ins/Components`, in Logic Pro und GarageBand einsetzen | Erscheint, Stimmanzeige funktioniert (auch `auval -v` im Terminal) |
| 6.7 | K | Ton Tuner als VST3 in einer fremden DAW (Reaper, Ableton Live) | Funktioniert |
| 6.8 | K | Reines AU-Plugin installiert | Wird in JamFoundry nicht angezeigt (wie dokumentiert) |
| 6.9 | P | Tutorial „BYOD und Dragonfly“: Plugin-Fenster aus der Kette öffnen, darin Regler drehen und Presets wählen | Fenster erscheint vorn und scharf (Retina); jede Änderung im Plugin-Fenster zählt als erreichtes Ziel (Ereignis `rig.pluginParameter`) |
| 6.10 | S | Plugin-Fenster offen lassen, Fenster der App verschieben, minimieren, App beenden | Kein Absturz, Fenster verschwindet mit der App |

## 7. MIDI

| # | | Test | Erwartet |
|---|---|---|---|
| 7.1 | P | USB-MIDI-Keyboard anstecken (während die App läuft) | Wird erkannt; Synth, Orgel, Gitarren-Sampler spielbar |
| 7.2 | S | MIDI-Aufnahme ins Arrangement, Wiedergabe | Timing stimmt |
| 7.3 | K | Bluetooth-MIDI (über „Audio-MIDI-Setup“) oder IAC-Bus | Wird erkannt |
| 7.4 | K | Tutorial-Extra mit MIDI-Keyboard (in Phase 82 nicht gelaufen) | Durchspielbar |

## 8. Arrangement, Jam-Track, Drums (Funktions-Stichprobe)

| # | | Test | Erwartet |
|---|---|---|---|
| 8.1 | P | Neues Projekt: Jam-Track erzeugen, Drums, Bass, Akkorde; abspielen | Klingt wie unter Windows |
| 8.2 | P | Audio-Aufnahme der Gitarre über das Interface, mehrere Spuren | Aufnahme latenzausgeglichen, kein Aussetzer |
| 8.3 | S | Time-Stretch (Rubber Band) eines importierten Songs, Tonhöhe ändern | Funktioniert ohne Knackser |
| 8.4 | S | Orgel (setBfree), lange Wiedergabe (10 min) | Keine steigende CPU-Last, keine Aussetzer |
| 8.5 | S | Auto-Wah, Chorus, Delay und Hall über die Leuchte des Blocks in der Kette schalten, Sound und Projekt speichern, neu öffnen (Korrektur aus Phase 86, auf keinem System von Hand geprüft) | Projekt wird als ungesichert markiert; der Schaltzustand ist nach dem Öffnen wieder da |
| 8.6 | S | Spuren einfrieren und auftauen, „In Audio umwandeln“ | CPU-Anzeige sinkt beim Einfrieren; Klang gleich; Auftauen stellt die Spur wieder her |

## 9. Tutorials (Phase 80–85)

| # | | Test | Erwartet |
|---|---|---|---|
| 9.1 | P | Rundgang von Hand durchspielen (ohne „Zeig es mir“) | Anker sitzen richtig, Texte zeigen Mac-Kürzel |
| 9.2 | S | „Plugins“-Tutorial: Mac-Ordner- und Gatekeeper-Hinweise | Stimmen mit dem echten Mac überein |
| 9.3 | S | Link in einem Tutorial anklicken → „Öffnen“ | Standardbrowser öffnet die Adresse erst nach Rückfrage |
| 9.4 | S | Video-Vorschau anklicken | Öffnet im System-Abspielprogramm (QuickTime) |
| 9.5 | S | Hörbeispiel mit `play: asIs` | Datei unverändert hörbar, Rig stumm, danach wieder an |
| 9.6 | S | Tutorial mit Aufnahme beenden → „Projekt speichern?“ | Projekt mit allen Aufnahmen liegt im gewählten Ordner |
| 9.7 | S | „Beigaben-Ordner öffnen“ in der Sidebar | Finder öffnet den Ordner |
| 9.8 | S | `--tutorial-verify="<Ordner>"` (alle 21 Tutorials nacheinander per `--tutorial-file`) und `--tutorial-anchors="<Ordner>"` auf dem Mac | Exit 0, auch ohne Supermassive |
| 9.9 | P | „Signalwege“ ohne Supermassive starten | Voraussetzung mit Dragonfly Hall erfüllt; Vorführung und automatischer Durchlauf nehmen Dragonfly; Hinweistexte nennen keinen Installer |
| 9.10 | S | „BYOD und Dragonfly“ mit entferntem BYOD (aus `Contents/PlugIns` verschoben) | Hinweis erscheint und nennt „Alle neu suchen“ bzw. Neuinstallation, keinen Installer |
| 9.10a | S | Tutorial „Plugins“, erstes Ziel | Setzt Dragonfly Hall Reverb hinter den Amp; Fenster öffnet sich; Ziel wird erreicht |
| 9.11 | P | „Schneller arbeiten“, „Projekte verwalten“, „Leistung sparen“: Texte, Sprechblasen der Vorführung und Tastenziele | Überall ⌘D, ⌘S, ⇧⌘F statt Strg; die Ziele gelten mit der Befehlstaste, nicht mit ctrl |
| 9.12 | P | F1 (Tastenkürzel-Übersicht) auf einer Mac-Tastatur, mit und ohne fn | Übersicht öffnet sich, das Ziel in „Schneller arbeiten“ wird erreicht; sonst braucht der Text einen Hinweis auf fn+F1 |
| 9.13 | S | „Projekte verwalten“: Speichern unter, „Mit allen Dateien speichern unter …“ in einen neuen leeren Ordner, Projekt wieder öffnen | Native Dialoge; der Pfad „Dokumente → JamFoundry → Projekte“ aus dem Text stimmt im Finder; Wiederöffnen zählt als Ziel |
| 9.14 | S | „Zeig es mir“ für Block-Menüs (Signalwege) auf Retina-Bildschirm und auf zweitem Bildschirm | Das Rechtsklick-Menü öffnet sich direkt am Block, nicht verschoben oder auf dem anderen Bildschirm |
| 9.15 | K | „Jam-Tracks nach Maß“ und „Feinschliff“ von Hand durchspielen | Anker der Jam-Track-Bausteine, Graphic EQ, Pedal-Fenster und Effekt-Vorgaben sitzen richtig |

## 10. Update in der App

| # | | Test | Erwartet |
|---|---|---|---|
| 10.1 | P | Ältere Mac-Version aus „Programme“ starten, Update auf die neue (ZIP aus dem Release) | Download, Ersetzen des Bundles, Neustart in der neuen Version; Einstellungen und Bibliothek bleiben |
| 10.2 | P | Nach dem Update | Mikrofon-Abfrage kommt erneut (dokumentiert); Gatekeeper meldet sich nicht erneut, oder es ist dokumentiert |
| 10.3 | S | Update als Benutzer ohne Schreibrecht auf „Programme“ | Kein halbes Update; klarer Hinweis, was zu tun ist |
| 10.4 | S | Update aus einer translozierten App (gestartet aus „Downloads“) | Wird erkannt und nicht kaputt ersetzt |
| 10.5 | S | Netzwerk während des Downloads trennen | Abbruch mit Meldung, alte Version läuft weiter |

## 11. Problembericht und Diagnose

| # | | Test | Erwartet |
|---|---|---|---|
| 11.1 | P | Problembericht erstellen | Enthält macOS-Version, Modell, Prozessor (Apple Silicon/Intel), Audio-Gerät, Puffer, Log; kein Absturz |
| 11.2 | S | Bericht im Finder zeigen / per Mail teilen | Funktioniert |
| 11.3 | K | Absturz erzwingen (z. B. kaputtes Plugin), danach neu starten | FlightRecorder-Daten landen im nächsten Bericht |

## 12. Selbst bauen auf dem Mac

| # | | Test | Erwartet |
|---|---|---|---|
| 12.1 | S | `tools/mac/build.sh` auf frischem Mac mit Xcode-Kommandozeilenwerkzeugen | Baut, testet, `dist/JamFoundry.app` startet |
| 12.2 | K | `tools/mac/build.sh --universal` | `lipo -archs` zeigt `x86_64 arm64` |
| 12.3 | K | `--design-preview` und `--intro-preview` lokal | PNGs entstehen, App beendet sich |

---

**Ergebnis festhalten:** je Zeile „ok“, „Fehler“ (mit macOS-Version, Mac-Modell, Interface und
Problembericht), „Mensch nötig“ (nur für Agenten) oder „nicht geprüft“. Danach den Einstellungsordner zurückspielen.
