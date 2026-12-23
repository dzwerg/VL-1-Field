# DSP-Aufwand und Lastgrenzen

**Es gibt noch keine Blackfin-Zyklusmessung auf einem OP-1 Field.** Ein Absinken unter die Echtzeitgrenze und die Meldung „SOUND BUDGET FULL“ lassen sich am Rechner nicht ausschließen. Alle Bankeinträge starten in Mono. Poly ist ein optionaler Versuch über T2.

## Aufwand im Callback

- Pro Stimme reserviert die Base vorab 64 Byte, also 384 Byte für sechs Stimmen. Die statischen Tabellen teilen sich alle Stimmen. Das Pack belegt 33.984 Byte für Code und Daten sowie 1.440 Byte BSS. Die Dateigröße enthält zusätzlich Header und Relokationsdaten.
- Keine Allokation, Betriebssystemaufrufe, Logs, Dateizugriffe, Sperren, Gleitkommaoperationen oder variablen Divisionen in `dz_render`. Das erzeugte Blackfin-Assembly hat dort keinen Funktionsaufruf. Der Prolog sichert acht Wörter und reserviert weitere 52 Byte, zusammen 84 Byte bei einer API-Grenze von 1024 Byte.
- Idle schreibt den Nullpuffer vor der Parametervorbereitung. Die innere Schleife nutzt entweder zwei binäre Gate-Abfragen mit RC-Aktualisierung oder für hohe Piano-Töne eine lineare Tabelleninterpolation mit RC-Rampe. Beide Pfade nutzen dieselbe Kennlinie und zwei rekursive Filter. Für die Bandbegrenzung wächst das Pack um 8.208 Byte. Der Stimmenspeicher bleibt gleich. Inaktive LFOs entfallen. Electro teilt ein Steuerintervall am Oktavwechsel. Die Audioausgabe ist Q1.31.
- Die Card deklariert vorläufig 30.000 Zyklen pro Stimme. Sechs Aufrufe entsprächen bei diesem Ansatz 180.000 Zyklen. Das ist eine Planungsgröße. Die tatsächliche Laufzeit hängt unter anderem von Cache, Unterbrechungen, weiteren Packs, Tape und USB ab.

## Transport und Anzeige in Pack 4

Gegenüber Pack 3 wächst die Datei um 1.912 Byte. Der beim Laden genullte Speicher sinkt um 8 Byte. Die Melodie liegt einmal pro Pack im RAM. Die Blackfin-Ausgabe von `dz_render` stimmt nach Umbenennung lokaler Sprungmarken mit Pack 2 überein. Der Sequencer nutzt eigene Tick-, Eingabe- und Noten-Callbacks. Der Notenempfänger kann auf dem Audio-Thread laufen. Die bisherige Messung des DSP-Kerns schließt dessen Aufwand und den des Displays aus. Beim Gerätetest zusätzlich gleichzeitige Notenwechsel am Schleifenanfang, sehr schnelle LIFT/DROP-Wechsel und REC bei hoher Last prüfen.

## Reproduzierbare Hostmessung

Der Benchmark in `field/tests/dsp.cpp` läuft mit `python field/tests/run.py ../open-field`. Getestet wurde mit GCC 14.2 und `-O2` auf Debian 13, Intel Xeon Platinum 8573C, ohne Sanitizer. Der Vergleich nutzt denselben Benchmark mit `dsp.h` aus Pack 1 (`507a7f9`) und Pack 2 im Wechsel. Die Tabelle zeigt den Median aus sieben Läufen je Version mit je 50.000 Blöcken zu 128 Frames. Ein Block entspricht 1,451 ms Audio.

Für eine gleichmäßige Dauerlast verwendet der Test die Piano-Pulsform mit dem gehaltenen Code `00099500`, Ausgang 100 und Phasenschritten ab 500.000.000 mit 2.500.000 Abstand je Stimme. Das Werks-Piano würde während der Messung ausklingen. Die CPU-Zeit stammt aus `std::clock` über die gesamte Schleife inklusive Messaufwand. Die Wandzeit mit `steady_clock` umfasst pro Block alle beteiligten Stimmen des DSP-Kerns.

| Pack | Stimmen | CPU je Stimme | CPU je Block | Wandzeit je Block, Median |
| --- | ---: | ---: | ---: | ---: |
| 1 | 1 | 588,1 ns | 588,1 ns | 476 ns |
| 2 | 1 | 531,2 ns | 531,2 ns | 434 ns |
| 1 | 6 | 595,1 ns | 3.570,7 ns | 2.890 ns |
| 2 | 6 | 520,3 ns | 3.121,5 ns | 2.507 ns |

Die Kontrollmessung mit sechs Electro-3-Stimmen und beiden LFOs ergab 2.753 bzw. 2.760 ns mediane Wandzeit pro Block. Die gemeinsam genutzte VM zeigt starke Schwankungen und einzelne Pausen länger als die Blockdauer. Die Messung umfasst weder den Gerätemixer noch die Firmware. Eine Umrechnung in Blackfin-Zyklen wäre unzuverlässig.

## Noch ausstehende Messung am Gerät

1. Gerät, Loader, Base, Pack-Hash, aktive Packs, Tape, FX und USB-Status protokollieren. Mit geringer Lautstärke und Mono beginnen. Auf PERFS die Gesamtlast verfolgen.
2. Piano, Violin und Electro 3 jeweils mit LFOs, schnellen Wiederholungen und langem Release spielen. Mono und Poly mit einer, drei und sechs gehaltenen Noten vergleichen. Siebte Note und wiederholte Akkordwechsel ergänzen.
3. Mit laufendem Tape, FX, weiteren üblichen Packs und anschließend mit aktivem USB-Audio wiederholen. Die periodischen Engine-Zeilen für Renderzahl, Mittelwert, Spitze und Überschreitungen mit der Gesamtlast abgleichen.
4. Ab Base 76 kann der globale Schutz bei acht Blöcken über 90 % in 512 Blöcken den maßgeblichen Verbraucher abschalten. Ein einzelner Render über 120.000 Zyklen kann das ebenfalls auslösen. Keine Schutzschwelle verändern. Bei Problemen zu Mono zurückkehren, Last reduzieren und die Engine erst danach auf einer unterstützten Base über PERFS wieder aktivieren.
5. Die Kostendeklaration anhand gemessener Spitzen mit Reserve nachprüfen. Bei Überlast den DSP weiter reduzieren und erneut messen. Erst bei stabiler Dauerlast ohne Abschaltungen die getestete Polyphonie als verlässlich einstufen.

[Grenzen und Schutzregeln der verwendeten Base](https://github.com/LaP0573/open-field/blob/b31dea4376602dde141de8d6001ef9d196b19e75/docs/level-9.md#the-cost-you-declare)
