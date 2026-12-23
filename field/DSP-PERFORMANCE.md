# DSP-Aufwand und Lastgrenzen

**Es gibt noch keine Blackfin-Zyklusmessung auf einem OP-1 Field.** Ein Absinken unter die Echtzeitgrenze und die Meldung „SOUND BUDGET FULL“ lassen sich am Rechner nicht ausschließen. Alle Bankeinträge starten in Mono. Poly ist ein optionaler Versuch über T2.

## Aufwand im Callback

- Pro Stimme reserviert die Base vorab 64 Byte, also 384 Byte für sechs Stimmen. Die statischen Tabellen teilen sich alle Stimmen. Das Pack belegt 19.748 Byte für Code und Daten sowie 120 Byte BSS. Die Dateigröße enthält zusätzlich Header und Relokationsdaten.
- Keine Allokation, Betriebssystemaufrufe, Logs, Dateizugriffe, Sperren, Gleitkommaoperationen oder variablen Divisionen in `dz_render`. Das erzeugte Blackfin-Assembly hat dort keinen Funktionsaufruf. Der Prolog sichert acht Wörter und reserviert weitere 52 Byte, zusammen 84 Byte bei einer API-Grenze von 1024 Byte.
- Idle schreibt den Nullpuffer vor der Parametervorbereitung. Die innere Schleife führt zwei binäre Gate-Abfragen, eine RC-Aktualisierung, eine Kennlinienabfrage und die beiden rekursiven Filter aus. Inaktive LFOs entfallen. Electro teilt ein Steuerintervall am Oktavwechsel. Die Audioausgabe ist Q1.31.
- Die Card deklariert vorläufig 30.000 Zyklen pro Stimme. Sechs Aufrufe entsprächen bei diesem Ansatz 180.000 Zyklen. Das ist eine Planungsgröße. Die tatsächliche Laufzeit hängt unter anderem von Cache, Unterbrechungen, weiteren Packs, Tape und USB ab.

## Reproduzierbare Hostmessung

`python field/tests/run.py ../open-field` nach dem Build. Debian 13, Intel Xeon Platinum 8573C, GCC 14.2, `-O2`, ohne Sanitizer. 50.000 Blöcke je Reihe, 128 Frames, Zustände fortlaufend. Aktiver Fall mit Electro 3, Sustain 9/9, Vibrato 9, Tremolo 1, hoher Clock und sechs verschiedenen Tonhöhen. Ein Block entspricht 1,451 ms Audio. CPU-Zeit mit `std::clock` über die gesamte Schleife inklusive Messaufwand. Die Wandzeit mit `steady_clock` umfasst pro Block alle beteiligten Stimmen des DSP-Kerns.

| Stimmen | CPU je Stimme | CPU je Block | Wandzeit Median | p99 | Maximum |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 inaktiv | 74,8 ns | 74,8 ns | 41 ns | 45 ns | 99.240 ns |
| 1 aktiv | 672,8 ns | 672,8 ns | 479 ns | 628 ns | 1.025.588 ns |
| 6 aktiv | 627,7 ns | 3.766,3 ns | 2.753 ns | 18.579 ns | 1.096.994 ns |

Das sind Werte eines einzelnen Laufs auf einer gemeinsam genutzten VM. Die Spitzen enthalten Scheduling-Pausen. Ein früherer Lauf überschritt mit 3,67 ms Wandzeit die Blockdauer. Die Messung umfasst weder den Gerätemixer noch die Firmware. Eine Umrechnung dieser Werte in Blackfin-Zyklen wäre unzuverlässig.

## Noch ausstehende Messung am Gerät

1. Gerät, Loader, Base, Pack-Hash, aktive Packs, Tape, FX und USB-Status protokollieren. Mit geringer Lautstärke und Mono beginnen. Auf PERFS die Gesamtlast verfolgen.
2. Piano, Violin und Electro 3 jeweils mit LFOs, schnellen Wiederholungen und langem Release spielen. Mono und Poly mit einer, drei und sechs gehaltenen Noten vergleichen. Siebte Note und wiederholte Akkordwechsel ergänzen.
3. Mit laufendem Tape, FX, weiteren üblichen Packs und anschließend mit aktivem USB-Audio wiederholen. Die periodischen Engine-Zeilen für Renderzahl, Mittelwert, Spitze und Überschreitungen mit der Gesamtlast abgleichen.
4. Ab Base 76 kann der globale Schutz bei acht Blöcken über 90 % in 512 Blöcken den maßgeblichen Verbraucher abschalten. Ein einzelner Render über 120.000 Zyklen kann das ebenfalls auslösen. Keine Schutzschwelle verändern. Bei Problemen zu Mono zurückkehren, Last reduzieren und die Engine erst danach auf einer unterstützten Base über PERFS wieder aktivieren.
5. Die Kostendeklaration anhand gemessener Spitzen mit Reserve nachprüfen. Bei Überlast den DSP weiter reduzieren und erneut messen. Erst bei stabiler Dauerlast ohne Abschaltungen die getestete Polyphonie als verlässlich einstufen.

[Grenzen und Schutzregeln der verwendeten Base](https://github.com/LaP0573/open-field/blob/b31dea4376602dde141de8d6001ef9d196b19e75/docs/level-9.md#the-cost-you-declare)
