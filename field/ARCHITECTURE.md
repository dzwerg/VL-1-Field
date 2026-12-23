# Architektur und Quellenauswertung

## Systemgrenze

`field/engine.cpp` ist der einzige für Blackfin kompilierte C++-Übersetzungsbaustein. Dazu kommt die von open-field erzeugte Card-Assembly. Die Card registriert einen Synth (Level 10, Mono-Ausgabekanal pro Stimme), den Synth-Sequencer `vl-1-onekey` und den Notenempfänger `vl1field-rec`. Sie importiert die Erweiterung `op1f_more_1`. Das Pack installiert keine Firmware-Patches und enthält keine Firmwaredaten. Der Host benötigt beim Bauen keinen DPF-Checkout.

Der Fork und [linuxmao-org/VL1-emulator](https://github.com/linuxmao-org/VL1-emulator/tree/892545cfb22e7dee94358f735e5d2291f19cc2ea) standen bei der Analyse beide auf `892545cfb22e7dee94358f735e5d2291f19cc2ea`. Die ursprünglichen DSP-Dateien bleiben für den Vergleich erhalten. Desktop-Audioanbindung, Desktop-UI, Rechner, Rhythmus und der ursprüngliche Sequencer entfallen im Pack.

## Signalweg

| Original unter `sources/` | Umsetzung |
| --- | --- |
| `Wave.cpp`, `WaveSet.cpp`, `VL1Defs.h` | `tables.cpp` ruft auf dem Build-Rechner das originale `CWave::Create` auf. Sieben periodische binäre Pulsfolgen mit je 32 × 16 Stützstellen und die originalen Tonhöhenfaktoren werden zu konstanten Tabellen. |
| `Voice.cpp`, `VoiceManager.cpp`, `Clock.cpp` | 32-Bit-Phase aus dem Block-Schritt, inklusive Glide und Bend. Fantasy verdoppelt die Frequenz, beide Gitarren und Horn halbieren sie. Electro 1–3 verwenden Piano, Fantasy und Violin mit abwechselnd ganzem und halbem Schritt. |
| `ADSR.cpp`, `LineInTime.cpp` | Die 15 Pegel und die Zeiten stammen aus `VL1Defs.h`. Ein Restakkumulator quantisiert die Steigung. Die Zeitbasis beträgt 2400 / 200000 Sekunden, hier auf 1059 Frames pro Tick gerundet. Das Gate merkt ein Loslassen während der Attack für die anschließende Release-Phase vor. |
| `LFO.cpp`, `Voice.cpp` | Ziffer 0 deaktiviert die jeweilige Modulation. Vibrato integriert die ursprüngliche Kosinusänderung analytisch als Sinusabweichung des Schritts. Die Rate beträgt 15 / Ziffer Hz. Tremolo moduliert vor der Diode mit (1 + cos) / 2 bei 35 / Ziffer Hz. |
| `EnvelopeShaper.cpp` | Die interne VL1-Hüllkurve steuert die Aufladung über eine 0,6-V-Diode. Das Modell nutzt 3,3 µF, 600 Ω und 33 kΩ. Die gemessene quadratische Kennlinie ist auf 1024 Stützstellen vorberechnet. Der Oszillator schaltet den geformten Pegel. |
| `Filters.cpp`, `plugin/PluginVL1.cpp` | Ein 800-Hz-Tiefpass, gefolgt von der Subtraktion seines 65-Hz-Tiefpassanteils, bildet die Ausgangsfärbung vor dem nativen Mixer nach. |
| `VL1Program.h`, `plugin/SharedVL1.cpp`, `PluginVL1::MemorizeAdsrPresetFromCalculator` | Die acht Dezimalstellen werden direkt editiert. `bank.json` hält sie als Zeichenketten. Der Test prüft die ersten sechs Codes gegen `gVL1Preset`. |

### Bewusste Unterschiede

Die Desktop-Voice interpoliert mit 16-facher Überabtastung und filtert die Teilsamples mit einem Biquad. Für die meisten Wellenformen wertet der Port pro Frame zwei Pulszustände aus und gewichtet die Kondensatorladung entsprechend. Die RC-Stufe und beide Ausgangsfilter laufen einmal je Frame. Der separate Oversampling-Biquad entfällt. Modulatoren und Pegel werden spätestens alle 16 Frames aktualisiert. Die Vibratotiefe bezieht sich auf den Testbetrieb der Original-Voice mit 88,2 kHz und Faktor 16.

### Bandbegrenzung der Piano-Pulsform ab Pack 2

Ab 689,0625 Hz (bei neutraler Stimmung ab MIDI 77) nutzt die Piano-Pulsform einschließlich Electro 1 einen bandbegrenzten Oszillator. Die Auswahl folgt dem tatsächlichen Phasenschritt nach Oktavwahl, Stimmung und Modulation. Die Phase läuft ohne Neustart weiter. Tiefere Piano-Töne sowie alle anderen Pulsformen behalten den bisherigen Signalweg.

- Beim Build prüft `tables.cpp` am Original die Pulsbreite von 352/512. Für das Audio-Gate zählt wegen der linearen Interpolation der Original-Voice schon die vorangehende Tabellenzelle mit. Die Fourierreihe verwendet dafür 353/512.
- Die oberen acht Bits des Phasenschritts liefern den Index `i`. Für die Obergrenze des jeweiligen Frequenzintervalls sind höchstens `floor(64 / (i + 1))` Harmonische zulässig. So liegen die synthetisierten Teiltöne unter 22,05 kHz. Bei noch höherem Grundton bleibt nur der Gleichanteil. Die 14 Tabellen enthalten je 256 Q14-Werte und einen wiederholten Endpunkt für lineare Interpolation. Die Bandwahl erfordert im Callback keine Division.
- Eine zweite harte Pulsabtastung im Ladepfad würde Störtöne erneut einprägen. Deshalb basiert die RC-Rampe je Steuerintervall auf der mittleren Einschaltdauer von 352/512 und vorberechneten Exponentialkoeffizienten für 1–16 Frames. Kennlinie und Ausgangsfilter bleiben erhalten.

Die Näherung verändert hohe Obertöne und den schnellen Ladeverlauf. Bei Tonhöhenänderungen über eine Bandgrenze kann die Zahl der Obertöne sprunghaft wechseln. Den Vergleich für gehaltene Einzeltöne dokumentiert der [Testbericht](TEST-REPORT.md#piano-über-den-gesamten-midi-bereich).

### Parameter und Clock

Die Codes verwenden die historischen Zehntelwerte der Tabelle direkt. Beim Desktop-Plugin kann die Umrechnung von normalisierten Werten über gerundete Hostparameter zu anderen Zwischenwerten führen. Bei exakt 0,7 verfehlt das strikte `> 0.7f` in `Voice.cpp` die erste Electro-Variante. Hier schaltet bereits Ziffer 7 den Effekt ein. Die Electro-Uhr startet pro Note, während die Desktop-Uhr global weiterläuft. Wie bei der Initialisierung des Managers kommt der erste Wechsel nach einem Tick, danach alle acht Ticks. Deren Dauer folgt `CClock::SetTempo` mit Standardwert 4. PATCH bietet bewusst eine um die Mittelstellung zentrierte Feinstimmung in Cent.

## Stimmen und Bedienung

Die [open-field-Engine-API](https://github.com/LaP0573/open-field/blob/b31dea4376602dde141de8d6001ef9d196b19e75/docs/level-9.md) liefert 128 Frames bei 88,2 kHz je Stimme. `dz_render` verarbeitet zuerst FRESH, dann BEGINS und ENDS. FRESH verwirft den alten Zustand. Ohne Anschlag bleibt der Puffer still. Bei laufender Stimme startet BEGINS die Hüllkurve und LFOs neu, behält aber Phase und Kondensator wie die Original-Voice. Das gilt auch bei Wiederverwendung einer Stimme. Die API liefert dafür kein eigenes Stealing-Flag. Eine schnell freigegebene Taste kann beide Ereignisse im selben Block liefern.

Die Firmware entscheidet über Mono, Legato und die Vergabe der bis zu sechs Stimmen. Sie übernimmt Velocity, Pan, Mischung und ihre eigene T2-Amplitudenhüllkurve. Die interne VL1-Steuerung ist für den nichtlinearen Klangverlauf nötig. Sie steuert den Eingang des RC-Modells. Die Werksbank verwendet T2 mit schnellem Attack, maximalem Sustain, langem Ausklang und Mono. Ein kurzer T2-Release kann die interne Release-Phase hörbar abschneiden.

Als Referenz dienten Rezept, Eingabe, Display und Zusatzspeicher von [analogBEAST-field experimental-v1.3](https://github.com/dzwerg/analogBEAST-field/tree/dd6cdc1de329f50190b910adbcdaa527dc46898a/analogbeast_field). Das Vierer-Raster, der rote Seitenwechsel und die Aufteilung von Eingabe und Frame folgen diesem Bedienmuster. Eigene Zähler sammeln Encoder-Ereignisse. Nur der Frame-Callback schreibt Parameter und zeichnet die T1-Seite auf 480 × 224 Pixel. Die Pulsanzeige zeigt die Grundform. Die acht Ziffern kommen aus `op1f_param_heard`.

## Universeller Sequencer in Pack 4

Die [Level-5-API](https://github.com/LaP0573/open-field/blob/f48a45de6170eb35a0a2bc0e57413b5c25065ba5/docs/level-5.md) erlaubt `op1f_note_on/off` für das aktuell gewählte Instrument nur aus den zugelassenen Callbacks einer Card mit dem dort gewählten Sequencer. Deshalb enthält dieselbe Card einen Synth-Sequencer. Die Engine bleibt an Index 0, der Sequencer steht an Index 1 und der Notenempfänger an Index 2. Die Auswahl erfolgt am Gerät. Das Pack ersetzt keinen anderen Sequencer automatisch.

- `dz_hear` hört bei REC ausschließlich Noten des Synth-Hosts. Die Klaviatur bleibt beim Instrument. Der Empfänger gibt selbst keine Noten aus. Die Base hat Platz für acht Notenempfänger und 16 zusätzliche Sequencer. Bei fehlender Registrierung das Startprotokoll prüfen.
- `melody.h` hält 100 Einträge mit Tonhöhe, Velocity, Start, Ende und einer von sechs Zuordnungen für überlappende Noten. Der siebte gleichzeitige Anschlag beendet den ältesten offenen Eintrag. Gleiche Tonhöhe schließt den vorigen Eintrag ab. Die kleinste Dauer beträgt einen Tick. Pro Tick verarbeitet PLAY bis zu sechs Anschläge. Schnellere Folgen innerhalb eines einzelnen Ticks können zusammenfallen.
- `dz_tick` folgt den 96 Impulsen je Viertelnote der Base. Die Schleifenlänge ergibt sich aus der Aufnahme bis STOP einschließlich offener Noten. LIFT und DROP starten die Note direkt aus `dz_input`. Das Ende gehört der Taste, die die aktuelle Note gestartet hat. Jeder Anschlag erhält eine eigene Kennung für Wiederholungen derselben Tonhöhe.
- `op1f_mask` schützt kurze Zustandsänderungen. Die Ausgabe gleicht angeforderte und gesendete Noten ab, zuerst alle fälligen Note-Offs. Sie ruft die Base außerhalb der Sperre und nur aus Input oder Tick mit `OP1F_NOTE_NO_MIDI` auf. Bei RUN_STOP beendet die Base ihre noch offenen Noten. Gleichzeitiges manuelles Spielen derselben Tonhöhe kann sich wegen der Zuordnung nach Tonhöhe auf die Wiedergabe auswirken.
- Die Basis für die Belegung sind [Op1fInput, Op1fKindHead und Op1fSequencer](https://github.com/LaP0573/open-field/blob/f48a45de6170eb35a0a2bc0e57413b5c25065ba5/module/build_r6e_card.h), die [Tastenliste](https://github.com/LaP0573/open-field/blob/f48a45de6170eb35a0a2bc0e57413b5c25065ba5/docs/base.md) und der Abgleich der Nummern mit [op1emu](https://github.com/atticusmas/op1emu/blob/e6994c87f0b3585e68badab5ea9ba60f545893b9/web/keymap.json). LIFT/DROP sind 10/11, REC/PLAY/STOP sind 33/34/35. Im Synth-Modus 0 benötigt der Transport kein `mine` und keine aktive DZ-Engine. Im gemeinsamen Sequencer-Modus 7 müssen die eigene Seite sichtbar und der Host Synth sein. `dz_run` und die Ticks des Synth-Hosts melden die Aktivierung. RUN_STOP gibt die Belegung frei. Die Encoder und der Randomizer bleiben auf die eigene T1-Seite beschränkt.
- Die Base liefert Tasten zuerst der sichtbaren Seite. Hat ein anderes Pack eine Taste bereits übernommen, kommt deren Down nicht bei diesem Sequencer an. Die eigene Sequencer-Seite hat im Modus 7 Vorrang. Die Anzeige zeichnet pro Anschlag eine Tonhöhe und markiert die Position im aktuellen 16er-Fenster. Tonhöhen außerhalb des darstellbaren Bereichs werden nur für die Grafik begrenzt.
- Vor der Weitergabe von Soundtasten, Shift + T1 und Modustasten sendet der Input-Callback ausstehende Note-Offs. Der Speicher bleibt erhalten. Bei einem Klangwechsel bleibt auch die manuelle Schrittposition erhalten. Beim Blättern zwischen Synth-Seiten läuft der Transport weiter.
- Der Frame-Callback liest zusätzlich `op1f_extra_state()->live`. Die Base aktualisiert diesen Slot auch ohne Anmeldung zusätzlicher Stimmen. Damit werden Slotwechsel ohne Tastendruck erfasst. `shown` und `frame` dürfen keine Noten senden. Bei einem nur im Frame erkannten Wechsel gibt der nächste Tick oder eine geeignete Eingabe die Noten frei. Bei stehender externer Uhr kann das bis zur nächsten Eingabe dauern. Ein programmgesteuerter Wechsel innerhalb desselben Slots ohne Tastendruck oder RUN_STOP ist an der Slotnummer allein nicht erkennbar.
- `lcd.h` zeichnet mit den RGB565-Helfern der Base. Die kleinen Siebensegmentziffern zeigen die acht aktuell hörbaren Werte. Der Melodiespeicher ist statisch und getrennt vom DSP und vom Presetformat.

## Preset-Vertrag

Die ersten acht Werte sind native `knobs` in der Reihenfolge des VL1-Codes. Die Base speichert den Träger `dsynth` mit `op1f_engine` gleich `vl1field`. Bei der Erzeugung sind die Reglerwörter auf 0…32767 skaliert. Das Feld `adsr` der JSON-Datei gehört zum OP-1 und steuert unter anderem den Spielmodus. Die acht VL1-Ziffern liegen separat.

Anstelle des älteren eigenen `keeps`-Formats der Referenz nutzt die Card die [More-API](https://github.com/LaP0573/open-field/blob/b31dea4376602dde141de8d6001ef9d196b19e75/docs/more-values.md). Die Reihenfolge Oktave, Cent, Clock und Ausgang ist dauerhaft festgelegt. Neue Werte dürfen nur hinten angehängt werden. Ein gespeicherter Ausschnitt kann so aussehen.

```json
{"op1f_engine":"vl1field","op1f_more":{"engine":{"name":"vl1field","values":[-1,23,-8,100]}}}
```

Die eingebetteten Werks-JSONs verwenden die vom Pack-Tool erlaubten Soundfelder. Die vier Zusatzwerte kommen beim Erstladen aus dem Rezept. Sobald ein Sound gespeichert wird, schreibt die Base das zusätzliche Feld. Der Audiopfad greift nur auf die Werte im erweiterten Voice-Block zu. Ein zu kurzer Block liefert Stille.


Pack 7 renamed the engine, sequencer and note receiver. Older packs used `dzvl1`, `vl1-keys` and `vl1-rec`; no automatic migration is provided.
