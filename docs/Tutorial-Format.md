# Tutorial-Format 1 (Spezifikation)

Ein Tutorial ist eine JSON-Datei, die der Tutorial Manager lädt und ausführt. Diese Spezifikation
ist verbindlich: Die App prüft jede Datei vollständig gegen sie, bevor sie startet.

Grundsätze:
- **Geschrieben von einem Agenten, nicht von Hand.** Darum gibt es für jede Aussage genau eine
  Schreibweise, jeden Wert mit festem Typ, keine Kurzformen und keine stillen Standardwerte für
  Felder, die etwas bedeuten.
- **Nur Daten.** Was eine Datei kann, legt der **Katalog** der App fest (`src/ui/tutorial/Catalog.cpp`):
  Anker, Abfragen, Aktionen, Ereignisse. Fehlt etwas, wird der Katalog in C++ erweitert, nicht das Format.
- **Der Vertrag ist maschinenlesbar.** `docs/tutorial-1.schema.json` (JSON Schema 2020-12) und
  `docs/Tutorial-Katalog.md` werden aus dem Katalog erzeugt; ein Test hält sie aktuell.
- **Ein Tutorial ändert nie Projekt oder Sound.** Aktionen navigieren nur. Handeln muss der Nutzer.

Ein vollständiges Beispiel ist `resources/tutorials/rundgang.tutorial.json`.

## 1. Datei

- Name `<id>.tutorial.json`, UTF-8, ein JSON-Objekt.
- Die App liest zwei Ordner, in dieser Reihenfolge:
  1. `resources/tutorials` (mitgeliefert);
  2. `tutorials` im Einstellungsordner (Windows `%APPDATA%\JamFoundry\tutorials`, Linux `~/JamFoundry/tutorials`).
- Eine gültige Datei im zweiten Ordner ersetzt ein mitgeliefertes Tutorial gleicher `id`. Eine
  fehlerhafte Datei ersetzt nie eine gültige; sie steht im Menü unter „Fehlerhafte Tutorial-Dateien“.
- Über „Tutorial-Datei öffnen …“ oder `--tutorial=<Datei>` lässt sich jede Datei für die laufende
  Sitzung laden.

## 2. Allgemeine Regeln

| Regel | Fehlercode |
|---|---|
| Unbekannte Felder sind Fehler. Einzige Ausnahme: `$schema` (Text) im Wurzelobjekt, wird ignoriert. | `unknownField` |
| Pflichtfelder müssen da sein. | `missingField` |
| Jeder Wert hat den angegebenen JSON-Typ. Wahrheitswerte sind `true`/`false`, nie `"true"` oder `1`. | `wrongType` |
| Ein Schlüssel steht in einem Objekt höchstens einmal. | `duplicateKey` |
| Listen sind nie leer. Optionale Listen lässt man weg, statt `[]` zu schreiben. | `emptyList` |
| Texte sind nie leer oder nur Leerzeichen. | `emptyText` |
| Ids: Buchstabe am Anfang, dann Buchstaben, Ziffern und einzelne Bindestriche (`^[A-Za-z][A-Za-z0-9]*(-[A-Za-z0-9]+)*$`). | `invalidValue` |
| Auswahlwerte (`enum`) nur aus der angegebenen Liste. | `invalidValue` |
| Ziel-Ids und Merker-Namen sind je Datei eindeutig. | `duplicateId` |

Texte sind reiner Text (Deutsch, `language` = `"de"`), ohne Auszeichnung. Zeilenumbrüche
bricht die Sidebar selbst um.

## 3. Wurzelobjekt (Tutorial)

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `format` | Ganzzahl, `1` | ja | Version dieser Spezifikation. Eine andere Zahl: `unsupportedFormat`, nichts weiter wird geprüft. |
| `id` | Id | ja | Eindeutig über alle Tutorials; Schlüssel für Fortschritt und `--tutorial=<id>`. |
| `version` | Ganzzahl ≥ 1 | ja | Version des Tutorials; bei inhaltlicher Änderung erhöhen. |
| `language` | `"de"` | ja | Sprache der Texte. |
| `title` | Text | ja | Name im Menü und Kopf der Sidebar. |
| `chapter` | Text | ja | Abschnitt im Menü. |
| `order` | Ganzzahl ≥ 0 | ja | Reihenfolge im Menü (aufsteigend, bei Gleichstand nach Titel). |
| `intro` | Text | ja | Steht in der Sidebar über den Zielen. |
| `outro` | Text | ja | Steht nach dem letzten Ziel unter „Geschafft!“. |
| `requires` | Liste von Voraussetzungen | nein | Nicht erfüllt: Das Tutorial startet nicht; die `reason`-Texte werden gezeigt. |
| `prepare` | Liste von Aktionen | nein | Laufen beim Start, in dieser Reihenfolge. |
| `goals` | Liste von Zielen | ja | Die Zwischenziele, in der Reihenfolge der Sidebar. |

## 4. Ziel

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `id` | Id | ja | Eindeutig im Tutorial; der Fortschritt merkt sich erreichte Ziel-Ids. |
| `title` | Text | ja | Zeile in der Sidebar. |
| `text` | Text | ja | Aufgabe, aufgeklappt beim aktuellen Ziel. |
| `optional` | Wahrheitswert | ja | `true`: hält den Ablauf nicht auf (siehe 9). |
| `baseline` | `"tutorialStart"` oder `"goalCurrent"` | ja | Ab wann `done` misst (siehe 9). |
| `tips` | Liste von Texten | nein | Ein Text pro Klick auf „Tipp“. |
| `done` | Bedingung | ja | Wann das Ziel erreicht ist. |
| `requires` | Liste von Voraussetzungen | nein | Beim Start nicht erfüllt: Das Ziel wird übersprungen. |
| `remember` | Liste von Merkern | nein | Beim Erreichen gemerkte Spuren (siehe 8). |
| `steps` | Liste von Schritten | nein | Die Vorführung „Zeig es mir“. |

Ein Ziel ohne `tips` und ohne `steps` ist gültig, ergibt aber die Warnung `noHelp`.

## 5. Schritt (Vorführung)

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `anchor` | Anker-Referenz | nein | Was aufleuchtet. Ohne: nur der Text, in der Sidebar. |
| `say` | Text | ja | Sprechblase am Anker und Text in der Sidebar. |
| `advance` | Weiter-Objekt | ja | Wann der nächste Schritt kommt. |
| `before` | Liste von Aktionen | nein | Laufen immer zuerst, in dieser Reihenfolge. |
| `skipIf` | Bedingung | nein | Gilt sie, wenn der Schritt an der Reihe ist, entfällt er. |

`advance` ist genau eine dieser Formen:

| Form | Weiter, wenn |
|---|---|
| `{"on": "click"}` | der Nutzer in die Fläche des Ankers klickt (der Klick wirkt normal). Braucht `anchor` (`clickWithoutAnchor`). |
| `{"on": "next"}` | der Nutzer „Weiter“ drückt (Sprechblase oder Sidebar). |
| `{"on": "goalDone"}` | nie von selbst: Die Vorführung endet, wenn das Ziel erreicht ist. |
| `{"on": "condition", "until": Bedingung}` | die Bedingung gilt (gemessen ab Beginn des Schritts). |
| `{"on": "time", "ms": Ganzzahl 100 … 600000}` | die Zeit vergangen ist. |

## 6. Referenzen

Anker, Abfragen, Aktionen und Ereignisse werden alle gleich geschrieben: ein Objekt mit `id` und
genau den **Schlüsseln**, die der Katalog für diese Id nennt, nicht mehr und nicht weniger.

```json
{ "id": "arrangement.record" }
{ "id": "chain.block", "block": "drive" }
{ "id": "track.arm", "track": { "by": "selected" } }
{ "id": "track.send", "track": { "by": "remembered", "name": "gitarre" }, "return": "A" }
```

| Art | Wo | Fehler bei unbekannter Id |
|---|---|---|
| Anker | `step.anchor`, Bedingung `showing` | `unknownAnchor` |
| Abfrage | Bedingungen `compare`, `changed`, `increased`, `decreased` | `unknownQuery` |
| Aktion | `before`, `prepare` | `unknownAction` |
| Ereignis | Bedingung `event` | `unknownEvent` |

Fehlender Schlüssel: `missingKey`. Überzähliger Schlüssel: `unknownField`. Wert nicht aus der
Liste: `invalidValue`. Die vollständige Liste aller Ids mit Schlüsseln steht in `docs/Tutorial-Katalog.md`.

Ein Anker ist eindeutig: Seine Id bezeichnet eine Rolle (nicht eine Beschriftung oder Position),
der Schlüssel wählt bei mehrfach vorhandenen Elementen genau eines. Jeder Anker kennt im Katalog
seinen Ort und den Weg dorthin (siehe 10).

## 7. Spurauswahl

Der Schlüssel `track` ist immer ein Objekt mit `by` und genau den Feldern dieser Form:

| Form | Meint |
|---|---|
| `{"by": "index", "index": 1 … 999}` | die Spur an dieser Stelle, 1 = oberste. |
| `{"by": "selected"}` | die ausgewählte Spur. |
| `{"by": "firstOfKind", "kind": "audio" \| "drum" \| "midi"}` | die oberste Spur dieser Art. |
| `{"by": "returnSlot", "slot": "A" \| "B" \| "C" \| "D"}` | die Return-Spur dieses Platzes. |
| `{"by": "added"}` | die zuletzt hinzugekommene, noch vorhandene Spur seit Start des Tutorials (die bei Start vorhandenen zählen nicht). |
| `{"by": "remembered", "name": Id}` | eine gemerkte Spur (siehe 8). |

Die Auswahl wird laufend neu aufgelöst („die ausgewählte Spur“ kann wechseln). Gibt es die Spur
nicht, ist ein Anker nicht zu sehen, und jede Abfrage über sie ist weder gleich noch ungleich (siehe 9).
Spurnamen sind bewusst keine Auswahl: Der Nutzer vergibt sie, und sie können doppelt vorkommen.

## 8. Merker

```json
"remember": [ { "name": "hall", "track": { "by": "added" } } ]
```

Erreicht der Nutzer das Ziel, merkt sich das Tutorial die Spur, die die Auswahl in diesem Moment
meint, unter `name`. Spätere Ziele verweisen mit `{"by": "remembered", "name": "hall"}` darauf.
Ein Verweis auf einen Namen, den kein **früheres** Ziel merkt, ist `unknownMemory`. Merker werden
mit dem Fortschritt gespeichert (siehe 11).

## 9. Bedingungen

Jede Bedingung ist ein Objekt mit `type` und genau den Feldern dieses Typs:

| `type` | Felder | Gilt, wenn |
|---|---|---|
| `compare` | `query`, `op`, `value` | der Wert der Abfrage `op` `value` ist. |
| `changed` | `query` | der Wert anders ist als zu Beginn der Messung (auch: vorher keine Spur, jetzt eine). |
| `increased` | `query`, `atLeast` (Zahl > 0) | der Wert um mindestens `atLeast` größer ist als zu Beginn. |
| `decreased` | `query`, `atLeast` (Zahl > 0) | der Wert um mindestens `atLeast` kleiner ist als zu Beginn. |
| `event` | `event`, `count` (Ganzzahl 1 … 1000) | das Ereignis seit Beginn der Messung mindestens `count`-mal kam. |
| `showing` | `anchor` | der Anker gerade auf dem Bildschirm ist (z. B. ein Fenster offen). |
| `all` | `of` (≥ 2 Bedingungen) | alle gelten. |
| `any` | `of` (≥ 2 Bedingungen) | mindestens eine gilt. |
| `not` | `condition` | die innere nicht gilt. |
| `never` | – | nie (das Ziel lässt sich nur überspringen). |

Zu `compare`:
- `op` ist `eq`, `ne`, `lt`, `le`, `gt` oder `ge`. Nur Abfragen vom Typ `number` erlauben die
  vier Größenvergleiche (`operatorNotAllowed`).
- `value` hat den Typ der Abfrage: `boolean` → `true`/`false`, `number` → Zahl, `text` → Text,
  `choice` → einer der genannten Werte (`valueTypeMismatch`, `invalidValue`).
- Liefert die Abfrage nichts (ihre Spur fehlt), gilt weder `eq` noch `ne`.

`increased` und `decreased` brauchen eine Abfrage vom Typ `number` (`queryNotNumeric`).

**Beginn der Messung.** `changed`, `increased`, `decreased` und `event` vergleichen mit dem
Zustand zu Beginn:
- `done` und `requires` eines Ziels: beim Start des Tutorials (`"baseline": "tutorialStart"`)
  oder erst, wenn das Ziel das aktuelle wird (`"baseline": "goalCurrent"`). `goalCurrent` braucht
  man, wenn frühere Ziele denselben Wert ändern („eine Spur mehr als vorher“).
- `until` und `skipIf` eines Schritts: beim Beginn des Schritts.

**Ablauf der Ziele.**
- Alle Ziele werden ab ihrem Beginn laufend geprüft (zehnmal pro Sekunde), auch spätere. Was der
  Nutzer schon getan hat, hakt die App sofort ab. Erreicht bleibt erreicht.
- Das aktuelle Ziel ist das erste offene. Ein offenes optionales Ziel gilt als übersprungen, sobald
  ein späteres erreicht ist. Übersprungene Ziele werden noch abgehakt, wenn ihre Bedingung später gilt.
- Fertig ist das Tutorial, wenn alle nicht optionalen Ziele erreicht oder übersprungen sind.

## 10. Voraussetzungen, Aktionen und Navigation

Eine Voraussetzung ist `{"check": Bedingung, "reason": Text}`, z. B.:

```json
{ "check": { "type": "compare", "query": { "id": "plugins.available", "name": "Ton Tuner" }, "op": "eq", "value": true },
  "reason": "Der Ton Tuner wurde von der Plugin-Suche nicht gefunden." }
```

Aktionen navigieren nur: Ansicht wechseln, Fenster, Menüs und Block-Regler öffnen oder schließen.

**Automatische Navigation.** Jeder Anker hat im Katalog einen Weg (z. B. `jamtrack.style`: ins
Arrangement, Jam-Track-Fenster öffnen). Vor einem Schritt:
1. laufen seine `before`-Aktionen;
2. ist der Anker nicht auf dem Bildschirm, läuft sein Weg;
3. wartet die App bis zu 3 s, bis er erscheint (Fenster gehen verzögert auf). Erscheint er nicht, steht
   der Text nur in der Sidebar, und bei `click` und `goalDone` gibt es „Weiter“.

`before` braucht man also nur für Wege, die der Katalog nicht kennt.

## 11. Fortschritt

Die App speichert je Tutorial-`id` die erreichten Ziel-Ids, die gemerkten Spuren und ob es fertig ist
(`tutorial-progress.json` im Einstellungsordner). Ein begonnenes Tutorial setzt beim nächsten
Start dort fort; diese Ziele zählen als erreicht. Ein fertiges beginnt von vorn. Ändert sich eine
Datei, bleiben erreichte Ziele erhalten, deren Id es noch gibt.

## 12. Fehlercodes

Jeder Befund hat `severity` (`error` oder `warning`), `path` (JSON-Pointer auf die Stelle,
z. B. `/goals/1/steps/0/anchor/id`; leer = ganze Datei), `code` und `message` (Deutsch).
Eine Datei mit mindestens einem `error` startet nicht.

| Code | Art | Bedeutung |
|---|---|---|
| `invalidJson` | error | Kein gültiges JSON. |
| `fileNotFound` | error | Datei fehlt. |
| `unsupportedFormat` | error | `format` ist nicht 1. |
| `missingField` | error | Pflichtfeld fehlt. |
| `unknownField` | error | Feld, das es an dieser Stelle nicht gibt. |
| `wrongType` | error | Falscher JSON-Typ. |
| `emptyText` | error | Leerer Text. |
| `emptyList` | error | Leere Liste. |
| `duplicateKey` | error | Schlüssel doppelt im selben Objekt. |
| `duplicateId` | error | Ziel-Id oder Merker-Name doppelt. |
| `invalidValue` | error | Wert außerhalb der erlaubten Werte oder Grenzen, ungültige Id. |
| `unknownAnchor`, `unknownQuery`, `unknownAction`, `unknownEvent` | error | Id nicht im Katalog. |
| `missingKey` | error | Schlüssel einer Referenz fehlt. |
| `operatorNotAllowed` | error | Größenvergleich auf einer Abfrage, die keine Zahl liefert. |
| `valueTypeMismatch` | error | `value` passt nicht zum Typ der Abfrage. |
| `queryNotNumeric` | error | `increased`/`decreased` auf einer Abfrage, die keine Zahl liefert. |
| `tooFewItems` | error | `all`/`any` mit weniger als zwei Bedingungen. |
| `clickWithoutAnchor` | error | `click` ohne Anker. |
| `unknownMemory` | error | Verweis auf einen Merker, den kein früheres Ziel setzt. |
| `noHelp` | warning | Ziel ohne Tipps und ohne Schritte. |
| `replacesTutorial` | warning | Diese Datei ersetzt ein Tutorial gleicher Id aus einem früheren Ordner. |

## 13. Werkzeuge

Alle Schalter am Programm (`JamFoundry.exe`, Arbeitsverzeichnis = Projektordner):

| Schalter | Wirkung |
|---|---|
| `--tutorial-schema="<Ordner>"` | Schreibt `tutorial-1.schema.json` und `Tutorial-Katalog.md`, beendet sich (Exit 0). Dieselben Dateien liegen in `docs/`. |
| `--tutorial-check="<Datei oder Ordner>"` | Prüft die Datei bzw. alle `*.tutorial.json` des Ordners, schreibt den Bericht nach stdout, beendet sich mit Exit 0 (alles gültig) oder 1. Mit `--tutorial-report="<Datei>"` zusätzlich als Datei (unter Windows sicherer, weil die App keine Konsole hat). Öffnet kein Fenster und ändert keine Einstellungen. |
| `--tutorial-preview="<Ordner>"` | Führt `--tutorial-file="<Datei>"` (sonst den Rundgang) auf simuliertem Interface aus: je Ziel ein Bild mit dem ersten Tipp, je Schritt ein Bild des Fensters, in dem der Anker liegt (App, eigenes Fenster oder Menü), dazu `report.json`; beendet sich. Schreibt die **echten Einstellungen** neu: vorher sichern. |
| `--tutorial=<id oder Datei>` | Startet ein Tutorial direkt. |

Bericht von `--tutorial-check`:

```json
{ "format": 1, "valid": false, "files": [
  { "file": "…/x.tutorial.json", "valid": false, "diagnostics": [
    { "severity": "error", "path": "/goals/1/done/op", "code": "operatorNotAllowed", "message": "…" } ] } ] }
```

`report.json` von `--tutorial-preview`:
- `steps`: je Schritt `goal`, `step` (ab 0), `anchor` (aufgelöst, z. B. `track.arm/<uuid>`),
  `found`, `screen` (`[x, y, w, h]`, wenn gefunden), `window` (`main`, `window`, `menu`), `image`.
- `goals`: je Ziel `result`:
  - `alreadyReached`: beim Start schon erfüllt;
  - `reached`;
  - `skippedByPreview`: Die Vorschau handelt nicht selbst und überspringt das Ziel nach der Vorführung.

`found: false` heißt: Der Anker ist trotz Navigation nicht erschienen. Dann stimmt die Referenz
nicht, oder der Katalog-Weg fehlt.

Empfohlener Ablauf für einen Agenten:
1. Schema und Katalog lesen.
2. Datei schreiben.
3. `--tutorial-check` laufen lassen, bis die Datei gültig ist.
4. `--tutorial-preview` laufen lassen, Bilder und `report.json` prüfen.

## 14. Änderungen am Format

- Neue Katalogeinträge (Anker, Abfragen, Aktionen, Ereignisse, Auswahlwerte) ändern `format` nicht.
- Jede andere Änderung an Feldern oder Bedeutungen erhöht `format`. Die App lehnt Dateien mit einem
  höheren `format` ab, statt sie halb zu verstehen.
