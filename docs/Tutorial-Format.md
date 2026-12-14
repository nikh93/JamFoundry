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
5. Jede genannte Datei (Bild, Hörbeispiel, Übung, Beigabe) liegt im Ordner der Tutorial-Datei oder darunter;
   ein Übungsprojekt ist mit allen Dateien gespeichert (1, 12, 13).
6. Jede Übersetzung neben der Datei deckt jeden Text ab und hat dieselbe `version` (15).
7. `--tutorial-check` meldet `"valid": true` (18). Was dort gültig ist, startet in der App.
8. Weitergegeben wird es als Paket `<autor>.<id>.tutorial.zip` (`--tutorial-pack`), importiert über das
   Tutorial-Menü (16).

## 1. Datei

- Ein JSON-Objekt in UTF-8; der Name endet auf `.tutorial.json`. Empfohlen ist `<id>.tutorial.json`;
  maßgeblich sind die Felder `author.id` und `id`, nicht der Name.
- Die App liest zwei Ordner, in dieser Reihenfolge, jeweils die Dateien im Ordner selbst und eine
  Ebene darunter (Ordner, deren Name mit `.` beginnt, nicht):
  1. `resources/tutorials` (mitgeliefert);
  2. `tutorials` im Einstellungsordner (Windows `%APPDATA%\JamFoundry\tutorials`, Linux
     `~/JamFoundry/tutorials`). Hier legt der Import jedes Tutorial in einen eigenen Ordner
     `<autor>.<id>/` (die vollständige Kennung, siehe 3 und 16).
- Ein Tutorial heißt in der App mit seiner **vollständigen Kennung** `<author.id>.<id>`. Gibt es
  sie in den Ordnern zweimal, bleibt die erste Datei; die zweite steht als fehlerhaft im Menü
  (`duplicateTutorial`). Eine Datei mit dem Autor `jamfoundry` im zweiten Ordner ist ebenfalls
  fehlerhaft (`reservedAuthor`): Ein Import ersetzt nie ein mitgeliefertes Tutorial. Eine
  fehlerhafte Datei ersetzt nie eine gültige; sie steht im Menü unter „Fehlerhafte Tutorial-Dateien“.
- „Tutorial-Datei nur für diese Sitzung öffnen …“ im Tutorial-Menü oder `--tutorial=<Datei>` lädt
  jede Datei, ohne sie zu kopieren (zum Schreiben und Testen); nur sie ersetzt ein Tutorial mit
  derselben Kennung (Warnung `replacesTutorial`). Für Nutzer ist der Import da (16).
- Bilder, Hörbeispiele, Übungsdateien und Beigaben liegen neben der Datei oder in Unterordnern (siehe 12, 13, 13a).
  Pfade sind relativ, mit `/` getrennt; kein Teil beginnt mit `.`, kein Pfad mit `/`, `\` oder
  einem Laufwerk (`invalidValue`). Fehlt die Datei: `mediaNotFound`.
- Ändert sich die Datei eines laufenden Tutorials (oder ihre Übersetzung), lädt die App sie binnen
  einer Sekunde neu, wenn sie nur für diese Sitzung geöffnet wurde; Dateien in den beiden Ordnern
  werden nicht überwacht. Erreichte Ziele bleiben erreicht, `prepare` läuft nicht noch einmal. Hat die neue Fassung Fehler, läuft die alte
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
| Grenzen des Inhalts: höchstens 100 Ziele, 50 Schritte je Ziel, 20 Tipps je Ziel, 4000 Zeichen je Text; Bilder bis 4096 × 4096 Pixel und 10 MB, GIFs, Videos, Hörbeispiele (`listen`, `playInput`) und Beigaben bis 50 MB je Datei; höchstens 20 Beigaben. | `invalidValue` |
| Auswahlwerte (`enum`) nur aus der angegebenen Liste. | `invalidValue` |
| Ziel-Ids und Merker-Namen sind je Datei eindeutig. | `duplicateId` |

Texte sind in der Sprache `language`. Zeilenumbrüche bricht die Sidebar selbst um. Die Texte
für Menschen außer `title`, `chapter`, `label` und `alt` kennen die **Auszeichnung** aus 2a, auch
`description` (die Dialoge „Über ein Tutorial …“ und Import zeigen sie ohne die Zeichen). `author.name`
ist ein Name und bleibt reiner Text; in allen anderen Feldern ist `*` ein gewöhnliches Zeichen.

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
| `author` | Objekt `{ "id": Id, "name": Text }` | ja | Wer das Tutorial geschrieben hat. `id` ist der Namensraum des Autors; `jamfoundry` ist den mitgelieferten Tutorials vorbehalten (ein Import damit: `reservedAuthor`). `name` wird angezeigt und ist übersetzbar. |
| `id` | Id | ja | Eindeutig beim Autor. Die **vollständige Kennung** ist `<author.id>.<id>` (z. B. `jamfoundry.rundgang`); sie ist Schlüssel für Fortschritt, `--tutorial=<Kennung>`, den Importordner `tutorials/<Kennung>/`, die Übung und `after`. |
| `description` | Text | ja | Ein bis drei Sätze, was man lernt; Menü (Hinweis) und Importdialog zeigen sie. Übersetzbar. |
| `minutes` | Ganzzahl 1 … 600 | ja | Geschätzte Dauer in Minuten; Menü und Importdialog zeigen sie. |
| `difficulty` | `"beginner"`, `"intermediate"` oder `"advanced"` | ja | Für wen es gedacht ist; Menü und Importdialog zeigen es. |
| `version` | Ganzzahl ≥ 1 | ja | Version des Tutorials; bei inhaltlicher Änderung erhöhen. |
| `keepsProgressFrom` | Ganzzahl 1 … `version` | ja | Fortschritt, den eine ältere Version gespeichert hat, gilt nicht mehr (siehe 11). Gleich `version` setzen, wenn Ziele etwas anderes bedeuten als vorher. |
| `language` | Sprachkürzel (`de`, `en`, `pt-BR` …) | ja | Sprache der Texte der Datei, die Ausgangssprache (Übersetzungen siehe 15). Zwei oder drei Buchstaben, dann Teile aus 2 bis 8 Buchstaben oder Ziffern, mit `-` getrennt. |
| `title` | Text | ja | Name im Menü und Kopf der Sidebar. |
| `chapter` | Text | ja | Abschnitt im Menü. |
| `order` | Ganzzahl ≥ 0 | ja | Reihenfolge im Menü (aufsteigend, bei Gleichstand nach Titel). |
| `intro` | Text | ja | Steht in der Sidebar über den Zielen. |
| `outro` | Text | ja | Steht nach dem letzten Ziel unter „Geschafft!“. |
| `after` | Liste von vollständigen Kennungen (`autor.id`) | nein | Empfohlen vorher. Das Menü nennt unfertige davon; nach dem letzten fertigen bietet die Sidebar dieses Tutorial als „Als Nächstes“ an. Unbekannte Kennung: Warnung `unknownTutorial`. Sich selbst: `invalidValue`. Führt `after` über andere Tutorials im Kreis zurück: Warnung `afterCycle` (nur in der App). Verglichen werden Kennungen, nie Titel. |
| `offer` | `"never"` oder `"afterSetup"` | ja | `afterSetup`: nach dem Einrichtungsassistenten einmal angeboten, wenn es noch nie lief. Bieten mehrere es an, gilt das mit der kleinsten `order` (Warnung `duplicateOffer`). |
| `practice` | Übung | ja | Wo das Tutorial spielt: im Projekt und Sound des Nutzers oder in einer Übung (siehe 12). |
| `nudge` | Anstoß | ja | Wann sich die Hilfe von selbst anbietet (siehe 13); ein Ziel kann es überschreiben. |
| `requires` | Liste von Voraussetzungen | nein | Nicht erfüllt: Das Tutorial startet nicht; die `reason`-Texte werden gezeigt. Fragt eine Voraussetzung (des Tutorials oder eines Ziels) nach einem Plugin, das die Plugin-Suche nicht kennt, sucht die App vorher einmal alle Plugins ab und prüft dann. |
| `prepare` | Liste von Aktionen | nein | Laufen beim Start, in dieser Reihenfolge. |
| `goals` | Liste von Zielen | ja | Die Zwischenziele, in der Reihenfolge der Sidebar. |
| `extras` | Liste von Beigaben `{"file": Pfad, "label": Text}` | nein | Dateien, die der Nutzer selbst importieren soll (NAM-Modell, IR, Musikstück); ab Katalog 3 (siehe 13a). |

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
| `requires` | Liste von Voraussetzungen | nein | Beim Start nicht erfüllt: Das Ziel wird übersprungen. Geprüft wird noch einmal, wenn das Ziel an der Reihe ist (ein Plugin kann inzwischen fehlen). |
| `remember` | Liste von Merkern | nein | Beim Erreichen gemerkte Spuren (siehe 8). |
| `steps` | Liste von Schritten | nein | Die Vorführung „Zeig es mir“. |
| `lostIf` | Bedingung | nein | Wird sie wahr, nachdem das Ziel erreicht ist, ist es wieder offen (siehe 11). Darf die eigenen Merker des Ziels nennen. |
| `nudge` | Anstoß | nein | Ersetzt für dieses Ziel den Anstoß des Tutorials. |
| `keys` | Liste von Tasten | nein | Tastenkürzel, die zum Ziel führen; die Sidebar zeigt sie als Tasten (siehe 13). |
| `image` | `{"file": Pfad .png/.jpg/.jpeg/.gif, "alt": Text}` | nein | Bild unter dem Text; `alt` beschreibt es für Vorleser. Ein GIF läuft in der Sidebar als Schleife, mit Pause-Knopf (siehe 13). |
| `video` | `{"file": Pfad .mp4/.webm, "alt": Text, "poster": Pfad .png/.jpg/.jpeg}` | nein | Vorschaubild mit Abspielknopf; öffnet das Video im Abspielprogramm des Systems (siehe 13). |
| `listen` | Liste von `{"label": Text, "file": Pfad .wav/.flac, "play": "throughRig" oder "asIs"}` | nein | Hörbeispiele; `play` ist Pflicht: `throughRig` lässt die DI-Aufnahme statt der Gitarre durch das Live-Rig laufen, `asIs` spielt die Datei unverändert („so soll es klingen“), das Rig schweigt solange. |
| `manual` | `{"section": Text}` | nein | Knopf „Im Handbuch: …“: zeigt diesen Abschnitt des Handbuchs: bevorzugt die feste Abschnitts-Id (siehe 13), auch die Überschrift (`##` oder `###`) wörtlich. Kennt das Handbuch den Abschnitt nicht, ist das nur eine Warnung (`unknownManualSection`); der Knopf entfällt dann. |
| `solution` | Liste von Lösungsschritten | nein | Was ein Nutzer tut, um das Ziel zu erreichen; `--tutorial-verify` führt es aus (siehe 14). |
| `extras` | Liste von Pfaden | nein | Die Beigaben, um die es in diesem Ziel geht: je ein `file` aus `extras` der Wurzel, genau so geschrieben. Die Sidebar zeigt je Beigabe einen Knopf, der sie im Dateimanager zeigt (siehe 13a). Ab Katalog 3. |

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

**Messungen nach dem Fortsetzen.** `changed`, `increased`, `decreased` und `event` messen ab dem
Start des Durchgangs, auch eines fortgesetzten: Nach dem Schließen und erneuten Öffnen beginnt die
Messung eines noch offenen Ziels neu (Anfangswert = Wert beim Fortsetzen, Ereigniszähler = 0).
Angefangene Zählungen werden nicht gespeichert; gespeichert sind nur erreichte Ziele (siehe 11).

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

Die App speichert je vollständiger Kennung `<author.id>.<id>` (`tutorial-progress.json` im Einstellungsordner, Feld `format`)
zwei getrennte Dinge: den **Durchgang** (erreichte Ziel-Ids, gemerkte Spuren, die `version`) und
„**einmal abgeschlossen**“ (`version` und Datum des ersten Abschlusses). Ein begonnenes Tutorial
setzt beim nächsten Start dort fort; diese Ziele zählen als erreicht. Ein fertiges beginnt von vorn;
sein Durchgang endet mit dem Abschluss, „einmal abgeschlossen“ bleibt bestehen, auch wenn ein neuer
Durchgang beginnt oder `lostIf` ein Ziel wieder öffnet. Nur „Fortschritt zurücksetzen“ löscht es.
Menü (Haken), `after`-Empfehlungen und das Angebot nach der Einrichtung lesen „einmal abgeschlossen“.
Wer fertig wird, ohne alle nicht optionalen Ziele erreicht zu haben (übersprungen oder wegen `requires`
ausgelassen), ist „fertig mit übersprungenen Zielen“: Haken und Empfehlung fürs nächste gibt es
genauso; die Sidebar zeigt „Fertig!“ statt „Geschafft!“ und nennt die übersprungenen Ziele, und
„einmal abgeschlossen“ hält ihre Ids im Feld `skipped` fest.
Eine nicht lesbare oder von einer neueren App geschriebene Datei wird nicht überschrieben, sondern
als `tutorial-progress.broken.json` beiseitegelegt; ein fehlgeschlagenes Schreiben steht im Log.
Ändert sich eine Datei, bleiben erreichte Ziele erhalten, deren Id es noch gibt, außer der
Fortschritt stammt von einer `version` kleiner als `keepsProgressFrom`: dann beginnt es neu.
Fortschritt, der vor der Einführung der Autoren unter der bloßen `id` gespeichert wurde, schreibt
die App beim ersten Lesen auf `jamfoundry.<id>` um.

**Zustand des Durchgangs.** Der Durchgang (`run`) hält außer den erreichten Zielen und Merkern die
übersprungenen Ziele (`skipped`), die während des Durchgangs hinzugekommenen Spuren (`added`), das
aktuelle Ziel mit der Zahl seiner gezeigten Tipps (`current`, `tips`) und den Pfad der Projektdatei
(`project`). Beim Fortsetzen sind sie wieder da; Messungen beginnen neu (Abschnitt 9). Bei
`practice.project` = `current` vergleicht die App den gespeicherten Pfad mit dem offenen Projekt und
bietet bei Abweichung an, das Projekt des Tutorials zu öffnen oder hier neu zu beginnen. Fehlt bei
`blank` oder `file` die Übungsdatei eines begonnenen Tutorials, beginnt es neu.

**Fortsetzen anbieten.** Lief beim Beenden der App ein Tutorial (oder wurde es in der Übung mit
„Später“ verlassen), fragt die App beim nächsten Start nach Intro und Einrichtung „Tutorial
fortsetzen?“ (Feld `resume` der Fortschrittsdatei); die Frage kommt einmal. Ein Tutorial, das man
ausdrücklich schließt, wird nicht angeboten.

**Neu beginnen und Rücksprung.** „Tutorial neu beginnen“ (Sidebar und Tutorial-Menü) verwirft den
Durchgang, die Rücksprungpunkte und die Übung; „einmal abgeschlossen“ bleibt. Je erreichtem Ziel
(und beim Start) legt die App in einer Übung (`blank`, `file`) selbst einen Rücksprungpunkt an
(`tutorial-practice/<Tutorial>/checkpoints/<Ziel-Id>/`: Projekt mit Sound und Ansicht, dazu der
Zustand des Durchgangs); der Autor schreibt nichts dafür. „Zurück zum letzten Ziel“ stellt nach
Rückfrage den Stand beim Erreichen des letzten Ziels her; jeder weitere Druck geht ein Ziel weiter
zurück, bis zum Start. Aufnahmen werden nicht kopiert. Im eigenen Projekt (`current`) gibt es
keine Rücksprungpunkte. Sie bleiben nach dem Schließen der App und werden gelöscht, wenn das
Tutorial fertig ist oder neu beginnt. Das Format hat dafür kein Feld.

**Wieder offen.** Erreicht bleibt erreicht, mit zwei Ausnahmen:
- `lostIf` des Ziels wird wahr (z. B. die angelegte Spur ist wieder gelöscht). Das Ziel ist wieder
  offen, seine Merker sind vergessen, und die Sidebar sagt es.
- Der Nutzer öffnet ein anderes Projekt oder beginnt ein neues (Datei > Öffnen, Neu; nicht „Speichern
  unter“, das ist dasselbe Projekt unter anderem Namen). Alle Merker und „hinzugekommene Spuren“ sind vergessen,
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
mitgelieferten den Pfad in `resources/`, ebenso die Modelle der Spur-Effekte und der Sounds von
Aufnahmen. So findet ihn jeder Rechner. Eigene Modelle und
VST3-Plugins muss der Nutzer haben; ein Tutorial nutzt mitgelieferte oder nennt das Plugin in `requires`.

Ist etwas anderes als `current` gewählt:
- Vor dem Start speichert die App das Projekt des Nutzers (wie beim Öffnen eines anderen) und merkt
  sich Projekt und Sound.
- Die Übung liegt im Einstellungsordner unter `tutorial-practice/<autor>.<id>/`. Ein begonnenes Tutorial
  setzt in seiner Übung fort, mit dem Sound, der darin gespeichert ist; ein neu begonnenes fängt
  mit einer frischen an.
- Endet das Tutorial fertig und wurde in der Übung aufgenommen (Audio, Loop oder MIDI), fragt die
  App zuerst „Projekt speichern?“: **Speichern …** legt die Übung mit allen Aufnahmen als eigenes
  Projekt ab (Vorschlag `Dokumente/JamFoundry/Projekte/<Titel>/`), **Nicht speichern** verwirft sie.
- Danach fragt die App „Zurück zu meinem Projekt“ oder „Später“ (dann im Tutorial-Menü). Wurde
  **Weiter zum nächsten Tutorial** gedrückt, fragt sie stattdessen „Weiter zum nächsten Tutorial?“ mit
  **Ja, weiter** (vorausgewählt) und **Zurück zu meinem Projekt**; die Übung wird in beiden Fällen verlassen.
  Beim Beenden der App kommen Projekt und Sound des Nutzers beim nächsten Start in jedem Fall zurück.
  Die Übung eines fertigen Tutorials wird gelöscht.

## 13. Hilfe: Anstöße, Tasten, Bilder, Hörbeispiele, Handbuch

**Anstoß** (`nudge`, alle drei Felder Pflicht):

| Feld | Typ | Bedeutung |
|---|---|---|
| `tipAfterSeconds` | Ganzzahl 5 … 3600 | So lange ohne Maus- oder Tastatureingabe in der App (gezählt ab der letzten Eingabe, nicht ab Beginn des Ziels): Der Knopf „Tipp“ pulsiert. |
| `showMeAfterSeconds` | Ganzzahl 5 … 3600, größer als `tipAfterSeconds` | So lange seit Beginn des Ziels bzw. seit der letzten Hilfe (Tipp, Vorführung): „Zeig es mir“ pulsiert. |
| `missedClicks` | Ganzzahl 1 … 20 | So viele Klicks neben dem leuchtenden Anker eines `click`-Schritts: Der Ring wird deutlicher. |

Die beiden Zeiten laufen auf verschiedenen Uhren: Wer ohne Erfolg weiterklickt, bekommt deshalb
unter Umständen „Zeig es mir“ vor „Tipp“ angeboten. Ein Anstoß drängt nie etwas auf, er macht nur
sichtbar.

**Taste** (`keys`): `{"key": Text, "ctrl": Wahrheitswert, "shift": Wahrheitswert, "alt": Wahrheitswert}`,
alle vier Felder Pflicht. `key` ist `A` … `Z`, `0` … `9` oder einer dieser Namen: `space`, `tab`,
`enter`, `escape`, `delete`, `backspace`, `left`, `right`, `up`, `down`, `home`, `end`, `F1` …
`F12`, `+`, `-`, `[`, `]` (sonst `invalidValue`). `ctrl` ist unter macOS die Befehlstaste. Die
Sidebar zeigt sie deutsch („Strg + Umschalt + R“), auf dem Mac mit Mac-Symbolen („⇧⌘R“).
Auch im Fließtext schreibt man die PC-Namen (Strg, Alt, Umschalt, Entf, Pos1): Auf dem Mac setzt
die App dafür ⌘, ⌥, ⇧, ⌫ und fn+← ein, „Strg+Z“ wird „⌘Z“.

**Bilder, Animationen, Videos.** `image` (am Ziel und am Schritt) zeigt `.png`, `.jpg`, `.jpeg` oder `.gif`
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

Jede `##`- und `###`-Überschrift des Handbuchs trägt am Zeilenende eine **feste Abschnitts-Id** als
unsichtbaren Kommentar: `## Loop <!-- id: loop -->`. Die Id besteht aus `a`–`z`, `0`–`9` und `-`
und bleibt, auch wenn die Überschrift umformuliert wird; `manual` nennt sie statt der Überschrift
(`{"section": "send-effekte-return-spuren-a-d"}`). Die Sidebar zeigt die aktuelle Überschrift. Eine
Id wird nie entfernt oder anderswohin gelegt; neue Abschnitte bekommen neue Ids. Ein Tutorial, das
eine Id oder Überschrift nennt, die ein App-Update nicht mehr kennt, läuft weiter, nur ohne den Knopf.

### 13a. Beigaben

Beigaben sind Dateien, die der Nutzer im Tutorial **selbst importieren** soll: ein NAM-Modell, eine
IR, ein Musikstück. So braucht das Tutorial weder Internet noch eigene Dateien. Sie stehen im
Wurzelobjekt unter `extras` (ab Katalog 3, sonst `invalidValue`), das Ziel nennt die, um die es geht:

```json
"extras": [
  { "file": "beigaben/clean-amp.nam", "label": "Amp-Modell zum Üben" },
  { "file": "beigaben/box-4x12.wav", "label": "Box (IR) zum Üben" } ],
"goals": [ { "id": "nam-import", "extras": ["beigaben/clean-amp.nam"], … } ]
```

| Feld | Typ | Pflicht | Bedeutung |
|---|---|---|---|
| `file` | Pfad `.nam`, `.wav`, `.flac`, `.aif`, `.aiff` oder `.ogg` | ja | Die Datei, relativ wie jeder Pfad (siehe 1). |
| `label` | Text | ja | Was es ist; Beschriftung des Knopfs in der Sidebar. Übersetzbar, ohne Auszeichnung. |

- Höchstens 20 Beigaben, je bis 50 MB (`invalidValue`). Alle landen in einem Ordner, deshalb
  müssen sich ihre Dateinamen (ohne Ordner, ohne Rücksicht auf Groß- und Kleinschreibung)
  unterscheiden (`duplicateId`).
- Die App prüft den Inhalt: Ein `.nam` ist eine JSON-Datei mit einem Objekt, eine Audiodatei liest
  die App ohne FFmpeg (sonst `invalidMedia`). MP3 und andere Formate fehlen deshalb absichtlich.
  Die Bibliothek nimmt als IR nur `.wav`; ins Arrangement gehen alle Audioformate der Liste.
- **Bereitstellen.** Beim Start des Tutorials kopiert die App die Beigaben nach
  `Dokumente/JamFoundry/Tutorial-Dateien/<autor>.<id>/`, jede nur unter ihrem Dateinamen. Eine Datei
  mit gleichem Inhalt bleibt liegen, eine geänderte oder fehlende wird neu kopiert (bei jedem
  Knopfdruck und jeder Aktion wieder). Den Ordner löscht die App nie: Projekte des Nutzers können
  auf die Dateien verweisen. Schlägt das Kopieren fehl, sagt es die Sidebar (und das Log); das
  Tutorial läuft weiter.
- **Kein Doppel.** Ein Import erkennt eine Datei am Inhalt: Liegt dieselbe Datei (gleich groß,
  gleicher Inhalt) schon in der Bibliothek, entsteht kein zweiter Eintrag, der vorhandene zählt als
  importiert. Soll der Nutzer eine Beigabe üben, die es schon gibt, blendet die Aktion
  `hideLibraryLikeExtras` (Katalog 4) die gleichen Einträge für die Dauer des Tutorials aus; der
  Import zeigt sie wieder, am Ende erhalten sie ihre Namen und Tags zurück.
- **Am Ziel** nennt `extras` Beigaben über ihren `file`-Pfad, genau wie in der Wurzel geschrieben
  (sonst `unknownExtra`; zweimal dieselbe: `duplicateId`). Die Sidebar zeigt je Beigabe einen Knopf
  mit ihrem `label`. Ein Klick öffnet den Ordner im Dateimanager und markiert die Datei; von dort
  zieht der Nutzer sie ins Programm oder wählt sie im Dateidialog (Dokumente → JamFoundry →
  Tutorial-Dateien).
- **Aktion** `showExtras` (ohne Schlüssel) öffnet den Ordner im Dateimanager, z. B. in `before`
  eines Schritts der Vorführung. Nur in einer Datei mit `extras` (sonst `invalidValue`).
  `--tutorial-verify` und `--tutorial-preview` öffnen nichts: Sie legen die Beigaben in
  `<Ausgabeordner>/Tutorial-Dateien/<autor>.<id>/`, die Aktion gilt als ausgeführt.
- Der Dateimanager und Dateidialoge sind keine Fenster der App: kein Spotlight, keine Vorführung
  darin. Ein Ziel, das einen Import verlangt, prüft deshalb das Ergebnis, nicht den Weg.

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
| `drop` | `extra` (Pfad einer Beigabe, genau wie in `extras`), `anchor` | legt die Beigabe auf den Anker ab, als hätte man sie aus ihrem Ordner dorthin gezogen (die App nimmt sie über ihr normales Ablegen an). Unbekannter Pfad: `unknownExtra`. |

Zwischen Schritten lässt die App der Oberfläche Zeit (Klick 0,4 s, sonst 0,25 s); `wait` braucht
man nur für langsame Abläufe (Fenster, Berechnungen).

## 15. Übersetzungen

Die Tutorial-Datei ist in ihrer Ausgangssprache (`language`) geschrieben, einer beliebigen. Eine
Übersetzung ist eine Datei daneben, `<name>.<sprache>.texts.json` (für `rundgang.tutorial.json`
auf Englisch: `rundgang.en.texts.json`; die Sprache ist ein Sprachkürzel wie `en` oder `pt-BR`,
ohne Punkt):

```json
{ "format": 1, "translates": "jamfoundry.rundgang", "version": 1, "language": "en",
  "texts": { "/title": "Tour", "/goals/0/title": "Switch to the arrangement", "/goals/0/tips/0": "…" } }
```

- `translates` ist die vollständige Kennung des Tutorials.
- `texts` hat für **jeden** Text für Menschen genau einen Eintrag, adressiert mit JSON-Pointer:
  `title`, `chapter`, `intro`, `outro`, `description`, `author/name`, `text`, `reached`, `say`, `reason`,
  `label`, `alt` und jeder Eintrag von `tips`. Die Links (2a) einer Übersetzung müssen dieselben sein wie im Original (`linkMismatch`). Fehlt einer: `missingTranslation`; einer, den es
  nicht gibt: `unknownTranslation`.
- `version` muss die des Tutorials sein, sonst `translationOutdated`: Ändert sich das Tutorial,
  muss die Übersetzung nachziehen.
- Die App zeigt ein Tutorial in der Sprache der App, wenn es dafür eine Übersetzung gibt (oder die
  Datei selbst in ihr geschrieben ist), sonst in der Ausgangssprache der Datei.
  `--tutorial-language=<sprache>` wählt die Sprache für alle Schalter (siehe 18); bei
  `--tutorial-check` fehlt dann eine Übersetzung als Fehler.
- Die Befunde (`message`) bleiben deutsch. Die Tastennamen der Sidebar (Strg, Umschalt,
  Leertaste …) folgen der Sprache der App: deutsch bei `de`, sonst englisch.

## 16. Pakete und Import

Ein Tutorial, das man weitergibt, ist ein **Paket**: die Tutorial-Datei mit allem, was sie nennt.

**Was zum Tutorial gehört** (und nur das wird importiert):
- die Tutorial-Datei;
- ihre Übersetzungen daneben (`<name>.<sprache>.texts.json`, siehe 15);
- jede Datei, die sie nennt: `practice.project.file` samt dem Ordner `Audio` daneben,
  `practice.sound.file`, `image.file` (auch an Schritten), `video.file` und `video.poster`, `listen[].file`, `solution[].file` (Schritt `playInput`)
  und `extras[].file` (Beigaben, siehe 13a).

**Paket als Archiv** `<autor>.<id>.tutorial.zip` (ZIP; der Name ist die vollständige Kennung):
- Die Tutorial-Datei liegt oben im Archiv. Liegt oben nur ein einziger Ordner, gilt dessen oberste
  Ebene (so entsteht ein Archiv, wenn man einen Ordner packt).
- Genau eine Tutorial-Datei auf dieser Ebene, sonst `packageInvalid`.
- **Mehrere Tutorials:** Oben liegt dann je Tutorial ein Ordner mit genau einer Tutorial-Datei und
  allem, was sie nennt (Pfade relativ zu diesem Ordner); oben liegt keine Tutorial-Datei. Ein
  Ordner ohne Tutorial-Datei oder mit mehreren ist `packageInvalid`. Jedes Tutorial wird für sich
  geprüft (siehe unten); dieselbe Kennung zweimal im Paket ist `duplicateId`. Die Ordnernamen
  sind beliebig.
- Optional liegt oben `package.json`: `{"format": 1, "title": Text, "description": Text}`
  (`format` und `title` Pflicht, `description` optional, sonst kein Feld). Der Importdialog zeigt
  Titel und Beschreibung des Pakets. Ein fehlerhaftes `package.json` ist `packageInvalid`. Es
  gehört nicht zu den Dateien der Tutorials und löst kein `unusedFile` aus.
- `after` darf Tutorials desselben Pakets nennen; nach dem Import kennt der Manager sie alle,
  `unknownTutorial` entfällt also.
- Alle anderen Dateien liegen an dem relativen Pfad, den die Tutorial-Datei nennt.
- Jeder Eintrag ist ein relativer Pfad mit `/`, kein Teil beginnt mit `.` oder ist `..`, keine
  Verknüpfungen; sonst `packageInvalid`. Was Archivprogramme selbst beilegen (`__MACOSX/`,
  `.DS_Store`, `Thumbs.db`, `desktop.ini`), wird übergangen.
- Höchstens 2000 Dateien und 1 GB entpackt, je Archiv (also je Paket, nicht je Tutorial; `packageInvalid`).
- Eine Datei, die das Tutorial nicht nennt: Warnung `unusedFile`, sie wird nicht übernommen.
- `--tutorial-pack` erzeugt ein solches Archiv aus geprüften Tutorial-Dateien oder aus einem Ordner
  (siehe 18). Wer ein Paket von Hand packt, prüft es mit `--tutorial-check="<Paket>"`.

**Importieren.** Wege in der App:
- Tutorial-Menü → „Tutorial importieren …“ (Archiv oder Tutorial-Datei, mehrere auf einmal);
- die Datei auf das Fenster ziehen, in jeder Ansicht;
- die App mit der Datei als einzigem Argument starten (`JamFoundry.exe "<Paket>"`);
- ohne Fenster: `--tutorial-import="<Paket oder Datei>"` (siehe 18).

Ablauf:
1. Das Archiv wird in einen temporären Ordner entpackt und **jedes** Tutorial vollständig geprüft, in
   seiner Sprache und mit jeder Übersetzung, wie bei `--tutorial-check`.
2. Hat auch nur eines Fehler, wird nichts kopiert, auch von den fehlerfreien nicht; die App zeigt
   die Befunde je Tutorial. Bei `catalogTooNew` sagt sie, dass
   eine neuere JamFoundry-Version nötig ist.
   Der Autor `jamfoundry` ist mitgelieferten Tutorials vorbehalten: ein Import damit scheitert mit
   `reservedAuthor` (je Tutorial geprüft). Ein Import kann also nie ein mitgeliefertes Tutorial ersetzen.
3. Die App zeigt, was importiert wird (Titel, Autor, Dauer, Schwierigkeit, Beschreibung) und fragt.
   Bei mehreren Tutorials gibt es **eine** Rückfrage für das ganze Paket: sie nennt Titel und
   Beschreibung aus `package.json` und je Tutorial, ob es neu ist oder ein importiertes gleicher
   Kennung ersetzt, mit beiden Versionsnummern.
4. Was zu einem Tutorial gehört, wird nach `tutorials/<autor>.<id>/` kopiert, an dieselben relativen Pfade. Der
   Ordner wird als Ganzes ersetzt: Erst wird alles vollständig kopiert, dann getauscht. Schlägt
   das Kopieren oder Tauschen fehl, bleiben die vorigen Tutorials (auch bei einem Paket: ganz oder gar nicht).
5. Das Tutorial steht sofort im Menü; die App bietet „Jetzt starten“ an.

Der Fortschritt hängt an der vollständigen Kennung und bleibt beim Ersetzen erhalten. Ob er für die neue `version`
noch gilt, regelt `keepsProgressFrom` (siehe 11).

**Entfernen:** Tutorial-Menü → „Importiertes Tutorial entfernen“ löscht den Ordner `tutorials/<autor>.<id>/`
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
| `duplicateId` | error | Ziel-Id oder Merker-Name doppelt; zwei Beigaben mit demselben Dateinamen oder eine Beigabe zweimal am Ziel; in einem Paket auch dieselbe Kennung in zwei Tutorials. |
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
| `mediaNotFound` | error | Bild, Video, Vorschaubild, Hörbeispiel, Übungsdatei oder Beigabe fehlt neben der Datei, oder eine Audiodatei des Übungsprojekts fehlt. |
| `projectNotSelfContained` | error | Das Übungsprojekt spielt eine Datei außerhalb seines Ordners. |
| `projectWithoutSound` | error | `sound` `project`, aber das Projekt wurde ohne Sound gespeichert. |
| `unknownManualSection` | warning | Das Handbuch hat keinen solchen Abschnitt (Id oder Überschrift); der Knopf „Im Handbuch“ entfällt. |
| `invalidMarkup` | error | Auszeichnung nicht geschlossen oder Link ohne `https` (2a). |
| `invalidMedia` | error | Ein GIF lässt sich nicht lesen oder ist zu groß (Grenzen in 13); eine Beigabe ist kein lesbares NAM-Modell bzw. keine Audiodatei, die die App ohne FFmpeg liest (13a). |
| `unknownExtra` | error | `extras` eines Ziels nennt einen Pfad, der nicht in `extras` der Wurzel steht (13a). |
| `linkMismatch` | error | Die Übersetzung enthält andere Links als das Original. |
| `missingTranslation` | error | Übersetzung oder ein Text darin fehlt. |
| `unknownTranslation` | error | Übersetzter Text für eine Stelle, die kein Text ist. |
| `translationOutdated` | error | Die Übersetzung gehört zu einer anderen `version`. |
| `reservedAuthor` | error | Der Autor `jamfoundry` ist den mitgelieferten Tutorials vorbehalten (Import, Paket; in der App auch eine Datei im Nutzerordner). |
| `packageInvalid` | error | Paket unbrauchbar: kein lesbares ZIP, unsicherer Pfad, keine oder mehrere Tutorial-Dateien oben (oder in einem Tutorial-Ordner), fehlerhaftes `package.json`, zu groß, eine genannte Datei außerhalb des Ordners der Tutorial-Datei, oder weder `.tutorial.json` noch `.tutorial.zip`. |
| `noHelp` | warning | Ziel ohne Tipps und ohne Schritte. |
| `noSolution` | warning | Ziel ohne `solution`: `--tutorial-verify` kann es nicht prüfen. |
| `replacesTutorial` | warning | Diese Datei, nur für die Sitzung geöffnet, ersetzt ein Tutorial gleicher Kennung. |
| `duplicateTutorial` | error | Die vollständige Kennung gibt es schon in einer Datei eines früheren Ordners; diese Datei gilt nicht (nur in der App). |
| `olderVersion` | warning | Dieselbe Kennung gibt es in einer neueren Fassung: Die nur für die Sitzung geöffnete Datei ist älter als die, die sie ersetzt; oder eine spätere Datei in den Ordnern hat die höhere Version, gilt aber nicht (nur in der App). |
| `unknownTutorial` | warning | `after` nennt ein Tutorial, das es nicht gibt (nur in der App, nicht bei `--tutorial-check`). |
| `afterCycle` | warning | `after` führt über andere Tutorials zurück zu diesem (nur in der App). |
| `duplicateOffer` | warning | Ein anderes Tutorial wird schon nach der Einrichtung angeboten (nur in der App). |
| `unusedFile` | warning | Eine Datei im Paket, die das Tutorial nicht nennt; sie wird nicht übernommen. `path` ist ihr Pfad im Paket. |

Befunde einer Übersetzung in einem Paket tragen den Namen der Übersetzung vor dem Pointer
(`rundgang.en.texts.json:/texts`).

## 18. Werkzeuge

Alle Schalter am Programm (`JamFoundry.exe`, Arbeitsverzeichnis = Projektordner):

| Schalter | Wirkung |
|---|---|
| `--tutorial-schema="<Ordner>"` | Schreibt `tutorial-1.schema.json` und `Tutorial-Katalog.md`, beendet sich (Exit 0). Dieselben Dateien liegen in `docs/`. |
| `--tutorial-check="<Datei oder Ordner>"` | Prüft die Datei, das Paket (jedes Tutorial darin, Bericht je Tutorial) bzw. alle `*.tutorial.json` und `*.tutorial.zip` des Ordners, schreibt den Bericht nach stdout, beendet sich mit Exit 0 (alles gültig) oder 1. Mit `--tutorial-report="<Datei>"` zusätzlich als Datei (unter Windows sicherer, weil die App keine Konsole hat). Öffnet kein Fenster und ändert keine Einstellungen. |
| `--tutorial-preview="<Ordner>"` | Führt `--tutorial-file="<Datei>"` (sonst den Rundgang) auf simuliertem Interface aus: je Ziel ein Bild mit dem ersten Tipp, je Schritt ein Bild des Fensters, in dem der Anker liegt (App, eigenes Fenster oder Menü), dazu `report.json`; Beigaben kommen nach `<Ordner>/Tutorial-Dateien/`; beendet sich. Schreibt die **echten Einstellungen** neu: vorher sichern. |
| `--tutorial-verify="<Ordner>"` | Führt `--tutorial-file="<Datei>"` (sonst den Rundgang) mit seiner Übung aus und spielt je Ziel dessen `solution` mit künstlicher Maus und Tastatur. Schreibt `verify.json` und je Ziel ein Bild (`verify-NN-<ziel>.png`), beendet sich mit Exit 0 (jedes Ziel mit Lösungsweg erreicht) oder 1. Bewegt dabei den echten Mauszeiger: währenddessen Maus und Tastatur nicht benutzen. Beigaben kommen nach `<Ordner>/Tutorial-Dateien/`. Schreibt die **echten Einstellungen** neu. |
| `--tutorial-anchors="<Ordner>"` | Prüft den Katalog gegen die App: legt ein Projekt mit Audio-, Drum-, MIDI- und Return-Spur an und öffnet jeden Anker mit jedem Wert über seinen Weg. Schreibt `anchors.json` (und je fehlendem Anker ein Bild), Exit 0 oder 1. Schreibt die **echten Einstellungen** neu. |
| `--tutorial-pack="<Datei oder Ordner>"` | Prüft die Tutorial-Datei samt Übersetzungen und schreibt das Paket `<autor>.<id>.tutorial.zip` neben sie oder nach `--tutorial-out="<Ordner>"`. Mehrere Tutorials: den Schalter mehrmals angeben (`--tutorial-pack=a --tutorial-pack=b`) oder einen Ordner nennen (seine `*.tutorial.json`, sonst je eine aus seinen Unterordnern; ein `package.json` darin wird übernommen). Das Paket heißt dann wie der Ordner, sonst `<autor>.bundle.tutorial.zip`. Jedes Tutorial wird geprüft; hat eines Fehler, entsteht nichts. Bericht wie unten (mit `files`/`tutorials` und `package`), Exit 0 oder 1. Ändert keine Einstellungen. |
| `--tutorial-import="<Paket oder Datei>"` | Importiert wie das Menü, ohne Fenster und ohne Rückfrage (ersetzt ein importiertes gleicher Kennung). Bei einem Paket mit mehreren Tutorials alle oder keines. Bericht mit `installed` (Ordner, je Tutorial), Exit 0 oder 1. Schreibt in den **echten** Tutorial-Ordner. |
| `"<Paket oder Datei>"` (einziges Argument) | Startet die App und importiert die Datei mit Rückfragen, wie über das Menü. |
| `--tutorial-language=<sprache>` | Zu den anderen Schaltern: Texte aus der Übersetzung (siehe 15). |
| `--tutorial=<Kennung oder Datei>` | Startet ein Tutorial direkt (vollständige Kennung, z. B. `jamfoundry.rundgang`). |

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
einem Fehler beim Schreiben um `error`. Ein Paket mit mehreren Tutorials (oder mit `package.json`)
meldet stattdessen `{ "file", "title", "description", "valid", "diagnostics" (des Pakets selbst),
"tutorials": [ <das Objekt oben je Tutorial> ] }`; `installed` steht dann in jedem Tutorial.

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
6. `--tutorial-pack` laufen lassen und das Paket `<autor>.<id>.tutorial.zip` weitergeben.

## 19. Änderungen am Format

Katalog-Revisionen:
- **1:** erste Fassung.
- **2:** `practice.sound` `{"from": "project"}`.
- **3:** Beigaben (13a): die Felder `extras` im Wurzelobjekt und am Ziel, die Aktion `showExtras`.
  Dazu der Lösungsschritt `drop` (14), damit `--tutorial-verify` Import-Ziele ohne Dateidialog
  gehen kann, und neue Anker, Abfragen und Ereignisse für RIG, Plugin-Verwaltung und Bibliothek.
- **4:** Ansichtsfilter für die Tutorials zu RIG und Bibliothek (Aktionen `showOnlyAmpsWithConfigurations`,
  `hideLibraryLikeExtras`).
- **5:** das Ereignis `rig.pluginParameter` (Änderung im Fenster eines VST3-Blocks).
- **6:** nur neue Katalogeinträge für die weiterführenden Tutorials: Signalwege (`chain.end`,
  `connections.level`, `rig.side`, `rig.link`, `rig.chainLevel`, `rig.routing`, Aktion `openChainMenu`),
  Vorgaben der Effekt-Editoren (`preset`), `rig.geq`, `pedal.model`, `pedal.on`, Jam-Track
  (`jamtrack.scopeChoice`, `jamtrack.block`, `jamtrack.more`), Clips (`clips.selected`,
  `track.clipProps`, `openMenu` `clip`), `track.name`, `tracks.frozen`, `app.shortcuts`,
  `menu.project.saveAll`, die Ereignisse `project.opened` und `window.opened` `shortcuts`.

Format 1 ist unveröffentlicht und wurde um Autor (`author`, vollständige Kennung), Angaben
(`description`, `minutes`, `difficulty`), beliebige Sprachkürzel und Inhaltsgrenzen ergänzt, ohne
`format` zu erhöhen.
Dazu kamen vor der Veröffentlichung `reached`, die Bedingung `confirmed`, die Auszeichnung (2a), `image` an
Schritten, GIF-Bilder, `video` und das Pflichtfeld `listen[].play`. Die Beigaben (`extras`) sind
ebenfalls eine Ergänzung von Format 1; wie `practice.sound` `project` sind sie erst ab Katalog 3
erlaubt, sodass eine ältere App eine Datei mit Beigaben als `catalogTooNew` ablehnt, statt sie
halb zu verstehen.

- **Zusage:** Katalogeinträge (Anker, Abfragen, Aktionen, Ereignisse, Schlüssel und Auswahlwerte)
  werden nie entfernt oder umgedeutet, nur ergänzt. Ebenso werden Abschnitts-Ids des Handbuchs
  (siehe 13) nie entfernt oder anderswohin gelegt. Ein Tutorial, das mit einer früheren
  Revision lief, läuft also mit jeder späteren; ein Test hält den Stand jeder Revision fest
  (`tests/catalog-revisions/revision-N.txt`; für eine neue Revision die Datei mit
  `JAMFOUNDRY_WRITE_CATALOG_REVISION=<Datei>` beim Testlauf schreiben lassen).
- Neue Katalogeinträge (Anker, Abfragen, Aktionen, Ereignisse, Auswahlwerte) ändern `format` nicht,
  erhöhen aber `Catalog::revision`. Eine Datei, die sie nutzt, nennt diese Revision in `catalog`.
- Jede andere Änderung an Feldern oder Bedeutungen erhöht `format`. Die App lehnt Dateien mit einem
  höheren `format` ab, statt sie halb zu verstehen.
