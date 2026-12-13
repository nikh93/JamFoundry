# Tutorial-Quests – Version 1 (Vorschlag)

Vorschlag für die ersten Quests des Tutorials, noch nicht umgesetzt. Das Fundament, auf dem sie
gebaut werden (Sidebar, Tipps, Vorführung, Zustandserkennung), beschreibt `docs/Tutorial.md`.

Prinzip:
- Jede Quest hat 3–5 Zwischenziele.
- Jede Quest braucht mehrere verwandte Funktionen zusammen.
- Das Programm erkennt selbst, ob ein Zwischenziel erreicht ist; man hakt nichts ab.
- Weiß man nicht weiter, gibt es Tipps und eine Vorführung, in der die Bedienelemente der Reihe
  nach aufleuchten.

## Welche Funktionen eingeführt werden

| Gruppe | Funktionen | Warum nicht trivial |
|---|---|---|
| Rig | Signalkette (LED, Klick = Editor, Ziehen = Reihenfolge, „+“), Amp → Konfiguration → Box/IR, Ton Tuner neben der Kette, Sounds speichern, A/B | Kette und Blöcke sind ungewohnt; Stimmgerät und A/B sind versteckt |
| Erste Aufnahme | Freie Aufnahme (AUTO-Tempo, REC → REC), Loop-Leiste, „zählt als“ | Größter Aha-Moment, funktioniert aber nur im leeren Projekt |
| Takes | Loop-Aufnahme mit Takes, TAKE-Menü, Schere, Comping, Fades | Ohne Anleitung kaum zu finden |
| Song | AKKORDE-Zeile, Akkordfolgen-Editor mit Bibliothek, Songteile, Loop auf Songteil | Mehrere Editoren hängen zusammen |
| Band | Jam-Track (Stil, Umfang), Dynamik je Songteil, AKKORDE-Tag, Band folgt den Akkorden | Kern der App, viele Optionen |
| Drums | Drum-Arrangement-Editor, Groove-Bibliothek, Fills, Drumcomputer (Swing, Menschlich) | Zwei Editoren, Verknüpfung mit den Songteilen |
| Nachbearbeiten | ❄ Auftauen/Einfrieren, Spur-FX, Return-Spur + SEND | Sound nach der Aufnahme ändern ist ein eigenes Konzept |
| Re-Amp | Re-Amp ins Live-Rig, neu aufnehmen | Für Fortgeschrittene |
| Fertigstellen | Projekt speichern, Export-Bereich, Mix/Stems/MIDI | Export-Bereich und Stems sind erklärungsbedürftig |
| Nebenbei | PITCH, Wah mit Maus, MIDI-Spur + Piano-Roll + Orgel, Bibliothek | Nützlich, aber nicht für jeden |

Nicht im Tutorial: Einrichtung und Latenz (das macht der Assistent), Diagnose, Updates,
Plugin-Verwaltung im Detail.

Die Reihenfolge der Quests ist eine Empfehlung; alle sind frei wählbar. „Extra“ heißt freiwillig.
„Geändert“ heißt: anders als beim Start der Quest.

## Kapitel 1 – Dein Sound

**Q1 „Stimmen und deinen Amp finden“** (Tuner, Signalkette, Amp-Karte)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Ton Tuner über „+“ → Effekt in die untere Reihe neben der Kette | Die Kette enthält einen VST3-Block „Ton Tuner“; fehlt das Plugin, wird der Schritt übersprungen |
| Anderen Amp wählen | `ampId` geändert |
| Andere Konfiguration wählen | `namId` geändert |
| Andere Box/IR wählen | `irId` geändert |

**Q2 „Dein erstes Pedalboard“** (LEDs, Block-Editor, Reihenfolge, Sounds, A/B)

| Zwischenziel | Erkannt, wenn |
|---|---|
| DRIVE per LED einschalten | Drive nicht mehr umgangen |
| DELAY oder REVERB an und einen Regler drehen | Block an und Ereignis „Parameter geändert“ |
| Einen Block in der Kette verschieben | Reihenfolge der Kette geändert |
| „Speichern unter …“ als eigener Sound | Ereignis „Sound gespeichert unter“ |
| Extra: A/B gegen einen Werks-Sound | Ereignis „A/B gewechselt“ |

## Kapitel 2 – Aufnehmen

Gitarre nötig. Braucht ein leeres Projekt: Die Quest bietet „Übungsprojekt starten“ an, über den
vorhandenen Ablauf für ein neues Projekt mit Rückfrage bei ungesicherten Änderungen.

**Q3 „Einfach losspielen“** (freie Aufnahme, Loop-Leiste, Tempo aus dem Loop)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Mit Tab ins ARRANGEMENT | Ansicht ist das Arrangement |
| REC drücken und eine Runde spielen (Anzeige AUTO) | `isRecordingFree()` |
| Noch einmal REC: Loop schließt sich | `onFreeLoop` ausgelöst und Loop an |
| Mit der Leertaste stoppen | Transport steht, es gibt einen Clip |
| Extra: „zählt als 2/8 Takte“ | Tempo nach dem freien Loop geändert, Clip unverändert |

**Q4 „Der beste Take“** (Loop-Aufnahme, Takes, Schere, Comping)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Neue Spur anlegen (+ Spur / Strg+T) und scharf schalten | Eine Spur mehr als beim Start, und sie ist scharf |
| Im Loop mindestens drei Runden aufnehmen | Clip auf der neuen Spur mit `takes.size() >= 3` |
| Im Feld TAKE einen anderen Take wählen | `activeTake` ist nicht mehr der zuletzt gespielte |
| Clip mit der Schere (C / Strg+E) teilen | Mindestens zwei Clips mit Takes auf der Spur |
| Verschiedene Takes je Teil wählen (Comping) | Die Teile haben verschiedene `activeTake` |
| Extra: Fade am Schnitt | `fadeIn` oder `fadeOut` größer 0 |

## Kapitel 3 – Song und Band

**Q5 „Dein erster Song“** (AKKORDE-Zeile, Akkordfolgen-Editor, Bibliothek, Songteile, Loop)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Vier Akkorde in die AKKORDE-Zeile tippen (Tab = nächster Takt) | Mindestens 4 Akkorde |
| Im Akkordfolgen-Editor einen Songteil „Strophe“ aus der Bibliothek übernehmen | Mindestens 1 Songteil |
| Zweiter Songteil „Refrain“ mit anderer Folge | Mindestens 2 Songteile mit verschiedenem Text |
| Doppelklick auf einen Songteil: Loop darauf | Loop an, Bereich deckt sich mit einem Songteil |

**Q6 „Deine Band“** (Jam-Track, Stil/Umfang, Dynamik, AKKORDE-Tag)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Jam-Track mit „Rock-Band“ und „Ganze Band“ erzeugen | Mindestens 2 Spuren mit `accompaniment` und eine mit `drumFollow` |
| Mindestens 8 Takte mitspielen | Transport ist 8 Takte gelaufen |
| Dynamik: Strophe leise, Refrain „Volle Kraft“ | Zwei Songteile mit `level`, und die Pegel unterscheiden sich |
| Über den AKKORDE-Tag einen Stil ändern | Stil einer verknüpften Spur geändert |
| Extra: einen Akkord ändern, die Band folgt | Akkorde geändert, Spuren bleiben verknüpft |

**Q7 „Groove nach Maß“** (Drum-Arrangement-Editor, Groove-Bibliothek, Drumcomputer)

Hinweis vorab: Wer von Hand ändert, löst die Spur von den Songteilen.

| Zwischenziel | Erkannt, wenn |
|---|---|
| Drum-Arrangement-Editor öffnen | Ereignis „Editor geöffnet“ |
| Im Refrain einen anderen Groove („← Als Groove“) | `groove` eines Abschnitts geändert |
| Fills öfter oder seltener | `fillEvery` geändert |
| Im Drumcomputer Swing oder „Menschlich“ ändern | Ereignis „Pattern geändert“ |

## Kapitel 4 – Nachträglich formen

**Q8 „Sound nach der Aufnahme ändern“** (❄, Spur-FX, Return-Spur, Send, Einfrieren)

| Zwischenziel | Erkannt, wenn |
|---|---|
| ❄ an einer Aufnahme klicken (auftauen) | `track.originals` |
| FX der Spur öffnen, Amp oder Regler ändern | FX-Einstellungen der Spur geändert |
| Return-Spur „Hall“ anlegen (Strg+Umschalt+R) | Spur mit `returnSlot >= 0` |
| SEND der Gitarrenspur zum Hall aufdrehen | Send-Pegel größer 0 |
| Spur wieder einfrieren | `isFrozen` passend zum Inhalt |

**Q9 „Re-Amping“** (Fortgeschritten)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Rechtsklick → „Re-Amp: ins Live-Rig spielen“ | `reampSource` gesetzt |
| Im RIG einen ganz anderen Amp wählen | `ampId` geändert, während Re-Amp läuft |
| Auf eine neue Rig-Spur aufnehmen | Neuer Clip, während Re-Amp läuft |
| Re-Amp beenden | `reampSource` leer |

## Kapitel 5 – Fertig machen

**Q10 „Teil deinen Song“** (Projekt speichern, Export-Bereich, Export)

| Zwischenziel | Erkannt, wenn |
|---|---|
| Projekt unter eigenem Namen speichern | Projektdatei vorhanden, nichts ungesichert |
| Export-Bereich setzen (Loop oder eigener Bereich) | `hasExportRange()` |
| Mix exportieren | Ereignis „Export fertig“ |
| Extra: Stems oder MIDI-Datei | Ereignis „Export fertig“ mit dieser Art |

## Nebenquests (nach Kapitel 2, freiwillig)

- **„Üben wie die Profis“:** PITCH −1 Halbton, Loop auf einen Songteil, mit Alt+→ zum nächsten Teil.
- **„Wah mit der Maus“:** WAH an, MAUS einschalten (W), eine Wah-Voreinstellung wählen.
- **„MIDI und Orgel“:** MIDI-Spur, Clip einfügen, Noten in der Piano-Roll, Hammond-Orgel, Zugriegel.

## Grenzen der Vorschläge

- Kapitel 2 braucht eine Gitarre. Eine stille Aufnahme zählt zwar als Zustand, aber die freie Aufnahme braucht einen Anschlag.
- Den Ton Tuner muss die Plugin-Suche gefunden haben.
