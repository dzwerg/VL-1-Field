# Installation von VL-1 Field

**Pack 8 wurde bisher nur am Rechner geprüft; Pack 6 wurde vom Maintainer am Gerät getestet.** Das Pack führt nativen Code auf dem Gerät aus. Fehler können den Start verhindern. Vorher Tapes, eigene Presets und vorhandene Packs sichern. Die inoffizielle Firmware birgt weitere Risiken einschließlich möglicher Geräteschäden und Garantieverlust. Es gelten die [Hinweise von open-field](https://github.com/LaP0573/open-field/blob/main/NOTICE.md).

## Voraussetzungen und Installation

1. Voraussetzung ist ein bereits eingerichtetes open-field für OS **1.7.3+0**, inklusive `base.pack`. Für Pack 4 wurde die Symbolauflösung mit **Base 87 (0.57) und Base 88 (0.58)** geprüft. Pack 7 behält die Symbolimporte bei; der Build verwendet das lokale SDK mit Pack-Builder aus Base 87. Die Engine braucht Level 10 und das ab Base 65 dokumentierte `op1f_more_1`. Wer noch die Originalfirmware einsetzt, sollte zunächst die [open-field-Anleitung](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) lesen. Dieses Pack enthält keine Firmware.
2. [vl1field.pack](vl1field.pack) über **Download raw file** beziehen. Größe und SHA-256 stehen im [Testbericht](TEST-REPORT.md). Die Datei gehört ausschließlich in den Ordner `packs/`. Niemals als Firmware flashen.
3. Über USB verbinden. Shift + COM drücken und Shift beim Druck auf T4 halten, um den Disk-Modus zu öffnen. Die einzelne Datei neben `base.pack` in `packs/` kopieren. Beim Wechsel von Pack 1–6 zunächst eigene Presets sichern und `packs/dzvl1.pack` entfernen. Dann `packs/vl1field.pack` kopieren. Die Engine-ID und der Presetordner sind neu. Alte Presets referenzieren weiterhin `dzvl1`; sie werden nicht automatisch migriert. Für die neue Engine müssen gegebenenfalls sowohl `op1f_engine` als auch der Engine-Name in `op1f_more` angepasst werden. Die alten Dateien nicht überschreiben.
4. Laufwerk sicher auswerfen, Disk-Modus verlassen und neu starten. Im Synth-Modus mit Shift + T1 nach `vl1field` suchen. Bei direkter Engine-Wahl bleiben die Einstellungen des bisherigen T2-Moduls maßgeblich.
5. Die Base legt die Sounds beim Start an. Für den Browser noch einmal neu starten. Mit Shift + 1–8 den Zielslot wählen, Blau auf `vl1field` und Ocker auf `piano` stellen. Mit niedriger Abhörlautstärke beginnen.

Für [One-Key-Playback](README.md#melodie-aufnehmen-und-spielen) mit dem gewünschten Synth über **Shift + Sequencer** den Eintrag `vl-1-onekey` auswählen und einschalten. Eine einzige Datei enthält Synth und Sequencer. Die Auswahl von `vl1field` als Engine ist optional. Solange **SEQ OFF** angezeigt wird, bedient REC den normalen OP-1-Transport. Der Melodiespeicher wird nicht mit Snapshots exportiert.

Für eine leere Bank braucht die Base bei normaler Slotprüfung **52 freie Presetplätze** für 32 Dateien und 20 Reserveplätze. Ist zu wenig Platz vorhanden, wird die ganze Bank zurückgestellt. Vorhandene Dateien bleiben erhalten. Die Engine ist unabhängig von der Bank wählbar.

## Presets sichern und übertragen

1. Klang auf T1 programmieren, Spielmodus auf T2 wählen und die entsprechende Soundtaste 1–8 zwei Sekunden gedrückt halten. Das Gerät legt einen Snapshot mit datumsbasiertem Namen an. Mit Shift + 1–8 im Ordner `snapshot` wieder laden. Im Browser lassen sich Presets mit Lift und Drop in eigene Ordner kopieren.
2. **Export** über USB mit Shift + COM, dann T4 für MTP. Im Synth-Presetbereich den kompletten Snapshot bzw. eigenen Presetordner auf den Rechner kopieren. Den sichtbaren Dateityp und alle Metadaten erhalten. Die interne open-field-Ablage der Bank lautet `user/synth_presets/vl1field/`. Die Darstellung im Dateibrowser kann abweichen.
3. **Import** auf ein Gerät mit demselben Pack über MTP in einen eigenen Synth-Presetordner unter einem freien Namen kopieren. Verbindung sauber trennen, neu starten und das Preset im Soundbrowser laden. Zur Kontrolle alle acht Ziffern bei ausgeschaltetem LFO, die vier PATCH-Werte und den T2-Modus vergleichen.
4. Bei einem direkt zugänglichen JSON die Felder `type`, `knobs`, `adsr`, `op1f_engine` und `op1f_more` sowie die übrigen Sounddaten gemeinsam aufbewahren. Ein VL1-Code allein enthält weder T2–T4 noch die Zusatzparameter. Ohne Pack kann open-field die Engine nicht spielen. Auf Stock-Firmware kann stattdessen der Träger `dsynth` erklingen.

Die Bedienfolgen folgen dem [OP-1 Field Guide](https://teenage.engineering/guides/op-1#save-a-preset) und der [Engine-API](https://github.com/LaP0573/open-field/blob/main/docs/level-9.md). Der USB-Transfer und die Snapshot-Wiederherstellung stehen auf Hardware noch aus.

## Entfernen und Fehlerbehebung

Bei Startproblemen **Help** beim Einschalten bis zum Startbildschirm halten. Im sicheren Start bleiben die Packs inaktiv. Im Disk-Modus ausschließlich `packs/vl1field.pack` entfernen, sicher auswerfen und neu starten. Gespeicherte Sounds bleiben auf dem Gerät. Bei einer Budgetmeldung die Last reduzieren und [das Messprotokoll](DSP-PERFORMANCE.md) beachten. Die Schutzfunktionen eingeschaltet lassen.


## Komplette Soundbank (47 Presets)

[vl1field-presets.zip](vl1field-presets.zip?raw=true) entpacken und den Ordner `VL-1 Field collection` über USB/MTP in den Synth-Presetbereich `synth/` kopieren. Enthält alle 47 Sounds einschließlich der 32 eingebetteten; alternativ nur die nicht automatisch installierten Sounds kopieren. Die AIFF-C-Dateien enthalten die Syntheseparameter, kein Audiosample als Klangquelle. Import am Gerät steht noch aus. Bitte vorhandene Dateien nicht überschreiben.
