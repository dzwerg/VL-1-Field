# Installation von DZ VL1 FIELD

**Pack 6 wurde bisher nur am Rechner geprüft.** Das Pack führt nativen Code auf dem Gerät aus. Fehler können den Start verhindern. Vorher Tapes, eigene Presets und vorhandene Packs sichern. Die inoffizielle Firmware birgt weitere Risiken einschließlich möglicher Geräteschäden und Garantieverlust. Es gelten die [Hinweise von open-field](https://github.com/LaP0573/open-field/blob/main/NOTICE.md).

## Voraussetzungen und Installation

1. Voraussetzung ist ein bereits eingerichtetes open-field für OS **1.7.3+0**, inklusive `base.pack`. Für Pack 4 wurde die Symbolauflösung mit **Base 87 (0.57) und Base 88 (0.58)** geprüft. Pack 6 nutzt dieselben Symbolimporte; der aktuelle Build wurde mit dem lokalen Base-79-SDK erstellt. Die Engine braucht Level 10 und das ab Base 65 dokumentierte `op1f_more_1`. Wer noch die Originalfirmware einsetzt, sollte zunächst die [open-field-Anleitung](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) lesen. Dieses Pack enthält keine Firmware.
2. [dzvl1.pack](dzvl1.pack) über **Download raw file** beziehen. Größe und SHA-256 stehen im [Testbericht](TEST-REPORT.md). Die Datei gehört ausschließlich in den Ordner `packs/`. Niemals als Firmware flashen.
3. Über USB verbinden. Shift + COM drücken und Shift beim Druck auf T4 halten, um den Disk-Modus zu öffnen. Die einzelne Datei neben `base.pack` in `packs/` kopieren. Beim Wechsel von Pack 1, 2, 3, 4 oder 5 nur `packs/dzvl1.pack` ersetzen. Die Engine-ID, die Bank und das Presetformat bleiben gleich. Keine zweite Version derselben Engine unter einem anderen Dateinamen mitladen.
4. Laufwerk sicher auswerfen, Disk-Modus verlassen und neu starten. Im Synth-Modus mit Shift + T1 nach `dzvl1` suchen. Bei direkter Engine-Wahl bleiben die Einstellungen des bisherigen T2-Moduls maßgeblich.
5. Die Base legt die Sounds beim Start an. Für den Browser noch einmal neu starten. Mit Shift + 1–8 den Zielslot wählen, Blau auf `dzvl1` und Ocker auf `piano` stellen. Mit niedriger Abhörlautstärke beginnen.

Für [One-Key-Playback](README.md#melodie-aufnehmen-und-spielen) mit dem gewünschten Synth über **Shift + Sequencer** den Eintrag `vl1-keys` auswählen und einschalten. Eine einzige Datei enthält Synth und Sequencer. Die Auswahl von `dzvl1` als Engine ist optional. Solange **SEQ OFF** angezeigt wird, bedient REC den normalen OP-1-Transport. Der Melodiespeicher wird nicht mit Snapshots exportiert.

Für eine leere Bank braucht die Base bei normaler Slotprüfung **38 freie Presetplätze** für 18 Dateien und 20 Reserveplätze. Ist zu wenig Platz vorhanden, wird die ganze Bank zurückgestellt. Vorhandene Dateien bleiben erhalten. Die Engine ist unabhängig von der Bank wählbar.

## Presets sichern und übertragen

1. Klang auf T1 programmieren, Spielmodus auf T2 wählen und die entsprechende Soundtaste 1–8 zwei Sekunden gedrückt halten. Das Gerät legt einen Snapshot mit datumsbasiertem Namen an. Mit Shift + 1–8 im Ordner `snapshot` wieder laden. Im Browser lassen sich Presets mit Lift und Drop in eigene Ordner kopieren.
2. **Export** über USB mit Shift + COM, dann T4 für MTP. Im Synth-Presetbereich den kompletten Snapshot bzw. eigenen Presetordner auf den Rechner kopieren. Den sichtbaren Dateityp und alle Metadaten erhalten. Die interne open-field-Ablage der Bank lautet `user/synth_presets/dzvl1/`. Die Darstellung im Dateibrowser kann abweichen.
3. **Import** auf ein Gerät mit demselben Pack über MTP in einen eigenen Synth-Presetordner unter einem freien Namen kopieren. Verbindung sauber trennen, neu starten und das Preset im Soundbrowser laden. Zur Kontrolle alle acht Ziffern bei ausgeschaltetem LFO, die vier PATCH-Werte und den T2-Modus vergleichen.
4. Bei einem direkt zugänglichen JSON die Felder `type`, `knobs`, `adsr`, `op1f_engine` und `op1f_more` sowie die übrigen Sounddaten gemeinsam aufbewahren. Ein VL1-Code allein enthält weder T2–T4 noch die Zusatzparameter. Ohne Pack kann open-field die Engine nicht spielen. Auf Stock-Firmware kann stattdessen der Träger `dsynth` erklingen.

Die Bedienfolgen folgen dem [OP-1 Field Guide](https://teenage.engineering/guides/op-1#save-a-preset) und der [Engine-API](https://github.com/LaP0573/open-field/blob/main/docs/level-9.md). Der USB-Transfer und die Snapshot-Wiederherstellung stehen auf Hardware noch aus.

## Entfernen und Fehlerbehebung

Bei Startproblemen **Help** beim Einschalten bis zum Startbildschirm halten. Im sicheren Start bleiben die Packs inaktiv. Im Disk-Modus ausschließlich `packs/dzvl1.pack` entfernen, sicher auswerfen und neu starten. Gespeicherte Sounds bleiben auf dem Gerät. Bei einer Budgetmeldung die Last reduzieren und [das Messprotokoll](DSP-PERFORMANCE.md) beachten. Die Schutzfunktionen eingeschaltet lassen.
