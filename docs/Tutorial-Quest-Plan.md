# Tutorial-Quest-Plan

Welche Tutorials JamFoundry als Erstes bekommt, was in welches gehört und wie sie aufgebaut sind.
Dieser Plan ist die Vorlage für die Agenten, die die Tutorials als `*.tutorial.json` schreiben
(`docs/Tutorial-Format.md`, `docs/Tutorial-Katalog.md`). Er legt Gruppen, Zwischenziele und
Lernabsicht fest, keine Klicks, Texte oder Bedingungen.

**Stand:** umgesetzt (Phase 82). Wo die Tutorials vom Plan abweichen, steht in ihrer Datei bzw. in
`PhasenDoku.txt`; der Plan bleibt die Begründung für Aufbau und Reihenfolge.

## Überblick

| Nr. | Kapitel | Titel | Thema | Dauer | Gitarre |
|---|---|---|---|---|---|
| 0 | Einstieg | Rundgang (vorhanden) | Wie Tutorials funktionieren | 3 min | nein |
| R1 | Dein Sound | Dein Amp, dein Ton | Kette lesen, Amp, Konfiguration, Box, Klangregelung, Stimmgerät | 10 min | hilfreich |
| R2 | Dein Sound | Dein Pedalboard | Effekte schalten, einstellen, umsortieren, Sound speichern, A/B | 12 min | hilfreich |
| R2b | Dein Sound | Zerre und Raum: BYOD und Dragonfly | Mitgelieferte Plugins: Verzerrerbrett vor dem Amp, Raum dahinter, als Sound speichern | 12 min | hilfreich |
| R3 | Dein Sound | Plugins: mehr Geräte für die Kette | Was VST3 ist, Plugins finden, herunterladen, importieren, einsetzen | 15 min | hilfreich |
| A1 | Aufnehmen | Der erste Loop | Freie Aufnahme, Transport, Loop, Tempo | 8 min | ja |
| A2 | Song und Band | Dein Song in Akkorden | AKKORDE-Zeile, Akkordfolgen-Editor, Songteile | 10 min | nein |
| A3 | Song und Band | Deine Band | Jam-Track, Stil, Umfang, Dynamik, Band folgt den Akkorden | 12 min | hilfreich |
| A4 | Aufnehmen | Der beste Take | Spur anlegen, Loop-Aufnahme, Takes, Schere, Comping, Fades | 15 min | ja |
| A5 | Mischen und abgeben | Mischen und nachträglich formen | Spurkopf, Spur-FX, Auftauen/Einfrieren, Return und Send | 12 min | nein |
| A6 | Mischen und abgeben | Fertig machen | Projekt speichern, Export-Bereich, Mix, Stems | 8 min | nein |
| A7 | Vertiefung | Groove nach Maß | Drum-Arrangement, Groove-Bibliothek, Fills, Drumcomputer | 12 min | nein |
| A8 | Vertiefung | Üben zu einem Song | Audio importieren, PITCH, Loop auf Stellen, Stretch | 10 min | hilfreich |
| A9 | Vertiefung | Tasten und MIDI | MIDI-Spur, Piano-Roll, Instrumente, Orgel | 12 min | nein |
| B1 | Bibliothek | Neue Amps und Boxen | NAM und IR verstehen, finden, importieren, ordnen, benutzen | 10 min | hilfreich |
| W1 | Weiterführend | Signalwege: neben der Kette | Block neben der Kette, Verbindungen, Pegel der Kette | 10 min | hilfreich |
| W2 | Weiterführend | Feinschliff: Kompressor, EQ und Pedal | Kompressor vor/nach Amp, Graphic EQ, NAM-Pedal, Modulation, Vorgaben | 10 min | hilfreich |
| W3 | Weiterführend | Jam-Tracks nach Maß | Tonart, Sphärisch, Anpassen, Stil ändern, Dynamik, Spur lösen | 12 min | nein |
| W3b | Weiterführend | Modal jammen | Dorisch, Mixolydisch, Phrygisch, Pentatonik-Tipp über den Spuren, Tonartwechsel im Refrain | 15 min | hilfreich |
| W4 | Weiterführend | Schneller arbeiten | Duplizieren, Wiederholen, Clip-Eigenschaften, Loop Teil für Teil, Tastenkürzel | 10 min | nein |
| W5 | Weiterführend | Projekte verwalten | Sound im Projekt, Speichern, vollständiger Ordner, Neu, Öffnen | 8 min | nein |
| W6 | Weiterführend | Leistung sparen: Einfrieren | Einfrieren, Bearbeiten taut auf, Rückgängig, In Audio umwandeln | 8 min | nein |

Zwei Tutorials erkunden das RIG, ein drittes (R3) erweitert es um VST3-Plugins; im Arrangement sechs auf dem Hauptweg (A1–A6) und drei zur Vertiefung
(A7–A9), eines für die Bibliothek. Weniger als sechs im Arrangement geht nicht, ohne dass ein
Tutorial mehr als sechs Ziele oder zwei unverwandte Themen bekommt; die drei Vertiefungen braucht
nicht jeder. Das Kapitel „Weiterführend“ (W1–W6) steht im Menü hinter allen anderen und erklärt,
was die Hauptwege auslassen.

Empfohlene Reihenfolge (Feld `after`, nichts ist gesperrt):

```
Rundgang → R1 → R2 → A1 → A2 → A3 → A4 → A5 → A6
                 └→ B1 → R3     └→ A7      A1 → A8      A3 → A9
```

## Kennungen und Angaben

Alle Tutorials dieses Plans werden mitgeliefert (`resources/tutorials/<id>/<id>.tutorial.json`,
Autor `jamfoundry`). Die Pflichtangaben des Formats stehen damit fest:

| Nr. | `id` | `chapter` | `order` | `difficulty` | `after` |
|---|---|---|---|---|---|
| R1 | `amp` | Dein Sound | 10 | beginner | `jamfoundry.rundgang` |
| R2 | `pedalboard` | Dein Sound | 20 | beginner | `jamfoundry.amp` |
| R2b | `byod-dragonfly` | Dein Sound | 25 | intermediate | `jamfoundry.pedalboard` |
| R3 | `plugins` | Dein Sound | 30 | intermediate | `jamfoundry.pedalboard`, `jamfoundry.bibliothek` |
| A1 | `erster-loop` | Aufnehmen | 40 | beginner | `jamfoundry.pedalboard` |
| A2 | `akkorde` | Song und Band | 50 | beginner | `jamfoundry.erster-loop` |
| A3 | `band` | Song und Band | 60 | beginner | `jamfoundry.akkorde` |
| A4 | `takes` | Aufnehmen | 70 | intermediate | `jamfoundry.band` |
| A5 | `mischen` | Mischen und abgeben | 80 | intermediate | `jamfoundry.takes` |
| A6 | `export` | Mischen und abgeben | 90 | beginner | `jamfoundry.mischen` |
| A7 | `groove` | Vertiefung | 100 | intermediate | `jamfoundry.band` |
| A8 | `ueben` | Vertiefung | 110 | intermediate | `jamfoundry.erster-loop` |
| A9 | `midi` | Vertiefung | 120 | intermediate | `jamfoundry.band` |
| B1 | `bibliothek` | Bibliothek | 130 | beginner | `jamfoundry.pedalboard` |

`minutes` ist die Dauer aus dem Überblick, `description` ein bis zwei Sätze aus der „Idee“ des
Tutorials, `offer` überall `never` (angeboten wird weiter nur der Rundgang). Die Kennungen sind
endgültig: An ihnen hängt der Fortschritt der Nutzer.

## Leitlinien für alle Tutorials

**Aufbau**
- 4 bis 6 Ziele, dazu höchstens ein freiwilliges Extra. Dauer 8 bis 15 Minuten. Wird es mehr, teilen.
- Ein Ziel führt genau eine neue Idee ein. Das Tutorial als Ganzes verbindet mehrere verwandte
  Funktionen zu einem Arbeitsgang, den man später wirklich so macht.
- Jedes Tutorial endet mit etwas, das man hört oder behält: ein gespeicherter Sound, ein Loop, ein
  Song mit Band, eine exportierte Datei. Das `outro` nennt dieses Ergebnis und was man jetzt kann.
- Reihenfolge der Ziele: erst ein schneller Erfolg (im ersten Ziel nach höchstens einer Minute),
  dann das Kernkonzept, zum Schluss eine offenere Aufgabe.

**Pädagogik**
- Erst tun, dann benennen. Der Zieltext sagt in einem Satz, wozu etwas gut ist, und dann die
  Aufgabe. Fachwörter (IR, Take, Send, Stem) fallen erst, wenn man die Sache vor sich hat, und
  werden in einem Halbsatz erklärt.
- Ziele beschreiben ein Ergebnis, keinen Weg: „Wähl einen anderen Amp“, nicht „Klick auf …“. Erkannt
  wird die Zustandsänderung, nicht ein bestimmter Wert, damit jeder Weg (Maus, Taste, Menü) zählt
  und der Nutzer nach Geschmack wählen darf.
- Hilfe in drei Stufen, die immer mehr verrät: Zieltext (was und warum), Tipps (wo; der letzte Tipp
  sagt es genau), „Zeig es mir“ (führt hin). Jedes Ziel bekommt alle drei und einen Lösungsweg.
- Hilfe wird weniger: In R1 und A1 sind die Ziele klein und genau. In späteren Tutorials kommen
  frühere Handgriffe ohne Erklärung wieder vor (Spur anlegen, Loop setzen, Block öffnen); so
  wiederholt man sie, ohne dass es ein eigenes Ziel braucht.
- Hören vor Regeln: Wo ein Unterschied hörbar ist (Amp, Box, Effekt vor oder hinter dem Amp), gibt
  es ein Hörbeispiel, damit das Ziel auch ohne Gitarre Sinn ergibt.
- Kein Ziel verlangt Können am Instrument. Aufnahmeziele gelten bei jeder Aufnahme, auch einer
  schlechten.

**Mittel des Formats und wofür sie da sind**
- **Lesen und Hören** (`done` `confirmed`, Knopf „Weiter“): für eine kurze Erklärung oder ein
  Hörbeispiel vor der ersten Handlung, höchstens zwei je Tutorial und nie zwei hintereinander.
  Sie zählen zu den 4 bis 6 Zielen.
- **Rückmeldung** (`reached`): ein Satz, der sagt, was sich gerade geändert hat („Der Amp wird
  jetzt härter angefahren“). Bei jedem Ziel, an dem man etwas hören soll.
- **Auszeichnung:** fett nur für das, was auf dem Bildschirm so heißt (Knöpfe, Menüeinträge),
  Listen für Aufzählungen im Intro und Outro. Kein Schmuck.
- **Links:** Suchbegriffe (B1, R3) als Link auf die fertige Suche, dazu der Begriff im Klartext,
  damit man ihn auch ohne Klick lernt. Links stehen in Zieltext, Tipps und Outro, nie in der
  Sprechblase (dort sind sie nicht klickbar). Keine Links auf einzelne Downloads.
- **Hörbeispiele** (`play`): `asIs` für „so klingt es“ (Vergleiche zwischen Amps, Boxen,
  Reihenfolgen, unabhängig vom Sound des Nutzers); `throughRig` für „spiel es durch deinen Sound“,
  wenn der Nutzer ohne Gitarre hören soll, was seine eigene Einstellung bewirkt.
- **Bilder, GIF, Video:** für alles außerhalb der App (Browser, Entpacken, Installer,
  Dateidialoge) und für Gesten, die ein Standbild nicht zeigt (Block ziehen, Clip teilen). In der
  App geht „Zeig es mir“ vor.
- **Handbuch** (`manual`): je Tutorial bei ein bis zwei Zielen, mit der festen Abschnitts-Id.
- **Rücksprung** („Zurück zum letzten Ziel“) gibt es nur in Übungsprojekten, also in A1 bis A9,
  nicht in R1 bis R3 und B1. Dort müssen die Ziele so gebaut sein, dass man sich nicht verrennen
  kann (jedes Ziel von jedem Zustand aus erreichbar).

**Motivation**
- Fortschritt ist sichtbar: Häkchen in der Sidebar, ✓ im Menü, „Als Nächstes“ nach dem Ende.
  Punkte, Zeitlimits, Ranglisten und Strafen gibt es nicht; wer ein Instrument in der Hand hat,
  soll nicht gehetzt werden.
- Das freiwillige Extra ist die Kür: etwas Kniffligeres oder Verstecktes für Neugierige, im Text
  als „Extra“ erkennbar. Es hält den Ablauf nie auf.
- Der Song wächst mit: A2 bis A6 arbeiten am selben Lied. Was man in A2 anlegt, begleitet in A3
  die Band, in A4 spielt man darüber, in A5 mischt man es, in A6 exportiert man es. Titel, Intro
  und Outro erzählen diese Linie („Dein Song hat jetzt eine Band. Als Nächstes nimmst du dich
  selbst dazu auf.“).
- Ton: du, kurz, freundlich, ohne Ausrufezeichen-Jubel. Lob steht im Outro und ist konkret.

**Übung und Startzustand**
- R1, R2 und B1 spielen im Projekt des Nutzers, mit dem Sound `cleanEffects`, damit die Kette
  aufgeräumt beginnt und der eigene Sound danach zurückkommt.
- A1 braucht ein leeres Übungsprojekt.
- A2 bis A9 sind einzeln startbar. Jedes bringt ein Übungsprojekt mit, das den Stand nach dem
  vorigen Tutorial enthält (dasselbe Lied, vom Autor in der App gebaut und mit allen Dateien
  gespeichert). Wer A3 ohne A2 beginnt, findet also Akkorde und Songteile schon vor. Die eigene
  Arbeit aus dem vorigen Tutorial wird nicht übernommen; das Intro sagt das in einem Satz.
- Das gemeinsame Lied: kurz (Intro, Strophe, Refrain, etwa 16 bis 24 Takte), mittleres Tempo, vier
  einfache Akkorde, nur mitgelieferte Modelle, Kits und Instrumente.
- Aufnahme-Tutorials (A1, A4) setzen einen offenen Eingang voraus und sagen das vor dem Start.

**Was nicht ins Tutorial gehört**
Einrichtung und Latenz (macht der Assistent), Diagnose und Problembericht, Updates, freies Routing
zwischen Blöcken, Gitarre → MIDI → Synth. Für das Routing kann später ein eigenes
Vertiefungs-Tutorial im Kapitel „Dein Sound“ folgen.

## Kapitel „Dein Sound“ (RIG)

### R1 – Dein Amp, dein Ton

**Idee:** Die Kette von links nach rechts lesen und den Grundklang aus drei Teilen bauen: Amp,
seine Konfiguration, Box. Wer das verstanden hat, findet sich im ganzen RIG zurecht.

**Zusammen erklärt:** Signalkette (IN → OUT, Block = ein Gerät), Amp-Karte, Konfiguration, Box/IR,
Klangregelung des Amps, Stimmgerät, „+“ zum Einfügen.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Gitarre stimmen: den Ton Tuner neben die Kette setzen und öffnen | „+“ fügt Blöcke ein; die untere Reihe hört mit, ohne im Klang zu liegen |
| Einen anderen Amp wählen | Der Amp bestimmt den Charakter; die Karte zeigt, was man spielt |
| Eine andere Konfiguration desselben Amps wählen | Ein Amp hat mehrere Aufnahmen (clean, crunch, lead); das ist kein Regler, sondern ein anderes Modell |
| Eine andere Box wählen | Die Box prägt den Klang so stark wie der Amp; manche Modelle bringen ihre Box schon mit |
| Bass, Mitten oder Höhen am Amp verändern | Klick auf einen Block öffnet seine Regler; immer ein Block zur Zeit |
| Extra: ein komplettes Rig laden | Fertige Kombinationen als Abkürzung; Laden ersetzt die Auswahl |

**Hinweise:** Hörbeispiele für „gleicher Riff, anderer Amp“ und „gleicher Amp, andere Box“. Fehlt
das Tuner-Plugin, entfällt das erste Ziel. Ergebnis: ein Grundklang, der einem gefällt; das Outro
kündigt an, dass R2 daraus einen eigenen Sound macht.

### R2 – Dein Pedalboard

**Idee:** Effekte sind Blöcke in der Kette. Ein, aus, einstellen, umstellen, und am Ende als
eigenen Sound sichern.

**Zusammen erklärt:** Leuchte (an/aus), Block-Editor, Effekte vor dem Amp (Kompressor, Drive, Wah)
und dahinter (Chorus, Delay, Reverb), Reihenfolge durch Ziehen, Sound-Leiste (Speichern unter,
Laden, A/B).

| Zwischenziel | Was man dabei lernt |
|---|---|
| Drive einschalten und Gain verändern | Leuchte schaltet, Klick öffnet; vor dem Amp heißt: der Amp wird härter angefahren |
| Delay oder Reverb einschalten und nach Geschmack einstellen | Raum und Echo liegen hinter dem Amp; Mix-Regler |
| Einen Block an eine andere Stelle ziehen und den Unterschied hören | Reihenfolge ist Klang (z. B. Chorus vor oder hinter den Amp) |
| Den Sound unter eigenem Namen speichern | Sounds sind Schnappschüsse der ganzen Kette |
| Den Sound verändern und per A/B mit dem gespeicherten vergleichen | A/B als Werkzeug, um Entscheidungen zu hören |
| Extra: Wah mit der Maus spielen oder mit PITCH einen Halbton tiefer stimmen | Zwei versteckte Spielzeuge ganz links in der Kette |

**Hinweise:** Hörbeispiel „Delay vor und hinter dem Amp“. Ergebnis: der erste eigene Sound in der
Liste. Das Outro verweist auf A1 (damit aufnehmen) sowie B1 und R3 (mehr Amps, Boxen und Effekte holen).

### R2b – Zerre und Raum: BYOD und Dragonfly

**Idee:** Die beiden mitgelieferten Plugin-Familien als Arbeitsgang: Zerre vor den Amp, Raum ans
Ende, beides im eigenen Fenster einstellen und als Sound behalten. Kein Download; nachgereicht
nach Phase 82.

| Zwischenziel | Was man dabei lernt |
|---|---|
| BYOD in die Kette setzen und öffnen | Ein Plugin ist ein Block mit eigenem Fenster; BYOD ist ein Brett aus Modulen |
| Ein Preset in BYOD wählen (z. B. Tube Screamer) | Presets im Plugin; Pedals gegen ganze Ketten (Players, Amps) |
| BYOD vor den Amp ziehen | Zerre fährt den Amp an; Reihenfolge wie in R2 |
| Einen Dragonfly-Raum hinter den Amp setzen | Hall, Room, Plate, Early Reflections und wofür jeder taugt |
| Den Raum einstellen | Dry Level und Late/Wet Level statt Mix, Decay, Presets |
| Board und Raum als eigenen Sound speichern | Der Sound merkt sich die Plugins mit ihren Einstellungen |
| Extra: Early Reflections und Hall hintereinander | Raum und Fahne getrennt bauen |

**Hinweise:** Erkannt wird das Einstellen im Plugin-Fenster über das Ereignis
`rig.pluginParameter` (Katalog 5). Fehlt BYOD oder Dragonfly, entfallen die Ziele dazu.

### R3 – Plugins: mehr Geräte für die Kette

**Idee:** Die Kette nimmt auch Geräte anderer Hersteller auf. Ein VST3-Plugin ist ein Effekt oder
Instrument als Datei, das in jedem Musikprogramm läuft; tausende sind kostenlos. Das Tutorial
nimmt die Scheu vor Herunterladen und Installieren und zeigt beide Wege in die App.

**Zusammen erklärt:** Was ein Plugin ist (Effekt oder Instrument, eigenes Fenster), mitgelieferte
Plugins, „+“-Menü, Plugin-Verwaltung (Liste, Datei importieren, Ordner hinzufügen, Alle neu
suchen), Plugin in der Kette oder daneben, Plugins im gespeicherten Sound.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Ein mitgeliefertes Plugin (Dragonfly Hall Reverb) hinter den Amp setzen und öffnen | Schneller Erfolg ohne Download: ein Plugin ist ein Block wie jeder andere, nur mit eigenem Fenster |
| Die Plugin-Verwaltung öffnen und ansehen, was schon da ist | Hersteller, Art (Effekt oder Instrument), Datei; hier kommt Neues herein |
| Das erste Plugin herunterladen und als Datei importieren | Suchen, beim Hersteller laden, entpacken, `.vst3` importieren; die App prüft es sofort |
| Das zweite Plugin mit seinem Installer einrichten und mit „Alle neu suchen“ finden | Der andere Weg: Installer legen in den Standardordner; dort sucht die App von selbst |
| Eines der neuen Plugins in die Kette setzen und einstellen | Wohin ein Effekt gehört (vor oder hinter den Amp) entscheidet man wie in R2 |
| Extra: ein Instrument laden und neben die Kette setzen | Instrumente machen selbst Ton und warten auf Noten (Keyboard oder MIDI-Spur, siehe A9) |

**Die drei Plugins.** Alle kostenlos, ohne Benutzerkonto, als VST3 für Windows und Linux, von
bekannten Herstellern und sofort hörbar:

| Plugin | Was es ist | Warum dieses |
|---|---|---|
| **TAL-Chorus-LX** (TAL Software) | Der Chorus des Juno-60: zwei Knöpfe, sofort breiter Clean-Sound | Winzig und unmissverständlich; ideal für den ersten Import |
| **CHOW Tape Model** (Chowdhury DSP) | Bandmaschine: Sättigung, Wärme, Leiern | Hinter dem Amp ein klarer Aha-Effekt; quelloffen, Download über GitHub, vom selben Autor wie das mitgelieferte BYOD |
| **Surge XT** (Surge Synth Team) | Großer Synthesizer mit hunderten Klängen | Das Extra: zeigt den Unterschied zwischen Effekt und Instrument und ist in A9 wieder nützlich |

Die Ziele nennen diese Plugins als Empfehlung, gelten aber für jedes neu gefundene Plugin. Der
Umsetzungsagent prüft vor dem Schreiben, dass es alle drei noch kostenlos als VST3 für beide
Systeme gibt und wie sie ausgeliefert werden (Zip mit `.vst3` oder Installer), und ordnet sie
danach den beiden Import-Zielen zu. Fällt eines weg: ein Ersatz mit denselben Eigenschaften.

**Suchbegriffe, die das Tutorial vermittelt** (in Zieltexten und Tipps der Import-Ziele, gesammelt
im Outro und im Handbuch):

| Man sucht | Suchbegriffe | Erklärung im Tutorial |
|---|---|---|
| Ein bestimmtes Plugin | Name und „VST3 download“: „TAL-Chorus-LX download“ | Immer die Seite des Herstellers nehmen, nicht Sammelseiten mit eigenen Downloads |
| Eine Art Effekt | „free reverb VST3“, „free delay VST“, „free compressor plugin“, „free tape saturation VST“ | „free“ und die Effektart reichen meist |
| Für Gitarre | „best free guitar VST plugins“, „free guitar effects VST3“ | Bestenlisten sind der schnellste Einstieg |
| Instrumente | „free synth VST3“, „free piano VST“, „free drum VST“ | Instrumente heißen oft „VSTi“ |
| Übersichten | „KVR Audio“, „Bedroom Producers Blog free plugins“ | Verzeichnis mit Filtern nach Format und System bzw. laufend gepflegte Listen |
| Für Linux | Name und „Linux VST3“ | Gibt es keine Linux-Fassung, läuft die Windows-Fassung oft über yabridge |

Stolperfallen, die das Tutorial nennt:
- **Nur VST3.** Beim Download oder im Installer VST3 wählen. Ältere „VST“ oder „VST2“ (`.dll`),
  AU, AAX und CLAP lädt JamFoundry nicht. Unter Windows die 64-Bit-Fassung.
- **Wohin die Datei kommt.** Installer nehmen den Standardordner, den die App kennt. Eine
  entpackte `.vst3` legt man selbst dorthin oder importiert sie in der Plugin-Verwaltung; ein
  eigener Plugin-Ordner lässt sich dort als Suchordner hinzufügen.
- **Sicherheit.** Plugins sind Programme. Nur beim Hersteller oder aus seinem GitHub-Projekt
  laden; kostenlose „Cracks“ bezahlter Plugins sind die übliche Quelle für Schadsoftware.
- **Wenn eines nicht lädt.** Es steht rot oben in der Verwaltung, mit Grund. Die App bleibt
  davon unberührt, weil jedes Plugin in einem eigenen Prozess geprüft wird.
- **Weitergeben.** Ein Sound oder Projekt merkt sich das Plugin, enthält es aber nicht. Wer es
  öffnet, braucht dasselbe Plugin.

**Hinweise:** Braucht Internet und einen Browser; das Intro sagt das, und die Download-Ziele
lassen sich überspringen. Browser, Entpacken, Installer und Dateidialoge liegen außerhalb der
App und bekommen keine Vorführung: Dort tragen Text, Tipps und ein Bild je Ziel. Das Tutorial lädt
nie selbst etwas herunter. Ausblenden per Haken „Menü“ wird nur erwähnt. Ergebnis: zwei neue
Effekte in der eigenen Kette und das Wissen, wie man jeden weiteren holt.

## Kapitel im ARRANGEMENT

### A1 – Der erste Loop (Kapitel „Aufnehmen“)

**Idee:** Der größte Aha-Moment zuerst: ohne Tempo, ohne Klick losspielen, und JamFoundry macht
daraus einen Loop mit Takt und Tempo.

**Zusammen erklärt:** REC, Play, Stop, Leertaste, freie Aufnahme (AUTO), Loop-Leiste, „zählt als“,
Tempo, Metronom, Rückgängig.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Aufnahme starten und eine Runde spielen | Im leeren Projekt gibt es kein Raster; die App wartet auf den ersten Ton |
| Aufnahme beenden, sodass der Loop sich schließt | Der zweite Druck legt die Länge fest; daraus entstehen Tempo und Takte |
| Stoppen und wieder abspielen | Transport und Leertaste |
| Festlegen, wie viele Takte der Loop zählt | Das Tempo passt sich an, die Aufnahme nicht |
| Das Metronom dazuschalten und hören, dass es passt | Ab jetzt hat das Projekt ein Raster |
| Extra: mit Rückgängig alles verwerfen und es noch einmal versuchen | Nichts ist endgültig |

**Hinweise:** Leeres Übungsprojekt, Gitarre nötig. Ergebnis: ein eigener Loop zum Darüberspielen.

### A2 – Dein Song in Akkorden (Kapitel „Song und Band“)

**Idee:** Ein Lied ist eine Folge von Akkorden in Teilen. Wer das aufschreibt, bekommt
Orientierung und die Grundlage für die Band.

**Zusammen erklärt:** AKKORDE-Zeile, Akkordfolgen-Editor mit Bibliothek, Songteile, Loop auf einen
Songteil, Tempo und Taktart.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Ein paar Akkorde direkt in die AKKORDE-Zeile schreiben | Akkorde stehen an Takten; schnelle Eingabe |
| Im Akkordfolgen-Editor eine Folge aus der Bibliothek als „Strophe“ übernehmen | Der Editor für ganze Teile; fertige Folgen als Start |
| Einen zweiten Songteil „Refrain“ mit anderer Folge anlegen | Songteile gliedern das Lied |
| Den Loop auf einen Songteil legen und abspielen | Songteile sind Sprungmarken zum Üben |
| Extra: Tempo oder Taktart ändern | Die Akkorde wandern mit |

**Hinweise:** Startet in einem fast leeren Übungsprojekt (nur Tempo gesetzt). Ergebnis: ein
Lead-Sheet des eigenen Lieds. Das Outro verspricht: In A3 spielt eine Band genau das.

### A3 – Deine Band (Kapitel „Song und Band“)

**Idee:** Aus Akkorden wird Begleitung. Der Kern der App: Die Band spielt, was oben steht, und
folgt jeder Änderung.

**Zusammen erklärt:** Jam-Track (Stil, Umfang), verknüpfte Spuren, Dynamik je Songteil,
Stilwechsel, Mute/Solo zum Mitspielen.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Einen Jam-Track mit ganzer Band erzeugen | Stil und Umfang; es entstehen mehrere Spuren auf einmal |
| Anhören und ein Stück mitspielen | Die Band als Übungspartner |
| Strophe leiser, Refrain kräftiger machen | Dynamik gehört zum Songteil, nicht zur Spur |
| Einen Akkord ändern und hören, wie die Band folgt | Die Spuren hängen an der AKKORDE-Zeile |
| Den Stil wechseln oder ein Instrument stumm schalten | Dieselben Akkorde, andere Band; Platz für die eigene Gitarre |

**Hinweise:** Übungsprojekt mit den Akkorden und Songteilen aus A2. Das Erzeugen dauert einen
Moment; der Text sagt das. Ergebnis: ein Playback des eigenen Lieds.

### A4 – Der beste Take (Kapitel „Aufnehmen“)

**Idee:** Niemand spielt es beim ersten Mal richtig. Im Loop mehrere Durchgänge aufnehmen und aus
den besten Stellen eine Spur bauen.

**Zusammen erklärt:** Spur anlegen und scharf schalten, Vorzähler, Loop-Aufnahme, Takes, Schere,
Comping, Fades, Clips verschieben und kürzen.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Eine Audiospur für die Gitarre anlegen und scharf schalten | Spurarten; scharf heißt: hier wird aufgenommen |
| Im Loop über den Refrain mehrere Runden aufnehmen | Jede Runde wird ein Take; man muss nicht anhalten |
| Die Takes durchhören und den besten wählen | Takes liegen übereinander im selben Clip |
| Den Clip teilen und je Teil einen anderen Take wählen | Comping: das Beste aus mehreren Versuchen |
| Den Schnitt mit einem Fade glätten | Schnitte knacken sonst; Fades am Clip |
| Extra: einen Clip verschieben oder am Rand kürzen | Grundlagen des Bearbeitens, Raster |

**Hinweise:** Übungsprojekt mit Band aus A3, Loop liegt schon auf dem Refrain. Gitarre nötig. Das
längste Tutorial; die Tipps dürfen hier ausführlicher sein. Ergebnis: eine eigene Gitarrenspur über
der Band.

### A5 – Mischen und nachträglich formen (Kapitel „Mischen und abgeben“)

**Idee:** Die Aufnahme ist nicht das Ende. Lautstärken ordnen, und den Gitarrensound ändern, ohne
neu zu spielen.

**Zusammen erklärt:** Lautstärke, Panorama, Mute, Solo, Spur-FX (eigene Kette je Spur), Auftauen
und Einfrieren, Return-Spur und SEND.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Die Gitarre gegen die Band ausbalancieren (Lautstärke, Solo zum Prüfen) | Der Spurkopf als Mischpult |
| Die Gitarrenspur auftauen und in ihren Spur-FX den Amp oder einen Effekt ändern | Aufgenommen wird auch das trockene Signal; der Sound bleibt änderbar |
| Eine Return-Spur mit Hall anlegen | Ein Effekt für mehrere Spuren |
| Die Gitarre per SEND in den Hall schicken | Anteil statt Kopie; gemeinsamer Raum |
| Die Spur wieder einfrieren | Schont den Rechner; aufgetaut ist nur zum Arbeiten |
| Extra: Re-Amping – die Spur durch das Live-Rig schicken und neu aufnehmen | Für Fortgeschrittene, mit Verweis aufs Handbuch |

**Hinweise:** Übungsprojekt mit Band und einer fertigen Gitarrenaufnahme, sodass keine Gitarre
nötig ist. Ergebnis: ein ausgewogener Mix.

### A6 – Fertig machen (Kapitel „Mischen und abgeben“)

**Idee:** Sichern und herausgeben. Ein Lied, das man verschicken kann, ist der Abschluss des
Hauptwegs.

**Zusammen erklärt:** Projekt speichern, Speichern mit allen Dateien, Export-Bereich (ganzer Song,
Loop, eigener Bereich), Mix, Stems, MIDI.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Das Projekt unter eigenem Namen speichern | Projektdatei und Audio-Ordner; Autosave ersetzt das nicht |
| Festlegen, was exportiert wird | Die drei Bereiche und wann man welchen nimmt |
| Den Mix exportieren | Eine Datei zum Anhören und Verschicken |
| Extra: Stems oder MIDI exportieren | Einzelspuren für andere Programme oder Mitmusiker |

**Hinweise:** Das kürzeste Tutorial, bewusst als Zieleinlauf. Dateidialoge bekommen keine
Vorführung; die Tipps beschreiben sie in Worten. Das Speichern-Ziel betrifft das Übungsprojekt.
Die App löscht die Übung, wenn das Tutorial fertig ist: Der Text sagt deshalb, dass das Lied nur
bleibt, wenn man es mit „Speichern unter“ an einen eigenen Ort legt. Das Outro fasst den ganzen Weg von R1 bis hier zusammen
und nennt die Vertiefungen.

### A7 – Groove nach Maß (Kapitel „Vertiefung“)

**Idee:** Das Schlagzeug selbst in die Hand nehmen, erst grob (welcher Groove in welchem Teil),
dann fein (einzelne Schläge).

**Zusammen erklärt:** Drum-Arrangement-Editor, Groove-Bibliothek, Fills, Drumcomputer (Pattern,
Swing, Menschlich), Kit-Wahl.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Den Drum-Arrangement-Editor öffnen und ansehen, welcher Groove wo spielt | Schlagzeug ist nach Songteilen gegliedert |
| Dem Refrain einen anderen Groove aus der Bibliothek geben | Grooves sind austauschbare Bausteine |
| Fills häufiger oder seltener machen | Übergänge zwischen Teilen |
| Im Drumcomputer ein Pattern ändern (Schläge setzen, Swing, Menschlich) | Die Feinarbeit; maschinell gegen lebendig |
| Extra: ein anderes Kit wählen | Derselbe Groove, anderer Klang |

**Hinweise:** Übungsprojekt mit Band aus A3. Vorab ein Satz: Wer von Hand ändert, löst die Spur
von der automatischen Begleitung.

### A8 – Üben zu einem Song (Kapitel „Vertiefung“)

**Idee:** JamFoundry als Übewerkzeug für fremde Stücke: Lied hineinziehen, schwere Stelle
einkreisen, Tonart und Tempo anpassen.

**Zusammen erklärt:** Import (auch Drag & Drop, Ton aus Videos mit FFmpeg), Loop frei setzen,
Zoom und Navigation, PITCH, Stretch-Werkzeug.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Eine Audiodatei importieren | Formate, Drag & Drop; landet auf einer eigenen Spur |
| Eine Stelle heranzoomen und den Loop darauf legen | Navigation und Loop ohne Songteile |
| Die Stelle langsamer machen | Stretch ändert das Tempo, nicht die Tonhöhe |
| Mit PITCH die eigene Gitarre an die Tonart des Stücks anpassen | Umstimmen ohne umzustimmen |
| Extra: das Tempo des Projekts an das Stück angleichen | Raster und Metronom passen dann zum Lied |

**Hinweise:** Ein kurzes, freies Musikstück liegt als Beigabe bei (`extras`, Katalog 3,
`docs/Tutorial-Format.md` 13a), damit niemand erst eine Datei suchen muss.

### A9 – Tasten und MIDI (Kapitel „Vertiefung“)

**Idee:** Noten statt Aufnahmen: eine Stimme zeichnen oder einspielen und einem Instrument geben.

**Zusammen erklärt:** MIDI-Spur, Clip, Piano-Roll (zeichnen, verschieben, Länge, Quantisieren,
Anschlagstärke), Instrumentwahl, Orgel mit Zugriegeln.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Eine MIDI-Spur anlegen und ein Instrument wählen | MIDI-Spuren spielen Instrumente, keine Aufnahmen |
| In der Piano-Roll ein paar Noten setzen | Raster, Tonhöhe, Länge |
| Noten verschieben, verlängern und quantisieren | Bearbeiten ohne neu zu spielen |
| Auf die Orgel wechseln und an den Zugriegeln den Klang formen | Dieselben Noten, anderes Instrument |
| Extra: mit einem MIDI-Keyboard einspielen | Nur wenn eines angeschlossen ist |

**Hinweise:** Übungsprojekt mit Band aus A3, damit die Stimme in einem Zusammenhang klingt.

## Kapitel „Bibliothek“

### B1 – Neue Amps und Boxen

**Idee:** JamFoundry ist nicht auf die mitgelieferten Amps beschränkt. Im Netz gibt es zehntausende
freie Modelle und Boxen; man muss nur wissen, wie sie heißen, wo man sucht und wie sie
hereinkommen.

**Zusammen erklärt:** Was ein NAM-Modell ist (`.nam`, die Aufnahme eines echten Amps oder Pedals),
was eine IR ist (`.wav`, der Klang einer Box mit Mikrofon), die beiden Listen der Bibliothek,
Import von Dateien und Ordnern (auch Drag & Drop), Umbenennen, Tags, Suche, fehlende Dateien neu
verknüpfen, Verwendung im RIG.

| Zwischenziel | Was man dabei lernt |
|---|---|
| Die Bibliothek öffnen und zwischen Modellen und Boxen wechseln | Zwei Arten von Dateien, zwei Listen |
| Ein NAM-Modell importieren | Datei oder ganzer Ordner; die App kopiert in den Modellordner |
| Eine Box (IR) importieren | Derselbe Weg, andere Liste |
| Dem neuen Eintrag einen sprechenden Namen und Tags geben | Dateinamen aus dem Netz sind kryptisch; Ordnung zahlt sich aus |
| Über die Suche wiederfinden | Suche geht über Name, Tag und Datei |
| Im RIG das neue Modell als Amp und die neue Box wählen und anspielen | Der Kreis schließt sich: Importiertes steht in den Auswahllisten |
| Extra: einen ganzen Ordner auf einmal importieren | Für heruntergeladene Pakete |

**Hinweise:**
- Ein freies Modell und eine freie IR liegen als Beigaben bei (`extras`, Katalog 3,
  `docs/Tutorial-Format.md` 13a), damit das Tutorial ohne Internet funktioniert. Die Ziele
  gelten für jede importierte Datei.
- Beginnt mit einem Ziel zum Lesen und Hören: was ein Modell ist und was eine Box (`asIs`:
  derselbe Riff ohne Box, mit Box).
- Dateidialoge bekommen keine Vorführung; Drag & Drop ist der Weg, den die Vorführung zeigt.
- „Fehlende Datei neu verknüpfen“ wird nur im Text erwähnt, nicht geübt.

**Suchbegriffe, die das Tutorial vermittelt.** Sie stehen in den Zieltexten und Tipps der beiden
Import-Ziele und noch einmal gesammelt im Outro; zusätzlich gehören sie als eigener Abschnitt ins
Handbuch, auf den das Tutorial verweist.

| Man sucht | Suchbegriffe | Erklärung im Tutorial |
|---|---|---|
| Amp-Modelle | „NAM model“, „Neural Amp Modeler capture“, „NAM profile“, dazu der Amp: „JCM800 NAM capture“, „5150 NAM“ | „Capture“ und „Profile“ meinen dasselbe wie Modell; die Datei endet auf `.nam` |
| Die große Sammlung | „TONE3000“ (früher „ToneHunt“) | Größte freie Sammlung; dort nach Amp, Pedal oder Künstler suchen und nach NAM filtern |
| Pedale | „NAM pedal capture“, „overdrive NAM“, „Tube Screamer NAM“, „boost capture“ | Kommen in den Pedal-Block vor dem Amp |
| Fertige Rigs | „NAM full rig“, „amp + cab capture“ | Box ist schon enthalten: im RIG die Box ausschalten |
| Boxen | „cabinet IR“, „guitar cab impulse response“, „free IR pack“, „IR wav“ | IR = Impulse Response; gebraucht wird eine `.wav` |
| Bestimmte Boxen | Box, Lautsprecher, Mikrofon: „Marshall 1960 4x12 V30 IR“, „Greenback IR“, „SM57 IR“ | So sind IRs benannt: Bauart (1x12, 2x12, 4x12), Lautsprecher (V30, Greenback), Mikrofon (SM57, R121) |
| Zum Ausprobieren | „best free guitar IRs“, „NAM starter pack“ | Listen und Pakete für den Anfang |

Dazu drei Dinge, die Anfänger sonst stolpern lassen:
- **Was nicht geht:** Dateien anderer Systeme (Kemper, ToneX, Quad Cortex, AIDA-X) sind keine
  NAM-Modelle und lassen sich nicht importieren.
- **Wörter in Dateinamen:** „DI“ oder „no cab“ heißt ohne Box (eine IR dazu wählen); „standard“,
  „lite“, „feather“, „nano“ sind Größen eines Modells (kleiner klingt etwas einfacher und braucht
  weniger Rechenleistung); bei IRs sind 48 kHz und Mono die übliche Wahl.
- **Rechte:** Die meisten Modelle und IRs sind für den eigenen Gebrauch frei. Wer Aufnahmen
  veröffentlicht oder Dateien weitergibt, sieht in die Lizenz der jeweiligen Datei.

Der Umsetzungsagent prüft die Begriffe und Größenbezeichnungen vor dem Schreiben gegen die
aktuellen Seiten (TONE3000, Neural Amp Modeler), nennt keine Preise und verlinkt nichts fest.

## Kapitel „Weiterführend“

Sechs Tutorials für das, was nach dem Hauptweg noch unerklärt war. Sie stehen im Menü hinter allen
anderen (`order` 140–190), bieten sich nie von selbst an und brauchen Katalog-Revision 6. Jedes hat
fünf Ziele und ein Extra und wurde mit `--tutorial-verify` durchgespielt.

### W1 – Signalwege: neben der Kette (`signalwege`)

- **Übung:** eigenes Projekt, `cleanEffects`. **Voraussetzung:** Dragonfly Hall Reverb (mitgeliefert) oder ValhallaSupermassive.
- **Ziele:** Hall neben die Kette (`rig.side`); in den Ausgang schicken (`rig.link` lastSide → output);
  statt der trockenen Gitarre die BOX hören lassen; Pegel der Kette auf „aus“ (`rig.chainLevel`); wieder
  0 dB; Extra: Pegel einer Verbindung im Fenster „Verbindungen und Pegel“ (`rig.routing`).
- Lösungsweg und Vorführung nehmen Dragonfly Hall Reverb; nur wenn es fehlt, zeigt die Vorführung ValhallaSupermassive (wird nicht mehr mitgeliefert).

### W2 – Feinschliff: Kompressor, EQ und Pedal (`feinschliff`)

- **Übung:** eigenes Projekt, `cleanEffects`.
- **Ziele:** Kompressor mit Vorgabe „Sanft“; VOR AMP (`rig.chain.order`); Graphic EQ „Mid Boost (Lead)“;
  NAM-Pedal mit mitgeliefertem Modell; Chorus oder Auto-Wah über eine Vorgabe; Extra: „Parallel“.
- „Clean Sustain“ stellt den Kompressor selbst vor den Amp; deshalb beginnt das Tutorial mit „Sanft“.

### W3 – Jam-Tracks nach Maß (`jamtrack`)

- **Übung:** leeres Projekt.
- **Ziele:** Nur Akkorde mit Grundton und Tonleiter; Sphärisch mit „Alle Flächen“ (`band.style`); das Pad
  über sein Schild AKKORDE ändern (`band.sound`); neu würfeln mit Dynamik „Steigerung“ (`chords.text`);
  eine Spur lösen (`tracks.linked`); Extra: nur das Schlagzeug dazu.
- Der Dialog öffnet jedes Mal mit Rock-Band und vollem Umfang. Wer nur einen Baustein will, geht über
  „Nur Akkorde“; das sagen Tipps und Vorführung.

### W3b – Modal jammen (`modal`)

- **Übung:** leeres Projekt. Braucht Katalog-Revision 7 (Anzeige `arrangement.keyTip`, `key.mode`, `song.keys`, Ereignis `key.changed`).
- **Ziele:** Akkorde + Schlagzeug in D Dorisch (`key.mode`); den Bund-Tipp lesen und losspielen (`transport.started`);
  neu würfeln in A Mixolydisch; in E Phrygisch (dieselbe Box wie D Dorisch); im Akkordfolgen-Editor den
  Refrain 1 auf E Dorisch (`song.keys` ≥ 2); über den Wechsel spielen (`key.changed`), schnell über einen Loop
  auf dem Pre-Chorus, der dann ausgeschaltet wird.
- Kein Extra; der Wechsel ist das letzte Ziel. Die Tipps nennen die Töne, die den Klang der Tonart ausmachen.

### W4 – Schneller arbeiten (`schneller`)

- **Übung:** Kopie des Stands von A5 (`mischen`).
- **Ziele:** Strg+D; Wiederholen 4× über das Clip-Menü; Gain in den Clip-Eigenschaften (`track.clipProps`);
  Loop auf die Strophe und mit Alt+→ zum Refrain; Übersicht der Tastenkürzel (F1); Extra: Mehrfachauswahl.

### W5 – Projekte verwalten (`projekte`)

- **Übung:** Kopie des Stands von A6 (`export`).
- **Ziele:** den Sound ändern (`project.unsaved`); Speichern; ein Lese-Ziel zum Projektordner;
  „Projekt mit allen Dateien speichern unter …“; Neues Projekt (`project.blank`); wieder öffnen
  (`project.opened`). Die Dateidialoge löst der Lösungsweg mit `post`.

### W6 – Leistung sparen: Einfrieren (`leistung`)

- **Übung:** Kopie des Stands von A5 (`mischen`).
- **Ziele:** den Bass einfrieren (Merker `bass`); die übrige Begleitung (`tracks.frozen`); den Bass-Clip
  duplizieren, was auftaut; Rückgängig friert wieder ein; die rechte Rhythmusgitarre in Audio
  umwandeln; Extra: mit ❄ auftauen.
- Ein Instrumentwechsel taut auch auf, ist aber kein Schritt für Rückgängig; deshalb bearbeitet das
  Ziel einen Clip.

## Was die App dafür noch braucht

**Format.** Zwei Stellen des Plans konnte Format 1 nicht ausdrücken; die Beigaben gibt es inzwischen
(Katalog 3, `docs/Tutorial-Format.md` 13a):

| Für | Was fehlt |
|---|---|
| B1, A8 | **Beigaben** (erledigt): Dateien, die der Nutzer selbst importieren soll (Modell, IR, Musikstück). Feld `extras` in der Wurzel und am Ziel (Knopf je Beigabe in der Sidebar), Aktion `showExtras` zeigt ihren Ordner. |
| R3, B1, A6, A8 | **Dateidialoge** bleiben ohne Vorführung. Kein Formatfehler, aber jeder dieser Wege braucht einen zweiten ohne Dialog (Drag & Drop) oder ein Bild. |

**Katalog.** Der Katalog (Revision 2) deckt RIG und Arrangement in Grundzügen ab. Bevor ein Tutorial
geschrieben wird, stellt sein Umsetzungsagent fest, welche Anker, Abfragen und Ereignisse fehlen,
und ergänzt sie zuerst (`docs/Tutorial.md`, „Den Katalog erweitern“). Absehbar fehlt:

| Für | Voraussichtlich nötig |
|---|---|
| R1 | Komplettes Rig geladen; Anker für „+“ und die Rig-Auswahl |
| R2 | Welcher Block geändert wurde (das Ereignis kennt den Block nicht); Sound geladen; Wah-Maus, PITCH-Wert |
| R3 | Anker für „+“ und die Plugin-Verwaltung; Anzahl der bekannten Plugins (für „irgendein neues“); Fenster der Verwaltung geöffnet |
| A1 | Metronom an; „zählt als“ gewählt |
| A2 | Songteile mit Namen und Inhalt; Loop deckt sich mit einem Songteil; Anker im Akkordfolgen-Editor |
| A3 | Verknüpfte Spuren, Stil, Dynamik je Songteil; Akkord geändert bei bestehender Verknüpfung |
| A4 | Aktiver Take je Clip, Fades, Anker für Take-Feld und Clips |
| A5 | Lautstärke und Panorama geändert, Solo; Spur-FX geändert; Anker im Spur-FX-Fenster |
| A7 | Groove und Fills je Abschnitt, Pattern geändert, Kit; Anker in beiden Editoren |
| A8 | Import fertig, Clip gestreckt, Loop-Bereich geändert |
| A9 | Noten im Clip, Instrument der Spur, Anker in Piano-Roll und Orgel |
| B1 | Fast alles: Anker für Listen, Import, Suche; Anzahl der Einträge je Liste; Ereignisse für Import, Umbenennen, Tags |

## Reihenfolge der Umsetzung

1. R1 und R2 (der Katalog reicht fast, kein Übungsprojekt nötig). Daran Ton und Länge der Texte
   festlegen; die späteren Tutorials übernehmen sie.
2. A1, dann das gemeinsame Lied bauen und in den Ständen „nach A2“ bis „nach A4“ speichern.
3. A2 bis A6 in dieser Reihenfolge, je ein Agent pro Tutorial.
4. B1 (braucht die größte Katalog-Erweiterung) und R3, danach A7 bis A9.

Vor dem ersten Tutorial liest der Umsetzungsagent `docs/Tutorial-Format.md` ganz; das Format hat
Pflichtfelder (`author`, `description`, `minutes`, `difficulty`, `listen[].play`), die der Rundgang
nur zum Teil zeigt.

Ein Tutorial ist fertig, wenn `--tutorial-check` es gültig nennt, `--tutorial-verify` jedes Ziel
über seinen Lösungsweg erreicht und ein Mensch es einmal ohne „Zeig es mir“ durchgespielt hat.
Der Rundgang bleibt, wie er ist; sein `outro` verweist künftig auf R1.
