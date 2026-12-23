# Testbericht für VL-1 Field

## Pack 8 – v1.1.0

- Blackfin build and pack check passed: 32 embedded presets, 47,376 bytes; SHA-256 `0d7c85f53be65c42d6b2fa7240c184177a9a616dc445d502c259c91c0e6dc0a0`.
- 47 generated AIFF-C presets passed ZIP integrity, chunk length, metadata and eight knob digit roundtrip checks. Physical USB import remains untested.
- All 18 prior preset codes are preserved. No engine, UI or melody source changes.

## Pack 7 – v1.0.0

- Native Blackfin build and pack validation passed; 41,836 bytes, SHA-256 `b15c4a9acaa2c5d311523474e8204d628a4e9b463a866fba735e638ff759c3f4`.
- Host UI: all 12 encoder popups, retrigger, timeout, rollover, page reset, help scope and drawing bounds passed.
- Registered IDs: `vl1field`, `vl-1-onekey`, `vl1field-rec`; 18 presets; 30,000 cycles per voice, 64 bytes per voice.
- DSP and melody logic unchanged from Pack 6. Pack 6 was accepted by the maintainer on hardware; Pack 7 has not yet been hardware-tested.


## Pack 6 – Korrektur blauer Encoder

Hardware-Rückmeldung zu Pack 5: Popup und Parameterreaktion am blauen Encoder fehlen. Ursache: Help-Taste und Encoder TURN benutzen beide Index 0. Die Help-Weiterleitung betrachtet jetzt ausschließlich Nicht-TURN-Ereignisse. Keine DSP- oder Transportänderung.

- UI-Test verwendet nun stets aktive CHECK-Prüfungen (auch bei NDEBUG). Der Test reproduziert den Fehler am ersten blauen TURN mit der unveränderten Pack-5-Quelle und besteht mit der Korrektur für alle zwölf Parameter, einschließlich Shift-Blau und Patch-Blau. Popup-Timeout, Retrigger, Help und Zeichnungsgrenzen ebenfalls bestanden. Der vorige Pack-5-Test hatte den Fehler nicht erkannt.
- Blackfin-Build und Pack-Prüfung mit demselben lokalen SDK und derselben Toolchain wie Pack 5 bestanden. 41.756 Byte, SHA-256 `85e9baa94ef5667d51b1d02860d29fca999db784616ff0f6538c0816e4f8b167`. Alle 16 Symbolimporte und das Ziel-OS unverändert.
- Hardwaretest des korrigierten Packs steht aus.

## Pack 5 – Vollbild-LCD, Parameter-Popup und Help

- Blackfin-Build unter Windows (lokales open-field SDK `0b68742684577bb3079f52a936a1e540cb945b2f`, Base 79; originaler Blackfin-Compiler); Tabellen mit Zig C++ 0.14.1 erzeugt. Pack-Formatprüfung und Relokationskontrolle bestanden.
- `dzvl1.pack`: 41.824 Byte, SHA-256 `e24bd8838dfb538c190e8f3ba56ad3b97a643f0314d94bcf6063072755811392`.
- Ziel-OS-Hash und alle 16 Symbolimporte identisch mit Pack 4. Alle 18 eingebetteten Presets und 19 als zusammenhängende Arrays vorhandenen DSP-Tabellen byteidentisch. Die unbenutzte Factory-Code-Tabelle ist nicht als zusammenhängendes Array enthalten. `dsp.h`, `melody.h` und `dz_render` sind unverändert.
- Neues `tests/ui.cpp`: 12 Encoder-Popups, Anzeige an Wertebegrenzungen, Retrigger, Ablauf bei 1500 ms, Zeitüberlauf, Seitenwechsel, Help-Taste auf eigener Synth- und Sequencer-Seite und Zeichengrenzen bestanden (Host mit SDK-API-Mocks; keine Hardwareanzeige).
- Die vollständigen Linux-DSP-/Sequencer-Regressionstests und der erneute Build mit Base 87/88 wurden für Pack 5 nicht ausgeführt. Gerätetest weiterhin offen. Die Ergebnisse darunter dokumentieren Pack 4 und frühere Stände.

## Historische Ergebnisse (Pack 4 und früher)

## Ergebnis

Blackfin-Build, Pack-Prüfung, Hosttests und der Vergleich gegen die ursprüngliche Voice sind bestanden. Der Hardwaretest des Nutzers mit Pack 1 ergab ein Quietschen bei hohen Piano-Noten. **Pack 4 wurde nur am Rechner geprüft.** Klang und Bedienbarkeit dieser Version am Gerät, dessen reale Voice-Stealing-Entscheidung, Snapshot-Dateien, Neustart und sichere Dauerpolyphonie bleiben offen.

| Merkmal | Wert |
| --- | --- |
| Datei | [dzvl1.pack](dzvl1.pack), 39.772 Byte |
| SHA-256 | `9bc4cf0faa15a8a7abe0ea02ee04090018d17a731e97203a665e20bbebaae886` |
| Ziel | OP-1 Field 1.7.3+0, Format 3, Pack 4, Level 10, More 1 |
| open-field | `b31dea4376602dde141de8d6001ef9d196b19e75`, Base 87 |
| Zweiter Build | open-field `f48a45de6170eb35a0a2bc0e57413b5c25065ba5`, Base 88 |
| open-xy | `f10f6bdc397b2766bb02ee68041687fcc478bdd1` |
| Original-DSP | `892545cfb22e7dee94358f735e5d2291f19cc2ea` |

## Build und Wiederholung

1. [Build-Anleitung](README.md#bauen) befolgen. Die Testumgebung war Debian 13 x64. Der Linux-Fetch meldete, dass für den Host kein freigegebenes Archiv vorliegt. Verwendet wurde das [Windows-x64-Archiv](https://github.com/etcetc000/open-xy/releases/download/toolchain-1/open-xy-toolchain-windows-x86_64.zip) aus dem open-xy-Profil mit geprüfter SHA-256 `6be9516300c6b43c6cb33d01cbcb867ce38e185be0c70a56b7613cdffbb6d9e8`. Wine 10 führte die Originalprogramme aus. Dafür im SDK unter `open-xy/local/toolchain/bin/` je einen ausführbaren Starter ohne Endung für `bfin-elf-g++`, `bfin-elf-as`, `bfin-elf-ld`, `bfin-elf-objcopy` und `bfin-elf-objdump` anlegen. Ein Starter kann nach Entpacken in ein separates Verzeichnis mit gesetztem `BFIN_ROOT` die Zeile `exec wine "$BFIN_ROOT/bin/$(basename "$0").exe" "$@"` nach einem Shell-Shebang verwenden. Das SDK und die Compiler-Binärdateien blieben unverändert.
2. Als Positivkontrolle ergab der Standalone-Build des SDK-Beispiels `fold` exakt die in `packs/built.json` hinterlegte SHA-256 `fa52ddd3c41fb4d04225e96d5aaf8b767e97368e56ceb0fbf6fc62ffca2722b5`. Der DZ-Build mit Blackfin GCC 8, `-mcpu=bf707 -O2`, durchlief Card-Erzeugung, `build3` und `check`. Die Wiederholung lieferte identische Bytes.
3. Im VL1-Root unter Linux `python field/tests/run.py ../open-field` ausführen. Erforderlich sind NumPy, Host-G++, ASan, UBSan und i386-Ausführung, hier über `qemu-i386` im PATH. Der 32-Bit-Test ist statisch und benötigt keine 32-Bit-libc. QEMU führt ausschließlich den Hosttest aus.
4. Zum Abgleich mit dem eingecheckten Pack `cmp field/build/dzvl1.pack field/dzvl1.pack` ausführen. Im SDK liefen zusätzlich alle 27 Tests aus `python -I -m unittest discover -s tools/tests -p "test_more_values.py"` erfolgreich.

## Ergebnisse der Tests

| Bereich | Geprüft |
| --- | --- |
| Binärformat | CRC, kein Firmware-Patch, alle 16 Importe von Base 87 und 88 angeboten. Platzierung hinter der veröffentlichten Base wurde Byte für Byte mit einer neuen Blackfin-Linker-Ausgabe verglichen. |
| Bank | 18 unterschiedliche Codes. Jede JSON-Datei im Pack gefunden und die acht Reglerwerte mit der dokumentierten 0–32767-Spanne zurückgerechnet. Alle sechs Originalprogramme mit der Quelltabelle abgeglichen. Die 17 spielbaren Programme lieferten Audio. |
| DSP | Jede Ziffer 0–9 an jeder der acht Positionen, alle drei Oktaven, alle Cent- und Clock-Werte, Ausgang 0 und 100, Halten, Ausklingen und vorzeitiges Loslassen. 20.000 wechselnde Blöcke mit sechs Stimmen sowie 50.000 Benchmark-Blöcke je Laststufe. ASan und UBSan ohne Befund. |
| 32-Bit-Card | Echte Callbacks und SDK-Header. FRESH ohne Note, BEGINS, ENDS, beide gleichzeitig, Wiederverwendung des ersten von sechs Stimmenspeichern für Note sieben, Puffergrenzen, auslaufende und inaktive Stimmen sowie zu kurzer Block. |
| Bedienung und Speicher | Simulierte Encoder, Shift, Seitenwechsel, 100 Randomisierungen und Zeichenkoordinaten. Acht Regler über Testfunktionen. Der echte SDK-Code aus `build_b64_more.cpp` serialisierte vier über die Encoder veränderte Werte und las sie als `[-1,23,-8,100]` in einem anderen Slot wieder ein. Keine Firmware-Dateizugriffe. |

## WP9 mit Pack 4

Die Builds mit den beiden oben genannten SDK-Ständen erzeugten identische Pack-Dateien. Die drei registrierten Komponenten sind die Engine `dzvl1`, der Synth-Sequencer `vl1-keys` und der Notenempfänger `vl1-rec`. Das Rezept behält 30.000 Zyklen und 64 Byte je Stimme bei. Die Schutzmechanismen der Base sind unverändert.

### Wiederholung unter Linux

Nach dem Build zusätzlich `python field/tests/run.py ../open-field --transport` ausführen. Für den erweiterten Test muss der Compiler statische i386-Programme mit C++-Standardbibliothek bauen können, etwa mit `g++-multilib`. Über `CXX32` kann ein eigener Compilerpfad angegeben werden. Der Test erzeugt unter `field/build/` sechs PPM-Bilder mit dem SDK-Zeichencode. [Sequencer-Seite](tests/sequencer.png) und [T1 bei Wiedergabe](tests/lcd.png).

| Prüfung | Ergebnis |
| --- | --- |
| Sequencer | Die vom Pack-Tool generierte Card wurde mit `engine.cpp`, `build_r6_seq.cpp`, `seq_sim_r5.h` und `build_r6b_paint.cpp` als i386-Programm getestet. Die SDK-Simulation protokolliert die an das Instrument übergebenen Noten. Keine vom SDK verweigerten Aufrufe. |
| REC und PLAY | Zwei Ticks Vorlauf, Töne mit drei und vier Ticks Länge, zwei Ticks Pause, unterschiedliche Anschlagstärken, STOP bei noch gehaltener Note, Schleifenanfang, überlappende Noten, MIDI 0 und 127, leerer Speicher und Grenze von 100 Noten geprüft. |
| LIFT und DROP | Gemeinsame Schrittfolge, erneuter Druck derselben Taste, Halten über 120 Ticks, Übergabe bei überlappenden Tasten, spätes Loslassen und Umlauf zum ersten Ton geprüft. |
| Andere Synths | Aufnahme auf einer simulierten eingebauten Synth-Seite ohne vorherigen Aufruf von `dz_shown` und mit `mine=0`. PLAY auf der Sequencer-Seite gestartet. Die vom SDK weitergereichten Noten 60 und 67 wurden per Testadapter an die echte SDK-Beispielengine `fold` übergeben. Beide ergaben Audiodaten. Die Firmware-Stimmenverteilung und Tonhöhenumrechnung übernimmt der Adapter. |
| Wechsel und Freigabe | Wechsel der Synth-Seite bei gehaltener Note, Soundtasten, Shift + T1, Slotwechsel ohne Taste, Tape, verspätetes Loslassen und RUN_STOP geprüft. Die erwarteten Note-Offs kamen an. One-Key-Position und Aufnahme blieben beim Klangwechsel erhalten. |
| Tastenbereich | Die fünf Tasten blieben in Modi 1–6, auf fremder Sequencer-Seite, mit Shift und bei ausgeschaltetem Sequencer frei. Die eigene Sequencer-Seite im Modus 7 nahm REC, PLAY, STOP, LIFT und DROP an. Fremde Encoder blieben frei. |
| Belastung | `tests/melody.cpp` prüft unter ASan und UBSan sechs überlappende Noten plus siebte Note, 70.000 Wiederholungen derselben Tonhöhe und 200.000 wechselnde Eingaben und Ticks. Keine offenen Noten nach STOP. |
| DSP | `dsp.h`, `tables.cpp`, die Werksbank und der Quelltext von `dz_render` sind gegenüber `56819f5` unverändert. Auch die erzeugten Blackfin-Instruktionen von `dz_render` stimmen nach Vereinheitlichung der lokalen Sprungmarken überein. Alle 128 Noten bestanden erneut. Die Messdatei `piano.csv` ließ sich bytegleich reproduzieren. Alle 18 eingebetteten Preset-JSONs und der normalisierte Blackfin-Code von `dz_render` wurden zusätzlich mit Pack 3 (`a0471f6`) verglichen und stimmen überein. |

Der Hosttest speist Tasten und Noten als API-Ereignisse ein. Physische Taster, das Verhalten der eingebauten Synths und sämtlicher Drittanbieter-Packs, Timing unter Systemlast, freie Notenempfängerplätze und der tatsächliche Tape-Transport sind damit nicht geprüft.

### Offener Gerätetest

1. Tape sichern. Mit niedriger Lautstärke und einem eingebauten Synth beginnen. `vl1-keys` einschalten und **STOP** auf der Sequencer-Seite prüfen. REC, zwei Noten mit Pause und STOP spielen. Das Tape soll stillstehen.
2. Mit PLAY zwei Durchläufe abhören. Mit STOP beenden und mit LIFT und DROP im Wechsel weiterspielen. Tasten überlappen lassen und die ältere Taste zuerst loslassen. Die neuere Note soll weiterklingen.
3. Bei laufender Wiedergabe T2 wählen und prüfen, dass der Loop weiterläuft. Während einer gehaltenen One-Key-Note auf einen anderen Sound wechseln. Die Note soll ausklingen, der nächste Druck die nächste Note auf dem neuen Klang spielen. Mit `dzvl1` und einem weiteren open-field-Synth wiederholen. Danach zu Tape wechseln und die normalen Tastenfunktionen prüfen. Auch mit externer Clock testen.
4. Hohe Piano-Noten abhören und die reale Last nach dem [Messprotokoll](DSP-PERFORMANCE.md) prüfen.

## Piano über den gesamten MIDI-Bereich

Bei MIDI 127 war in Pack 1 ein Ton um 786 Hz fast so laut wie der Grundton von 12.543,85 Hz. Das passt zum Aliasing der 14. Harmonischen. Bei zwei gleichmäßig verteilten Gate-Abfragen je Frame ergibt sich eine Abtastrate von 176.400 Hz. Die Differenz zu 14 × 12.543,85 Hz beträgt rund 786 Hz. Die Mittelung zweier Werte unterdrückt diese Komponente kaum. Sie liegt im Durchlassbereich der Ausgangsfilter, während der 800-Hz-Tiefpass den hoch liegenden Grundton stark dämpft. Die Referenz arbeitet mit 16-facher Überabtastung und Biquad vor der Mittelung. Der Befund erklärt das gemeldete Geräusch plausibel. Eine Geräteaufnahme zum direkten Abgleich liegt nicht vor.

Pack 2 [begrenzt die Obertöne an der Quelle](ARCHITECTURE.md#bandbegrenzung-der-piano-pulsform-ab-pack-2). Beide Ausgangsfilter bleiben unverändert. Die Tabelle zeigt für jede Beispielnote die stärkste Linie von Pack 1 zwischen 150 Hz und 90 % des Grundtons. Alle drei Pegel beziehen sich auf dieselbe FFT-Frequenz und jeweils auf den eigenen Grundton.

| MIDI | Frequenz | Emulator | Pack 1 | Pack 2 |
| ---: | ---: | ---: | ---: | ---: |
| 105 | 399,71 Hz | −81,92 dBc | −19,84 dBc | −74,96 dBc |
| 120 | 588,13 Hz | −74,15 dBc | −6,94 dBc | −89,74 dBc |
| 127 | 785,96 Hz | −61,24 dBc | −0,05 dBc | −74,50 dBc |

Die stärkste verbleibende Linie im Suchbereich bei MIDI 127 liegt bei −44,26 dBc. Der mittlere relative Fehler des Betragsspektrums für MIDI 96–127 sinkt von **18,52 % auf 2,44 %**. Für 50 der 51 Noten ab MIDI 77 sinkt der Fehler. Bei MIDI 79 steigt er von 1,23 % auf 1,46 %. Die verglichenen Ausgabewerte für MIDI 0–76 sind zwischen beiden Packs identisch.

![Fehler je Note und Spektrum bei MIDI 127](tests/piano.png)

[Messwerte aller 128 Noten](tests/piano.csv) · [Zeitmessungen](DSP-PERFORMANCE.md)

### Messverfahren und Grenzen

- `tests/spectrum.cpp` spielt für jede Note das Werks-Piano `00453200` bei neutraler Stimmung ab dem Anschlag über 65.536 Frames mit 88.200 Hz. Referenz sind `CVoice::Clock` und die zwei originalen CIIR1-Filter. Beim Port wird der konstante Ausgangsfaktor zurückgerechnet. Der Vergleich endet vor T2 und Gerätemixer.
- `tests/spectrum.py` berechnet nach einem Hann-Fenster die L2-Norm der Differenz beider Betragsspektren von 20 Hz bis 20 kHz, geteilt durch die Referenznorm. Bei den tiefsten Noten liegt der Grundton außerhalb dieses Auswertungsbands. Die separate Grundtonmessung erfasst stets das Maximum innerhalb von ±3 Hz um die Sollfrequenz.
- Pro Note muss die Grundtonabweichung unter 0,3 dB bleiben. Der relative Spektralfehler muss unter 25 % bis MIDI 76 und unter 8 % ab MIDI 77 liegen. Ab MIDI 77 muss jede Linie im genannten Suchbereich unter −40 dBc bleiben.
- Der Phasenschritt beträgt gerundet `2^32 × f / 88200`. Die vorzeichenlose 32-Bit-Phase wurde nach jedem Block gegen die Sollphase modulo 2³² geprüft. `tests/dsp.cpp` prüft zusätzlich Bandgrenzen, Phasenumbruch, alle drei Oktaven und ±50 Cent mit beiden LFOs für Piano und Electro 1. Keine unerwartete Phasenabweichung oder vorzeichenbehaftete Festkommaüberläufe in den geprüften Fällen.

Der normale Testlauf prüft den unveränderten DSP aus Pack 2 gegen die Originalengine. Für den zusätzlichen Vorher-Nachher-Vergleich nach dem Build im Repository-Root ausführen. Die gemeinsame Testumgebung nutzt für beide Versionen dieselben ursprünglichen Puls- und Parametertabellen.

```sh
mkdir -p field/build/v1
git show 507a7f9:field/dsp.h > field/build/v1/dsp.h
python field/tests/spectrum.py --baseline field/build/v1
cmp field/build/piano.csv field/tests/piano.csv
```

## Klangvergleich bei A4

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
