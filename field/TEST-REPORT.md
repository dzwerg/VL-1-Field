# Testbericht für DZ VL1 FIELD

## Ergebnis

Blackfin-Build, Pack-Prüfung, Hosttests und der Vergleich gegen die ursprüngliche Voice sind bestanden. **Kein physischer OP-1 Field wurde angeschlossen, installiert oder getestet.** Klang und Bedienbarkeit am Gerät, dessen reale Voice-Stealing-Entscheidung, Snapshot-Dateien, Neustart und sichere Dauerpolyphonie bleiben offen.

| Merkmal | Wert |
| --- | --- |
| Datei | [dzvl1.pack](dzvl1.pack), 22.200 Byte |
| SHA-256 | `d5d39401e89fba7468d7bd32ccd03ac07271dec4222bcfe5f47955ce07124352` |
| Ziel | OP-1 Field 1.7.3+0, Format 3, Pack 1, Level 10, More 1 |
| open-field | `b31dea4376602dde141de8d6001ef9d196b19e75`, veröffentlichte Base 87 |
| open-xy | `f10f6bdc397b2766bb02ee68041687fcc478bdd1` |
| Original-DSP | `892545cfb22e7dee94358f735e5d2291f19cc2ea` |

## Build und Wiederholung

1. [Build-Anleitung](README.md#bauen) befolgen. Die Testumgebung war Debian 13 x64. Der Linux-Fetch meldete, dass für den Host kein freigegebenes Archiv vorliegt. Verwendet wurde das [Windows-x64-Archiv](https://github.com/etcetc000/open-xy/releases/download/toolchain-1/open-xy-toolchain-windows-x86_64.zip) aus dem open-xy-Profil mit geprüfter SHA-256 `6be9516300c6b43c6cb33d01cbcb867ce38e185be0c70a56b7613cdffbb6d9e8`. Wine 10 führte die Originalprogramme aus. Dafür im SDK unter `open-xy/local/toolchain/bin/` je einen ausführbaren Starter ohne Endung für `bfin-elf-g++`, `bfin-elf-as`, `bfin-elf-ld`, `bfin-elf-objcopy` und `bfin-elf-objdump` anlegen. Ein Starter kann nach Entpacken in ein separates Verzeichnis mit gesetztem `BFIN_ROOT` die Zeile `exec wine "$BFIN_ROOT/bin/$(basename "$0").exe" "$@"` nach einem Shell-Shebang verwenden. Das SDK und die Compiler-Binärdateien blieben unverändert.
2. Als Positivkontrolle ergab der Standalone-Build des SDK-Beispiels `fold` exakt die in `packs/built.json` hinterlegte SHA-256 `fa52ddd3c41fb4d04225e96d5aaf8b767e97368e56ceb0fbf6fc62ffca2722b5`. Der DZ-Build mit Blackfin GCC 8, `-mcpu=bf707 -O2`, durchlief Card-Erzeugung, `build3` und `check`. Die Wiederholung lieferte identische Bytes.
3. Im VL1-Root unter Linux `python field/tests/run.py ../open-field` ausführen. Erforderlich sind Host-G++, ASan, UBSan und i386-Ausführung, hier über `qemu-i386` im PATH. Der 32-Bit-Test ist statisch und benötigt keine 32-Bit-libc. QEMU führt ausschließlich den Hosttest aus.
4. Zum Abgleich mit dem eingecheckten Pack `cmp field/build/dzvl1.pack field/dzvl1.pack` ausführen. Im SDK liefen zusätzlich alle 27 Tests aus `python -I -m unittest discover -s tools/tests -p "test_more_values.py"` erfolgreich.

## Ergebnisse der Tests

| Bereich | Geprüft |
| --- | --- |
| Binärformat | CRC, kein Firmware-Patch, alle 11 Importe von Base 87 angeboten. Platzierung hinter der veröffentlichten Base wurde Byte für Byte mit einer neuen Blackfin-Linker-Ausgabe verglichen. |
| Bank | 18 unterschiedliche Codes. Jede JSON-Datei im Pack gefunden und die acht Reglerwerte mit der dokumentierten 0–32767-Spanne zurückgerechnet. Alle sechs Originalprogramme mit der Quelltabelle abgeglichen. Die 17 spielbaren Programme lieferten Audio. |
| DSP | Jede Ziffer 0–9 an jeder der acht Positionen, alle drei Oktaven, alle Cent- und Clock-Werte, Ausgang 0 und 100, Halten, Ausklingen und vorzeitiges Loslassen. 20.000 wechselnde Blöcke mit sechs Stimmen sowie 50.000 Benchmark-Blöcke je Laststufe. ASan und UBSan ohne Befund. |
| 32-Bit-Card | Echte Callbacks und SDK-Header. FRESH ohne Note, BEGINS, ENDS, beide gleichzeitig, Wiederverwendung des ersten von sechs Stimmenspeichern für Note sieben, Puffergrenzen, auslaufende und inaktive Stimmen sowie zu kurzer Block. |
| Bedienung und Speicher | Simulierte Encoder, Shift, Seitenwechsel, 100 Randomisierungen und Zeichenkoordinaten. Acht Regler über Testfunktionen. Der echte SDK-Code aus `build_b64_more.cpp` serialisierte vier über die Encoder veränderte Werte und las sie als `[-1,23,-8,100]` in einem anderen Slot wieder ein. Keine Firmware-Dateizugriffe. |

## Klangvergleich

`tests/reference.cpp` kompiliert die Originalklassen direkt aus `sources/`. Der Test spielt A4 mit 440 Hz, neutraler Stimmung und Velocity 1 bei 88.200 Hz über 131.072 Frames. Note-Off erfolgt nach 65.536 Frames. Die Referenz verwendet 16-fache Überabtastung sowie die beiden originalen CIIR1-Filter. Beim Port wird der feste Ausgangsfaktor zurückgerechnet. Kein zeitlicher Abgleich und keine nachträgliche Pegelanpassung pro Klang. Die normalisierte Korrelation ist das Skalarprodukt geteilt durch beide Signalnormen. NRMSE ist die Norm des Differenzsignals geteilt durch die Referenznorm.

| VL1-Programm | Code | Korrelation | NRMSE |
| --- | --- | ---: | ---: |
| Piano | 00453200 | 0,99989 | 0,01481 |
| Fantasy | 10099630 | 0,99166 | 0,12906 |
| Violin | 23099130 | 0,96739 | 0,25959 |
| Flute | 33099130 | 0,99726 | 0,07395 |
| Guitar | 41071200 | 0,99657 | 0,08273 |
| ADSR | 00000000 | beide stumm | entfällt |

Zehn zusätzliche Vergleiche mit gleicher Hüllkurve und wechselnder Wellenform lagen zwischen 0,96763 und 0,99990. Tremolo allein ergab 0,99989, beide LFOs zusammen 0,99855. Bei Electro 1 nutzt die Referenz 0,701 zur Aktivierung der Modulation. Die Clock wird im Test nach der Zeitformel vorgegeben. Die [Architektur](ARCHITECTURE.md) erklärt den Grenzfall. Für jedes hörbare Signal prüft der Test Korrelation über 0,95, weniger als 5 % RMS-Pegelabweichung und NRMSE unter 0,32.

Diese Messungen gelten für die angegebene Note und die interne Synthesestufe. Sie erlauben keine Aussage über Bitgleichheit, andere Tonlagen oder die Hörwirkung nach der Gerätehüllkurve. Für den Gerätetest zusätzlich tiefe und hohe Noten, T2-Einfluss, Pegel, schnelle Retrigger, Encodergefühl, Snapshot nach Neustart und USB-Import prüfen. Das [Lastprotokoll](DSP-PERFORMANCE.md) beschreibt den Belastungstest.
