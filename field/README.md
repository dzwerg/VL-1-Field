# VL-1 Field

[vl1field.pack](vl1field.pack) ist eine native Synth-Engine für open-field, gebaut für das Profil OP-1 Field OS 1.7.3+0. Sie enthält fünf klassische VL1-Instrumente, den leeren ADSR-Speicher und 26 weitere Klänge. Die sieben Pulsformen und drei Electro-Varianten entstehen synthetisch. Die Engine braucht beim Spielen weder Samples noch einen Computer.

**Pack 8 (v1.1.0)** enthält außerdem [vl-1-onekey](#melodie-aufnehmen-und-spielen). Dieser Sequencer spielt die jeweils gewählte Synth-Engine über die Notenschnittstelle von open-field. Die Bandbegrenzung des Piano-Pulses aus Pack 2 bleibt erhalten. Der [Vergleich mit der Originalengine](TEST-REPORT.md#piano-über-den-gesamten-midi-bereich) umfasst alle 128 MIDI-Noten. Pack 6 wurde vom Maintainer am Gerät getestet; der Gerätetest des Pack 8 steht aus. Vor dem Einsatz [Installation und Wiederherstellung](INSTALLATION.md) lesen. Für den ersten Versuch empfiehlt sich das Preset **piano**. Die Bank startet in Mono. Poly mit bis zu sechs Stimmen ist experimentell.

## Spielen und Programmieren

Im Synth-Modus öffnet Shift + T1 die Engine-Liste. Dort `vl1field` wählen. Für die vorbereiteten Sounds Shift + 1–8 drücken und den Ordner `vl1field` wählen. T1 zeigt die Pulsform und den achtstelligen VL1-Code auf einem durchgehenden Retro-LCD. Eine Encoder-Raste bewegt eine Ziffer. Beim Drehen jedes Encoders erscheint ein farblich markiertes Fenster mit Parameter und eingestelltem Wert; nach 1,5 Sekunden ohne Drehbewegung verschwindet es. Help ohne Shift gedrückt halten, um die aktuelle Encoder-Belegung zu sehen.

| T1-Seite | Blau | Ocker | Grau | Rot |
| --- | --- | --- | --- | --- |
| 01 SHAPE | Wave 0–9 | Attack | Decay | Sustain-Level |
| 02 MOTION | Sustain-Time | Release | Vibrato | Tremolo |
| 03 PATCH | Oktave −1…+1 | Stimmung −50…+50 Cent | Electro-Clock −9…+9 | Ausgang 0–100 |

- **Rot klicken** blättert weiter, Shift + Rot zurück. Auf den ersten beiden Seiten tauscht Shift beim Drehen die beiden Vierergruppen.
- **Shift + Blau klicken** erzeugt einen neuen Zupf-, Tasten- oder Bläserklang. Der Generator begrenzt die Ausklingzeit, wählt hörbare Sustain-Werte und setzt höchstens einen internen LFO ein. Die vier Patch-Werte bleiben erhalten. Vorher sichern, wenn der aktuelle Klang erhalten bleiben soll.
- **T2, dann Shift halten und Blau drehen** wählt den Spielmodus. Mono nutzt eine Stimme mit neuer Attack bei erneutem Anschlag. Poly verwendet die Stimmenvergabe des Geräts. T2 formt zusätzlich die Gesamtlautstärke. T3 und T4 bleiben für Effekt und Geräte-LFO frei.
- Zum Speichern die aktuelle Soundtaste 1–8 zwei Sekunden halten. Das Preset liegt unter `snapshot`. [Import und Export](INSTALLATION.md#presets-sichern-und-übertragen) umfassen auch die zusätzlichen Patch-Werte.

Die obere Zeile zeigt die Seite und den Transport. Die feste Encoder-Leiste entfällt; die Belegung steht in der Help-Blase. Darunter stehen der Instrumentenname zur gewählten Wellenform, zwei Perioden der Pulsfolge und der achtstellige ADSR-Code. Die Unterstriche markieren die vier gerade editierbaren Ziffern. Rechts unten zeigt das LCD die Position und die Zahl gespeicherter Noten.

## Melodie aufnehmen und spielen

1. Im Synth-Modus einen beliebigen Klang wählen, auch von einem eingebauten Synth oder einem anderen open-field-Pack. **Shift + Sequencer** öffnet die Sequencer-Liste. Mit Blau **vl-1-onekey** wählen und per Klick auf Blau oder mit der Sequencer-Taste einschalten.
2. Vor REC auf der Sequencer-Seite **STOP** im LCD prüfen. Die LCD-Vollbildanzeige zeigt den aktuellen Ton, seine Position, die Anzahl gespeicherter Noten und bis zu 16 Anschläge in Spielreihenfolge. Help gedrückt halten, um die Transporttasten anzuzeigen. Die Bedientasten bleiben auf den Synth-Seiten T1 bis T4 aktiv. Bei **SEQ OFF** bleiben die normalen Tape-Funktionen des OP-1 aktiv.
3. **REC** kurz drücken, die Melodie spielen und **STOP** drücken. **PLAY** startet die Schleife. Alternativ bei gestopptem Transport **LIFT** und **DROP** im eigenen Rhythmus spielen.

| Taste ohne Shift im Synth-Modus | Funktion bei eingeschaltetem vl-1-onekey |
| --- | --- |
| REC | Beginnt eine neue Aufnahme und ersetzt die bisherige Melodie sofort. |
| PLAY | Schließt eine laufende Aufnahme ab und spielt ab Anfang in Schleife. Bei leerem Speicher bleibt der Transport stehen. |
| STOP | Beendet Aufnahme oder Wiedergabe, lässt die eigenen Noten ausklingen und setzt die Position zurück. |
| LIFT oder DROP | Bei STOP mit gespeicherten Noten spielt jeder Druck den nächsten Ton. Die beiden Tasten teilen sich die Position. Nach der letzten Note folgt die erste. |

Die Aufnahme speichert bis zu **100 Noten im RAM** einschließlich Anschlagstärke, Pausen und Notenlänge. Die Uhr läuft ab REC mit 96 Impulsen je Viertelnote. Auch Stille vor dem ersten Ton und vor STOP wird aufgenommen. PLAY folgt dem aktuellen Tempo und benötigt bei externer Synchronisation laufende Clock-Impulse. Die 101. Note beendet die Aufnahme und wird verworfen. Ein neuer REC-Druck oder ein Neustart löscht die Melodie. Sie gehört keinem Preset und bleibt beim Klangwechsel im laufenden Betrieb erhalten.

Bei ONE KEY bestimmt die Haltedauer der Taste die Notenlänge. Loslassen löst das normale Note-Off aus. Bei überlappenden Tastendrücken übernimmt die zuletzt gedrückte Taste. Akkorde werden in der Reihenfolge der Anschläge durchlaufen. Beim automatischen Abspielen bestimmt T2, ob mehrere Noten gleichzeitig klingen.

**Klang wechseln.** Bei einer Soundtaste oder Shift + T1 beendet das Pack die laufende Aufnahme oder Wiedergabe und gibt gehaltene Sequencer-Noten frei. Die Melodie und die Position im One-Key-Spiel bleiben erhalten. Nach dem Wechsel startet PLAY die Schleife von vorn. Ein einfacher Seitenwechsel zwischen T1 bis T4 und der eigenen Sequencer-Seite unterbricht das Spiel nicht.

Außerhalb des Synth-Modus, mit Shift oder bei ausgeschaltetem `vl-1-onekey` gelten die normalen OP-1-Funktionen. Auch LIFT und DROP bei leerem Speicher oder während REC und PLAY bleiben frei. Die Wiedergabe sendet keine zusätzlichen MIDI-Noten nach außen.

**Bei Tastenkonflikten** die eigene Seite von `vl-1-onekey` benutzen. open-field bietet Eingaben zuerst dem Pack mit der sichtbaren Seite an. Wenn eine andere Synth-Oberfläche selbst eine Taste belegt, kann sie das Ereignis vorher abfangen.

## VL1-Code

Von links nach rechts stehen die acht Ziffern für Wave, Attack, Decay, Sustain-Level, Sustain-Time, Release, Vibrato und Tremolo. **00453200** ergibt Piano. Die führenden Nullen gehören zum Code. **33099130** ergibt Flute. Ausgehend von Flute macht **33099105** den Ton mit Tremolo pulsierend und schaltet Vibrato aus.

| Ziffer | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Wave | Piano | Fantasy | Violin | Flute | Guitar 1 | Guitar 2 | Horn | Electro 1 | Electro 2 | Electro 3 |

Die Wellenwahl ändert nur den Oszillator. Ein Instrument aus der Bank setzt alle acht Ziffern. Die Anzeige folgt den gehörten Werten, auch bei T4-Modulation. Für die Abschrift eines festen Codes zuerst den Geräte-LFO ausschalten.

Attack 0 erreicht sofort die Spitze. Decay 0 springt direkt zum Sustain-Level. Sustain-Time 9 hält den Ton bis zum Loslassen, 0 beendet die Sustain-Phase sofort. **ADSR 00000000 ist absichtlich stumm**, wie der leere Originalspeicher. Zum Programmieren zunächst Sustain-Level und Sustain-Time auf 9 drehen. Release 0 beendet den Ton abrupt. Für die beiden LFOs bedeutet 0 aus, größere Ziffern bewirken eine langsamere Schwingung. Clock verändert nur die Oktavwechsel der Electro-Klänge.

Die neuen Klänge heißen tin bell, reed, dusk, shortwave, wire, tide, orbit, arcade, brass, hush, mallet und flicker. Alle Codes stehen in [bank.json](bank.json).

## Bauen

Voraussetzungen sind Git, Python 3, ein Host-G++ mit C++14 und die [Blackfin-Toolchain von open-field](https://github.com/LaP0573/open-field/blob/b31dea4376602dde141de8d6001ef9d196b19e75/docs/build.md). Die folgenden Befehle beginnen im Root des VL1-Forks. Sie verwenden ein separates SDK neben dem Fork.

```sh
git clone https://github.com/LaP0573/open-field ../open-field
git -C ../open-field checkout b31dea4376602dde141de8d6001ef9d196b19e75
git clone https://github.com/etcetc000/open-xy ../open-field/open-xy
git -C ../open-field/open-xy checkout f10f6bdc397b2766bb02ee68041687fcc478bdd1
python ../open-field/open-xy/sdk.py toolchain fetch
python field/field.py ../open-field
```

Der Fetch-Schritt ist für unterstützte Download-Hosts wie Windows x64 gedacht. Linux x64 hat an diesem Stand kein vorgefertigtes Linux-Archiv. Dort die [Linux-Bauanleitung](https://github.com/etcetc000/open-xy/blob/f10f6bdc397b2766bb02ee68041687fcc478bdd1/docs/toolchain.md) verwenden oder die im [Testbericht](TEST-REPORT.md) beschriebene Windows-Toolchain unter Wine bereitstellen.

Das Skript erzeugt die Tabellen, Preset-JSONs und Card-Assembly in `field/build/`, ruft `card`, `build3` und `check` auf und schreibt bei Erfolg `field/build/vl1field.pack`. Das eingecheckte [Pack](vl1field.pack) bleibt dabei unverändert. Für eine neue Bank muss die Pack-Version steigen, damit die Base fehlende Sounds erneut anlegt.

[Architektur](ARCHITECTURE.md) · [Messungen](DSP-PERFORMANCE.md) · [Tests](TEST-REPORT.md) · [MIT-Lizenz](LICENSE) · [Dank und Drittanbieter](THIRD-PARTY-NOTICES.md)


## Erweiterte Soundbank

32 Sounds werden automatisch mit Pack 8 installiert. Die [vollständige Bank mit 47 unterschiedlichen Codes](vl1field-presets.zip?raw=true) enthält zusätzlich 15 Sounds als native `.aif`-Dateien; siehe [Presets](PRESETS.md).
