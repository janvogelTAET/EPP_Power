# Laborjournal: Stromverbrauch tinyK22

Messung des Stromverbrauchs des tinyK22 (NXP K22FN512, Cortex-M4F) mit dem
NXP MCU-Link Pro. Ziel (Teil 3, Folie 43): Basismessung der Bare-Metal-Anwendung,
danach schrittweise optimieren und jede Massnahme messen.

## 1. Was die Anwendung tut

`src/application.c`, Endlosschleife ohne FreeRTOS:

1. Trigger-Pin PTE1 (Pin 37) auf High, 1 ms warten, grüne LED 1 ms an
2. 500-mal ein Array mit 15 Werten sortieren (`selectionSort`)
3. 500 ms aktiv warten
4. grüne LED 1 ms an, Trigger-Pin auf Low
5. 3000 ms aktiv warten

Beim Start blinkt die blaue LED 5 s lang (Sicherheitsgurt in `LP_Init`).
Alle Wartezeiten sind Zählschleifen (`McuWait_Waitms`): Die CPU läuft dabei mit vollem Takt.

## 2. Hardware und Software

| Was | Stand |
|---|---|
| Board | tinyK22 (K22FN512, 120 MHz) |
| Mess- und Speisungs-Probe | MCU-Link Pro r1CF, Firmware CMSIS-DAP V3.174 |
| Flash-Probe | eingebauter J-Link des tinyK22 (Stecker PRG/J1) |
| LinkServer | v26.9.130 (`C:\NXP\LinkServer_26.9.130`). **v1.6.133 kennt `measure` nicht.** |
| SEGGER J-Link | V8.18 (`C:\Program Files\SEGGER\JLink_V818`) |
| Build-Container | `erichstyger/nxp-mcuxpresso-image@sha256:7b5da96013ee2d47ce6367b43edf8e1ae24051b1b4cefa8ae6df87bf8954aa43` |
| Toolchain (im Container) | arm-none-eabi-gcc 15.2.1 |
| MCUXpresso SDK | 25.06.00 (aus `epp-template-projects.zip`, nicht im Repo) |

## 3. Aufbau

### Jumper am MCU-Link Pro (Teil 2, Folien 12–13)

| Jumper | Stellung | Bedeutung |
|---|---|---|
| J6 | gesteckt | MCU-Link versorgt das Target |
| J5 | offen | Zielspannung 3,3 V (gesteckt: 1,8 V) |

### Verkabelung (Teil 2, Folie 19), nur im stromlosen Zustand stecken

| Kabel | von | nach |
|---|---|---|
| rot | MCU-Link: 3,3 V (bei J6) | MCU-Link: **Supply** der Strommessung (Stiftleiste links unten) |
| gelb | MCU-Link: **Target** der Strommessung | tinyK22: **Pin 41 (+3V3)** |
| grau | MCU-Link: **GND** | tinyK22: **Pin 40 (GND)** |

Pin 40–42 liegen in der Reihe am PRG-Ende: 42 = +5V, 41 = +3V3, 40 = GND (Teil 2, Folie 15).

Für Messungen mit Trigger (`measure.ps1 -Trigger`) zusätzlich:

| Kabel | von (tinyK22) | nach (MCU-Link Pro) |
|---|---|---|
| Trigger | **Pin 37 (PTE1)** | **J19 Pin 13** „Energy Measurement trigger“ (rote Ader im mitgelieferten J19-Kabel, UM11673 Tabelle 2) |

GND ist über das graue Kabel schon gemeinsam. Gemessen wird dann nur, solange
PTE1 High ist (`workerJob()` in `src/application.c`: Sortieren **plus 500 ms aktives
Warten**, ohne die 3 s Warten danach).

Nicht verwendet:
- **Kein SWD-Kabel** an TGT-SWD (am Board nicht nutzbar). Geflasht wird über PRG-USB.

**Während der Messung steckt am tinyK22 kein USB-Kabel.** Sonst versorgt sich der
K22 über USB (JP1, Teil 5, Folie 66) und die Messung ist falsch.

## 4. Ablauf pro Messung

1. **Takt wählen:** in `src/platform.h`
   ```c
   #define PL_CONFIG_CLOCK   PL_CLOCK_HSRUN_120_MHZ   /* oder _RUN_80_MHZ, _VLPR_4_MHZ */
   ```
2. **Bauen** in VS Code im DevContainer (Titel zeigt `[Dev Container …]`), Terminal:
   ```
   cmake --build --preset debug
   ```
   Ohne VS Code, aus PowerShell im Ordner `tinyK22`:
   ```
   docker run --rm -v ${PWD}:/workspace -w /workspace erichstyger/nxp-mcuxpresso-image:latest cmake --build --preset debug
   ```
3. **Flashen:** MCU-Link vom USB trennen, PRG-USB am tinyK22 einstecken, dann in PowerShell im Ordner `tinyK22`:
   ```
   .\measurements\flash.ps1
   ```
   Erfolgreich, wenn am Ende `O.K.` steht. Danach blinkt die blaue LED 5 s.
4. **Umstecken:** PRG-USB abziehen, MCU-Link einstecken. Der tinyK22 startet neu.
5. **Messen:** mindestens 10 s warten (Sicherheitsgurt), dann
   ```
   .\measurements\measure.ps1 -Name hsrun_120mhz
   ```
   Bei VLPR 4 MHz `-Seconds 20`, damit sicher ein ganzer Durchlauf drin ist.
   Ablage in `measurements/results/<Datum>_<Name>/`:
   - `report.txt`: Ausgabe von LinkServer (min/avg/max, Leistung, Energie)
   - `raw.zip`: Rohdaten, 50 000 Samples/s. Wieder ansehen mit
     `LinkServer measure gui --offline raw.zip`
   - `info.txt`: Git-Commit und Takt-Einstellung zum Zeitpunkt der Messung

## 5. Resultate

**Massgebend ist die Energie pro Job mit Trigger** (JV-T0, JV-T2, JV-T5 im
gemeinsamen [`Messprotokoll.md`](../../Messprotokoll.md), Abschnitt 4):

| ID | Takt | Fensterdauer | Ø I | E pro Job | Δ zu JV-T0 |
|---|---|---|---|---|---|
| JV-T0 | HSRUN 120 MHz | 519,9 ms | 32,42 mA | 55,71 mJ | – |
| JV-T2 | RUN 80 MHz | 528,8 ms | 20,72 mA | 36,28 mJ | −34,9 % |
| JV-T5 | VLPR 4 MHz | 1011,1 ms | 1,89 mA | 6,350 mJ | −88,6 % |

Die folgende Tabelle ist der Vorversuch **ohne Trigger** (Ø über Job und Pause).
Versorgung 3,31 V über MCU-Link Pro. Die Messdauer ist nicht überall gleich, deshalb
ist die Energie zum Vergleichen auf 10 s umgerechnet (avg Leistung × 10 s).

| # | Einstellung | avg Strom | avg Leistung | Dauer | Energie gemessen | Energie pro 10 s | min / max | Ordner |
|---|---|---|---|---|---|---|---|---|
| 1 | HSRUN 120 MHz (Basis) | 32,07 mA | 106,0 mW | 10,4 s | 307,6 µWh | 294,5 µWh | 27,4 / 36,8 mA | `results/2026-12-09_0935_hsrun_120mhz` |
| 2 | RUN 80 MHz | 20,63 mA | 68,3 mW | 10,4 s | 198,0 µWh | 189,8 µWh | 16,4 / 24,9 mA | `results/2026-12-09_0939_run_80mhz` |
| 3 | VLPR 4 MHz | 1,85 mA | 6,15 mW | 20,5 s | 35,0 µWh | 17,1 µWh | 0,72 / 4,38 mA | `results/2026-12-09_0942_vlpr_4mhz` |

### Plausibilität Basis (Datenblatt `K22P121M120SF7`, Tabelle 6)

| HSRUN 120 MHz, Code aus Flash, 3,0 V | typisch |
|---|---|
| alle Peripherie-Takte aus | 25,7 mA |
| alle Peripherie-Takte an | 35,6 mA |
| **gemessen (ganzes Board)** | **32,1 mA** |

Der Messwert liegt zwischen beiden Datenblattwerten. Gemessen wird das ganze Board
inklusive LEDs, deshalb die Spitzen bis ca. 37 mA.

Datenblatt-Erwartung für die weiteren Takte: RUN 80 MHz ca. 17–23 mA, VLPR 4 MHz ca. 0,8–1,2 mA
(Vergleich mit den Messwerten in Abschnitt 6.1).

## 6. Massnahmen

### 6.1 Takt senken (Teil 5, Folien „Clock“ und „Gear Shifting“)

Statt der generierten Voreinstellung (HSRUN, 120 MHz) wählt `src/main.c` je nach
`PL_CONFIG_CLOCK` eine der drei Takt-Funktionen aus `board/clock_config.c`
(`BOARD_BootClockHSRUN`, `BOARD_BootClockRUN`, `BOARD_BootClockVLPR`).
Die Wartezeiten bleiben gleich lang, weil `McuWait` zur Laufzeit mit `SystemCoreClock` rechnet.

Resultat RUN 80 MHz gegenüber Basis (HSRUN 120 MHz):

| | Basis | 80 MHz | Änderung |
|---|---|---|---|
| Strom avg | 32,07 mA | 20,63 mA | −35,7 % |
| Energie (10 s) | 307,6 µWh | 198,0 µWh | −35,6 % |

Der Takt sinkt um 33 %, der Strom um 36 %: Der Verbrauch ist hier fast nur
dynamisch und damit etwa proportional zur Taktfrequenz (Teil 3, Gleichung 4:
P ~ f). Datenblatt RUN 80 MHz: 16,8 mA (Peripherie-Takte aus) bis 22,9 mA (an),
der Messwert liegt dazwischen.

Energie sinkt hier gleich stark wie der Strom, weil die Anwendung fast nur aktiv
wartet: Die Laufzeit pro Durchlauf bleibt praktisch gleich (3,5 s Warten), nur das
Sortieren dauert bei 80 MHz etwas länger.

Resultat VLPR 4 MHz gegenüber Basis:

| | Basis | 4 MHz | Änderung |
|---|---|---|---|
| Strom avg | 32,07 mA | 1,85 mA | −94,2 % (Faktor 17) |
| Leistung avg | 106,0 mW | 6,15 mW | −94,2 % |

Der Takt sinkt um Faktor 30, der Strom nur um Faktor 17. Bei so wenig dynamischem
Verbrauch fällt der statische Anteil (Leckströme, Board) stärker ins Gewicht.

**Offener Punkt:** Laut Datenblatt braucht der K22 in VLPR 0,76 mA (Peripherie-Takte
aus) bis 1,2 mA (an). Gemessen sind 1,85 mA im Mittel, der tiefste Wert (0,72 mA)
liegt dagegen im Datenblatt-Bereich. Die rund 0,6 mA Differenz kommen vermutlich
vom Board und nicht vom K22 selbst. Mögliche Ursachen, noch nicht untersucht:
- LEDs (grüne LED bei jedem Durchlauf, Spitzen bis 4,4 mA)
- Debug-Leitungen zum unversorgten Debug-Chip am PRG-Stecker
- Pins mit Pull-ups (Teil 5, Folie „Pins“), aktive Oszillatoren

**Energie:** Weil die Anwendung fast nur aktiv wartet, sinkt auch die Energie pro
Zeit um Faktor 17. Das Sortieren dauert bei 4 MHz zwar rund 30-mal länger, macht
aber nur einen kleinen Teil des Durchlaufs aus. Würde die CPU zwischen den
Arbeitsblöcken schlafen statt aktiv warten, sähe das anders aus: Dann wäre schnell
rechnen und lange schlafen oft sparsamer als langsam rechnen („race to sleep“).
Das ist die nächste Massnahme (Low-Power-Modi, Teil 5, Folien „ARM Power Modes“ ff.).

## 7. Stolpersteine

| Symptom | Ursache / Lösung |
|---|---|
| `cmake --build` in PowerShell: `CMakeCache … different directory`, `ninja` fehlt | Build läuft nur im Container (Prompt `vscode ➜ /workspace $`). In VS Code „Reopen in Container“ oder `docker run …` (Abschnitt 4) |
| `LinkServer … Error: No such command 'measure'` | alte LinkServer-Version 1.6.133 erwischt, v26.9.130 verwenden |
| VS Code F5: `could not connect … host.docker.internal:2331` | J-Link GDB-Server läuft nicht: `start_tinyK22.bat` starten, Fenster offen lassen |
| Programm geflasht, LEDs dunkel, solange der GDB-Server läuft | GDB-Server hält beim Verbinden die CPU an. Zum Messen nicht nötig, Reset drücken oder Board neu versorgen |
| Messung zeigt nur 2–25 µA, LEDs dunkel | tinyK22 hängt nicht im Messpfad (gelbes/graues Kabel, Steckbrett-Reihe). Ein laufender K22 braucht mehrere mA |
| J-Link: nach `erase` wird „Cortex-M0“ erkannt, Laden schlägt fehl | Löschen und Laden in getrennten J-Link-Sitzungen ausführen (`flash.ps1` löscht nicht separat) |
