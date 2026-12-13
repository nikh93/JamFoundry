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

**Damit eine Datei läuft** (jeder Punkt ist eine Prüfung der App; Einzelheiten in den Abschnitten):
1. Ein JSON-Objekt in UTF-8, Name endet auf `.tutorial.json` (1).
2. `format` ist `1`, `catalog` höchstens die Revision der App (3, `docs/Tutorial-Katalog.md`).
3. Alle Pflichtfelder da, keine unbekannten Felder, jeder Wert im richtigen Typ (2, 3–15).
4. Jedes Ziel hat eine `done`-Bedingung; Anker, Abfragen, Aktionen und Ereignisse stehen im Katalog (4–10).
5. Jede genannte Datei (Bild, Hörbeispiel, Übung) liegt im Ordner der Tutorial-Datei oder darunter;
   ein Übungsprojekt ist mit allen Dateien gespeichert (1, 12, 13).
6. Jede Übersetzung neben der Datei deckt jeden Text ab und hat dieselbe `version` (15).
7. `--tutorial-check` meldet `"valid": true` (18). Was dort gültig ist, startet in der App.
8. Weitergegeben wird es als Paket `<id>.tutorial.zip` (`--tutorial-pack`), importiert über das
   Tutorial-Menü (16).

## 1. Datei

- Ein JSON-Objekt in UTF-8; der Name endet auf `.tutorial.json`. Empfohlen ist `<id>.tutorial.json`;
  maßgeblich ist das Feld `id`, nicht der Name.
- Die App liest zwei Ordner, in dieser Reihenfolge, jeweils die Dateien im Ordner selbst und eine
  Ebene darunter (Ordner, deren Name mit `.` beginnt, nicht):
  1. `resources/tutorials` (mitgeliefert);
  2. `tutorials` im Einstellungsordner (Windows `%APPDATA%\JamFoundry\tutorials`, Linux
     `~/JamFoundry/tutorials`). Hier legt der Import jedes Tutorial in einen eigenen Ordner
     `<id>/` (siehe 16).
- Eine gültige Datei im zweiten Ordner ersetzt ein mitgeliefertes Tutorial gleicher `id`. Eine
  fehlerhafte Datei ersetzt nie eine gültige; sie steht im Menü unter „Fehlerhafte Tutorial-Dateien“.
- „Tutorial-Datei nur für diese Sitzung öffnen …“ im Tutorial-Menü oder `--tutorial=<Datei>` lädt
  jede Datei, ohne sie zu kopieren (zum Schreiben und Testen). Für Nutzer ist der Import da (16).
- Bilder, Hörbeispiele und Übungsdateien liegen neben der Datei oder in Unterordnern (siehe 12, 13).
  Pfade sind relativ, mit `/` getrennt; kein Teil beginnt mit `.`, kein Pfad mit `/`, `\` oder
  einem Laufwerk (`invalidValue`). Fehlt die Datei: `mediaNotFound`.
- Ändert sich die Datei eines laufenden Tutorials (oder ihre Übersetzung), lädt die App sie binnen
  einer Sekunde neu. Erreichte Ziele bleiben erreicht. Hat die neue Fassung Fehler, läuft die alte
  weiter, und die Sidebar sagt es.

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

Texte sind Deutsch (`language` = `"de"`). Zeilenumbrüche bricht die Sidebar selbst um. Die Texte
für Menschen außer `title`, `chapter`, `label` und `alt` kennen die **Auszeichnung** aus 2a; in allen
anderen ist `*` ein gewöhnliches Zeichen.

### 2a. Auszeichnung

Genau diese Mittel gibt es; alles andere ist reiner Text:

| Schreibweise | Wirkung |
|---|---|
| `**fett**` | fett |
| `*kursiv*` | kursiv |
| `[Text](https://adresse)` | Link. Nur `https` (ohne Leerzeichen und Klammern in der Adresse); der Linktext ist einfacher Text. Ein Klick fragt zuerst („Link öffnen?“, mit der vollen Adresse) und öffnet dann den Browser. |
| Leerzeile | neuer Absatz |
| Zeilen mit `- ` am Anfang | Aufzählung (ein Eintrag je Zeile) |
| `\*`, `\[`, `\\` | ein wörtliches `*`, `[` oder `\` |

Eine Auszeichnung muss im selben Absatz bzw. Aufzählungseintrag geschlossen werden; ein nicht
geschlossenes `**` oder `*`, ein `[` ohne `](https://…)` oder eine Adresse ohne `https://` ist
`invalidMarkup`. (Soll ein einzelnes `*` Text sein, schreibt man `\*`.) Wo kein Platz für
Auszeichnung ist (Fenstertitel, Rückfragen), zeigt die App den Text ohne ihre Zeichen. Eine
Übersetzung (15) muss dieselben Links enthalten wie das Original, sonst `linkMismatch`.

## 3. Wurzelobjekt (Tutorial)

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `format` | Ganzzahl, `1` | ja | Version dieser Spezifikation. Eine andere Zahl: `unsupportedFormat`, nichts weiter wird geprüft. |
| `catalog` | Ganzzahl ≥ 1 | ja | Die Katalog-Revision, für die die Datei geschrieben ist (`docs/Tutorial-Katalog.md` nennt die aktuelle). Größer als die der App: nur `catalogTooNew`, das Menü zeigt „braucht eine neuere JamFoundry-Version“. |
| `id` | Id | ja | Eindeutig über alle Tutorials; Schlüssel für Fortschritt und `--tutorial=<id>`. |
| `version` | Ganzzahl ≥ 1 | ja | Version des Tutorials; bei inhaltlicher Änderung erhöhen. |
| `keepsProgressFrom` | Ganzzahl 1 … `version` | ja | Fortschritt, den eine ältere Version gespeichert hat, gilt nicht mehr (siehe 11). Gleich `version` setzen, wenn Ziele etwas anderes bedeuten als vorher. |
| `language` | `"de"` | ja | Sprache der Texte (Übersetzungen siehe 15). |
| `title` | Text | ja | Name im Menü und Kopf der Sidebar. |
| `chapter` | Text | ja | Abschnitt im Menü. |
| `order` | Ganzzahl ≥ 0 | ja | Reihenfolge im Menü (aufsteigend, bei Gleichstand nach Titel). |
| `intro` | Text | ja | Steht in der Sidebar über den Zielen. |
| `outro` | Text | ja | Steht nach dem letzten Ziel unter „Geschafft!“. |
| `after` | Liste von Tutorial-Ids | nein | Empfohlen vorher. Das Menü nennt unfertige davon; nach dem letzten fertigen bietet die Sidebar dieses Tutorial als „Als Nächstes“ an. Unbekannte Id: Warnung `unknownTutorial`. Sich selbst: `invalidValue`. |
| `offer` | `"never"` oder `"afterSetup"` | ja | `afterSetup`: nach dem Einrichtungsassistenten einmal angeboten, wenn es noch nie lief. Bieten mehrere es an, gilt das mit der kleinsten `order` (Warnung `duplicateOffer`). |
| `practice` | Übung | ja | Wo das Tutorial spielt: im Projekt und Sound des Nutzers oder in einer Übung (siehe 12). |
| `nudge` | Anstoß | ja | Wann sich die Hilfe von selbst anbietet (siehe 13); ein Ziel kann es überschreiben. |
| `requires` | Liste von Voraussetzungen | nein | Nicht erfüllt: Das Tutorial startet nicht; die `reason`-Texte werden gezeigt. |
| `prepare` | Liste von Aktionen | nein | Laufen beim Start, in dieser Reihenfolge. |
| `goals` | Liste von Zielen | ja | Die Zwischenziele, in der Reihenfolge der Sidebar. |

## 4. Ziel

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `id` | Id | ja | Eindeutig im Tutorial; der Fortschritt merkt sich erreichte Ziel-Ids. |
| `title` | Text | ja | Zeile in der Sidebar. |
| `text` | Text | ja | Aufgabe, aufgeklappt beim aktuellen Ziel. |
| `reached` | Text | nein | Rückmeldung: erscheint beim Erreichen in der Zeile des Ziels, bis das nächste Ziel erreicht ist. |
| `optional` | Wahrheitswert | ja | `true`: hält den Ablauf nicht auf (siehe 9). |
| `baseline` | `"tutorialStart"` oder `"goalCurrent"` | ja | Ab wann `done` misst (siehe 9). |
| `tips` | Liste von Texten | nein | Ein Text pro Klick auf „Tipp“. |
| `done` | Bedingung | ja | Wann das Ziel erreicht ist. Nur hier erlaubt: `{"type": "confirmed"}` (siehe 9). |
| `requires` | Liste von Voraussetzungen | nein | Beim Start nicht erfüllt: Das Ziel wird übersprungen. |
| `remember` | Liste von Merkern | nein | Beim Erreichen gemerkte Spuren (siehe 8). |
| `steps` | Liste von Schritten | nein | Die Vorführung „Zeig es mir“. |
| `lostIf` | Bedingung | nein | Wird sie wahr, nachdem das Ziel erreicht ist, ist es wieder offen (siehe 11). Darf die eigenen Merker des Ziels nennen. |
| `nudge` | Anstoß | nein | Ersetzt für dieses Ziel den Anstoß des Tutorials. |
| `keys` | Liste von Tasten | nein | Tastenkürzel, die zum Ziel führen; die Sidebar zeigt sie als Tasten (siehe 13). |
| `image` | `{"file": Pfad .png/.jpg/.jpeg/.gif, "alt": Text}` | nein | Bild unter dem Text; `alt` beschreibt es für Vorleser. Ein GIF läuft in der Sidebar als Schleife, mit Pause-Knopf (siehe 13). |
| `video` | `{"file": Pfad .mp4/.webm, "alt": Text, "poster": Pfad .png/.jpg/.jpeg}` | nein | Vorschaubild mit Abspielknopf; öffnet das Video im Abspielprogramm des Systems (siehe 13). |
| `listen` | Liste von `{"label": Text, "file": Pfad .wav/.flac, "play": "throughRig" oder "asIs"}` | nein | Hörbeispiele; `play` ist Pflicht: `throughRig` lässt die DI-Aufnahme statt der Gitarre durch das Live-Rig laufen, `asIs` spielt die Datei unverändert („so soll es klingen“), das Rig schweigt solange. |
| `manual` | `{"section": Text}` | nein | Knopf „Im Handbuch: …“: zeigt diesen Abschnitt des Handbuchs (Überschrift `##` oder `###` in `docs/Arrangement.md`, wörtlich; sonst `unknownManualSection`). |
| `solution` | Liste von Lösungsschritten | nein | Was ein Nutzer tut, um das Ziel zu erreichen; `--tutorial-verify` führt es aus (siehe 14). |

Ein Ziel ohne `tips` und ohne `steps` ist gültig, ergibt aber die Warnung `noHelp`; eines ohne
`solution` die Warnung `noSolution`. Beides gilt nicht für ein Ziel mit `{"type": "confirmed"}`:
`--tutorial-verify` drückt dort selbst „Weiter“.

## 5. Schritt (Vorführung)

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `anchor` | Anker-Referenz | nein | Was aufleuchtet. Ohne: nur der Text, in der Sidebar. |
| `say` | Text | ja | Sprechblase am Anker und Text in der Sidebar. |
| `advance` | Weiter-Objekt | ja | Wann der nächste Schritt kommt. |
| `before` | Liste von Aktionen | nein | Laufen immer zuerst, in dieser Reihenfolge. |
| `skipIf` | Bedingung | nein | Gilt sie, wenn der Schritt an der Reihe ist, entfällt er. |
| `keys` | Liste von Tasten | nein | Tasten, die diesen Schritt ersetzen; in der Sprechblase gezeigt. |
| `image` | wie beim Ziel | nein | Bild (auch GIF) unter dem Text des Schritts in der Sidebar. |
| `video` | wie beim Ziel | nein | Video mit Vorschaubild unter dem Text des Schritts. |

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
| `confirmed` | – | der Nutzer in der Sidebar „Weiter“ (oder F4) drückt. Nur als ganze Bedingung `done` eines Ziels (sonst `invalidValue`); für Erklärungen und „hör dir das an“. Ein solches Ziel hat statt „Überspringen“ den Knopf „Weiter“. |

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
- `lostIf` eines Ziels: wenn das Ziel erreicht wird (und nach einem Projektwechsel neu).
- `until` und `skipIf` eines Schritts: beim Beginn des Schritts.

**Ablauf der Ziele.**
- Alle Ziele werden ab ihrem Beginn laufend geprüft (zehnmal pro Sekunde), auch spätere. Was der
  Nutzer schon getan hat, hakt die App sofort ab. Erreicht bleibt erreicht (Ausnahmen: `lostIf`
  und Projektwechsel, siehe 11).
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

Die App speichert je Tutorial-`id` die erreichten Ziel-Ids, die gemerkten Spuren, die `version`
und ob es fertig ist (`tutorial-progress.json` im Einstellungsordner). Ein begonnenes Tutorial setzt
beim nächsten Start dort fort; diese Ziele zählen als erreicht. Ein fertiges beginnt von vorn.
Ändert sich eine Datei, bleiben erreichte Ziele erhalten, deren Id es noch gibt, außer der
Fortschritt stammt von einer `version` kleiner als `keepsProgressFrom`: dann beginnt es neu.

**Wieder offen.** Erreicht bleibt erreicht, mit zwei Ausnahmen:
- `lostIf` des Ziels wird wahr (z. B. die angelegte Spur ist wieder gelöscht). Das Ziel ist wieder
  offen, seine Merker sind vergessen, und die Sidebar sagt es.
- Der Nutzer öffnet ein anderes Projekt. Alle Merker und „hinzugekommene Spuren“ sind vergessen,
  offene Ziele messen ab dem neuen Projekt; erreichte bleiben erreicht.

**Pause.** Solange ein Dialog offen ist (modale Fenster, der Einrichtungsassistent), hält die
Vorführung an und sagt warum; das Prüfen der Ziele läuft weiter.

## 12. Übung

`practice` legt fest, wo das Tutorial spielt:

```json
"practice": { "project": { "from": "blank" }, "sound": { "from": "cleanEffects" } }
```

| Feld | Formen | Bedeutung |
|---|---|---|
| `project` | `{"from": "current"}` | im Projekt des Nutzers. |
| | `{"from": "blank"}` | in einem neuen, leeren Übungsprojekt. |
| | `{"from": "file", "file": Pfad .tonproj}` | in einer Kopie dieses Projekts (mit seinem Ordner `Audio` daneben). |
| `sound` | `{"from": "current"}` | mit dem Sound des Nutzers. |
| | `{"from": "cleanEffects"}` | Amp, Box und Klangregelung des Nutzers, alle Effekte aus, Kette in Grundordnung. |
| | `{"from": "file", "file": Pfad .json}` | mit diesem Sound (Format des Sound-Exports). |
| | `{"from": "project"}` | mit dem Sound, der im Übungsprojekt gespeichert ist. Nur mit `project` `{"from": "file"}` und ab Katalog 2 (`invalidValue`). |

**Startzustand aus einem Projekt** (`project` `{"from": "file"}`): Ein Projekt speichert seine
Spuren, den Live-Sound und die Ansicht. Der Autor baut den Anfangszustand in der App und speichert
ihn mit „Projekt mit allen Dateien speichern unter …“ in den Ordner des Tutorials. Beim Start
lädt die Übung:
- alle Spuren, wie sie gespeichert sind;
- die Ansicht: RIG, ARRANGEMENT oder BIBLIOTHEK, Abspielposition, Zoom, Scrollposition, Spurhöhe,
  Raster und die ausgewählte Spur. `prepare` läuft danach;
- den Sound nach `sound`: `project` nimmt den gespeicherten, `current` den des Nutzers,
  `cleanEffects` und `file` wie oben.

Die Prüfung verlangt von einem solchen Projekt:
- Jede Audiodatei, die es spielt, liegt in seinem Ordner (`projectNotSelfContained`) und ist da
  (`mediaNotFound`). Eingefrorene Spuren rechnet die App bei Bedarf neu.
- Mit `sound` `project` muss es mit Sound gespeichert sein (`projectWithoutSound`).

Der gespeicherte Sound nennt neben den Ids der Bibliothek auch die Datei jedes Modells, bei
mitgelieferten den Pfad in `resources/`. So findet ihn jeder Rechner. Eigene Modelle und
VST3-Plugins muss der Nutzer haben; ein Tutorial nutzt mitgelieferte oder nennt das Plugin in `requires`.

Ist etwas anderes als `current` gewählt:
- Vor dem Start speichert die App das Projekt des Nutzers (wie beim Öffnen eines anderen) und merkt
  sich Projekt und Sound.
- Die Übung liegt im Einstellungsordner unter `tutorial-practice/<id>/`. Ein begonnenes Tutorial
  setzt in seiner Übung fort, mit dem Sound, der darin gespeichert ist; ein neu begonnenes fängt
  mit einer frischen an.
- Endet das Tutorial, fragt die App „Zurück zu meinem Projekt“ oder „Später“ (dann im Tutorial-Menü).
  Beim Beenden der App kommen Projekt und Sound des Nutzers beim nächsten Start in jedem Fall zurück.
  Die Übung eines fertigen Tutorials wird gelöscht.

## 13. Hilfe: Anstöße, Tasten, Bilder, Hörbeispiele, Handbuch

**Anstoß** (`nudge`, alle drei Felder Pflicht):

| Feld | Typ | Bedeutung |
|---|---|---|
| `tipAfterSeconds` | Ganzzahl 5 … 3600 | So lange ohne Fortschritt und ohne Klick auf Tipp: Der Knopf „Tipp“ pulsiert. |
| `showMeAfterSeconds` | Ganzzahl 5 … 3600, größer als `tipAfterSeconds` | Danach pulsiert „Zeig es mir“. |
| `missedClicks` | Ganzzahl 1 … 20 | So viele Klicks neben dem leuchtenden Anker eines `click`-Schritts: Der Ring wird deutlicher. |

Gezählt wird ab Beginn des Ziels bzw. ab der letzten Hilfe. Ein Anstoß drängt nie etwas auf, er
macht nur sichtbar.

**Taste** (`keys`): `{"key": Text, "ctrl": Wahrheitswert, "shift": Wahrheitswert, "alt": Wahrheitswert}`,
alle vier Felder Pflicht. `key` ist `A` … `Z`, `0` … `9` oder einer dieser Namen: `space`, `tab`,
`enter`, `escape`, `delete`, `backspace`, `left`, `right`, `up`, `down`, `home`, `end`, `F1` …
`F12`, `+`, `-`, `[`, `]` (sonst `invalidValue`). `ctrl` ist unter macOS die Befehlstaste. Die
Sidebar zeigt sie deutsch („Strg + Umschalt + R“).

**Bilder, Animationen, Videos.** `image` (am Ziel und am Schritt) zeigt `.png`, `.jpg` oder `.gif`
in der Breite der Sidebar (höchstens 170 Punkte hoch); `alt` ist Pflicht. Ein GIF liest die App
mit einem eigenen Dekoder (JUCE liest nur das erste Bild): Es läuft in einer Schleife, ein Knopf
„Pause“ hält es an. Grenzen: höchstens 4096 × 4096 Punkte, 500 Bilder und 48 Millionen Punkte
insgesamt (Bilder mal Fläche); sonst `invalidMedia`. `video` hat `file` (`.mp4` oder `.webm`),
`alt` und `poster`; die Sidebar zeigt das Vorschaubild mit einem Abspielknopf, der die Datei im
Abspielprogramm des Systems öffnet. Ein eingebettetes Video gibt es nicht.

**Hörbeispiele.** `listen[].play` ist Pflicht: `throughRig` (die DI-Aufnahme ersetzt die Gitarre
vor dem Live-Rig, in einer Schleife) oder `asIs` (die Datei geht unverändert zum Ausgang, das Rig
ist solange still). Ein zweiter Klick auf den Knopf hält an; mit dem Ziel endet auch das Beispiel.

**Handbuch.** Die App liefert `docs/Arrangement.md` als `resources/Handbuch.md` mit. `manual`
zeigt den Abschnitt (bis zur nächsten Überschrift gleicher oder höherer Ebene) in einem eigenen
Fenster, mit „Ganzes Handbuch öffnen“.

Tastatur in der App, während ein Tutorial läuft: **F2** Tipp, **F3** Zeig es mir / Vorführung
anhalten, **F4** Weiter. Die Textgröße der Sidebar (100–150 %) steht im Tutorial-Menü.

## 14. Lösungsweg

`solution` beschreibt, was ein Nutzer tut, als Folge von Lösungsschritten. Er wird nie dem Nutzer
gezeigt; `--tutorial-verify` führt ihn in der echten App mit künstlicher Maus und Tastatur aus und
prüft, dass das Ziel dadurch (und erst dadurch) erreicht wird. Jeder Schritt hat `do` und genau
die Felder dieser Form:

| `do` | Felder | Tut |
|---|---|---|
| `click` | `anchor` | klickt in die Mitte des Ankers (fehlt er: erst sein Katalog-Weg, bis zu 3 s warten). |
| `doubleClick` | `anchor` | doppelklickt. |
| `type` | `anchor`, `text`, `enter` (Wahrheitswert) | schreibt den Text in das Textfeld des Ankers, mit `enter` danach Enter. |
| `key` | `key` (Taste) | drückt die Taste im Fenster mit dem Fokus. |
| `select` | `anchor`, `item` (Text) | wählt im Auswahlfeld des Ankers den Eintrag mit genau diesem Text. |
| `set` | `anchor`, `value` (Zahl) | stellt den Regler des Ankers auf den Wert. |
| `action` | `action` (Aktion) | führt eine Navigation aus. |
| `post` | `event` (Ereignis) | meldet ein Ereignis, das sich nicht auslösen lässt. |
| `playInput` | `file` (Pfad .wav/.flac), `ms` (100 … 600000) | spielt die Aufnahme statt der Gitarre und wartet `ms`. |
| `wait` | `ms` (100 … 600000) | wartet. |

Zwischen Schritten lässt die App der Oberfläche Zeit (Klick 0,4 s, sonst 0,25 s); `wait` braucht
man nur für langsame Abläufe (Fenster, Berechnungen).

## 15. Übersetzungen

Die Tutorial-Datei bleibt deutsch. Eine Übersetzung ist eine Datei daneben,
`<name>.<sprache>.texts.json` (für `rundgang.tutorial.json` auf Englisch: `rundgang.en.texts.json`):

```json
{ "format": 1, "translates": "rundgang", "version": 1, "language": "en",
  "texts": { "/title": "Tour", "/goals/0/title": "Switch to the arrangement", "/goals/0/tips/0": "…" } }
```

- `texts` hat für **jeden** Text für Menschen genau einen Eintrag, adressiert mit JSON-Pointer:
  `title`, `chapter`, `intro`, `outro`, `text`, `reached`, `say`, `reason`, `label`, `alt` und
  jeder Eintrag von `tips`. Die Links (2a) einer Übersetzung müssen dieselben sein wie im Original (`linkMismatch`). Fehlt einer: `missingTranslation`; einer, den es nicht gibt: `unknownTranslation`.
- `version` muss die des Tutorials sein, sonst `translationOutdated`: Ändert sich das Tutorial,
  muss die Übersetzung nachziehen.
- Die App zeigt ein Tutorial in der eingestellten Sprache, wenn es dafür eine Übersetzung gibt,
  sonst deutsch. `--tutorial-language=<sprache>` wählt sie für alle Schalter (siehe 18); bei
  `--tutorial-check` fehlt dann eine Übersetzung als Fehler.

## 16. Pakete und Import

Ein Tutorial, das man weitergibt, ist ein **Paket**: die Tutorial-Datei mit allem, was sie nennt.

**Was zum Tutorial gehört** (und nur das wird importiert):
- die Tutorial-Datei;
- ihre Übersetzungen daneben (`<name>.<sprache>.texts.json`, siehe 15);
- jede Datei, die sie nennt: `practice.project.file` samt dem Ordner `Audio` daneben,
  `practice.sound.file`, `image.file` (auch an Schritten), `video.file` und `video.poster`, `listen[].file`, `solution[].file` (Schritt `playInput`).

**Paket als Archiv** `<id>.tutorial.zip` (ZIP):
- Die Tutorial-Datei liegt oben im Archiv. Liegt oben nur ein einziger Ordner, gilt dessen oberste
  Ebene (so entsteht ein Archiv, wenn man einen Ordner packt).
- Genau eine Tutorial-Datei auf dieser Ebene, sonst `packageInvalid`. Ein Paket enthält genau ein Tutorial.
- Alle anderen Dateien liegen an dem relativen Pfad, den die Tutorial-Datei nennt.
- Jeder Eintrag ist ein relativer Pfad mit `/`, kein Teil beginnt mit `.` oder ist `..`, keine
  Verknüpfungen; sonst `packageInvalid`. Was Archivprogramme selbst beilegen (`__MACOSX/`,
  `.DS_Store`, `Thumbs.db`, `desktop.ini`), wird übergangen.
- Höchstens 2000 Dateien und 1 GB entpackt (`packageInvalid`).
- Eine Datei, die das Tutorial nicht nennt: Warnung `unusedFile`, sie wird nicht übernommen.
- `--tutorial-pack="<Datei>"` erzeugt ein solches Archiv aus einer geprüften Tutorial-Datei
  (siehe 18). Wer ein Paket von Hand packt, prüft es mit `--tutorial-check="<Paket>"`.

**Importieren.** Wege in der App:
- Tutorial-Menü → „Tutorial importieren …“ (Archiv oder Tutorial-Datei, mehrere auf einmal);
- die Datei auf das Fenster ziehen, in jeder Ansicht;
- die App mit der Datei als einzigem Argument starten (`JamFoundry.exe "<Paket>"`);
- ohne Fenster: `--tutorial-import="<Paket oder Datei>"` (siehe 18).

Ablauf:
1. Das Archiv wird in einen temporären Ordner entpackt und das Tutorial vollständig geprüft, in
   seiner Sprache und mit jeder Übersetzung, wie bei `--tutorial-check`.
2. Hat es Fehler, wird nichts kopiert; die App zeigt die Befunde. Bei `catalogTooNew` sagt sie, dass
   eine neuere JamFoundry-Version nötig ist.
3. Ist schon ein Tutorial gleicher `id` importiert, fragt die App, ob es ersetzt werden soll, mit
   beiden Versionsnummern. Ein mitgeliefertes wird ohne Frage ersetzt (siehe 1); die Meldung sagt es.
4. Was zum Tutorial gehört, wird nach `tutorials/<id>/` kopiert, an dieselben relativen Pfade. Der
   Ordner wird als Ganzes ersetzt: Erst wird vollständig kopiert, dann getauscht. Schlägt das
   Kopieren fehl, bleibt das vorige Tutorial.
5. Das Tutorial steht sofort im Menü; die App bietet „Jetzt starten“ an.

Der Fortschritt hängt an der `id` und bleibt beim Ersetzen erhalten. Ob er für die neue `version`
noch gilt, regelt `keepsProgressFrom` (siehe 11).

**Entfernen:** Tutorial-Menü → „Importiertes Tutorial entfernen“ löscht den Ordner `tutorials/<id>/`
(oder eine Datei, die direkt in `tutorials` liegt, mit ihren Übersetzungen). Mitgelieferte
Tutorials lassen sich nicht entfernen. Der Fortschritt bleibt für einen erneuten Import.

Ein Tutorial ist nur Daten: Es enthält keinen Code, und Aktionen navigieren nur (siehe oben). Ein
fremdes Paket kann deshalb nichts tun, was der Katalog nicht anbietet.

## 17. Fehlercodes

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
| `catalogTooNew` | error | `catalog` ist größer als die Revision der App; sonst wird nichts geprüft. |
| `mediaNotFound` | error | Bild, Video, Vorschaubild, Hörbeispiel oder Übungsdatei fehlt neben der Datei, oder eine Audiodatei des Übungsprojekts fehlt. |
| `projectNotSelfContained` | error | Das Übungsprojekt spielt eine Datei außerhalb seines Ordners. |
| `projectWithoutSound` | error | `sound` `project`, aber das Projekt wurde ohne Sound gespeichert. |
| `unknownManualSection` | error | Das Handbuch hat keine solche Überschrift. |
| `invalidMarkup` | error | Auszeichnung nicht geschlossen oder Link ohne `https` (2a). |
| `invalidMedia` | error | Ein GIF lässt sich nicht lesen oder ist zu groß (Grenzen in 13). |
| `linkMismatch` | error | Die Übersetzung enthält andere Links als das Original. |
| `missingTranslation` | error | Übersetzung oder ein Text darin fehlt. |
| `unknownTranslation` | error | Übersetzter Text für eine Stelle, die kein Text ist. |
| `translationOutdated` | error | Die Übersetzung gehört zu einer anderen `version`. |
| `packageInvalid` | error | Paket unbrauchbar: kein lesbares ZIP, unsicherer Pfad, keine oder mehrere Tutorial-Dateien oben, zu groß, eine genannte Datei außerhalb des Ordners der Tutorial-Datei, oder weder `.tutorial.json` noch `.tutorial.zip`. |
| `noHelp` | warning | Ziel ohne Tipps und ohne Schritte. |
| `noSolution` | warning | Ziel ohne `solution`: `--tutorial-verify` kann es nicht prüfen. |
| `replacesTutorial` | warning | Diese Datei ersetzt ein Tutorial gleicher Id aus einem früheren Ordner. |
| `unknownTutorial` | warning | `after` nennt ein Tutorial, das es nicht gibt (nur in der App, nicht bei `--tutorial-check`). |
| `duplicateOffer` | warning | Ein anderes Tutorial wird schon nach der Einrichtung angeboten (nur in der App). |
| `unusedFile` | warning | Eine Datei im Paket, die das Tutorial nicht nennt; sie wird nicht übernommen. `path` ist ihr Pfad im Paket. |

Befunde einer Übersetzung in einem Paket tragen den Namen der Übersetzung vor dem Pointer
(`rundgang.en.texts.json:/texts`).

## 18. Werkzeuge

Alle Schalter am Programm (`JamFoundry.exe`, Arbeitsverzeichnis = Projektordner):

| Schalter | Wirkung |
|---|---|
| `--tutorial-schema="<Ordner>"` | Schreibt `tutorial-1.schema.json` und `Tutorial-Katalog.md`, beendet sich (Exit 0). Dieselben Dateien liegen in `docs/`. |
| `--tutorial-check="<Datei oder Ordner>"` | Prüft die Datei, das Paket bzw. alle `*.tutorial.json` und `*.tutorial.zip` des Ordners, schreibt den Bericht nach stdout, beendet sich mit Exit 0 (alles gültig) oder 1. Mit `--tutorial-report="<Datei>"` zusätzlich als Datei (unter Windows sicherer, weil die App keine Konsole hat). Öffnet kein Fenster und ändert keine Einstellungen. |
| `--tutorial-preview="<Ordner>"` | Führt `--tutorial-file="<Datei>"` (sonst den Rundgang) auf simuliertem Interface aus: je Ziel ein Bild mit dem ersten Tipp, je Schritt ein Bild des Fensters, in dem der Anker liegt (App, eigenes Fenster oder Menü), dazu `report.json`; beendet sich. Schreibt die **echten Einstellungen** neu: vorher sichern. |
| `--tutorial-verify="<Ordner>"` | Führt `--tutorial-file="<Datei>"` (sonst den Rundgang) mit seiner Übung aus und spielt je Ziel dessen `solution` mit künstlicher Maus und Tastatur. Schreibt `verify.json` und je Ziel ein Bild (`verify-NN-<ziel>.png`), beendet sich mit Exit 0 (jedes Ziel mit Lösungsweg erreicht) oder 1. Bewegt dabei den echten Mauszeiger: währenddessen Maus und Tastatur nicht benutzen. Schreibt die **echten Einstellungen** neu. |
| `--tutorial-anchors="<Ordner>"` | Prüft den Katalog gegen die App: legt ein Projekt mit Audio-, Drum-, MIDI- und Return-Spur an und öffnet jeden Anker mit jedem Wert über seinen Weg. Schreibt `anchors.json` (und je fehlendem Anker ein Bild), Exit 0 oder 1. Schreibt die **echten Einstellungen** neu. |
| `--tutorial-pack="<Datei>"` | Prüft die Tutorial-Datei samt Übersetzungen und schreibt das Paket `<id>.tutorial.zip` neben sie oder nach `--tutorial-out="<Ordner>"`. Bericht wie unten (mit `files` und `package`), Exit 0 oder 1. Ändert keine Einstellungen. |
| `--tutorial-import="<Paket oder Datei>"` | Importiert wie das Menü, ohne Fenster und ohne Rückfrage (ersetzt ein importiertes gleicher `id`). Bericht mit `installed` (Ordner), Exit 0 oder 1. Schreibt in den **echten** Tutorial-Ordner. |
| `"<Paket oder Datei>"` (einziges Argument) | Startet die App und importiert die Datei mit Rückfragen, wie über das Menü. |
| `--tutorial-language=<sprache>` | Zu den anderen Schaltern: Texte aus der Übersetzung (siehe 15). |
| `--tutorial=<id oder Datei>` | Startet ein Tutorial direkt. |

`--tutorial-pack`, `--tutorial-import` und `--tutorial-check` schreiben mit
`--tutorial-report="<Datei>"` den Bericht auch in eine Datei.

Bericht von `--tutorial-check`:

```json
{ "format": 1, "valid": false, "files": [
  { "file": "…/x.tutorial.json", "valid": false, "diagnostics": [
    { "severity": "error", "path": "/goals/1/done/op", "code": "operatorNotAllowed", "message": "…" } ] } ] }
```

Für ein Paket steht in `files` statt des Datei-Eintrags oben:
`{ "file", "id", "valid", "files": [Pfade im Paket], "diagnostics": [...] }`; `--tutorial-pack` und
`--tutorial-import` geben genau dieses Objekt aus, ergänzt um `package` bzw. `installed` und bei
einem Fehler beim Schreiben um `error`.

`report.json` von `--tutorial-preview`:
- `steps`: je Schritt `goal`, `step` (ab 0), `anchor` (aufgelöst, z. B. `track.arm/<uuid>`),
  `found`, `screen` (`[x, y, w, h]`, wenn gefunden), `window` (`main`, `window`, `menu`), `image`.
- `goals`: je Ziel `result`:
  - `alreadyReached`: beim Start schon erfüllt;
  - `reached`;
  - `skippedByPreview`: Die Vorschau handelt nicht selbst und überspringt das Ziel nach der Vorführung.

`found: false` heißt: Der Anker ist trotz Navigation nicht erschienen. Dann stimmt die Referenz
nicht, oder der Katalog-Weg fehlt.

`verify.json`: `tutorial`, `file`, `failures` und `goals`, je Ziel `goal`, `result`, `steps`,
`image` und bei Bedarf `problems` (Schritte, deren Anker nicht erschien oder die nichts taten):
- `reached`: Der Lösungsweg erreicht das Ziel;
- `notReached`: Er erreicht es nicht innerhalb von 3 s nach dem letzten Schritt (zählt als Fehler);
- `trueAtStart`: Das Ziel galt schon beim Start (meist ein Fehler im `done` oder in `practice`);
- `noSolution`: kein Lösungsweg.

`anchors.json`: `catalog`, `missing` und je Anker `anchor`, `value`, `found`, `required`, `screen`,
`ms`. Spur-Anker werden auf jeder Art von Spur gesucht; Pflicht ist nur die Audiospur
(`trackKind` sagt, wo einer fehlt). Anker mit `shownWhen` erscheinen nur in einem Zustand, den
der Nutzer herstellt; sie zählen nicht als fehlend.

Empfohlener Ablauf für einen Agenten:
1. Schema und Katalog lesen.
2. Datei schreiben, mit `solution` für jedes Ziel.
3. `--tutorial-check` laufen lassen, bis die Datei gültig ist.
4. `--tutorial-verify` laufen lassen, bis jedes Ziel `reached` ist.
5. `--tutorial-preview` laufen lassen, Bilder und `report.json` prüfen.
6. `--tutorial-pack` laufen lassen und das Paket `<id>.tutorial.zip` weitergeben.

## 19. Änderungen am Format

Katalog-Revisionen:
- **1:** erste Fassung.
- **2:** `practice.sound` `{"from": "project"}`.

Format 1 bekam vor der Veröffentlichung dazu: `reached`, die Bedingung `confirmed`, die Auszeichnung
(2a), `image` an Schritten, GIF-Bilder, `video` und das Pflichtfeld `listen[].play`.

- Neue Katalogeinträge (Anker, Abfragen, Aktionen, Ereignisse, Auswahlwerte) ändern `format` nicht,
  erhöhen aber `Catalog::revision`. Eine Datei, die sie nutzt, nennt diese Revision in `catalog`.
- Jede andere Änderung an Feldern oder Bedeutungen erhöht `format`. Die App lehnt Dateien mit einem
  höheren `format` ab, statt sie halb zu verstehen.
