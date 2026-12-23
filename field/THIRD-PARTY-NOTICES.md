# Lizenzen und Danksagung

DZ VL1 FIELD steht unter der [MIT-Lizenz](LICENSE). Die bestehenden Lizenzen außerhalb von `field/` bleiben unverändert. Bei Weitergabe des Packs bitte diese Hinweise und die Lizenz beilegen.

### VL1-Emulator

Danke an **PolyValens** für die ursprüngliche Klangmodellierung, an **Jean Pierre Cimalando** und die [linuxmao-org-Mitwirkenden](https://github.com/linuxmao-org/VL1-emulator) für die portable Fassung. Copyright (C) 2006 PolyValens und Copyright (C) 2019 Jean Pierre Cimalando. Für die verwendeten, mit `CC0-1.0 or MIT` gekennzeichneten Quellen wird die MIT-Option gewählt. [MIT-Originaltext](../LICENSE.MIT) und [CC0](../LICENSE.CC0) liegen im Fork.

- Die Tabellenherstellung nutzt `Wave.cpp/.h`, `WaveSet.h`, `SharedData.h`, `Utils.h` und `VL1Defs.h`. Die Synthese verwendet die Pulsdefinitionen, Hüllkurvenwerte und das Verhalten der Original-Voice.
- Der Vergleich kompiliert zusätzlich `WaveSet.cpp`, `VL1Defs.cpp` und die CPP-/Header-Paare `Voice`, `ADSR`, `LineInTime`, `LFO`, `EnvelopeShaper` und `Filters`. Die Abhängigkeiten wurden mit dem Host-Präprozessor ermittelt und die Lizenzköpfe geprüft.
- `VoiceManager.cpp`, `Clock.cpp`, `VL1Program.h`, `plugin/PluginVL1.cpp` und `plugin/SharedVL1.cpp` dienten zur Prüfung von Trigger, Timing, Speicherformat und Signalweg. DPF, VST-SDK, Desktop-GUI, Abbildungen und Rechner sind nicht im Pack enthalten.

### open-field und Werkzeuge

Danke an **LaP0573 und die open-field-Mitwirkenden** für die native Engine-Schnittstelle, das Presetsystem, die Beispiele und die Prüftools. [open-field](https://github.com/LaP0573/open-field) ist MIT-lizenziert. Das Pack verwendet `module/build_r6e_card.h`, die vom Pack-Tool generierte Card und die öffentlichen Base-Symbole. Der Hosttest verwendet zusätzlich `build_b64_more.cpp/.h` und die zusammenhängenden Base- und Card-Header. Der Transporttest nutzt zusätzlich die SDK-Implementierungen für Sequencer und Grafik sowie die zugehörigen Host-Hilfen. Ab Pack 4 bindet der Hosttest auch `examples/fold/fold.cpp` und `fold_card.s` aus dem MIT-lizenzierten SDK ein. Die Fold-Engine ist nur im Testprogramm enthalten. Die LCD-Vorschau zeigt die 5×7-Schrift der Base. Danke an atticusmas für die veröffentlichte [Tastenbelegung von op1emu](https://github.com/atticusmas/op1emu/blob/e6994c87f0b3585e68badab5ea9ba60f545893b9/web/keymap.json), die zum Abgleich der Tastennummern diente. Kein Code der proprietären Firmware, kein Gerätedump, keine Displaygrafiken und keine Audiodateien werden verteilt.

```
MIT License

Copyright (c) 2026 open-field contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

[open-xy](https://github.com/etcetc000/open-xy) (MIT, Copyright 2026 Open-XY contributors) stellt das Build-Hilfsmodul und die gepinnte Blackfin-Toolchain bereit. GCC und GNU Binutils sind separate GPL-Werkzeuge. Das freistehende Pack linkt weder libgcc noch eine Standardbibliothek. Compiler, Python, Wine und QEMU sind Build- bzw. Testwerkzeuge und gehören nicht zur Auslieferung.

[ANALOGBEAST FIELD](https://github.com/dzwerg/analogBEAST-field/tree/experimental-v1.3) von dzwerg ist GPL-3.0-only. Sein Integrationskonzept war technische Referenz. Es wurden weder Quelltexte noch Sounds oder Grafiken daraus übernommen.

Dieses unabhängige Projekt ist weder mit Teenage Engineering noch mit Casio verbunden. Marken und Produktnamen gehören ihren jeweiligen Inhabern.
