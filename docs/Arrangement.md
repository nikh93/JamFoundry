# Arrangement (Mehrspur-Aufnahme und -Bearbeitung)

Das Arrangement ist die Mehrspur-Ansicht von JamFoundry.
Umschalten über die Reiter **RIG / ARRANGEMENT / BIBLIOTHEK** oben oder **Tab** (Rig ↔ Arrangement).
Das Live-Rig (NAM, IR, Effekte, VST3) läuft in beiden Ansichten weiter.

Aufbau der Oberfläche:
- **Transportleiste** (oben): Projekt-Button mit Projektname (• = ungespeichert; Neu, Öffnen, Speichern), Transport (Anfang, Play, Stop, Aufnahme), Display mit Position in Takten und Zeit, Tempo (Doppelklick zum Ändern) und Taktart, dann Loop, Metronom und Vorzähler, rechts Master-Lautstärke und Tastenkürzel.
- **Bearbeitungsleiste**: Werkzeuge Zeiger, Schere, Stretch, Raster, Zoom, Rückgängig/Wiederholen, rechts Import und Export.
- **Spurspalte**: „+ Spur“ legt Audio-, Drum-, MIDI- oder Return-Spuren an; dieselbe Liste steht per Rechtsklick in die Spurfläche unter **Neue Spur**. Jeder Spurkopf zeigt Name, Aufnahme-Scharfschaltung, Mute, Solo, Quelle mit Abhören (Kopfhörer), FX und SEND, Lautstärke, Panorama und Pegel. Alle Buttons erklären sich per Tooltip.

## Spuren und Eingänge <!-- id: spuren-und-eingaenge -->

Jede Spur hat eine Aufnahmequelle (Auswahlfeld im Spurkopf):

| Quelle | Was aufgenommen wird |
| --- | --- |
| **Live-Rig (bearbeitet, Stereo)** | das fertige Signal des Live-Rigs |
| **In N: … (dry)** | der unbearbeitete Interface-Eingang N (Mono) |

Mehrere Eingänge aktivierst du in den Audio-Einstellungen (Zahnrad oder Geräteanzeige oben rechts) unter **Active input channels**. Das Rig nutzt immer den ersten aktiven Eingang.

Spurkopf: **●** scharf schalten · **M** Stumm · **S** Solo · **FX** eigene Effektkette · **IN** Eingang abhören · Lautstärke · Panorama · Pegelanzeige.
Rechtsklick auf den Spurkopf: Umbenennen, Farbe, Spur-Effekte, Spur exportieren, Spur löschen.

## Aufnehmen <!-- id: aufnehmen -->

1. Spur(en) scharf schalten (●). Ist keine Spur scharf, wird die ausgewählte Spur für diese Aufnahme genommen und danach wieder freigegeben.
2. **REC** oder **F9**. Mit dem **Vorzähler** zählt das Metronom einen Takt vor.
3. **Stop** oder **Leertaste** beendet die Aufnahme. Die Takes landen als WAV im Projektordner unter `Audio/`.
4. Aufgenommen wird, was man hört – mit Amp und Effekten. Die Spur spielt danach diese fertige Datei und rechnet den Sound nicht noch einmal. Daneben liegt das trockene Gitarrensignal als Original (`… DI.wav`), siehe [Spuren einfrieren](#spuren-einfrieren-freeze).

- Mehrere scharfe Spuren werden gleichzeitig aufgenommen (bis zu 32).
- Die Treiberlatenz und die Latenz der Effektkette werden automatisch ausgeglichen.
- Liegen Takes trotzdem leicht daneben: **Zahnrad → Ordner & Programme → Aufnahme-Latenz**.
- Neue Takes überschreiben den darunterliegenden Bereich. **Strg+Z** stellt ihn wieder her.

### Einfach losspielen: der erste Loop bestimmt Tempo und Takte <!-- id: einfach-losspielen-der-erste-loop-bestimmt-tempo-und-takte -->

In einem leeren Projekt (noch keine Clips, Akkorde oder Songteile), mit ausgeschaltetem Metronom und ohne von Hand gesetztes Tempo steht im Display **AUTO** statt BPM. Dann gilt:

1. **REC** (F9) – ohne Vorzähler, einfach spielen. Unter der Werkzeugleiste klappt die Loop-Leiste mit **FREIE AUFNAHME** auf.
2. Am Ende der Runde noch einmal **REC** (oder **Strg+L**): Der Loop ist geschlossen und läuft sofort weiter. **Leertaste** stoppt stattdessen.
3. Das Programm sucht den ersten Anschlag und das Ende der Runde, zählt die Takte und stellt das Tempo so, dass der Loop genau auf ganzen Takten liegt. Die Aufnahme wird nicht gestreckt.

- Drückst du genau auf die Eins der nächsten Runde, zählt der Abstand vom ersten Anschlag bis zum Druck. Hörst du vorher auf oder drückst später, rundet das Programm über den erkannten Puls auf ganze Takte.
- Zählst du anders (z. B. 2 statt 4 Takte): in der Loop-Leiste **zählt als 1 · 2 · 4 · 8 Takte** anklicken – das Tempo folgt, die Aufnahme bleibt.
- **Strg+Z** nimmt alles zurück; das Projekt ist dann wieder leer und frei.
- Mit Metronom, einem getippten Tempo oder einem eingeschalteten Loop wird wie gewohnt im Raster aufgenommen. Aufnahmen unter einer halben Sekunde oder über zwei Minuten bleiben gewöhnliche Takes ohne Loop.
- Die Erkennung ist eine Schätzung: Sie bevorzugt mittlere Tempi und 1, 2, 4 oder 8 Takte. Halbes oder doppeltes Tempo korrigierst du mit **zählt als**.

### Loop-Aufnahme mit Takes <!-- id: loop-aufnahme-mit-takes -->

Loop einschalten (**Strg+L**, Bereich in der Loop-Spur über dem Lineal ziehen) und aufnehmen (**F9**): Der Loop läuft weiter und jede Runde wird ein **Take**. Nach dem Stopp liegt ein Clip über dem Loop-Bereich, der den zuletzt vollständig gespielten Take abspielt.

- Das Feld **TAKE 3/5 ▾** im Clip öffnet die Liste der Takes – einfach den besten anklicken. Während der Loop weiterläuft, hört man den Wechsel sofort.
- **]** / **[** (frei belegbar): nächster / vorheriger Take der ausgewählten Clips – auf mehreren Spuren zugleich.
- **Comping:** Clip mit der Schere (oder **Strg+E**) teilen, dann für jeden Teil den besten Take wählen – z. B. Takt 1–2 aus Take 2, Takt 3–4 aus Take 5. Fades an den Schnitten glätten die Übergänge.
- **Andere Takes verwerfen** (im Take-Menü) behält nur den gewählten.
- Steht die Abspielposition außerhalb des Loops, beginnen Wiedergabe und Aufnahme am Loop-Anfang (mit Vorzähler einen Takt davor). Innerhalb des Loops beginnen sie an der Abspielposition; diese angefangene erste Runde wird kein Take, ebenso eine letzte Runde unter einer halben Loop-Länge. Wird die Aufnahme bei laufender Wiedergabe vor dem Loop gestartet, bleibt der Vorlauf ein eigener Clip.
- Alle Takes liegen in derselben Aufnahmedatei; Wechseln kostet nichts und ist rückgängig machbar. Takes werden mit dem Projekt gespeichert.

## Effekte pro Spur (NAM, IR, EQ, Graphic EQ, Effekte, VST3) <!-- id: effekte-pro-spur -->

**FX** im Spurkopf öffnet die Effektkette der Spur. Jede Spur ist unabhängig einstellbar:

- Das Fenster ist aufgebaut wie das Live-Rig: oben die **Signalkette**, links die Karte mit NAM-Pedal, **Amp, Konfiguration und Box** wie im Rig (Amps der Sammlung mit ihren Konfigurationen, darunter **Eigene Modelle**, am Ende *NAM-Dateien importieren …* bzw. *IR-Dateien importieren …* – ein Import von hier lässt das Live-Rig unverändert) und Input/Bass/Mid/Treble/Output, rechts die Einstellungen des Blocks, der in der Kette angeklickt ist (Pitch, Wah, Drive, Graphic EQ, Kompressor, Auto-Wah, Chorus, Delay, Reverb). Ein- und ausgeschaltet wird nur an der **LED des Blocks** in der Kette.
- **Live-Rig übernehmen** kopiert den aktuellen Live-Sound inklusive VST3-Zuständen in die Spur.
- **Insert (nachträglich)**: Die Spur wird trocken aufgenommen, die Kette läuft erst bei der Wiedergabe. Amp und Effekte bleiben jederzeit änderbar. So wendest du NAMs und Effekte auch im Nachhinein auf bestehende Spuren an.
- **Mit aufnehmen**: Die Kette wird beim Aufnehmen in die Datei eingerechnet. Das Abhören läuft dabei über die Kette.

Rig-Spuren nehmen das Live-Rig auf. Ihre eigene Kette wirkt dort zusätzlich als Insert.

**Was wirkt bei der Wiedergabe?** Nur die Kette der Spur selbst. Das Live-Rig (oben im Tab RIG) verarbeitet ausschließlich das, was gerade am Eingang hereinkommt; Aufnahmen laufen nie noch einmal hindurch. Bei einer Rig-Spur ist der Live-Sound schon in der Aufnahme enthalten: Ein Wah, das beim Einspielen aus war, lässt sich danach nicht mehr über das Rig hinzuschalten – auch kein anderer Rig-Effekt. Wer den Sound nachträglich ändern will, nimmt die Gitarre trocken auf (Audio-Spur mit Eingang, Insert) und baut den Sound in der Spurkette, z. B. mit **Live-Rig übernehmen** – oder spielt sie per Re-Amping erneut durch das Live-Rig.

### Re-Amping <!-- id: re-amping -->

Rechtsklick auf eine Audio-Spur → **Re-Amp: ins Live-Rig spielen**. Bei der Wiedergabe spielt die Spur dann statt der Gitarre durch das Live-Rig: Wah per Maus, Amp, Plugins, Sounds – alles lässt sich live verändern. Eine scharfgeschaltete Rig-Spur nimmt das Ergebnis auf, mit Loop auch als mehrere Takes.

- Die Spur hört man dabei nur über das Rig, nicht direkt. Ihr Fader und Mute wirken nicht auf das Re-Amping (wie ein Re-Amp-Ausgang vor dem Fader).
- Im Spurkopf leuchtet **RE-AMP**; ein Klick darauf schaltet aus. Im Tab RIG steht der Rig-Eingang über der Quellenwahl.
- Gestoppt spielt wieder die Gitarre ins Rig.
- Die Aufnahme wird nur um die Latenz des Rigs verschoben, nicht um die des Audio-Interfaces – das Signal verlässt das Programm nicht.
- Gespielt wird das trockene Signal: bei einer Aufnahme ihr trockenes Original, auch wenn die Spur eingefroren die fertige Aufnahme spielt. Aufnahmen ohne Original (ältere Projekte, importiertes Audio) spielen, wie sie sind. Von Hand eingefrorene Spuren erst auftauen. Die Einstellung gilt für die Sitzung und wird nicht im Projekt gespeichert.

Die Spurkette bearbeitet Clips und das Drum-Instrument einer Drum-Spur gleichermaßen und arbeitet in Stereo: Ausgeschaltete eingebaute Effekte lassen das Stereobild durch, eingeschaltete eingebaute Effekte sind mono, VST3-Plugins stereo. Return-Spuren erhalten so auch das Panorama der sendenden Spuren.

## Send-Effekte (Return-Spuren A–D) <!-- id: send-effekte-return-spuren-a-d -->

Statt jeder Spur einen eigenen Hall zu geben, teilen sich mehrere Spuren einen Effekt. Das klingt zusammenhängender und spart Rechenleistung.

- **+ Spur** (oben in der Spurspalte) **→ Return-Spur (Send-Effekt)** oder **Strg+Umschalt+R** legt bis zu vier Return-Spuren an. Sie stehen immer unten.
- Die Effektvorgabe ist 100 % nass: A = Hall, B = Delay, C = Plate, D = Slapback. Über **FX** lässt sich jede Kette wie eine Spurkette bearbeiten, inklusive NAM, IR, EQ und Kompressor.
- **SEND** im Spurkopf (oder Rechtsklick → **Sends …**) öffnet je Return einen Regler (aus … +6 dB). Der Button leuchtet, sobald ein Send aktiv ist.
- Sends sind **post-Fader**: Lautstärke, Panorama und Mute der Spur gelten auch für den Send.
- Return-Spuren haben Lautstärke, Panorama, Mute, Solo und Pegelanzeige. Sie nehmen keine Clips auf. Beim Solo einer anderen Spur bleiben sie hörbar, so bleibt der Hall der Solo-Spur erhalten.
- Beim Export enthält der Mix die Returns. Bei Stems bekommt jede Return-Spur eine eigene Datei mit dem Effektanteil, die normalen Spuren sind dann trocken.

## Spuren einfrieren (Freeze) <!-- id: spuren-einfrieren-freeze -->

Eine eingefrorene Spur spielt eine fertige Datei statt Amp, Effekten oder Instrument und kostet so gut wie keine Rechenleistung. Der Spurkopf zeigt dann ❄.

**Aufnahmen sind von Anfang an eingefroren.** Beim Aufnehmen schreibt JamFoundry zwei Dateien: den Sound, wie man ihn hört (das spielt die Spur), und daneben das trockene Signal als Original. Nichts wird nachträglich berechnet.

- **Rig-Spur** (der Normalfall): Aufgenommen wird das Live-Rig; das Original ist die trockene Gitarre am Rig-Eingang. Das Projekt merkt sich dazu den Sound des Rigs zum Zeitpunkt der Aufnahme.
- **Spur mit trockenem Eingang und eigener Effektkette** (Insert): Aufgenommen wird, was die Kette beim Einspielen ausgibt; das Original ist der trockene Eingang.
- **Auftauen** (Klick auf ❄, Rechtsklick → **Spur eingefroren** oder **Strg+Umschalt+U**): Jetzt spielt das trockene Original durch die Effektkette der Spur (**FX** im Spurkopf), und jede Änderung an Amp, Box und Effekten ist sofort zu hören. Eine Rig-Spur bekommt dabei den aufgenommenen Rig-Sound als eigene Kette. Die Spur bleibt live, bis sie wieder eingefroren wird.
- **Wieder einfrieren:** Wurde an der Kette nichts geändert, spielt die Spur einfach wieder die Aufnahme. Sonst wird das Original einmal durch die geänderte Kette gerechnet (siehe unten).
- Solange die Spur eingefroren ist, ruht ihre Kette: Änderungen im FX-Fenster hört man erst nach dem Auftauen. Das FX-Fenster sagt, in welchem Zustand die Spur ist.
- Schneiden, Verschieben, Takes wählen und Dehnen gelten für Aufnahme und Original zugleich und tauen nicht auf.
- **Aufnehmen** geht ohne Auftauen. Eine scharfe Spur mit trockenem Eingang, die ihren Eingang abhört (**IN**), hört man dabei weiter durch ihre Kette.
- Hat eine Rig-Spur eigene Spur-Effekte, die zusätzlich auf die Aufnahme wirken (z. B. Hall), bleiben sie aktiv. Auftauen geht dann erst, wenn „Effekte aktiv“ aus ist – die Kette wird dabei durch den aufgenommenen Sound ersetzt.
- Liegen auf einer Spur Aufnahmen mit verschiedenen Sounds, gilt aufgetaut für alle die eine Kette der Spur.
- Ohne Original: Aufnahmen aus älteren Projekten, importiertes Audio und Spuren im Modus „Mit aufnehmen“. Sie spielen wie bisher.

**Im Hintergrund vorberechnet** wird, was nicht schon als fertige Aufnahme vorliegt: importiertes Audio auf einer Spur mit eigener Effektkette und Aufnahmen, deren Kette nach dem Auftauen geändert und die wieder eingefroren wurden.

- Ruht die Wiedergabe zwei Sekunden, rechnet JamFoundry eine solche Spur vor. Wiedergabe, Aufnahme oder eine Bearbeitung brechen das ab, danach beginnt es neu. Es ist kein eigener Rückgängig-Schritt.
- Wer an Clips oder Effekten einer so eingefrorenen Spur etwas ändert, hört sofort wieder die Live-Kette; in der nächsten Pause friert die Spur neu ein.
- Eine von Hand aufgetaute Spur bleibt live, bis sie von Hand wieder eingefroren wird.
- Nicht von selbst: Drum-, MIDI- und Band-Spuren sowie Returns.
- Abschalten: **Zahnrad → Ordner & Programme → Spuren einfrieren**. Dann nehmen Spuren mit eigener Effektkette wieder nur das trockene Signal auf und spielen live durch die Kette. Rig-Spuren nehmen weiterhin Sound und Original auf.

Von Hand, für jede Spur außer Returns:

- Rechtsklick auf den Spurkopf → **Spur eingefroren** (ein Schalter mit Haken) oder **Strg+Umschalt+F** für die ausgewählte Spur.
- Die Spur wird im Hintergrund durch Instrument und Effektkette in `Audio/Freeze/` gerendert, mit 4 s Nachlauf für Hall und Delay. Danach spielt sie diese Datei statt der Kette. Der Spurkopf zeigt ❄, die Clips einen hellblauen Schleier.
- Lautstärke, Panorama, Mute/Solo und Sends wirken weiter, weil sie nach dem Einfrieren kommen.
- **Bearbeiten taut automatisch auf**: Wer Clips, Patterns, Instrument, Effekte oder Tempo ändert, hört wieder die Live-Kette, und die Statuszeile meldet es (nicht bei Spuren, die von selbst wieder einfrieren). Rückgängig stellt den eingefrorenen Zustand wieder her.
- **Auftauen**: Klick auf ❄, derselbe Menüpunkt **Spur eingefroren** noch einmal oder **Strg+Umschalt+U**.
- Eingefroren wird erst, wenn Amp-Modell und NAM-Pedal der Kette fertig geladen sind.
- **In Audio umwandeln** ersetzt die Clips durch das Ergebnis und schaltet die Kette aus. Die Einstellungen bleiben dabei erhalten.
- Return-Spuren lassen sich nicht einfrieren.

## Kompressor <!-- id: kompressor -->

Im Effekt-Rack (Live-Rig und jede Spur- bzw. Return-Kette) gibt es die Karte **KOMPRESSOR** mit Threshold, Ratio, Attack, Release, Knee, Makeup und Mix.

- **VOR AMP** setzt ihn wie ein Kompressor-Pedal vor Drive und NAM, für mehr Sustain. Aus heißt nach Amp, Box und EQs, wie im Studio.
- Vorgaben: **Sanft** (2,5:1), **Clean Sustain** (Pedal), **Funk Squash** (12:1, schnell) und **Parallel** (Mix 45 % für New-York-Kompression).
- Technik: Feed-Forward, Peak-Detektor über alle Kanäle, Soft Knee, Attack/Release auf der Gainreduktion in dB.

## Wah-Pedal mit Maussteuerung <!-- id: wah-pedal-mit-maussteuerung -->

Im Effekt-Rack gibt es die Karte **WAH-PEDAL**: ein klassisches Wah wie Cry Baby oder Vox. Es ist ein resonanter Bandpass, der beim Durchtreten exponentiell von **HEEL** (dunkel) nach **TOE** (hell) wandert. In der Kette sitzt es nach dem Kompressor (Stellung „vor Amp“) und vor Drive und NAM-Amp.

- **MAUS** (oder Taste **W**, frei belegbar) macht die Maus zum Pedal. Die vertikale Mausposition auf dem Bildschirm steuert das Pedal: **oben = Toe** (hell, offen), **unten = Heel** (dunkel). Klicken muss man nicht, die Maus kann über jedem Fenster stehen.
- Oben und unten sind je 5 % des Bildschirms Totzone, damit die Endstellungen leicht zu treffen sind. Der POSITION-Regler zeigt die aktuelle Stellung.
- Regler: **POSITION** (fest eingestellt ergibt sich ein „Cocked Wah“), **HEEL**, **TOE**, **Q** (Resonanz) und **MIX**.
- Vorgaben: **Cry Baby** (350–2200 Hz), **Vox** (450–1800 Hz), **Bass-Wah** (180–1100 Hz) und **Fester Wah** (ohne Maus, halb getreten).
- Die Maussteuerung wirkt auf das Live-Rig, auch während der Aufnahme im Arrangement, und auf jede Spurkette, in der beim Wah **MAUS** eingeschaltet ist (bei der Wiedergabe hörbar). Die Taste W schaltet nur das Live-Rig um.

## Tastenkürzel <!-- id: tastenkuerzel -->

Das Tastatur-Symbol oben rechts in der Kopfzeile oder **F1** öffnet die Übersicht aller Befehle, nach Bereich sortiert.

Dieses Handbuch nennt die Tasten eines PCs. Auf dem Mac gilt **⌘** statt **Strg**, **⌥** statt **Alt**; die App zeigt dort alle Kürzel mit Mac-Symbolen (z. B. **⇧⌘Z**).

- **Klick auf eine Taste**: ändern oder entfernen. **+**: weitere Taste für denselben Befehl.
- Ist eine Taste schon belegt, fragt das Programm, ob sie umgelegt werden soll.
- **Standard wiederherstellen** setzt alles zurück. Änderungen gelten sofort und werden gespeichert.
- Ohne Standardtaste und frei belegbar sind z. B. Metronom, Vorzähler, In Audio umwandeln und Sends.
- Die Mausgesten stehen unten in der Übersicht, sie sind fest.

## Bearbeiten <!-- id: bearbeiten -->

| Aktion | Bedienung |
| --- | --- |
| Clip verschieben (auch auf andere Spur) | Clip ziehen |
| Kopie ziehen | **Strg** + ziehen |
| Wiederholen (mehrmals hintereinander) | Griff unten rechts im Clip nach rechts ziehen – die Blase zeigt **×N**; oder Rechtsklick → **Wiederholen** |
| Kürzen (Trim) | linke/rechte Clipkante ziehen |
| Time-Stretch (Rubber Band) | **Strg** + Kante ziehen oder Werkzeug **Stretch (T)** |
| Fade-In/-Out | kleine Griffe oben links/rechts im Clip ziehen |
| Teilen | **Strg+E** an der Abspielposition, Werkzeug **Schere (C)**, Rechtsklick → Hier teilen |
| Ohne Raster | **Alt** beim Ziehen |
| Mehrfachauswahl | **Shift**-Klick oder Rahmen in freier Fläche ziehen |
| Duplizieren / Kopieren / Ausschneiden / Einfügen | **Strg+D / C / X / V** |
| Löschen | **Entf** / **Backspace** |
| Rückgängig / Wiederholen | **Strg+Z** / **Strg+Y** oder **Strg+Umschalt+Z** |
| Clip-Eigenschaften (Name, Gain, Stretch %, Transponieren) | Doppelklick auf den Clip |

Wiederholungen sind eigene Clips auf derselben Aufnahmedatei: Jede lässt sich einzeln schneiden, verschieben oder löschen, ein **Strg+Z** nimmt alle zurück. Sind mehrere Clips ausgewählt, wird die ganze Gruppe wiederholt.

Rechtsklick auf einen Clip → **Eigenschaften …** enthält neben Gain die Time-Stretch-Vorgaben (50 % … 200 %, **An ganze Takte anpassen**) und **Transponieren** (Tonhöhe ohne Tempoänderung, −12 … +12 Halbtöne); beides gilt für alle ausgewählten Clips.
Beides rechnet die Rubber Band Library (R3-Engine, Offline-Modus) im Hintergrund. Bis das Ergebnis fertig ist, hörst du eine Varispeed-Vorschau und im Clip steht „Rubber Band rechnet …“.

## Zoom und Navigation <!-- id: zoom-und-navigation -->

- **Strg + Mausrad**: horizontal zoomen um die Mausposition, auch per Touchpad-Pinch, **Strg + / Strg -** oder die Lupen-Buttons. Der dritte Zoom-Button bzw. **Z** zeigt das ganze Arrangement.
- **Mausrad**: Spuren scrollen · **Shift + Mausrad**: horizontal scrollen · **Alt + Mausrad**: Spurhöhe.
- Klick ins Takt-Lineal oder in eine freie Fläche setzt die Abspielposition. **Pos1** springt zum Anfang. **Stop** zweimal = zurück zum Anfang. **F** schaltet das Mitlaufen der Ansicht an/aus.
- Raster (1 Takt … 1/32 oder aus), Tempo (BPM-Feld: klicken und tippen, nach oben/unten ziehen oder Mausrad), Taktart, Metronom.

## Loop <!-- id: loop -->

Über dem Takt-Lineal liegt die **Loop-Spur**. Fährt die Maus darüber, steht dort, was geht; solange ein Loop an ist, klappt unter der Werkzeugleiste die **Loop-Leiste** auf und erklärt in einer Zeile, was zu dem passt, was du gerade tust. Das **?** rechts blendet diese Erklärungen aus und wieder ein.

| Aktion | Bedienung |
| --- | --- |
| Neuen Bereich anlegen | in der freien Loop-Spur ziehen |
| Verschieben | Balken ziehen |
| Länge ändern | Anfang oder Ende des Balkens ziehen (Mauszeiger ↔) |
| An / aus | Klick auf den Balken, Loop-Button oder **Strg+L** – der Bereich bleibt stehen |
| Loop auf Songteil oder Takt | Doppelklick in der Loop-Spur (mit Songteilen: der Teil unter der Maus, sonst der Takt) |
| Loop auf die ausgewählten Clips | **Umschalt+L** oder Rechtsklick auf den Clip → **Loop auf Auswahl** |
| Eine Loop-Länge weiter / zurück | **Alt+→ / Alt+←** oder **‹ ›** in der Loop-Leiste |
| Verdoppeln / halbieren | **Alt+↑ / Alt+↓** oder **×2 / ÷2** |
| Alles Weitere (Songteil wählen, Tempo aus dem Loop) | Rechtsklick in der Loop-Spur |

- Alles rastet am Raster ein, **Alt** beim Ziehen schaltet es ab. Der Balken zeigt die Länge („4 Takte“), außerhalb des Loops sind die Spuren abgedunkelt.
- **Parts üben:** Doppelklick auf einen Songteil (oder Bereich ziehen), Play. **Alt+→** springt bei laufender Wiedergabe an dieselbe Stelle des nächsten Abschnitts – Teil für Teil, ohne anzuhalten.
- **Einschalten ohne sichtbaren Bereich** (Loop-Button, Strg+L): Der Loop legt sich auf die ausgewählten Clips, sonst auf den Songteil an der Abspielposition, sonst auf 4 Takte ab dort. Ein Bereich, der im Bild ist, wird beim Einschalten nie verschoben.
- **Loop wandert mit:** Liegt der Loop genau über den Clips, die du verschiebst, geht er mit.
- **Rückgängig lässt den Loop in Ruhe:** Strg+Z nimmt Bearbeitungen zurück, ohne den Übungsbereich zu verstellen – außer der Schritt selbst hat ihn bewegt (freier Loop, Tempo aus dem Loop, Mitwandern).
- Play außerhalb des Loops springt an den Loop-Anfang. Während einer Aufnahme läuft der Loop weiter (jede Runde ein Take) und lässt sich nicht verändern.

### Loop, Tempo und Takte <!-- id: loop-tempo-und-takte -->

- **Nur Audio im Projekt** (keine Akkorde, Drum- oder MIDI-Clips): Der Loop darf das Tempo bestimmen. **zählt als N Takte** in der Loop-Leiste (oder Rechtsklick → **Tempo aus dem Loop**) stellt das Tempo so, dass der Loop genau N Takte lang ist, und schiebt alles so, dass er auf einem Taktstrich beginnt. Die Aufnahmen bleiben unverändert. Ändert man danach Tempo oder Taktart, bleibt der Loop auf der Aufnahme liegen.
- **Mit Akkorden, Drums oder MIDI:** Das Tempo führt. Bei einer Tempo- oder Taktartänderung behält der Loop seine Takte (er bleibt z. B. Takt 5–8); die Auswahl **zählt als** entfällt.

## Import <!-- id: import -->

**Import** (**Strg+I**) oder Dateien per Drag & Drop auf die Timeline ziehen. Mehrere Dateien landen auf neuen Spuren.

- Direkt, ohne Zusatzsoftware: WAV, AIFF, FLAC, Ogg Vorbis, MP3, unter Windows zusätzlich WMA/Windows-Media-Formate und auf dem Mac zusätzlich AAC/M4A, ALAC und CAF (über Core Audio).
- **Mit FFmpeg**: AAC/M4A, ALAC, Opus, AC3, APE, WavPack usw. und **Audio aus Videos** (MP4, MOV, MKV, AVI, WebM, WMV, FLV, MPG …). Die Tonspur wird als WAV in den Projektordner (`Audio/`) extrahiert.

FFmpeg wird nicht mitgeliefert. JamFoundry findet `ffmpeg.exe` neben `JamFoundry.exe`, in einem Unterordner `ffmpeg\` bzw. `ffmpeg\bin\`, im `PATH` oder über **Zahnrad → Ordner & Programme → FFmpeg**. Auf dem Mac sucht es zusätzlich in den Ordnern von Homebrew und MacPorts (`brew install ffmpeg` genügt).

## Export <!-- id: export -->

**Bereich:** Das Menü **Export** fragt zuerst, was exportiert wird – für Mix, Stems, einzelne Spuren und MIDI: **Ganzer Song**, **Loop-Bereich** (der Loop, wie er beim Export steht) oder **Eigener Bereich**. Nur beim eigenen Bereich erscheint unter den Spuren der Balken **EXPORT-BEREICH**: Anfang und Ende ziehen (Mauszeiger ↔), die Mitte verschiebt den Bereich, außerhalb des Balkens ziehen legt einen neuen an; alles rastet am Raster ein (Alt: frei). Doppelklick = wieder ganzer Song, der Balken verschwindet. Der Bereich wird mit dem Projekt gespeichert.

**Export** bietet darunter (unter jedem Eintrag steht kurz, was er enthält und wofür er sich eignet):

- **Mix**
- **Alle Spuren einzeln (Stems)** in einen Ordner. Stems enthalten Lautstärke und Panorama der Spur und ignorieren Mute/Solo. Return-Spuren erscheinen als eigene Stems.
- **MIDI-Datei (MIDI- und Drum-Spuren)**: eine Standard-MIDI-Datei (Typ 1, `.mid`) für andere DAWs. Ein Fenster listet die MIDI- und Drum-Spuren mit Clips, alle angehakt; nur die angehakten kommen in die Datei, jede als eigene MIDI-Spur mit ihrem Namen. Spuren mit Audio können nicht als MIDI exportiert werden: Das Fenster nennt sie mit einer Warnung. Leere Spuren und Return-Spuren erscheinen nicht.
- **Ausgewählte Spur** (auch per Rechtsklick auf den Spurkopf)

Formate: WAV 16/24/32-Bit-Float, AIFF 24, FLAC 24, Ogg Vorbis sowie MP3 320 kbps, AAC/M4A 256 kbps und Opus 192 kbps über FFmpeg.
Ein Export ist erst möglich, wenn alle Rubber-Band-Berechnungen fertig sind.
Die Effektketten der Spuren (Insert) und der Return-Spuren werden mitgerendert. Solange der Export läuft, spielen diese Spuren live ohne Effekte.

**MIDI-Datei im Detail:** Die erste Spur trägt Tempo und Taktart. MIDI-Spuren spielen auf Kanal 1, Drum-Spuren auf Kanal 10 mit General-MIDI-Noten (wie sie auch JamFoundrys Drum-Instrumente bekommen), mit Swing und „Menschlich“ wie gespielt. Drum-Schläge sind eine Sechzehntel lang. Es gilt derselbe Bereich wie für Audio: Zeit 0 der Datei ist der Anfang des Bereichs, Noten davor fehlen, Noten über das Ende hinaus enden dort. Der Klang (Instrument, Effekte, Lautstärke) steckt nicht in der MIDI-Datei.

Während des Exports ersetzt ein Fortschrittsbalken die Buttons Import/Export (bei MP3, AAC und Opus folgt „Konvertiere …“ mit FFmpeg). **Abbrechen** stoppt den Export und löscht die angefangenen Dateien.

## Projekte <!-- id: projekte -->

- Ein Projekt ist ein Ordner mit `Name.tonproj` (XML) und dem Unterordner `Audio/` für Aufnahmen und extrahierte Audiodateien. Importierte WAV- und FLAC-Dateien außerhalb des Projekts werden dort abgespielt, wo sie liegen.
- Das Projekt speichert alle Spuren so, wie sie sind (Clips, Takes, Fades, Mixer, Sends, Spur-Effekte, Instrumente, Drum- und Jam-Track-Einstellungen), dazu Tempo, Loop, Akkorde, Songteile und Export-Bereich.
- **Der Live-Sound gehört zum Projekt:** Amp, Box, Klangregelung und die ganze Signalkette mit ihren Effekten und Plugins. Öffnet man ein Projekt, lädt es den Sound, mit dem es gespeichert wurde. Ändert man den Sound, hat das Projekt ungespeicherte Änderungen (• am Projektnamen). Ein Projekt aus einer älteren Version ohne Sound lässt den aktuellen Sound stehen.
  - Mitgelieferte Amp-Modelle und Boxen findet ein Projekt auch auf einem anderen Rechner wieder, im Live-Sound wie in den Spur-Effekten und im Sound von Aufnahmen (zum Auftauen). Fehlt ein eigenes Modell, sagt die Statuszeile welches.
  - VST3-Plugins findet es auch dann wieder, wenn sie auf dem anderen Rechner in einem anderen Ordner lagen – auch zwischen Windows, Linux und Mac: über die Kennung des Plugins, sonst über Name und Hersteller. Das gleiche Plugin muss installiert sein.
- Mit dem Projekt gespeichert werden auch Abspielposition, Zoom, Scrollposition, Spurhöhe, Raster und die ausgewählte Spur. Beim Öffnen kommen sie zurück; ein älteres Projekt wird wie bisher ganz gezeigt.
- **Projekt → Speichern / Speichern unter / Öffnen / Neues Projekt.** Bei „Speichern unter“ werden die Dateien aus `Audio/` mitkopiert. Ein neues Projekt behält den aktuellen Sound.
- **Projekt mit allen Dateien speichern unter …** kopiert zusätzlich alle importierten Dateien in den Projektordner (`Audio/Import/`). Danach ist der Ordner vollständig und lässt sich weitergeben oder als Startzustand eines Tutorials verwenden.
- Neue Projekte liegen unter `Dokumente\JamFoundry\Projekte\`. Beim Beenden und beim Projektwechsel wird automatisch gespeichert. Das zuletzt geöffnete Projekt wird beim Start wieder geladen, mit dem Sound vom Beenden.
- JamFoundry läuft nur einmal. Ein zweiter Start fragt „JamFoundry läuft bereits“: **Alte Instanz beenden** schließt die laufende (sie speichert wie beim normalen Beenden) und startet neu; **Abbrechen** holt die laufende nach vorn.
- `JamFoundry.exe Pfad\zum\Projekt.tonproj` öffnet ein Projekt direkt, z. B. per Dateizuordnung. Auf dem Mac öffnet ein Doppelklick auf die `.tonproj` im Finder das Projekt.
- Ändert sich die Samplerate des Audiogeräts, bleiben die musikalischen Positionen erhalten und das Audio wird neu geladen.

## Akkorde (Lead-Sheet) <!-- id: akkorde-lead-sheet -->

Die Leiste über dem Lineal hat zwei Zeilen: oben die **SONGTEILE**, darunter die **AKKORDE** – pro Takt ein Akkord oder pro halbem Takt zwei.

- **Songteile** (obere Zeile): Jeder Teil (Intro, Strophe, Refrain …) ist ein beschrifteter Kasten; seine Füllung zeigt die Dynamik. **Ziehen** verschiebt den Teil taktweise, die **rechte Kante** ändert seine Länge – die Akkorde des Teils wandern mit, verknüpfte Begleitspuren ziehen nach. Ein **Klick** öffnet das Menü des Teils: Dynamik (*Sehr leise … Volle Kraft, Steigerung, Abfall, Ohne Vorgabe*), *Akkordfolge des Teils bearbeiten …*, *Songteil löschen* und *Dynamik des ganzen Songs*. Ein Klick in eine freie Stelle legt einen neuen Teil an. Teile bleiben zwischen ihren Nachbarn; die Drum-Spur folgt neuen Grenzen erst, wenn sie im Jam-Track-Dialog neu eingespielt wird.

- **Takt anklicken und tippen**, z. B. `Am7`, `G/H`, `F#m7b5`, `Dsus4`, `N.C.`. **Enter** übernimmt, **Tab** übernimmt und springt in den nächsten Takt (so tippt man eine ganze Folge durch), **Esc** bricht ab, ein leeres Feld löscht den Akkord.
- **Zwei Akkorde in einem Takt:** einfach mit Leerzeichen tippen (`Am G`) – der Takt wird in zwei halbe Takte geteilt. **Umschalt+Klick** bearbeitet gezielt eine Takthälfte; in einem geteilten Takt bearbeitet ein Klick die angeklickte Hälfte.
- **Rechtsklick:** *Ganzer Takt (ein Akkord)*, *Halbe Takte (zwei Akkorde)*, *Akkord löschen*, *Alle Akkorde löschen*.
- Grundton und Bass werden großgeschrieben (`am` → `Am`, `c/e` → `C/E`); H ist der deutsche Name für B, beide werden akzeptiert. Nicht erkannte Namen erscheinen rot.
- Akkorde hängen an Takten, nicht an Sekunden: Bei Tempowechseln bleiben sie auf ihrem Takt. Sie werden mit dem Projekt gespeichert, jede Änderung lässt sich rückgängig machen.

## Akkordfolgen-Editor und Bibliothek <!-- id: akkordfolgen-editor-und-bibliothek -->

Rechtsklick in die Akkordleiste → **Akkordfolgen-Editor & Bibliothek …** (oder Klick auf „AKKORDE · Editor …“ links). Der Editor arbeitet mit den **Songteilen** der Leiste: eine Folge über einen Taktbereich, die dort wiederholt wird – z. B. „Strophe“ Takt 1–8 und „Refrain“ Takt 9–16. So muss man nichts doppelt eintippen.

- **Songteile** (links): *+ Songteil* (hinter den letzten Teil und hinter Akkorde, die schon in der Leiste stehen – ein getipptes Intro bleibt), *Duplizieren* (gleiche Folge direkt dahinter, z. B. die zweite Strophe), *Löschen*. Für den markierten Abschnitt: Name, *Ab Takt*, *Takte* und die **Folge** als Akkordnamen, z. B. `Am | F | C G/H | Dm7 G`. Takte werden mit `|` getrennt, zwei Akkorde in einem Takt sind halbe Takte, `%` wiederholt den Takt davor, `-` ist eine Pause. Unbekannte Akkordnamen werden sofort rot angezeigt.
- **Bibliothek** (rechts): **Grundton** und **Tonart** wählen – Ionisch (Dur), Dorisch, Phrygisch, Lydisch, Mixolydisch, Äolisch (Moll), Lokrisch, Harmonisch Moll, Melodisch Moll. Die Liste zeigt jede Folge als **Stufen** (z. B. `i | bVI | bIII | bVII`) und darunter als Akkorde in der gewählten Tonart (`Am | F | C | G`). Filter nach Länge (2, 4, 8, 12, 16 Takte) oder nur Kadenzen. Doppelklick oder *← In Songteil übernehmen* schreibt die Folge in den markierten Teil. Die Bibliothek beginnt in der Tonart der Stelle, an der der Editor geöffnet wurde. Unter der Auswahl steht bei den Kirchentonarten ein **Tipp zur Orientierung**: welche Moll-Pentatonik dieselben Töne hat (die parallele Moll-Tonart der zugrunde liegenden Dur-Tonleiter) und in welchem Bund ihr Grundton auf der tiefen E-Saite liegt – z. B. D Dorisch → A-Moll-Pentatonik, 5. Bund. Bei Harmonisch und Melodisch Moll gibt es keinen Tipp, ihre große Septime fehlt der Pentatonik.
- **Stufen-Schreibweise:** bezogen auf die Dur-Tonleiter wie in Pop und Jazz üblich – Großbuchstaben Dur, Kleinbuchstaben Moll, ° vermindert, ø halbvermindert, + übermäßig, b/# erniedrigt/erhöht. Also z. B. `bVII` in Mixolydisch und Moll, `II` in Lydisch, `bII` in Phrygisch, `V7` in harmonisch Moll, `i(maj7)` in melodisch Moll.
- **Jede Änderung gilt sofort** und steht gleich in der Akkordleiste (je ein Schritt für Rückgängig; getippter Text mit Enter oder beim Verlassen des Felds). Einen Knopf zum Schreiben gibt es nicht mehr. Was in der Leiste verschoben oder rückgängig gemacht wird, zeigt der offene Editor ebenfalls. Akkorde, die in einem unveränderten Teil von Hand überschrieben wurden, bleiben stehen. Verknüpfte Begleitspuren ziehen sofort mit.
- **Neu würfeln …** (unten) öffnet **Jam-Track erstellen** beim Baustein *Akkordfolge*: Gewürfelt wird nur noch dort.

**Bibliothek (Auswahl):**

| Tonart | Folgen (Stufen) | Kadenzen |
|---|---|---|
| Ionisch (Dur) | I–IV · I–V–vi–IV · I–vi–IV–V · vi–IV–I–V · I–vi–ii–V · IVmaj7–V7–iii7–vi7 · ii7–V7–Imaj7 · Kanon I–V–vi–iii–IV–I–IV–V · Rhythm Changes · Blues 12 Takte · 16-Takt-Song | V–I · ii–V–I · IV V–I · IV–I · Halbschluss ii–V / IV–V · Trugschluss V–vi |
| Dorisch | i7–IV7 · i7–ii7 · i–IV–i–IV · i–bVII–IV–i · i–bIII–IV–i · 8 und 16 Takte | IV–i · bVII–i · v–i |
| Phrygisch | i–bII · i–bII–bIII–bII · i–iv–bII–i · i–bvii–bVI–bII | bII–i · bvii–i · iv–i |
| Lydisch | I–II · Imaj7–II · I–II–iii–II · vi–vii–II–I · I–V–II–I | II–I · vii–I · V–I |
| Mixolydisch | I–bVII · I–bVII–IV–I · I–IV–bVII–IV · I–v–IV–I · I7–IV–bVII–I7 | bVII–I · bVII IV–I · v–I |
| Äolisch (Moll) | i–bVII · i–bVI–bIII–bVII · i–bVII–bVI–bVII · i–iv–bVII–bIII · i–iv–v–i · Moll-Quintfall 8 Takte · 16 Takte | bVII–i · bVI bVII–i · iv–i · iv V–i |
| Lokrisch | i°–bII · i°–bII–biii–bII · i°–bV–bII–i° | bII–i° · bvii–i° |
| Harmonisch Moll | i–V · i–iv–V–i · Andalusische Kadenz i–bVII–bVI–V · i–bVI–V–i · iiø7–V7–i · Flamenco 8 Takte | V7–i · iv V–i · iiø7 V7–i · Trugschluss V–bVI |
| Melodisch Moll | i(maj7)–IV7 · i–IV · i(maj7)–ii7–V7–i(maj7) · i–bIII+–IV–V | V7–i · IV7 V7–i · ii7 V7–i |

## Tonart-Anzeige und Pentatonik-Tipp <!-- id: tonart-anzeige-und-pentatonik-tipp -->

In der Werkzeugleiste über den Spuren, zwischen *Wiederholen* und *Import*, steht immer die **Tonart an der Abspielposition** und dazu, welche **Moll-Pentatonik** passt und in welchem Bund ihr Grundton auf der tiefen E-Saite liegt, z. B. **D Dorisch · A-Moll-Pentatonik im 5. Bund**.

- **Warum das passt:** Jede Kirchentonart hat die Töne einer Dur-Tonleiter (D Dorisch die von C-Dur). Deren parallele Molltonart (A-Moll) liefert die Pentatonik, die über die ganze Tonart passt. Darum zeigen D Dorisch, E Phrygisch, F Lydisch, G Mixolydisch und A Äolisch dieselbe Box im 5. Bund. Bei Ionisch ist es die parallele Moll-Pentatonik (C-Dur → A-Moll), bei Äolisch die Moll-Pentatonik auf dem Grundton. Liegt der Grundton auf der leeren E-Saite, steht dort „12. Bund (oder leer)“.
- **Harmonisch und Melodisch Moll** haben eine große Septime, die der Moll-Pentatonik fehlt: Dort steht nur die Tonart, ohne Tipp.
- **Woher die Tonart kommt:** aus den Songteilen. *Jam-Track erstellen* und *← In Songteil übernehmen* im Akkordfolgen-Editor schreiben sie in den Teil. Getippte Teile ohne Tonart übernehmen die des Teils davor. Gibt es keine, steht dort „noch keine“.
- **Tonartwechsel:** Läuft der Song in einen Teil mit einer anderen Tonart, zeigt die Anzeige die neue und **leuchtet dreimal auf**. Beim Springen oder Bearbeiten im Stillstand wechselt sie ohne Aufleuchten. Einen Wechsel baust du im Akkordfolgen-Editor: Songteil wählen, Grundton oder Tonart der Bibliothek ändern, Folge übernehmen.
- **Klick auf die Anzeige** öffnet den Akkordfolgen-Editor beim Takt der Abspielposition; seine Bibliothek beginnt in der Tonart dieser Stelle.
- Ist das Fenster sehr schmal, wird die Anzeige ausgeblendet.

## Drum-Arrangement: Editor und Groove-Bibliothek <!-- id: drum-arrangement-editor-und-groove-bibliothek -->

Rechtsklick auf den Kopf einer Drum-Spur (oder in ihre Spur) → **Drum-Arrangement: Editor & Groove-Bibliothek …**, oder der Knopf **Drum-Arrangement …** oben im Drumcomputer – das Gegenstück zum Akkordfolgen-Editor.

- **Abschnitte** (links): ein Groove über einen Taktbereich, z. B. „Strophe“ Takt 1–8 mit *Rock: Standard*. Dazu ein **Fill** (*Nur im letzten Takt*, *alle 2/4/8 Takte* oder *Kein Fill*; die Auswahl ist ausgegraut, solange der Abschnitt kein Fill-Pattern hat) und **Crash am Anfang** (der erste Takt bekommt ein Crash-Becken). *Duplizieren* setzt denselben Teil direkt dahinter. Groove „(Pause)“ lässt den Bereich leer.
- **Groove-Bibliothek** (rechts): 14 Stile – Rock, Pop, Funk, Disco/House, Hip-Hop, Metal, Blues/Shuffle, Jazz, Reggae, Latin, Punk, Country, Ballade sowie 3/4 & 6/8 – mit je mehreren Grooves und Fills, angezeigt als kleines Step-Raster mit typischem Tempo und Swing. Es erscheinen nur Patterns, die zur Taktart des Songs passen (4/4: 16 Sechzehntel, 3/4 und 6/8: 12). *← Als Groove* / *← Als Fill* oder Doppelklick übernimmt in den markierten Abschnitt; die Patterns landen im Drumcomputer der Spur und lassen sich dort weiter bearbeiten.
- **Neu würfeln …** (unten) öffnet **Stil ändern** für diese Drum-Spur: anderer Groove-Stil oder **Andere Variante würfeln** (andere Grooves und Fills desselben Stils); **Übernehmen** spielt die vorhandene Spur neu ein, keine zweite entsteht.
- **Das Schlagzeug folgt den Songteilen:** Eine erzeugte Drum-Spur trägt das Schild **SONGTEILE** und zieht von selbst mit, wenn Songteile verschoben, verlängert, gelöscht oder in der Dynamik geändert werden oder sich Tempo und Taktart ändern – genau wie die Begleitspuren den Akkorden folgen. Stil und Variante bleiben dabei. Wer Abschnitte in diesem Editor oder Clips von Hand ändert, löst die Verknüpfung (das Schild verschwindet); Rechtsklick auf den Spurkopf → **Wieder den Songteilen folgen** stellt sie her, **Von den Songteilen lösen** trennt sie bewusst.
- Patterns aus der Bibliothek, die über die acht Plätze A–H hinausgehen, erreicht man im Drumcomputer über die Auswahl **Weitere: …** oben – dort lassen sie sich bearbeiten wie A–H.
- **Jede Änderung gilt sofort** auf der Drum-Spur (je ein Schritt für Rückgängig): Geänderte Abschnitte werden neu geschrieben, gelöschte oder verschobene räumen ihre alten Takte; gleiche Takte hintereinander werden ein Clip. Die Abschnitte werden mit der Spur gespeichert.

## Jam-Track erstellen <!-- id: jam-track-erstellen -->

Ein Dialog für alles, was sich erzeugen lässt – Akkordfolge, Schlagzeug und die Instrumente, die die Akkorde spielen. Er öffnet sich über **„Jam-Track …“** links in der Akkordleiste, über **+ Spur → Jam-Track erstellen …** oder per Rechtsklick in die Akkordleiste.

1. **Stil** – *Rock-Band* (Gitarren über Verstärker-Modelle, Bass, Schlagzeug, Orgel) oder *Sphärisch* (Synth-Flächen). Daneben das **Tempo**; in einem leeren Projekt schlägt der Schlagzeug-Stil eines vor.
2. **Umfang** – eine Entscheidung, wie viel entstehen soll: **Nur Akkorde** · **Akkorde + Schlagzeug** · **Ganze Band** (bzw. *Alle Flächen*). Die Stufe schaltet die Bausteine darunter.
3. **Bausteine** – je eine Zeile mit Schalter, Namen und einem Satz, was entsteht: *Akkordfolge würfeln*, *Schlagzeug*, dazu im Rock-Stil *E-Bass*, *Rhythmusgitarren*, *Hammond-Orgel*, im sphärischen Stil *Pad*, *Sub-Bass*, *Shimmer*, *Raum*. Jede Kombination ist erlaubt – etwa nur Schlagzeug zu vorhandenen Akkorden.
4. **Anpassen** rechts in der Zeile klappt die wenigen Einstellungen eines Bausteins auf (immer nur einer): Grundton, Tonleiter, Länge und die gewürfelte Folge mit **Neu würfeln**; der Groove-Stil des Schlagzeugs; Spielweise, Riff, Polyrhythmik, Platz für dich, Clean-Gitarre und Song-Idee der Gitarren; die Registrierung der Orgel; Lage, Farben und Swell des Pads; der Rhythmus des Shimmers. Was gewählt ist, steht danach in der Zeile. Das Fenster wächst dabei mit und bleibt auf dem Bildschirm; ist der zu niedrig, lässt sich der Inhalt scrollen.

- Der Dialog sieht ins Projekt: Stehen schon Akkorde in der Leiste, bleibt *Akkordfolge würfeln* aus (eingeschaltet ersetzt es sie – die Zeile sagt das). Eine Drum-Spur oder Stimme, die es schon gibt, wird nicht ein zweites Mal angelegt, solange man sie nicht einschaltet.
- Die Zeile unten sagt, was **Erzeugen** tut (z. B. „16 Takte Akkorde, 4 neue Spuren, Tempo 120 BPM“). Alles zusammen ist **ein** Schritt für Rückgängig (Strg+Z).
- Bedienung ohne Maus: Tab wandert durch die Elemente, Leertaste schaltet, Enter erzeugt, Esc bricht ab; alle Elemente sind für Bildschirmleser benannt.
- Das Schlagzeug spielt in der Rock-Band **Zum Riff** (Standard): Es begleitet das komponierte Riff der Band (siehe *Komponiertes Riff*). Daneben gibt es jeden Stil der Groove-Bibliothek (Rock, Pop, Funk, Blues/Shuffle …). In jedem Fall folgt es den Songteilen der Akkordfolge und ihrer Dynamik. Feinheiten bleiben im Drum-Arrangement, die Akkordfolge im Akkordfolgen-Editor.

**Was das Würfeln macht:** Es wählt eine Tonart. Grundton und Tonart lassen sich unter *Akkordfolge → Anpassen* einzeln festlegen oder auf „Zufällig“ stellen (z. B. fest E, Tonart zufällig – oder fest Dorisch, Grundton zufällig). Zufällig heißt: meist Dur oder Moll, seltener die anderen Modi; gitarrenfreundliche Grundtöne häufiger. Dann füllt es die gewählte Zahl Takte ab Takt 1 mit einem **Song aus Teilen**: je nach Länge Strophe und Refrain (8/16 Takte), dazu Pre-Chorus und Outro (24), Intro und Bridge (32) bis zu Intro · Strophe 1 · Pre-Chorus · Refrain 1 · Strophe 2 · Pre-Chorus · Refrain 2 · Bridge · Refrain 3 · Outro (64 Takte). Die Strophe kreist über einer Folge aus der Bibliothek, der Refrain bekommt bewusst eine **andere** Folge (wenn möglich mit anderem Anfangsakkord), der Pre-Chorus endet offen auf der Dominante bzw. dem Spannungsakkord der Tonart, die Bridge weicht aus und führt zurück, das Intro spielt die Strophenfolge an. Vor dem Refrain steht ein Halbschluss, am Ende ein Schluss auf der Tonika. Jeder Teil bekommt außerdem einen **Dynamikwert** (Song-Bogen, siehe „Dynamik“ unten). Gefällt das Ergebnis nicht: nochmal würfeln. Unter der Vorschau steht derselbe Pentatonik-Tipp wie im Akkordfolgen-Editor, passend zur gewürfelten Tonart.

### Dynamik: eine Kurve über dem Song <!-- id: dynamik-eine-kurve-ueber-dem-song -->

Zur gewürfelten Akkordfolge gehört ein **Dynamikverlauf**: Jeder Songteil hat einen Wert von leise (0) bis volle Kraft (1) für Anfang und Ende, dazwischen verläuft er gerade. Unter *Akkordfolge würfeln → Anpassen* wählt man die **Länge** (8 bis 64 Takte – je länger, desto mehr Teile) und die **Dynamik**; darunter zeigt eine Vorschau die Kurve über den Songteilen und die Akkorde jedes Teils. Die Dynamik lässt sich umstellen, ohne neu zu würfeln.

| Dynamik | Verlauf |
|---|---|
| **Song-Bogen** | Intro sehr leise, Strophe verhalten (die zweite etwas kräftiger), Pre-Chorus steigt an, Refrain voll (der letzte am lautesten), Bridge fällt ab und baut wieder auf, Outro klingt aus |
| **Steigerung** | beginnt fast leer und wächst gleichmäßig bis zum Schluss |
| **Laut/leise** | ruhige Strophen, volle Refrains |
| **Ohne** | keine Dynamik – jeder Teil wird gespielt wie bisher |

Alle erzeugten Spuren folgen der Kurve:

- **Schlagzeug** in sechs Stufen: Pause · nur Becken mit Kick auf der Eins · leise mit Rimclick statt Snare und geschlossener Hi-Hat · verhalten · wie notiert · laut. Am Ende eines Teils steht ein Fill; geht es in einen deutlich lauteren Teil, wird daraus eine **Steigerung** (Snare-Achtel, dann Sechzehntel, lauter werdend, Kick auf den Vierteln). Vor einem leiseren Teil gibt es kein Fill, ein Crash nur, wo es nicht leiser wird. Im Rock-Stil wechselt außerdem der Groove mit der Spielweise (Standard · Treibend · Ride).
- **Rhythmusgitarren:** ganz leise spielt nur eine Gitarre gedämpfte Viertel, die zweite setzt später ein; leise Teile bleiben durchgehend abgedämpft; darüber Strophe/Refrain wie gehabt, mit etwas härterem Anschlag je lauter. Im letzten Takt vor einem lauteren Teil kommen offene Achtel, die anwachsen. Unterhalb der untersten Stufe pausieren sie.
- **E-Bass:** ganz leise ein langer Ton pro Takt, sonst mit der Bassdrum; vor einem lauteren Teil Achtel, die anwachsen.
- **Hammond-Orgel:** wartet, solange der Song fast leer ist; dann liegende Akkorde im leisen Register; ab mittlerer Lautstärke **Stabs** – kurz angeschlagene Akkorde im vollen Register mit Oktave, erst sparsam neben den Schlägen (auf „2 und“ und „4“), dann dichter im 3-3-2 des Rock; im lautesten Bereich liegende Akkorde mit schnellem Leslie, die ganz oben im Takt nachgedrückt werden. Vor einem vollen Teil wird der letzte Schlag schon voll angeschlagen, und auf der letzten Achtel läuft ein **Glissando** über die weißen Tasten hinauf in den neuen Akkord – auch aus der Stille heraus, wenn die Orgel davor pausiert hat.
- **Pad, Sub-Bass, Shimmer:** Anschlag folgt der Kurve; der Sub-Bass pausiert ganz unten, der Shimmer pausiert in leisen Teilen, läuft halb so schnell, solange es ruhig ist, und doppelt so schnell bei voller Kraft.

Die Begleitspuren sind mit den Akkorden verknüpft und ziehen sofort mit, wenn sich die Dynamik ändert; das erzeugte Schlagzeug folgt den Songteilen ebenso (Schild **SONGTEILE**), solange es nicht von Hand geändert wurde. In der Zeile **SONGTEILE** zeigt die grüne Füllung jedes Teils die Kurve. **Ein Klick auf einen Songteil** stellt ihn ein (*Sehr leise · Leise · Mittel · Laut · Volle Kraft · Steigerung · Abfall*) oder legt über *Dynamik des ganzen Songs* einen der Verläufe über alles – auch über selbst geschriebene Abschnitte: Namen wie Intro, Strophe/Verse, Pre-Chorus, Refrain/Chorus, Bridge/Solo, Outro/Schluss werden erkannt, bei anderen Namen gilt die erste Art als Strophe und die zweite als Refrain.

Grenze: Verzerrte Gitarren werden durch den Verstärker kaum leiser, wenn man sie weicher anschlägt. Der Lautstärkeunterschied im Mix entsteht deshalb vor allem durch die Besetzung und Spielweise (wer spielt, wie dicht), durch Schlagzeug, Bass und Orgel – nicht durch einen Lautstärkeregler hinter dem Amp.

## Begleitung aus Akkorden <!-- id: begleitung-aus-akkorden -->

Die Instrumente des Jam-Tracks im Einzelnen. Ein Klick auf das Schild **AKKORDE** einer erzeugten Spur (bei der Drum-Spur **SONGTEILE**) öffnet **Stil ändern**: den Jam-Track-Dialog, auf den Baustein dieser Spur beschränkt, mit **Übernehmen** statt *Erzeugen*. Ein eigenes Fenster dafür gibt es nicht mehr. Neue Begleitspuren entstehen nur im Jam-Track-Dialog. Es gibt zwei Stile: **Sphärisch** (Synth-Flächen, wie unten beschrieben) und **Rock** (Gitarren über Verstärker-Modelle, Bass und Schlagzeug – siehe [Rock-Modus](#rock-modus-gitarren-über-nam-bass-schlagzeug)). Beide lassen sich nebeneinander verwenden.

Im Stil *Sphärisch* wird jede gewählte Ebene eine eigene MIDI-Spur:

| Ebene | Was sie spielt | Klang |
|---|---|---|
| **Pad** | volle Akkorde in offener Lage, Stimmen bewegen sich so wenig wie möglich, gemeinsame Töne klingen über den Akkordwechsel weiter | Synth „Atmo“ (breiter Stereo-Chorus, langsam atmender Filter) bzw. „Swell“ |
| **Sub-Bass** | Grundton, bei Slash-Akkorden der Basston (`G/H` → H) | Synth „Sub“ |
| **Shimmer** | die Akkordtöne hoch oben auf und ab in Vierteln, Achteln oder Sechzehnteln, jede Note klingt nach | Synth „Glass“ |

- **Lage** (tief/mittel/hoch), **Farben** (wie notiert · dezent mit add9 · reich mit 7, 9, 11, 13) und der Shimmer-Rhythmus gelten für alle Ebenen. **Swell** lässt das Pad bei jedem Akkord langsam anschwellen.
- **Raum:** Die Ebenen gehen per Send in eine Return-Spur **„Atmo-Hall“** – mit Valhalla Supermassive, wenn installiert, sonst Dragonfly Hall, sonst der eingebaute Hall (jeweils 100 % nass). Weitere Begleitungen nutzen dieselbe Return-Spur.
- **Verknüpft:** Die Spuren tragen im Kopf das grüne Schild **AKKORDE**. Solange es da ist, folgen sie jeder Änderung der Akkordleiste (auch einer neuen Taktart): neuer Akkord, halbe Takte, gelöschter Akkord – die Noten werden sofort neu gesetzt. Klick auf das Schild ändert den Stil der Spur.
- **Von Hand bearbeiten:** Wer Noten in der Piano-Roll ändert oder die Clips verschiebt/kürzt, löst die Verknüpfung automatisch – die eigenen Änderungen bleiben dann erhalten, das Schild verschwindet. Rechtsklick auf den Spurkopf: *Wieder aus den Akkorden erzeugen* (überschreibt die Änderungen) bzw. *Von den Akkorden lösen*.
- Takte ohne Akkord, `N.C.` und rot markierte (unbekannte) Akkorde sind Pausen; zwischen solchen Lücken entstehen getrennte Clips. Statt des eingebauten Synths kann jede Spur über den Instrument-Knopf auch ein VST3-Instrument spielen – die Noten bleiben verknüpft.
- Erzeugen, Ändern und jedes Nachziehen nach einer Akkordänderung sind ein gemeinsamer Schritt für Rückgängig (Strg+Z).

### Rock-Modus: Gitarren über NAM, Bass, Schlagzeug <!-- id: rock-modus-gitarren-ueber-nam-bass-schlagzeug -->

Stil **Rock** im selben Dialog baut aus den Akkorden eine Band. Ein Verstärker-Modell erzeugt keine Gitarre – es reagiert auf ein trockenes Gitarrensignal. Deshalb spielt hier eine gesampelte **DI-Gitarre** (direkt aufgenommen, ohne Verstärker), und der Klang entsteht wie beim eigenen Spielen in der Effektkette der Spur: NAM-Modell und Box.

| Spur | Was sie spielt | Klang |
|---|---|---|
| **Rhythmusgitarre L / R** | Powerchords (Grundton, Quinte, Oktave) auf den tiefen Saiten. Zwei Spuren, hart links und rechts – nicht kopiert, sondern zweimal verschieden „eingespielt“ (anderes Timing, andere Anschläge, andere Samples), so wie man Rhythmusgitarren im Studio doppelt. | Instrument „E-Gitarre (DI)“, in den Spur-Effekten links Peavey 6505+ (Red) und rechts Marshall JCM2000, beide über die 4x12 mit unterschiedlichem Mikrofon |
| **Clean-Gitarre** (mit dem Riff *Komponiert*, im Dialog abschaltbar) | Die ruhigen Teile des Songs: Arpeggien und liegende Akkorde mit vier Tönen statt Powerchords, gefärbt aus der Tonart – add9, sus2, große und kleine Septimen. Wo sie spielt, pausieren die verzerrten Gitarren (siehe unten) | Instrument „E-Gitarre (DI)“, in den Spur-Effekten ein Fender Twin Reverb (clean) über die 4x12, dazu Chorus und Hall; Spur in der Mitte |
| **E-Bass** | Mit dem Riff *Komponiert* (Standard) spielt er das Riff der Gitarren mit, im Refrain eine eigene Linie. Mit den festen Riffs spielt er mit der Bassdrum: jeder Kick der Drum-Spur ist ein Basston auf dem Grundton (bei `G/H` das H). Strophe: dazu kurze Vorschläge, auf der Snare ist Pause. Refrain: zusätzlich die Zählzeiten, gebunden. Weitere Teile: treibende Achtel. Am Phrasenende Quinte und Oktave | Instrument „E-Bass (Plektrum)“, ohne Effekte |
| **Orgel** (im Dialog zuschaltbar) | die rechte Hand einer Hammond: Akkorde in enger Lage zwischen H3 und H5 – über den Powerchords der Gitarren, damit die Orgel neben ihnen zu hören ist –, von Akkord zu Akkord mit möglichst kurzen Wegen. Mit Dynamikkurve entscheidet die Lautstärke jedes Takts, was die Hand spielt (siehe *Dynamik*): liegende Akkorde, rhythmische **Stabs** oder die volle Orgel. Ohne Kurve gilt die Art des Teils. Erste Strophe: liegend, **leises Register**, Leslie langsam. Refrain: **volles Register**, jeder Takt neu angeschlagen und jeden zweiten Takt auf „2 und“ nachgedrückt, mit Oktave obenauf, Leslie schnell. Strophen nach dem ersten Refrain und Zwischenteile (Pre-Chorus, Bridge) behalten das volle Register und die Oktave (Leslie langsam) und spielen **Stabs** im 3-3-2 – das Gegenstück zu den Gitarrenriffs; der Song baut sich auf. Auf dem letzten Schlag vor dem Refrain dreht der Leslie schon hoch – so wie ein Organist einen Schlag früher schaltet –, und ein **Glissando** über die weißen Tasten führt in den Refrain. In anderen Taktarten liegen die Stabs auf den Betonungen des Takts. | Instrument „Hammond-Orgel: Rock“ (leise 88 8000 000, voll 88 8800 000, heiße Zerre, Leslie) |
| **Drums (Zum Riff)** | Standard: Schlagzeug zum komponierten Riff (siehe unten). Im Stil **Rock** stattdessen feste Grooves nach den Songteilen: geschlossene HiHat zur Strophe, Ride zum Refrain, Fills und Crashs an den Übergängen, Schlusstakt. „Menschlich“ ist eingeschaltet | SM Drums |

- **Songteile:** Gitarre, Bass und Schlagzeug lesen die Form des Songs gleich – aus den Abschnitten des Akkordfolgen-Editors (die erste Art von Teil ist die Strophe, die zweite der Refrain, weitere Teile werden mit durchgehenden offenen Abschlägen gespielt, ein Schluss/Outro wie ein Refrain), ohne Abschnitte als Strophe, Strophe, Refrain, Refrain in 8-Takt-Teilen (bei kurzen Songs 4). Im letzten Takt wird der Akkord einmal angeschlagen und klingt aus.
  - Mit dem Riff **Komponiert** (Standard) gilt der Abschnitt *Komponiertes Riff* unten. Für die festen Riffs gilt:
  - **Strophe:** Palm Mutes mit offenen Akzenten, im gewählten **Riff**.
  - **Refrain:** offen geschlagen, Ab- und Aufschläge; Aufschläge treffen nur die hohen Saiten. Das Schlagmuster passt zum Riff der Strophe.
  - Jeder vierte Takt eines Teils und sein letzter bekommen eine Variation.
- **Feste Riffs** (im 4/4-Takt, auf Sechzehnteln geschrieben; je zwei Takte, die einander antworten):

  | Riff | Strophe |
  |---|---|
  | **Klassisch** | gedämpfte Achtel, Akzente 3 + 3 + 2 |
  | **Galopp** | Achtel und zwei Sechzehntel („dam da-da“), der zweite Takt bricht mit Akzenten aus |
  | **Synkopen und Stopps** | drei kurz abgestoppte Akkordschläge gegen den Takt, dann Palm Mutes; am Phrasenende eine Pause vor den letzten Akzenten |
  | **Mit der Kick** | Palm-Mute-Achtel, offene Akzente genau dort, wo die Bassdrum der Drum-Spur schlägt; der zweite Takt läuft mit einem Sechzehntel in die Akzente |
  | **Halten und Chug** | ein stehender Akkord, darauf eine gedämpfte Antwort |

  Andere Taktarten bekommen ein Achtel-Muster mit Akzenten in Dreier- und Zweiergruppen.
- **Komponiertes Riff** (Riff *Komponiert*, Standard; im 4/4-Takt): Statt eines festen Musters erfindet die App ein eigenes Riff und entwickelt es durch den Song. Gitarren, Bass und das Schlagzeug *Zum Riff* spielen dieselbe Idee.
  - **Song-Idee:** Aus ihr entsteht alles. Sie bestimmt den Charakter (*Pedal-Riff* auf dem Grundton mit Akzenten, *Linien-Riff* mit Melodie auf den tiefen Saiten, *Stopp-Riff* mit Pausen, *Galopp-Riff*) und den Rhythmus. Die App würfelt viele Kandidaten und behält den besten: mit Synkopen, einer Atempause und einem zweiten Takt, der dem ersten antwortet. Dieselbe Idee ergibt immer dieselbe Band. **Neue Idee würfeln** unter *Rhythmusgitarren → Anpassen* erfindet ein anderes Riff; die Zeile **Song-Idee** nennt, was gerade gilt.
  - **Töne:** Nicht nur Powerchords. Das Riff nutzt Einzeltöne aus der Pentatonik des Akkords (an die Tonart angepasst), Zweiklänge, Oktaven und Läufe in den nächsten Akkord.
  - **Form:** Die Strophe spielt das Riff gedämpft mit offenen Akzenten. Der Refrain schlägt Akkorde auf dem Gerüst des Riffs, der Bass bekommt dort eine eigene Linie. Der Pre-Chorus spielt das Gerüst als Stopps mit Pausen und treibt dann in den Refrain. Die Bridge bringt das Riff in halbem Tempo oder nur seine Akzente. Phrasen enden verschieden: mit einem Lauf, einem Stopp, einem vorgezogenen Akkord, einer Steigerung oder einem Fill. Leise Stellen der Dynamikkurve spielen nur das Gerüst.
  - **Arrangement:** Nicht alle spielen immer alles. Beginnt der Song gleich mit dem Riff, kommt die Band nach und nach: eine Gitarre allein, Bass und Schlagzeug zuerst oder eine Gitarre über den Becken; zur Hälfte des Teils steigen alle mit einem Auftakt ein. Die zweite Gitarre hat eigene Stimmen: In der ersten Strophe setzt sie erst zur Hälfte ein oder lässt Akkorde liegen, in späteren Strophen spielt sie die Akzente des Riffs als Oktaven darüber; manche späte Strophe beginnt zwei Takte ohne Bass und nur mit Becken. Im Refrain doppeln beide Gitarren.
  - **Platz für dich** (unter *Rhythmusgitarren → Anpassen*): wie viel Raum die Band deinem Spiel lässt.

    | Wahl | Was die Band tut |
    |---|---|
    | **Volle Band** | Das Riff läuft durch |
    | **Frage und Antwort** | In Strophe und Bridge spielen die Gitarren einen Takt Riff und lassen im nächsten einen Akkord stehen. Bass und Schlagzeug spielen das Riff weiter; die Antwort spielst du. Refrain und Pre-Chorus bleiben voll |
    | **Bühne frei** | Die Gitarren setzen in Strophe und Bridge nur die Akzente des Riffs und liegende Akkorde, im Refrain hält die zweite Gitarre Akkorde aus. Eine Begleitung zum Solieren |

    Phrasenenden (Fills, Läufe, Stopps) spielt die Band in jeder Wahl gemeinsam.
  - **Schlagzeug *Zum Riff*:** Die Bassdrum schlägt auf den Akzenten des Riffs, die Snare hält den Backbeat. Fills, Stopps und Crashs folgen den Phrasenenden des Riffs. Jede Phrase von bis zu vier Takten ist ein eigenes Pattern (*Riff A*, *Riff B* …) im Drum-Arrangement.
  - **Clean-Gitarre:** Mit dem Schalter **Clean-Gitarre in den ruhigen Teilen** (unter *Rhythmusgitarren → Anpassen*, Standard: an) entsteht eine dritte Gitarrenspur über einen cleanen Amp. Ihr gehören die leisen Teile: das Intro (meist), sehr leise und leise Teile immer, je nach Song-Idee auch die erste Hälfte der ersten Strophe und die Bridge. Die verzerrten Gitarren pausieren dort und kommen mit dem Phrasenende (Fill, Lauf, Steigerung) und einem Crash zurück; Bass und Schlagzeug spielen weiter, die Snare als Rimclick.
    - **Akkorde:** vier Töne in weiter Lage mit einer Farbe aus der Tonart: add9, Septime, sus2 oder Dreiklang mit Terz oben. Derselbe Akkord klingt im ganzen Song gleich. Eine notierte Septime (`G7`, `Am7`) wird gespielt; Töne außerhalb der Tonart kommen nur vor, wenn der Akkord sie nennt, eine kleine None nie.
    - **Spielweise:** im Intro einzelne Töne in Vierteln, in Strophen Arpeggien in Achteln, die die Akzente des Riffs aufnehmen, in der Bridge ein angeschlagener Akkord mit einzelnen Tönen darüber. Mit *Frage und Antwort* lässt sie im Antworttakt den Akkord stehen, mit *Bühne frei* in jedem Takt.
    - Der Schalter gilt beim Erzeugen der Band. Später: die Spur löschen (die verzerrten Gitarren spielen dann wieder durch) oder die Band neu erzeugen. Mit einem festen Riff entsteht keine Clean-Gitarre; wird das Riff später auf ein festes umgestellt, bleibt ihre Spur leer.
  - **Der Schlagzeuger:** Am Set sitzt einer von fünf Spielertypen; die Zeile *Schlagzeug* im Dialog nennt ihn. **Andere Variante würfeln** setzt den nächsten ans Set, das Riff bleibt.

    | Spieler | Wie er spielt |
    |---|---|
    | **der Solide** | HiHat in Achteln auf dem Schlag, wenige Ghost Notes, Fills die Toms hinunter |
    | **der Treibende** | HiHat mit Betonung auf dem „und“, öffnet sie auf Riff-Akzenten, Snare-Wirbel in die Toms, Refrain auf offener HiHat |
    | **der Verspielte** | Sechzehntel-HiHat mit einer Hand, viele Ghost Notes und Auftakte auf der Bassdrum, lineare Fills (Hände und Fuß wechseln sich ab) |
    | **der Wuchtige** | breite Viertel auf der HiHat, schwere Tom-Fills in Achteln, im lauten Refrain Crash auf jeder Zählzeit |
    | **der Feine** | Ghost Notes, offene HiHat zu den Akzenten, Fills als Snare-Wirbel mit Akzenten, im Refrain die Ride-Glocke auf dem Schlag |

    Gemeinsam ist allen: Ghost Notes stehen dort, wo die Hand Zeit hat (vor und nach dem Backbeat, in den Lücken des Riffs) und bleiben je zwei Takte gleich, damit ein Groove entsteht. Der Antworttakt bekommt je nach Spieler einen Auftakt auf der Bassdrum. In der zweiten Hälfte eines Teils spielt die Hand etwas fester. Fills entstehen für den jeweiligen Takt: Sie spielen mit, was die Band dort spielt, und füllen die Lücken. Alles bleibt mit zwei Händen und zwei Füßen spielbar.
  - **Polyrhythmik** (fünf Stufen, unter *Rhythmusgitarren → Anpassen*): wie weit das Riff gegen den Takt läuft. Das Schlagzeug hält dabei den 4/4-Puls, das Riff verschiebt sich dagegen und trifft die Eins erst nach mehreren Takten wieder.

    | Stufe | Was passiert |
    |---|---|
    | **Aus** | Das Riff bleibt im Takt |
    | **Leicht** | Akzente in Dreiergruppen, Hemiolen am Phrasenende, HiHat-Akzente in Dreiern im Pre-Chorus |
    | **Mittel** | Die Strophe spielt eine Figur von 5, 6 oder 7 Sechzehnteln, die über zwei Takte gegen den 4/4-Takt wandert |
    | **Stark** | Zyklen von 5, 7 oder 9 Sechzehnteln über vier Takte, ein zweiter Zyklus im Pre-Chorus und in der Bridge, Triolen am Phrasenende |
    | **Insane** | Zyklen von 7 bis 13 Sechzehnteln über acht Takte, eigene Zyklen in Pre-Chorus und Refrain, Becken im eigenen Kreis, Snare im halben Tempo, Quintolen und 5 gegen 4 |

  - **Grenzen:** Nur im 4/4-Takt. In anderen Taktarten spielen die Gitarren das Riff *Mit der Kick* und das Schlagzeug den Stil Rock. Song-Idee, Stufe und *Platz für dich* gelten für den ganzen Song und alle verknüpften Spuren. Ein Schlagzeug in einem anderen Stil spielt das Riff nicht mit; dafür unter *Schlagzeug → Anpassen* den Groove **Zum Riff** wählen.
- **Zusammenspiel mit festen Riffs:** Bass und Gitarre lesen Kick und Snare aus der ersten Drum-Spur mit Clips – egal ob vom Rock-Modus angelegt oder selbst programmiert. Ändert man dort ein Pattern oder das Drum-Arrangement, ziehen Bass und (beim Riff *Mit der Kick*) Gitarre mit. Ohne Drum-Spur gilt die Kick eines schlichten Rock-Grooves (1, 3, 3+). Eine durchgetretene Doublebass spielt der Bass nicht mit, er bleibt auf den Achteln.
- **Gitarren:** *Nach Songteil* (Standard), *Durchgehend gedämpft* oder *Durchgehend offen*, dazu Riff, Polyrhythmik, Platz für dich und Song-Idee – nachträglich über das Schild **AKKORDE** einer Gitarrenspur änderbar; die Änderung gilt für beide Gitarrenspuren und das Riff auch für den Bass, damit alle dasselbe spielen. Das Schlagzeug *Zum Riff* zieht bei einer neuen Idee mit, solange es den Songteilen folgt.
- **So gespielt wie notiert:** Jede Saite eines Anschlags ist eine eigene Note, wenige Millisekunden nach der vorigen. In der Piano-Roll gilt: **Anschlag unter 64 = Palm Mute, ab 64 = offen** (je höher, desto härter). Eine Note-Off dämpft die Saite, derselbe Ton zweimal hintereinander nimmt nie dasselbe Sample.
- **Anderer Sound:** Die Gitarrenspuren sind normale Spuren mit Effektkette – im Spur-Effektfenster ein anderes NAM-Modell, eine andere Box, Drive davor oder den Sound des Live-Rigs übernehmen. Die DI-Gitarre kommt mit dem Pegel einer kräftig gespielten Gitarre an (Abschlag über drei Saiten um −18 dBFS). Wer sie ohne Verstärker hört, hört sie trocken.
- **Verknüpft** wie die Synth-Ebenen: Gitarren und Bass folgen jeder Änderung der Akkorde und der Abschnitte, bis man ihre Noten von Hand bearbeitet. Das **Schlagzeug** ist ein normales Drum-Arrangement und folgt Änderungen der Akkorde nicht von selbst – im Drum-Arrangement-Editor neu würfeln (Stil Rock, „Akkord-Abschnitte folgen“) oder von Hand anpassen.
- **Orgel in der Piano-Roll:** Orgeltasten kennen keine Anschlagstärke. Der Anschlag einer Note ist stattdessen die andere Hand des Organisten: **unter 64 das leise Register, ab 64 das volle, ab 96 dazu Leslie schnell** – Horn und Trommel brauchen dann wie beim echten Gerät ihre Zeit, um hoch- und herunterzudrehen. Die Zugriegel wechseln wie am Instrument für alle klingenden Tasten.
- Die Spurlautstärken sind so gesetzt, dass der Mix ausgewogen ist und der Master nicht übersteuert (Drums −4 dB, Gitarren, Bass und Orgel −2 dB). Die Orgel ist so gepegelt, dass sie im Refrain etwa so laut ist wie eine der beiden Gitarren und knapp unter beiden zusammen liegt.
- Die beiden Instrumente stehen auch jeder anderen MIDI-Spur zur Verfügung (Instrument-Knopf im Spurkopf → *Gesampelte Instrumente*), zum Selberspielen und -schreiben.

## MIDI-Spuren und Piano-Roll <!-- id: midi-spuren-und-piano-roll -->

**+ Spur → MIDI-Spur** legt eine Instrumentspur an. Ihr Klang kommt vom Knopf im Spurkopf: der **eingebaute Synth** (Pad, Keys, Bass, Lead – funktioniert ohne Plugins), ein **gesampeltes Instrument** – die trockene **E-Gitarre (DI)** für Verstärker-Modelle in den Spur-Effekten (Anschlag unter 64 = Palm Mute) oder der **E-Bass (Plektrum)** –, die **Hammond-Orgel mit Leslie** oder ein **VST3-Instrument** wie Vital oder Surge XT (dort auch „Plugin-Fenster öffnen“). VST3-Instrumente empfangen die Noten auf MIDI-Kanal 1.

- **Hammond-Orgel:** eine Tonrad-Orgel mit neun Zugriegeln, Percussion, Tastenklick, Scanner-Vibrato/Chorus, Röhrenzerre und Leslie – gerechnet vom Klangkern von [setBfree](https://github.com/pantherb/setBfree) (GPL). Jede Orgel hat **zwei Register**, zwischen denen der Anschlag der Noten umschaltet – so wie ein Organist zwischen Strophe und Refrain Zugriegel nachzieht und den Leslie umlegt:

  | Anschlag | Register | Schweller | Leslie (Einstellung „Nach Anschlag“) |
  |---|---|---|---|
  | unter 64 | leise | etwas zurück (ca. −2,5 dB, weniger Zerre) | langsam |
  | 64–95 | voll | offen | langsam |
  | ab 96 | voll | offen | schnell |

  Der Instrument-Knopf bietet fertige Registrierungen an (leise / voll), zusammengestellt nach dem, was Rock-, Blues- und Gospel-Organisten als ihre Einstellungen beschreiben:

  | Registrierung | leise | voll | Dazu |
  |---|---|---|---|
  | **Rock** | 88 8000 000 | 88 8800 000 | heiße Zerre. Die ersten drei Zugriegel sind der Grundklang, der vierte (4') gibt die Durchsetzung neben verzerrten Gitarren. |
  | **Hard Rock** | 88 8800 000 | 88 8888 888 | heiße Zerre, Percussion auf der zweiten Harmonischen |
  | **Rock, schneidend** | 88 8000 000 | 88 8000 008 | heiße Zerre; der 1'-Zugriegel pfeift über der Band |
  | **Rockballade** | 68 8000 000 | 68 8600 000 | clean, weich; neben verzerrten Gitarren die leiseste Registrierung |
  | **Blues / R&B** | 80 3600 000 | 88 8800 000 | Chorus C3, Röhrenzerre |
  | **Soul, erdig** | 88 0000 220 | 88 8000 220 | Chorus C3, Zerre |
  | **Gospel** | 80 8800 600 | 66 8848 588 | Chorus C3, Zerre |
  | **Jazz** | 88 8000 000 | 88 8800 000 | Percussion (dritte Harmonische, leise, kurz), Chorus C3, clean |

  **Zugriegel, Leslie und Zerre einstellen …** (ganz oben im Instrument-Menü) öffnet den Orgel-Editor: beide Zugriegelsätze zum Ziehen (Maus oder Mausrad; ziehen = lauter), Percussion (aus / 2. / 3. Harmonische, leise, kurz), Vibrato/Chorus (V1–C3), Leslie (nach Anschlag / steht / langsam / schnell) und Zerre (clean / Röhrenzerre / heiß). Jede Änderung klingt sofort, auch während der Song läuft; die Knöpfe unter den Zugriegeln halten einen Akkord zum Anhören – leise, voll, und voll mit schnellem Leslie. Nur eine andere Zerr-Stufe startet die Orgel neu (kurze Unterbrechung). „Wie voll“ gleicht das leise Register dem vollen an, dann ändert der Anschlag nur noch Schweller und Leslie.

  **Zerre und Durchsetzung:** Eine cleane Orgel hat oberhalb von etwa 1 kHz kaum Anteile und verschwindet hinter verzerrten Gitarren. Erst die Röhrenstufe erzeugt die Obertöne, mit denen sie im Mix zu hören ist – deshalb laufen die Rock-Registrierungen mit heißer Zerre, und alle drei Stufen sind auf etwa gleiche Lautstärke abgeglichen. Wer die Orgel clean will, spielt sie höher oder zieht die oberen Zugriegel.

  Gespielt wird das obere Manual (61 Tasten, MIDI 36–96; Noten darunter oder darüber erklingen in der nächsten Oktave des Manuals). Für noch mehr Rock – Jon Lord spielte seine Orgel über Marshall-Türme – in den Spur-Effekten ein Verstärker-Modell dahinter setzen. Der Tastenklick ist zufällig wie beim Original, deshalb sind zwei Exporte nicht bis aufs Sample gleich. Eine Note beginnt mit dem nächsten Rechenblock der Orgel, höchstens 2,7 ms nach ihrem Zeitpunkt.
- **MIDI-Clip anlegen:** Doppelklick in die leere Spur (4 Takte ab diesem Takt) oder Rechtsklick → *MIDI-Clip einfügen*. Clips lassen sich wie Audio verschieben, kürzen, teilen, kopieren und einfrieren; sie folgen dem Tempo.
- **Piano-Roll** (Doppelklick auf den Clip): links die Tastatur (Klick spielt den Ton), in der Mitte die Noten, unten der Anschlag.
  - Klick ins Leere zeichnet eine Note, Ziehen bestimmt ihre Länge. Die nächste Note bekommt die zuletzt verwendete Länge.
  - Note ziehen verschiebt (Zeit und Tonhöhe), ihr rechter Rand ändert die Länge; mehrere ausgewählte Noten bewegen sich gemeinsam.
  - Shift+Ziehen wählt mit einem Rahmen aus, Shift+Klick ergänzt die Auswahl, Strg+A wählt alles.
  - Doppelklick, Rechtsklick oder Entf löscht. ↑/↓ transponiert (mit Shift um eine Oktave), ←/→ verschiebt um ein Raster, Strg+D dupliziert, **Q** quantisiert die Auswahl (ohne Auswahl alles).
  - Im Anschlag-Streifen ziehen ändert die Lautstärke der Note (bzw. der ausgewählten Noten).
  - Raster 1/4 bis 1/32 und Triolen; Alt schaltet das Raster beim Zeichnen und Ziehen aus. Strg+Mausrad zoomt, Shift+Mausrad scrollt waagerecht.
  - Noten außerhalb des Clips (grau hinterlegt) werden nicht gespielt. Jede Bearbeitung ist ein Schritt für Rückgängig (Strg+Z).
- **Live spielen und aufnehmen:** Eine scharf geschaltete MIDI-Spur wird von den MIDI-Keyboards (und virtuellen MIDI-Ports) gespielt – das Live-Rig bekommt die Keyboards dann nicht. Mit **Aufnahme** werden die gespielten Noten zu einem MIDI-Clip (auf ganze Takte gerundet). Im Loop entsteht ein Clip über den Loop, in dem alle Runden zusammenkommen.
- Wiedergabe-Stopp, Sprünge und Loop-Wiederholungen beenden alle Noten, es bleibt nichts hängen.

## Drumcomputer <!-- id: drumcomputer -->

**+ Spur → Drum-Spur (Drumcomputer)** legt eine Drum-Spur an und öffnet den Step-Sequencer (später über den Button **Drumcomputer** im Spurkopf oder per Doppelklick auf einen Pattern-Clip).

- **8 Patterns (A–H)** mit Startvorlagen: Rock, Rock-Fill, Half-Time, Four on the Floor, Metal (Double Bass), Shuffle, Funk, leer.
- **12 Instrumente** in General-MIDI-Belegung: Kick 36, Snare 38, Rimshot 37, Clap 39, HiHat zu/Pedal/offen 42/44/46, Toms 45/47/50, Crash 49, Ride 51.
- **8 bis 64 Schritte** (Sechzehntel) und **Swing**.
- **Bedienung im Raster:** Klick schaltet einen Schritt an/aus, Ziehen malt, Shift setzt einen Akzent, Rechtsklick wechselt die Anschlagstärke (ghost/normal/Akzent/aus). Ein Klick auf den Instrumentnamen hört den Klang vor.
- **▶ Vorhören** spielt das Pattern bei gestopptem Transport in Schleife.
- **Menschlich** (gilt für die ganze Spur): jeder Schlag kommt minimal früher oder später und etwas härter oder weicher – auf den Zählzeiten weniger als dazwischen. Die Abweichung hängt an der Stelle im Song, klingt also bei jedem Durchlauf und im Export gleich. Aus ist der Standard; der Rock-Modus der Begleitung schaltet es ein.
- **In Arrangement einfügen** legt einen Pattern-Clip über 1–32 Takte an der Abspielposition an. Pattern-Clips lassen sich verschieben, kopieren, kürzen, teilen und duplizieren wie Audio-Clips. Rechtsklick → **Pattern wechseln**. Sie folgen dem Projekttempo und werden deshalb nicht gestretcht.
- Mix, Stems und Einzelspur-Export rendern Drum-Spuren mit, auch mit VST3-Instrumenten. Dafür wird eine unabhängige Kopie des Instruments benutzt.

**Klangquelle** (Auswahl oben rechts im Drumcomputer):

- **Internes Synth-Kit:** synthetisierte 808/909-artige Sounds. Funktioniert sofort, ohne Samples oder Plugins.
- **VST3-Instrument:** z. B. das freie Open-Source-Drum-Plugin [JDrummer](https://github.com/jmantra/jdrummer) (GPL-3, 28 Soundfont-Kits). Den Ordner `jdrummer.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren, dann im Drumcomputer **VST3-Instrumente suchen …** und das Plugin auswählen. Das Kit wählst du im **Plugin-Editor**. Gesendet wird General MIDI auf Kanal 10, deshalb passen auch andere GM-Drum-Plugins.

JamFoundry teilt jeden Audio-Block an den Schlag-Positionen auf. Dadurch sitzen die Schläge sample-genau, auch bei Plugins, die MIDI nur am Blockanfang auswerten (JDrummer tut das). Mit JDrummer geprüft: Alle 12 Instrumente erklingen exakt an ihrer Position, auch bei 8192-Sample-Exportblöcken.

Für JDrummer oder jedes andere VST3-Drum-Instrument gibt es einen eigenen Test, der als separater Prozess läuft:

```powershell
& "JamFoundry.exe" --drum-instrument-test "C:\Program Files\Common Files\VST3\jdrummer.vst3" report.xml
```

## Live-Transponieren (PITCH, Rubber Band) <!-- id: live-transponieren-pitch-rubber-band -->

**PITCH** im Live-Rig (neben GRAPHIC EQ) und der Pitch-Bereich im Spur-Effektfenster transponieren das Live-Signal mit der Rubber Band Library, z. B. **eine Oktave tiefer** (Schnellwahl −24, −12, −7, −5, +5, +7, +12).

- Die Stufe sitzt am Anfang der Kette, vor Drive und NAM-Amp, wie ein Pitch-Pedal vor dem Verstärker.
- Eingeschaltet wird sie wie jeder Block an ihrer Leuchte (im Spur-Effektfenster am Schalter **PITCH**); Halbtöne oder Schnellwahl einstellen schaltet sie nicht ein.
- Einstellbar sind **Mix** (Original ↔ transponiert), **Formanten erhalten** und der Modus.
- **Modus** wählbar wie bei jedem Intervall: **Niedrige Latenz (R2)**, **Hohe Qualität (R3)** und, nur bei genau −12, zusätzlich **Analog-Oktaver (Flip-Flop, 0 ms)**. Steht der Analog-Oktaver auf einem anderen Intervall, läuft dort Rubber Band mit niedriger Latenz, und die Infozeile sagt es.
  - Analog-Oktaver: Nachbau klassischer Oktavpedale (Flip-Flop-Teiler). Das Signal wird auf den Grundton gefiltert, ein Schmitt-Trigger macht daraus ein Rechteck, ein Flip-Flop teilt es durch zwei. Das Ergebnis folgt der Anschlagsdynamik und wird über ein Tonfilter abgerundet.
  - Grundton-Erkennung: Fünf parallele Tiefpässe im Oktavabstand laufen gleichzeitig. Der Trigger hört auf das tiefste Band, das noch Signal führt. So wird vom tiefen E bis zum 22. Bund der hohen E-Saite sauber geteilt, ohne dass Obertöne doppelt schalten.
  - Es wird nichts gepuffert, also keine Latenz außer der Phasenverschiebung der Filter (1–2 ms), und es gibt keinen Latenzausgleich.
  - Wie beim Pedal einstimmig: Einzelnoten und Riffs funktionieren, Akkorde zerfallen. Der Klang ist synthartiger als Rubber Band, der Mix-Regler mischt das Original dazu.
- **Niedrige Latenz** (R2-Echtzeit-Engine, kurzes Fenster): gemessen eine Oktave tiefer bei 48 kHz etwa **28 ms** mit Interface-Puffern von 32/64 Samples, **37 ms** bei 128 und **43–46 ms** bei 256–1024 Samples.
- **Hohe Qualität** (R3 `RubberBandLiveShifter`): sauberer, aber etwa **87 ms**.
- Originalsignal und transponiertes Signal laufen zeitgleich, es gibt also kein Doppeln oder Flammen im Mix. Aufnahmen werden um die Verzögerung ausgeglichen.
- Die Verzögerung ist dennoch hörbar. Für knackiges Live-Spielen eher kleine Interface-Puffer verwenden, gut geeignet ist es z. B. für Bass-Oktaven zum Schichten.
- Zwei Oktaven (±24) klingen im Niedrig-Latenz-Modus hörbar ungenauer.

## Graphic EQ <!-- id: graphic-eq -->

10 Bänder nach ISO-Oktaven (31,5 Hz … 16 kHz, ±12 dB) mit Frequenzgang-Anzeige und Presets.
Im Live-Rig über den Block **GRAPHIC EQ** der Signalkette (wird mit Sounds/A-B gespeichert); seine Regler erscheinen rechts neben der Amp-Karte, sobald der Block angeklickt ist – im Live-Rig wie im FX-Fenster der Spur.
Er sitzt in der Kette nach dem Amp-EQ und vor Kompressor (Stellung „nach Amp“), Auto-Wah, Chorus, Delay und Reverb.
Technisch sind es konstant-Q-RBJ-Peaking-Filter aus JUCEs `dsp::IIR::ArrayCoefficients`, die ohne Speicherallokation auskommen und damit echtzeitsicher sind.

## VST3-Plugins im RIG <!-- id: vst3-plugins -->

Ein VST3-Plugin ist ein Effekt oder Instrument eines anderen Herstellers als Datei; die Kette im RIG nimmt es wie einen eingebauten Block auf. JamFoundry bringt einige mit: **Ton Tuner** (Stimmgerät), **BYOD** (Verzerrer, Amps und Boxen zum Zusammenstecken) und **Dragonfly Reverb** (Hall, Room, Plate und Early Reflections). Das Tutorial **Zerre und Raum: BYOD und Dragonfly** führt durch die beiden letzten.
- **Empfohlen, nicht mitgeliefert:** **Valhalla Supermassive** (Hall und Delay, kostenlos) darf JamFoundry nicht weitergeben. Fehlt es unter Windows oder macOS, steht beim Start unter der oberen Leiste **Plugins installieren**: Der Knopf öffnet die Download-Seite von Valhalla (Supermassive steht dort ganz unten), nach der Installation sucht **Neu suchen** und die Leiste verschwindet. **Später** blendet sie bis zum nächsten Start aus. Liegt es schon in einem Suchordner, wird es beim Start still nachgesucht (wie jedes neue Plugin, siehe unten). Unter Linux gibt es nur die Windows-Version (über yabridge, siehe Plugin-Verwaltung).
- **Einsetzen:** **+** am Ende der Kette → **Effekt / Audio → MIDI** → Plugin; es sitzt dann hinter dem Amp, **Ziehen** verschiebt es. **Neben die Kette:** Der Effekt hört die Gitarre, liegt aber nicht im Klang (z. B. das Stimmgerät). **Instrument:** ein Synth oder Sampler, der auf MIDI-Noten wartet; Instrumente kommen immer neben die Kette.
- **Bedienen:** Ein Klick auf den Block öffnet das Fenster des Plugins, die Leuchte schaltet es ein und aus, Rechtsklick verbindet, verschiebt oder entfernt.
- **Plugin-Verwaltung** (**+** → *Plugins verwalten / importieren …* oder **Einstellungen**, Reiter **Plugins**): alle bekannten Plugins mit Hersteller, Art und Datei. **Plugin-Datei importieren …** oder einen entpackten Ordner `Name.vst3` auf die Liste ziehen; **Ordner hinzufügen …** für einen eigenen Suchordner; **Alle neu suchen** prüft alles noch einmal. Neue Dateien in den Suchordnern (etwa die Plugins einer neuen JamFoundry-Version nach einem Update) prüft die App beim Start von selbst im Hintergrund; Dateien, die schon bekannt oder als fehlerhaft gemeldet sind, nicht noch einmal. Der Haken **Menü** blendet ein Plugin im **+** aus.
- **Wo die App von selbst sucht:** neben dem Programm (`plugins`), `C:\Program Files\Common Files\VST3` und `Dokumente\VST3` (macOS: `/Library/Audio/Plug-Ins/VST3`, `~/Library/Audio/Plug-Ins/VST3`; Linux: `~/.vst3`, `/usr/lib/vst3`). Ein Plugin wird immer dort geladen, wo es liegt: Entpacken an einen Ort, der bleibt.
- **Stolperfallen:** Nur **VST3** lädt (keine DLL von VST2, kein CLAP, AAX, AU). 32-Bit-Plugins laden nicht. Was beim Prüfen abstürzt oder hängt, steht rot oben in der Liste mit Grund; die App läuft weiter, weil jedes Plugin in einem eigenen Prozess geprüft wird.
- **Sicher laden:** nur beim Hersteller, nie „Cracks“ bezahlter Plugins. Ein gespeicherter Sound merkt sich seine Plugins, enthält sie aber nicht: Wer ihn bekommt, braucht dieselben Plugins; fehlende stehen gestrichelt als „nicht geladen“ in der Kette.

**Suchbegriffe:** Name des Plugins und „download“; für eine Art Effekt „free reverb VST3“, „free compressor plugin“, „best free guitar VST plugins“; Instrumente heißen oft „VSTi“. Linux: Name und „Linux VST3“, sonst die Windows-Fassung über yabridge.

## Neue Amps und Boxen (Bibliothek) <!-- id: neue-amps-und-boxen -->

Der Reiter **BIBLIOTHEK** hat zwei Listen: links die **NAM-BIBLIOTHEK** mit den Amp-Modellen, rechts die **IR-BIBLIOTHEK** mit den Boxen.
- Ein **NAM-Modell** (`.nam`) ist die Aufnahme eines echten Amps oder Pedals (Neural Amp Modeler). Im Netz heißt es auch *capture* oder *profile*.
- Eine **IR** (Impulse Response, `.wav`) ist der Klang einer Box mit Mikrofon. Ein Amp-Modell ohne Box klingt kratzig; erst die IR macht daraus einen Gitarrenlautsprecher.
- **Importieren:** Dateien oder einen ganzen Ordner auf eine Liste ziehen, oder **NAM importieren** bzw. **IR importieren** → **Dateien importieren …** oder **Ordner importieren …**. Ein Ordner wird nach `.nam` und `.wav` aufgeteilt, Unterordner eingeschlossen. Ein heruntergeladenes ZIP-Paket vorher entpacken. Die App kopiert jede Datei in den Modellordner (`Dokumente\JamFoundry\Modelle`), lädt das erste neue Modell und die erste neue Box sofort ins RIG und markiert sie in der Liste.
- **Ordnen:** **Umbenennen** gibt dem markierten Eintrag einen Anzeigenamen, **Tags** Suchwörter (durch Komma getrennt). Die Datei bleibt, wie sie ist.
- **Suchen:** Das Suchfeld über jeder Liste findet Name, Tag und Dateiname; mehrere Wörter müssen alle passen. **Esc** leert es.
- **Fehlende Dateien:** Wurde eine Datei verschoben oder gelöscht, steht ihr Eintrag als fehlend in der Liste; **Neu verknüpfen** zeigt ihm die Datei wieder.
- **Im RIG:** Importierte Modelle stehen in der Auswahl des Amps unter **Eigene Modelle**, Boxen in der Auswahl **BOX / IR**. Ein Klick auf einen Eintrag der Bibliothek lädt ihn ebenfalls.

### Suchbegriffe für Modelle und Boxen <!-- id: suchbegriffe-modelle-und-boxen -->

| Man sucht | Suchbegriffe | Gut zu wissen |
|---|---|---|
| Amp-Modelle | „NAM model“, „NAM capture“, „NAM profile“, „amp head capture“, dazu der Amp: „JCM800 NAM capture“, „5150 NAM“ | *Capture* und *profile* meinen dasselbe wie Modell; die Datei endet auf `.nam`. |
| Die große Sammlung | „TONE3000“ (früher „ToneHunt“) | Größte freie Sammlung für NAM-Modelle und IRs. Format „NAM“ oder „IR“ wählen, dann die Art: „Amp Head“ (nur Amp), „Amp + Cab“ (mit Box), „Pedal“, „Cabinet“ (Boxen-IRs). Zum Herunterladen braucht man ggf. ein kostenloses Konto. |
| Pedale | „NAM pedal capture“, „overdrive NAM“, „Tube Screamer NAM“, „boost capture“ | Gehören in den Block **NAM-PEDAL** vor dem Amp; dort lädt man sie auch (Auswahl „Pedal-Modell importieren (.nam)“). |
| Fertige Rigs | „NAM amp + cab“, „NAM full rig“, „full rig capture“ | Die Box ist schon enthalten (TONE3000: „Amp + Cab“, älter „Full Rig“): im RIG die Box ausschalten. |
| Boxen | „cabinet IR“, „guitar cab impulse response“, „free cab IR“, „free guitar IR pack“ | IR = Impulse Response; gebraucht wird eine `.wav`. |
| Bestimmte Boxen | Box, Lautsprecher, Mikrofon: „Marshall 1960 4x12 V30 IR“, „Greenback IR“, „SM57 IR“ | So sind IRs benannt: Bauart (1x12, 2x12, 4x12), Lautsprecher (V30, Greenback), Mikrofon (SM57, R121) und oft die Mikrofonposition (cap, edge). |
| Zum Ausprobieren | „best free guitar IRs“, „best free NAM captures“, „NAM starter“ | Listen und Pakete für den Anfang. |

Worauf man achten sollte:
- **Was nicht geht:** Modelle enden auf `.nam`, Boxen auf `.wav`. Dateien anderer Systeme (Kemper, ToneX, Quad Cortex, AIDA-X mit `.json`) sind keine NAM-Modelle und lassen sich weder importieren noch umwandeln.
- **Wörter in Dateinamen:** „DI“, „no cab“, „amp only“ oder „Amp Head“ heißt ohne Box: eine IR dazu wählen. „A2“ ist die neue Modellgeneration (seit 2026), „A1“ die ältere; beide sind `.nam`-Dateien, und JamFoundry lädt beide. Ältere Modelle tragen ihre Größe im Namen: „standard“, „lite“, „feather“, „nano“ (kleiner klingt etwas einfacher und braucht weniger Rechenleistung). Eine A2-Datei enthält „Full“ und „Lite“ zugleich.
- **IRs:** Üblich ist eine Mono-`.wav` mit 44,1 oder 48 kHz; JamFoundry passt die Abtastrate selbst an. Hat ein Paket mehrere Fassungen: 48 kHz, Mono, die längere.
- **Rechte:** Die meisten Modelle und IRs darfst du frei benutzen, auch für Aufnahmen, die du veröffentlichst. Die Datei selbst weiterzugeben ist meist nicht erlaubt. Im Zweifel steht die Lizenz auf der Seite der Datei (auf TONE3000 im Feld „License“).

## Tutorial <!-- id: tutorial -->

Der Knopf **Tutorial** oben rechts öffnet die Liste der Tutorials. Ein gestartetes Tutorial klappt rechts eine Sidebar auf: oben die Aufgabe, darunter die Zwischenziele. Was schon erledigt ist, hakt die App von selbst ab – auch wenn man es vor dem Start getan hat.
- **Tipp** zeigt einen Hinweis nach dem anderen.
- **Zeig es mir** führt Schritt für Schritt vor: Das nötige Bedienelement leuchtet auf, eine Sprechblase sagt, was zu tun ist, und die App wechselt dafür selbst die Ansicht oder öffnet Fenster und Menüs. Den Klick macht man selbst; er wirkt ganz normal. **Weiter** und **Stopp** stehen in der Sprechblase und in der Sidebar.
- **Überspringen** lässt ein Ziel aus. Das Tutorial ändert nie Projekt oder Sound von sich aus.
- Tasten: **F2** Tipp, **F3** Zeig es mir (noch einmal: anhalten), **F4** Weiter. Die Sidebar zeigt bei einem Ziel auch die Tastenkürzel, die dorthin führen.
- Hängt man an einem Ziel, beginnt nach einer Weile erst **Tipp** (gezählt ab der letzten Maus- oder Tastatureingabe in der App), dann **Zeig es mir** (ab der letzten Handlung am Ziel) zu pulsieren. Wer mehrmals neben den leuchtenden Knopf klickt, bekommt einen deutlicheren Ring.
- Manche Ziele haben ein Bild (auch ein GIF, das in einer Schleife läuft; **Pause** hält es an), ein Video (das Vorschaubild mit ▶ öffnet es im Abspielprogramm des Systems), **Hörbeispiele** (▶ spielt eine Aufnahme entweder durch dein Rig statt der Gitarre oder unverändert, dann schweigt das Rig solange; ■ stoppt) oder **Im Handbuch: …**, das den passenden Abschnitt dieses Handbuchs in einem eigenen Fenster zeigt.
- Texte der Tutorials können fett, kursiv, als Liste und mit Links gesetzt sein. Ein Klick auf einen Link fragt zuerst und zeigt die Adresse; erst „Öffnen“ startet den Browser. Bei Zielen zum Lesen und Hören gibt es statt „Überspringen“ den Knopf **Weiter**. Manche Ziele melden in ihrer Zeile kurz, was gelungen ist.
- Macht man ein erreichtes Ziel wieder rückgängig (etwa die angelegte Spur gelöscht), ist es wieder offen. Öffnet man ein anderes Projekt oder beginnt ein neues, misst das Tutorial ab dort neu („Speichern unter“ zählt nicht als Wechsel). Solange ein Dialog offen ist, wartet die Vorführung.
- **Übung:** Manche Tutorials spielen in einem eigenen Übungsprojekt oder mit einem schlichten Sound. Wurde darin aufgenommen, fragt die App am Ende eines fertigen Tutorials „Projekt speichern?“ und legt die Übung mit allen Aufnahmen als eigenes Projekt ab. Das eigene Projekt wird vorher gespeichert und kommt danach zurück („Zurück zu meinem Projekt“; mit **Später** bleibt man in der Übung, das Tutorial-Menü führt jederzeit zurück). Mit **Weiter zum nächsten Tutorial** am Ende fragt die App stattdessen „Weiter zum nächsten Tutorial?“: **Ja, weiter** (vorausgewählt) beginnt es, **Zurück zu meinem Projekt** kehrt zurück. Auch nach dem Schließen der App öffnen sich beim nächsten Start das eigene Projekt und der eigene Sound.
- Nach dem Einrichtungsassistenten bietet die App einmal den Rundgang an. Nach einem fertigen Tutorial schlägt die Sidebar das nächste vor; im Menü steht bei einem Tutorial, welche man am besten vorher macht.
- Bei schmalem Fenster liegt die Sidebar über dem rechten Rand und lässt sich mit **›** auf eine schmale Leiste einklappen. Tastenkürzel funktionieren weiter. Die **Textgröße der Tutorial-Leiste** (100–150 %) steht im Tutorial-Menü.
- Die Liste ist nach Kapiteln geordnet. Erledigte Tutorials tragen ein ✓, angefangene „(begonnen)“. Der Fortschritt bleibt über das Schließen hinaus erhalten: Ein begonnenes Tutorial macht dort weiter, ein erledigtes beginnt von vorn und behält sein ✓. Ein Wechsel zu einem anderen Tutorial beendet das laufende erst, wenn das neue startbar ist. **Fortschritt zurücksetzen** im selben Menü fängt eines neu an. Wurde die App mit einem laufenden Tutorial beendet, fragt sie beim nächsten Start, ob es fortgesetzt werden soll. **Tutorial neu beginnen** (Menü und Sidebar) beginnt von vorn, das ✓ bleibt. In einer Übung legt die App bei jedem erreichten Ziel einen Rücksprungpunkt an; **Zurück zum letzten Ziel** in der Sidebar stellt nach Rückfrage den Stand von damals wieder her, weitere Druckfolgen gehen Ziel für Ziel zurück. Im eigenen Projekt gibt es das nicht. Wurde ein Tutorial in einem anderen Projekt begonnen, als jetzt offen ist, bietet die App an, jenes zu öffnen oder hier neu zu beginnen.
- Tutorials sind Dateien (`*.tutorial.json`), weitergegeben als Paket (`*.tutorial.zip`) mit ihren Bildern, Hörbeispielen und Übungsdateien. Mitgeliefert sind der **Rundgang** und Tutorials zu RIG, Arrangement und Bibliothek; das Kapitel **Weiterführend** am Ende der Liste erklärt Signalwege neben der Kette, die übrigen Effekt-Blöcke, den Jam-Track-Dialog in der Tiefe, schnelles Bearbeiten, Projekte und das Einfrieren.
- **Tutorial importieren …** im Tutorial-Menü übernimmt ein Paket oder eine Tutorial-Datei dauerhaft; ebenso, wenn man die Datei auf das Fenster zieht oder JamFoundry damit öffnet. Die App prüft das Tutorial vorher vollständig; ein fehlerhaftes wird nicht übernommen, und die App zeigt, was nicht stimmt. Vor dem Import zeigt sie Titel, Autor, Dauer, Schwierigkeit und Beschreibung und fragt; ist es schon importiert, nennt die Frage beide Versionen. Ein Paket kann mehrere Tutorials enthalten: Die App prüft alle, importiert alle oder keines und stellt eine Frage für das ganze Paket (neu oder ersetzt, mit Versionen). Danach steht es im Menü, und **Jetzt starten** beginnt es sofort. **Importiertes Tutorial entfernen** löscht es wieder; der Fortschritt bleibt für einen erneuten Import.
- Jedes Tutorial hat einen Autor und heißt `autor.id` (der Autor `jamfoundry` gehört den mitgelieferten Tutorials); ein Import kann daher kein mitgeliefertes ersetzen. Im Menü stehen bei jedem Tutorial Dauer und Schwierigkeit, die Beschreibung erscheint als Hinweis. Es erscheint in der Sprache der App, wenn es eine Übersetzung gibt, sonst in der Sprache der Datei. Eigene Dateien direkt im Ordner `tutorials` des Einstellungsordners erscheinen ebenfalls in der Liste. **Tutorial-Datei nur für diese Sitzung öffnen …** lädt eine Datei, ohne sie zu übernehmen (zum Schreiben und Testen von Tutorials).
- Eine fehlerhafte Datei startet nicht. Sie steht unter **Fehlerhafte Tutorial-Dateien**; ein Klick zeigt, was an welcher Stelle nicht stimmt. Fehlt etwas, das ein Tutorial voraussetzt (z. B. ein Plugin), sagt die App das vor dem Start. Kennt die Plugin-Suche ein benötigtes Plugin nicht, sucht die App vor dem Start einmal alle Plugins ab; erst wenn es danach noch fehlt, startet das Tutorial nicht oder das Ziel wird übersprungen. Ein Tutorial für eine neuere JamFoundry-Version steht ausgegraut in der Liste.
- Ändert man die Datei eines laufenden Tutorials, das mit **Tutorial-Datei nur für diese Sitzung öffnen …** geladen wurde, lädt die App sie sofort neu; der Fortschritt bleibt, die Startaktionen laufen nicht noch einmal. Dateien in den Tutorial-Ordnern werden nicht überwacht.
- Wer ein Tutorial beendet, ohne alle Ziele erreicht zu haben (übersprungen), gilt als fertig: ✓ und Empfehlung fürs nächste wie sonst; die Sidebar nennt die übersprungenen Ziele.
- Was in Tutorials passiert (begonnen, Tipps, Vorführungen, erreichte Ziele), protokolliert die App nur auf dem eigenen Rechner (`tutorial-log.jsonl` im Einstellungsordner). Es kommt nur in einen Problembericht, den man selbst verschickt.
- Das Format beschreibt `docs/Tutorial-Format.md`, die App-Seite `docs/Tutorial.md`.

## Lizenzen <!-- id: lizenzen -->

- **Gitarren- und Bass-Samples** (`resources/guitars`): „EGuitar FSBS direct“ (Version 2022-09-11) und „Picked Bass YR“ (Version 2019-09-30, Andrea Biasior) aus dem [FreePats](http://freepats.zenvoid.org/)-Projekt, beide **CC0 1.0** (gemeinfrei). Für die App gekürzt und neu verpackt mit `tools/guitars/convert_freepats.py`; der Lizenztext liegt jeweils im Ordner.
- **Rubber Band Library** (Breakfast Quay / Particular Programs, <https://breakfastquay.com/rubberband/>) liegt als Submodul unter `third_party/rubberband` (v4.0.0) und wird über den Single-File-Build einkompiliert. Lizenz: GPL-2.0-or-later. Wer die Anwendung unter anderen Bedingungen als der GPL verbreiten will, braucht eine kommerzielle Rubber-Band-Lizenz.
- **FFmpeg** wird als externes Programm aufgerufen. Das Windows-Paket aus dem Release-Workflow legt einen statischen LGPL-Build (`ffmpeg.exe`) neben die exe, die Lizenz steht in `licenses/FFmpeg-LICENSE.txt`. Bei eigener Weitergabe gelten die Bedingungen des verwendeten Builds (LGPL/GPL).
