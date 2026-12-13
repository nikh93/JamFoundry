# Plan: Tutorial-Schnittstelle ausreifen

Stand: 13.12.2026. Grundlage ist die Prüfung von `docs/Tutorial-Format.md`, des Katalogs und des
Codes in `src/ui/tutorial` und `src/ui/MainComponentTutorials.cpp` auf diesem Branch. Noch nichts
davon ist umgesetzt.

Ziele:
1. Eine ausgereifte Schnittstellendefinition für Tutorial-Dateien.
2. Fremde Tutorial-Dateien lassen sich importieren und ausführen.
3. Ein begonnenes Tutorial geht nach dem Schließen der App genau dort weiter, wo man aufgehört hat.

Entschieden und **nicht** Teil dieses Plans:
- Kein Erkennen von Gespieltem (Pegel, Anschlag, Stimmung). Tutorials prüfen nur den Zustand der App.
- Kein Ausbau des Katalogs für alle Quests aus `docs/Tutorial-Quests-v1.md`.
- Keine Signatur oder Herkunftsprüfung für Pakete.
- Keine Lizenzangabe.
- Keine vom Autor geschriebenen Startzustände je Ziel (die App speichert sie selbst, siehe C2).

Formatnummer: Format 1 ist noch nicht veröffentlicht (nur auf diesem Branch). Vorschlag: Die
Änderungen fließen in Format 1 ein, statt ein Format 2 zu beginnen; `rundgang.tutorial.json`,
Schema und Katalog-Doku werden nachgezogen. Siehe offene Punkte.

---

## A. Fehler aus der Prüfung

**A1. „Speichern unter“ gilt als Projektwechsel.**
Die Projektidentität ist der Dateipfad. Speichern unter neuem Namen löscht deshalb alle Merker und
meldet „Ein anderes Projekt ist offen“; „Neues Projekt“ aus einem ungespeicherten Projekt bleibt
dagegen unbemerkt.
- Der `ArrangementController` führt einen Zähler, der nur bei „Öffnen“ und „Neu“ steigt.
- `Probe::projectIdentity()` liefert diesen Zähler statt des Pfads.

**A2. „Fertig“ geht beim erneuten Öffnen verloren.**
`startTutorial` löscht den Fortschritt eines fertigen Tutorials sofort. Wer nur hineinschaut,
verliert den Haken; Folge-Tutorials zeigen wieder „am besten nach …“.
- „Einmal abgeschlossen“ (mit Datum) wird getrennt vom Fortschritt des laufenden Durchgangs
  gespeichert und bleibt bestehen, auch wenn ein neuer Durchgang beginnt oder `lostIf` greift.
- Menü, `missingBefore`, `recommendedAfter` und das Angebot nach der Einrichtung lesen dieses Feld.

**A3. Tutorialwechsel beendet das laufende, ohne das neue zu starten.**
`startTutorial` stoppt das laufende Tutorial, bevor es `requires` des neuen prüft.
- Erst laden und `requires` prüfen, dann das laufende beenden.

---

## B. Fortsetzen nach dem Schließen

**B1. Beim Start anbieten.** Lief beim Beenden ein Tutorial (oder wurde es mit „Später“ in der
Übung verlassen), fragt die App beim nächsten Start „Tutorial ‚…‘ fortsetzen?“ mit „Fortsetzen“
und „Später“. Die Frage kommt nach Intro und Einrichtungsassistent, nie zusammen mit dem Angebot
`afterSetup`. „Später“ lässt den Menüeintrag „(begonnen)“ unverändert.

**B2. Vollständiger Zustand des Durchgangs.** Gespeichert wird zusätzlich zu den erreichten Zielen
und Merkern:
- übersprungene Ziele (vom Nutzer übersprungen, von einem späteren Ziel überholt);
- die Liste der hinzugekommenen Spuren (für die Spurauswahl `added`);
- das aktuelle Ziel und die Zahl seiner gezeigten Tipps;
- die Projektidentität (Pfad der Projektdatei), zu der der Fortschritt gehört.

**B3. Messungen beginnen neu.** `changed`, `increased`, `decreased` und `event` messen nach dem
Fortsetzen ab dem Fortsetzen (entschieden). Angefangene Zählungen werden nicht gespeichert. Die
Spezifikation sagt das ausdrücklich in Abschnitt 9 und 11.

**B4. Fortsetzen im falschen Projekt.** Bei `practice.project` = `current`: Ist beim Fortsetzen ein
anderes Projekt offen als das gespeicherte, bietet die App an, das Projekt des Tutorials zu öffnen
oder hier neu zu beginnen. Fehlt die Übungsdatei eines begonnenen Tutorials, beginnt es neu, statt
mit erreichten Zielen in einem leeren Projekt zu stehen.

**B5. Fortschrittsdatei.**
- `tutorial-progress.json` bekommt ein Feld `format`.
- Eine nicht lesbare Datei wird als `tutorial-progress.broken.json` beiseitegelegt, nicht
  überschrieben; ein fehlgeschlagenes Schreiben wird im Log vermerkt.
- Alter Fortschritt (Schlüssel ohne Autor, siehe D1) wird beim ersten Lesen umgeschrieben.

---

## C. Neu beginnen und zurückspringen

**C1. Neu beginnen.** Die Sidebar und das Tutorial-Menü bieten „Tutorial neu beginnen“: Fortschritt
des Durchgangs und alle Rücksprungpunkte weg, die Übung wird frisch angelegt. „Einmal
abgeschlossen“ (A2) bleibt.

**C2. Zum letzten Ziel zurückspringen.** Je erreichtem Ziel speichert die App selbst einen
Rücksprungpunkt; der Autor schreibt dafür nichts.
- Inhalt: Projekt (Spuren, Clips, Akkorde, Songteile), Sound, Ansicht (wie beim Startzustand einer
  Übung) und der Zustand des Durchgangs aus B2.
- Ort: `tutorial-practice/<Tutorial>/checkpoints/<Ziel-Id>/`. Aufnahmen werden nicht kopiert,
  solange die Übung besteht; Dateien, die ein Rücksprungpunkt noch nennt, werden nicht gelöscht.
- „Zurück zum letzten Ziel“ in der Sidebar stellt den Stand her, der beim Erreichen des letzten
  Ziels galt, also den Beginn des aktuellen Ziels. Nach Rückfrage, weil alles danach verloren geht.
- Die Rücksprungpunkte überleben das Schließen der App; sie werden gelöscht, wenn das Tutorial
  fertig ist, neu beginnt oder entfernt wird.
- Format: kein neues Feld. Die Spezifikation beschreibt das Verhalten in Abschnitt 11.

---

## D. Fremde Tutorials

**D1. Autor-Präfix.**
- Neues Pflichtobjekt `author`: `{"id": Id, "name": Text}`.
- Die vollständige Kennung eines Tutorials ist `<author.id>.<id>` (z. B. `jamfoundry.rundgang`).
  Sie ist Schlüssel für Fortschritt, `--tutorial=…`, den Importordner `tutorials/<Kennung>/` und
  die Übung.
- `after` nennt vollständige Kennungen.
- `jamfoundry` ist den mitgelieferten Tutorials vorbehalten. Ein Import mit diesem Autor wird
  abgelehnt (`reservedAuthor`). Ein importiertes Tutorial kann damit kein mitgeliefertes ersetzen;
  die Regel „der zweite Ordner ersetzt den ersten“ entfällt für Importe und bleibt nur für
  „nur für diese Sitzung öffnen“.

**D2. Angaben zum Tutorial** (Pflichtfelder im Wurzelobjekt, im Menü und im Importdialog gezeigt):
- `author` (siehe D1);
- `description`: Text, ein bis drei Sätze;
- `minutes`: Ganzzahl 1 … 600, geschätzte Dauer;
- `difficulty`: `"beginner"`, `"intermediate"` oder `"advanced"`.
`description` und `author.name` gehören zu den übersetzbaren Texten.

**D3. Alle Sprachen.**
- `language` ist ein Sprachkürzel (`de`, `en`, `pt-BR` …), nicht mehr nur `"de"`.
- Übersetzungen daneben wie bisher, in jede Sprache; `translates` nennt die vollständige Kennung.
- Die App zeigt die Fassung in der eingestellten Sprache, sonst die Ausgangssprache der Datei.
- Befunde der Prüfung (`message`) bleiben deutsch; die Tastennamen der Sidebar folgen der
  Sprache der App.

**D4. Pakete mit mehreren Tutorials.**
- Ein Archiv `*.tutorial.zip` enthält ein Tutorial (wie bisher, Datei oben) oder mehrere: dann
  liegt oben je Tutorial ein Ordner mit genau einer Tutorial-Datei und allem, was sie nennt.
- Optional oben `package.json`: `{"format": 1, "title": Text, "description": Text}` für den
  Importdialog.
- Der Import prüft alle Tutorials vollständig, bevor er etwas kopiert. Ist eines fehlerhaft, wird
  nichts importiert; der Bericht nennt die Befunde je Tutorial.
- Eine Rückfrage für das ganze Paket, die sagt, welche Tutorials neu sind und welche ersetzt
  werden (mit Versionsnummern).
- `after` darf Tutorials desselben Pakets nennen, ohne Warnung `unknownTutorial`.
- `--tutorial-pack` nimmt mehrere Dateien oder einen Ordner; `--tutorial-check` und
  `--tutorial-import` berichten je Tutorial. Die Grenzen (2000 Dateien, 1 GB) gelten je Paket.

**D5. Robustheit gegen App-Updates.**
- `manual.section`: Eine unbekannte Überschrift ist nur noch Warnung; der Knopf entfällt dann.
  Zusätzlich bekommt das Handbuch feste Abschnitts-Ids, die `manual` statt der Überschrift nennt.
- Die Spezifikation sagt in Abschnitt 19 zu: Katalogeinträge werden nie entfernt oder umgedeutet,
  nur ergänzt; ein Test hält frühere Katalog-Revisionen fest.
- Versionen: Hat eine „für diese Sitzung geöffnete“ oder ältere Kopie dieselbe Kennung wie ein
  neueres Tutorial, warnt der Manager (`olderVersion`).

**D6. Grenzen im Inhalt** (`invalidValue`): höchstens 100 Ziele, 50 Schritte je Ziel, 20 Tipps je
Ziel, 4000 Zeichen je Text, Bilder bis 4096 × 4096 Pixel und 10 MB, Animationen und Klangbeispiele
bis 50 MB je Datei.

---

## E. Inhalte

**E1. Rückmeldetext.** Neues optionales Feld `reached` (Text) am Ziel: erscheint beim Abhaken in
der Zeile des Ziels, bis das nächste Ziel erreicht ist.

**E2. Ziele ohne Aufgabe.** Neue Bedingung `{"type": "confirmed"}`: Das Ziel ist erreicht, wenn der
Nutzer in der Sidebar „Weiter“ drückt. Für Erklärungen und „hör dir das an“. Nur in `done`
erlaubt. (Annahme aus „alles unterstützen“, siehe offene Punkte.)

**E3. Hervorhebung und Links.** Alle Texte für Menschen außer `title`, `chapter`, `label` und
`alt` erlauben genau diese Auszeichnung:
- `**fett**`, `*kursiv*`;
- `[Text](https://…)`: nur `https`, öffnet den Browser nach einer Rückfrage, die die Adresse zeigt;
- Absatz durch eine Leerzeile, Aufzählung durch Zeilen mit `- `.
Alles andere ist reiner Text; eine nicht geschlossene Auszeichnung ist `invalidMarkup`.
Übersetzungen müssen dieselben Links enthalten.

**E4. Bilder in Schritten.** Ein Schritt bekommt das optionale Feld `image` wie das Ziel
(`{"file", "alt"}`); gezeigt in der Sidebar unter dem Text des Schritts.

**E5. Animation und Video.** `image.file` darf zusätzlich `.gif` sein (animiert, in Schleife, mit
Pause-Knopf; `alt` Pflicht). Ein Video ist ein eigenes Feld `video` am Ziel und am Schritt:
`{"file": Pfad .mp4/.webm, "alt": Text, "poster": Pfad .png/.jpg}`. Technischer Vorbehalt siehe
offene Punkte.

**E6. Klangbeispiele.** Ein Eintrag von `listen` bekommt das Pflichtfeld `play`:
- `"throughRig"`: die DI-Aufnahme läuft statt der Gitarre durch das Live-Rig (wie bisher);
- `"asIs"`: die Datei wird unverändert abgespielt („so soll es klingen“), das Rig schweigt solange.

---

## F. Kleinere Punkte im Manager

- `recommendedAfter` und `missingBefore` vergleichen Kennungen, nicht Titel.
- Zyklen in `after` meldet `crossCheck` als Warnung (`afterCycle`).
- „Fertig“ unterscheidet „alle Ziele erreicht“ von „mit übersprungenen Zielen“; den Haken im Menü
  und die Empfehlung fürs nächste gibt es in beiden Fällen, die Sidebar nennt die übersprungenen.
- `requires` eines Ziels wird geprüft, wenn das Ziel an der Reihe ist, nicht nur beim Start.
- Die Dateiüberwachung (jede Sekunde) läuft nur für Dateien, die für diese Sitzung geöffnet sind.
- Hot Reload führt `prepare` nicht erneut aus.
- Der Anstoß „Tipp“ zählt ab der letzten Maus- oder Tastatureingabe in der App, nicht ab Beginn
  des Ziels.

---

## G. Nachziehen

- `docs/Tutorial-Format.md`, `docs/tutorial-1.schema.json`, `docs/Tutorial-Katalog.md`,
  `docs/Tutorial.md`, der betroffene Abschnitt von `docs/Arrangement.md`.
- `resources/tutorials/rundgang.tutorial.json` (Autor `jamfoundry`, neue Pflichtfelder).
- `tests/TutorialTests.cpp`: je Punkt aus A–F ein Test; besonders Fortsetzen (B2, B4),
  Rücksprung (C2), Kennungen und reservierter Autor (D1), Mehrfachpakete (D4).
- `PhasenDoku.txt` nach jeder Phase.

## Reihenfolge

1. A (Fehler) und B5: unabhängig vom Format, sofort möglich.
2. D1–D3 und D6: ändern Pflichtfelder und Kennungen; vor allem anderen am Format, weil
   Fortschritt, Ordner und Pakete daran hängen.
3. B1–B4 und C: Fortsetzen und Rücksprung auf dem neuen Fortschrittsformat.
4. D4 und D5: Mehrfachpakete und Robustheit.
5. E: Inhalte.
6. F und G.

## Offene Punkte

1. **Formatnummer.** Vorschlag oben: in Format 1 einarbeiten, weil noch keine Datei im Umlauf
   ist. Falls doch schon Dateien weitergegeben wurden: Format 2, und Format 1 wird beim Laden
   umgeschrieben.
2. **Ziele mit „Weiter“ (E2).** In der Antwort nicht einzeln genannt; als Teil von „alles
   unterstützen“ aufgenommen. Streichen, falls nicht gewünscht.
3. **Rücksprung im eigenen Projekt.** Bei `practice.project` = `current` würde ein Rücksprung die
   Arbeit des Nutzers seit dem letzten Ziel verwerfen. Vorschlag: Rücksprung nur in einer Übung
   (`blank` oder `file`) anbieten.
4. **Mehrfach zurückspringen.** Vorschlag: Der Knopf lässt sich wiederholen und geht jedes Mal ein
   Ziel weiter zurück, bis zum Start.
5. **Video (E5).** JUCE spielt Video unter Linux nicht ab und liest von GIF nur das erste Bild.
   Vorschlag: animierte GIFs mit eigenem Dekoder in der Sidebar; `video` öffnet die Datei im
   Abspielprogramm des Systems (Vorschaubild `poster` in der Sidebar). Eingebettetes Video wäre
   ein eigenes, größeres Vorhaben.
