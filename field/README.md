# DZ VL1 FIELD

[dzvl1.pack](dzvl1.pack) ist eine native Synth-Engine für open-field, gebaut für das Profil OP-1 Field OS 1.7.3+0. Sie enthält fünf klassische VL1-Instrumente, den leeren ADSR-Speicher und zwölf neue Klänge. Die sieben Pulsformen und drei Electro-Varianten entstehen synthetisch. Die Engine braucht beim Spielen weder Samples noch einen Computer.

**Pack 2** begrenzt die Obertöne der Piano-Pulsform in hohen Lagen. Der [Vergleich mit der Originalengine](TEST-REPORT.md#piano-über-den-gesamten-midi-bereich) umfasst alle 128 MIDI-Noten. Der Gerätetest dieser Version steht aus. Vor dem Einsatz [Installation und Wiederherstellung](INSTALLATION.md) lesen. Für den ersten Versuch empfiehlt sich das Preset **piano**. Die Bank startet in Mono. Poly mit bis zu sechs Stimmen ist experimentell.

## Spielen und Programmieren

Im Synth-Modus öffnet Shift + T1 die Engine-Liste. Dort `dzvl1` wählen. Für die vorbereiteten Sounds Shift + 1–8 drücken und den Ordner `dzvl1` wählen. T1 zeigt die Pulsform und den achtstelligen VL1-Code. Eine Encoder-Raste bewegt eine Ziffer.

| T1-Seite | Blau | Ocker | Grau | Rot |
| --- | --- | --- | --- | --- |
| 01 SHAPE | Wave 0–9 | Attack | Decay | Sustain-Level |
| 02 MOTION | Sustain-Time | Release | Vibrato | Tremolo |
| 03 PATCH | Oktave −1…+1 | Stimmung −50…+50 Cent | Electro-Clock −9…+9 | Ausgang 0–100 |

- **Rot klicken** blättert weiter, Shift + Rot zurück. Auf den ersten beiden Seiten tauscht Shift beim Drehen die beiden Vierergruppen.
- **Shift + Blau klicken** erzeugt einen neuen Zupf-, Tasten- oder Bläserklang. Der Generator begrenzt die Ausklingzeit, wählt hörbare Sustain-Werte und setzt höchstens einen internen LFO ein. Die vier Patch-Werte bleiben erhalten. Vorher sichern, wenn der aktuelle Klang erhalten bleiben soll.
- **T2, dann Shift halten und Blau drehen** wählt den Spielmodus. Mono nutzt eine Stimme mit neuer Attack bei erneutem Anschlag. Poly verwendet die Stimmenvergabe des Geräts. T2 formt zusätzlich die Gesamtlautstärke. T3 und T4 bleiben für Effekt und Geräte-LFO frei.
- Zum Speichern die aktuelle Soundtaste 1–8 zwei Sekunden halten. Das Preset liegt unter `snapshot`. [Import und Export](INSTALLATION.md#presets-sichern-und-übertragen) umfassen auch die zusätzlichen Patch-Werte.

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

Das Skript erzeugt die Tabellen, Preset-JSONs und Card-Assembly in `field/build/`, ruft `card`, `build3` und `check` auf und schreibt bei Erfolg `field/build/dzvl1.pack`. Das eingecheckte [Pack](dzvl1.pack) bleibt dabei unverändert. Für eine neue Bank muss die Pack-Version steigen, damit die Base fehlende Sounds erneut anlegt.

[Architektur](ARCHITECTURE.md) · [Messungen](DSP-PERFORMANCE.md) · [Tests](TEST-REPORT.md) · [MIT-Lizenz](LICENSE) · [Dank und Drittanbieter](THIRD-PARTY-NOTICES.md)
