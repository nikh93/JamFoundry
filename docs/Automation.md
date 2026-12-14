# MCP-Schnittstelle für Agenten und E2E-Tests

JamFoundry bringt einen eigenen **MCP-Server** (Model Context Protocol) mit. Agenten wie Claude Code
bedienen damit die laufende App: Sie lesen den Zustand, klicken, ziehen, tippen, drücken Tasten,
öffnen Fenster, laden und speichern Projekte, ändern den Sound und machen Bilder. Dieselben Werkzeuge
treiben die automatischen **End-to-End-Tests** auf Windows, macOS und Linux.

## Starten

    JamFoundry --mcp [--mcp-port-file=<Datei>] [--profile=<Ordner>] [--simulated-audio] [--mcp-token=<Token>]

| Schalter | Wirkung |
|---|---|
| `--mcp` / `--mcp=<Port>` | MCP über HTTP („Streamable HTTP“) auf `http://127.0.0.1:<Port>/mcp`; ohne Port ein freier. Die Adresse steht auf stdout und im Log. |
| `--mcp-port-file=<Datei>` | Schreibt `{"url", "port", "version"}` als JSON, sobald der Server lauscht (zuletzt, also kann ein Starter darauf warten). |
| `--mcp-token=<Token>` | Verlangt `Authorization: Bearer <Token>`. |
| `--profile=<Ordner>` | Eigenes Profil: Einstellungen, Log, Caches und der Dokumente-Ordner (Projekte, Modelle, Problemberichte) liegen darin. Die echten Einstellungen bleiben unberührt. |
| `--simulated-audio` | Die simulierten Geräte der Assistent-Vorschau statt der echten (CI-Rechner ohne Ton, reproduzierbare Läufe). |

Mit `--mcp` startet weder der Einrichtungsassistent noch die Intro-Animation. Der Server nimmt nur
Verbindungen von 127.0.0.1 an. Anfragen mit fremdem `Origin` (eine Webseite im Browser) werden
abgewiesen.

### In Claude Code einbinden

App starten (aus dem Projektordner, damit `resources/` gefunden wird), dann:

    claude mcp add --transport http jamfoundry http://127.0.0.1:<Port>/mcp

Für Clients, die nur stdio-Server starten: `python3 tools/mcp/jamfoundry_mcp.py stdio` startet die
gebaute App selbst (eigenes Profil in einem Temp-Ordner, simuliertes Audio; `JAMFOUNDRY_PROFILE`
und `JAMFOUNDRY_REAL_AUDIO=1` ändern das) und reicht JSON-RPC-Zeilen durch. Mit `--url` verbindet
sie sich mit einer laufenden App. Einzelaufruf zum Ausprobieren:

    python3 tools/mcp/jamfoundry_mcp.py call --url http://127.0.0.1:<Port>/mcp get_state

## Werkzeuge

| Werkzeug | Zweck |
|---|---|
| `about` | Steckbrief der App: was sie ist (Ansichten, Funktionen), Version, System, Pfade (Programm, Ressourcen, Einstellungen, Log, Dokumente, Handbuch, Profil), Größe der Bibliothek, Audiogerät, Tutorials, Werkzeuge dieser Schnittstelle |
| `help` | Antworten aus dem mitgelieferten Handbuch (deutsch): ohne Argumente das Inhaltsverzeichnis mit Ids; `search` findet die passenden Abschnitte (alle Wörter, auch gebeugt, beste zuerst, mit der Fundzeile); `section` gibt einen Abschnitt mit Unterabschnitten im Wortlaut (`max_chars` kürzt) |
| `get_state` | Ansicht, Projekt, Transport, Spuren (mit `clips: true` jeder Clip), Live-Sound, Audiogerät, Tutorial, offene Fenster, Fokus |
| `get_ui` | Fenster und Bedienelemente: Pfad (`w0/4/2`), Typ, Barrierefreiheits-Rolle, Text, Wert, Tooltip, Anker, Bildschirmrechteck. Flach (Standard) oder als Baum; `filter`, `role`, `window`, `limit` |
| `list_anchors` | Die Tutorial-Anker auf dem Bildschirm (stabile Namen wie `arrangement.record`, `chain.block/drive`, `track.arm/<uuid>`); `all: true` den ganzen Katalog mit Weg dorthin |
| `list_catalog` | Abfragen, Navigationsaktionen, Ereignisse, Anker des Tutorial-Katalogs mit ihren Schlüsseln |
| `query` | Werte des Katalogs lesen (`transport.tempo`, `rig.block.on` mit `block`, `track.armed` mit `track`); mehrere mit `queries` |
| `click`, `drag`, `scroll`, `hover` | Zeiger wie von der Maus, über das Fenster des Betriebssystems (Rechtsklick, Doppelklick, gehaltene Tasten) |
| `press_key`, `type_text` | Tasten (`space`, `mod+s`, `shift+tab`, `escape`; `mod` = Cmd auf dem Mac, sonst Strg) und Text in Felder |
| `set_value` | Regler, Auswahl, Schalter, Textfeld direkt auf einen Wert setzen |
| `dismiss` | Menüs schließen, weitere Fenster schließen, Dialogknopf drücken |
| `list_commands`, `run_command` | Die Tastaturbefehle der App mit Kürzeln, ausführen nach Id oder Name |
| `navigate` | Navigationsaktionen der Tutorials: `view:arrangement`, `open:block:delay`, `menu:addTrack` … |
| `transport` | Abspielen, Stopp, Aufnahme, Position (Takt), Tempo, Loop |
| `project` | Neu, Öffnen, Speichern (unter), Audio importieren, Exportieren (Mix oder Stems), Spur anlegen, Rückgängig/Wiederholen – ohne Dateidialog |
| `get_sound`, `set_sound` | Der ganze Live-Sound als JSON; einzelne Eigenschaften oder einen ganzen Sound setzen |
| `import_models` | NAM-Modelle oder IRs in die Bibliothek (und ins Rig) |
| `play_input` | Eine WAV-Datei als Gitarreneingang einspeisen (Hören, Aufnehmen ohne Gitarre) |
| `tutorial` | Liste, Start, Stopp, Stand der Ziele |
| `wait_for` | Warten auf Anker, Text, Fenster, Abfragewert oder Leerlauf (Import, Render, Export fertig) |
| `screenshot` | PNG oder JPEG vom Hauptfenster, einem Fenster, allen Fenstern zusammen oder einem Bauteil; `save_to` |
| `get_log` | Die letzten Zeilen des Logs (auch jeder MCP-Aufruf steht dort als `[MCP] …`) |
| `quit` | Beenden mit Exit-Code |

**Ziele** (`target`) für die Eingabewerkzeuge: `{"anchor": …}`, `{"path": …}` aus `get_ui`,
`{"text": …}` (sichtbarer Text, Titel oder Tooltip; mit `role`, `type`, `exact`, `index`, `window`)
oder `{"x", "y"}` in Koordinaten eines Fensters (Standard: Hauptfenster), dazu `offset_x`/`offset_y`.

Die Eingabewerkzeuge antworten nach einer kurzen Pause (`wait_ms`) mit der Fensterliste. So sieht der
Agent, ob ein Menü oder Dialog aufging. Öffnet eine Aktion einen modalen Dialog mit eigener
Nachrichtenschleife, kommt die Antwort sofort mit `dialog_open: true`. Der Agent beantwortet den
Dialog dann mit `click` oder `dismiss button=…`.

## Aufbau

| Datei | Inhalt |
|---|---|
| `src/automation/McpServer.h` | `McpProtocol` (JSON-RPC 2.0, `initialize`, `tools/list`, `tools/call`, ohne Transport), `McpHttpServer` (Socket-Threads, HTTP/1.1 mit Keep-alive, Origin- und Token-Prüfung), `callOnMessageThread` (jeder Aufruf läuft im Message-Thread, der HTTP-Thread wartet) |
| `src/automation/UiDriver.h` | App-unabhängig: Fensterliste, Beschreibung der Bauteile (Barrierefreiheit von JUCE), Pfade, Suche nach Text, Zeiger, Rad und Tasten über `ComponentPeer`, Bilder |
| `src/ui/MainComponentAutomation.cpp` | `MainComponent::addAutomationTools`: alle Werkzeuge; der Wächter für modale Dialoge sitzt in der Hülle `add` |
| `src/Main.cpp` | Schalter, Start und Ende des Servers (vor dem Fenster beendet) |
| `src/config/AppPaths.h` | `setProfileFolder` für `--profile` |
| `tools/mcp/jamfoundry_mcp.py` | Python-Client, Starter, stdio-Brücke (nur Standardbibliothek) |
| `tools/mcp/e2e.py`, `tests/e2e/*.e2e.json` | E2E-Runner und Szenarien |
| `src/automation/HelpIndex.h` | Das Handbuch für `help`: Abschnitte mit Id und Gliederung, Suche, Abschnitt mit Unterabschnitten |
| `tests/AutomationTests.cpp` | Unit-Tests: Protokoll, HTTP über einen echten Socket (auch eine Antwort größer als der Sendepuffer), Tastensyntax, Beschreibung der Bauteile, Handbuch-Suche |

Ein neues Werkzeug: in `addAutomationTools` mit `add({ name, title, description, schema, run, readOnly })`
eintragen. `run` bekommt die Argumente und ruft `reply` genau einmal auf, sofort oder später
(Timer, Rückruf). Für Werte, die Tutorials auch brauchen, lieber eine Abfrage im Katalog anlegen
(`docs/Tutorial.md`): `query` und `wait_for` können sie dann ohne Weiteres.

## E2E-Tests

    python3 tools/mcp/e2e.py [--app <Programm>] [--out build/e2e] [--filter <Name>]

Unter Linux ohne Desktop mit `xvfb-run -a -s "-screen 0 1920x1080x24"` davor. Jedes Szenario bekommt eine
frische App mit eigenem Profil und simuliertem Audio und wird danach beendet. `build/e2e/report.json`
enthält Schritte und Zeiten, dazu kommen die Bilder der Szenarien. Bei einem Fehler legt der Runner
außerdem `failure.png` (alle Fenster) und die letzten Logzeilen ab. Ohne `--app` nimmt der Runner
den Build dieses Checkouts.

Szenario (`tests/e2e/<name>.e2e.json`):

```json
{ "name": "beispiel", "description": "…",
  "steps": [
    { "tool": "navigate", "args": { "action": "view:arrangement" } },
    { "tool": "get_state", "expect": { "tracks": { "len": 2 } }, "save": { "first": "tracks.0.id" } },
    { "tool": "click", "args": { "target": { "anchor": "track.arm/${first}" } } },
    { "tool": "query", "args": { "id": "track.armed", "track": 1 }, "expect": { "value": true } },
    { "tool": "project", "args": { "action": "open", "path": "${tmp}/fehlt.tonproj" }, "error": true },
    { "screenshot": "armed" }
  ] }
```

- `expect`: gepunkteter Pfad in den Daten des Werkzeugs → Wert oder Operator (`gt`, `ge`, `lt`, `le`,
  `ne`, `contains`, `len`, `exists`, `approx` mit `tolerance`).
- `save` merkt Werte für `${name}`; dazu kommen `${tmp}` (Ordner des Szenarios), `${repo}`, `${resources}` und `${platform}`.
- `error: true` oder ein Textstück erwartet einen Fehler. Weitere Schritte: `make_wav` (Sinus-WAV),
  `expect_file` (mit `min_bytes`), `sleep_ms`; `platforms` begrenzt ein Szenario auf Systeme.
- Wo möglich Anker und Katalog-Abfragen verwenden: Texte der Oberfläche sind deutsch und ändern sich.

CI: `.github/workflows/e2e.yml` baut die App auf Linux, macOS und Windows und führt alle Szenarien aus
(bei jedem Push auf `main`, `claude/**`, `codex/**` und bei Pull Requests). Bericht, Bilder und Logs
liegen als Artefakt `JamFoundry-e2e-<System>` bereit.

Fragt ein Agent nach der App selbst („Was kann JamFoundry?“, „Wie friere ich eine Spur ein?“), nimmt er
`about` und `help`. So antwortet er aus dem Handbuch der installierten Version statt aus dem Gedächtnis.
Das Handbuch ist `docs/Arrangement.md`, in den Paketen `resources/Handbuch.md`.

Eingabewerkzeuge holen die App zuerst nach vorn: macOS schließt Menüs einer App im Hintergrund und
gibt ihren Feldern keine Tasten.

## Grenzen

- Native Dateidialoge des Systems lassen sich nicht bedienen. Dafür gibt es `project`, `import_models`
  und `play_input` mit Pfaden.
- Plugin-Fenster (VST3) erscheinen in der Fensterliste und im Bild. Bauteile darin sieht `get_ui` nur,
  wenn das Plugin JUCE-Bauteile hat. Klicks per Koordinate gehen immer.
- Künstliche Eingaben gehen an die App, nicht an das Betriebssystem: Was ein anderes Programm
  verdeckt, trifft der Klick trotzdem nicht (Fehlermeldung „Nothing of the app at …“).
- Liegt ein Ziel (Anker, Pfad, Text) in einem gescrollten Bereich außer Sicht, wird es wie von Hand
  erst hineingescrollt, dann geklickt oder gelesen.
- Menüs nehmen ein Loslassen erst 250 ms nach dem Öffnen an. `click` wartet dafür bei Menüeinträgen 300 ms.
- Ein Werkzeugaufruf wartet höchstens `timeoutMs` des Werkzeugs plus `timeout_ms` der Argumente.
  Danach meldet er einen Fehler, und die App läuft weiter.
