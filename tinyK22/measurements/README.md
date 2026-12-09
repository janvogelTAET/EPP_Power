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

Nicht verwendet:
- **Kein SWD-Kabel** an TGT-SWD (am Board nicht nutzbar). Geflasht wird über PRG-USB.
- Kein Trigger-Kabel (PTE1/Pin 37 → EM trigger). Gemessen wird durchgehend.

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
   Ablage in `measurements/results/<Datum>_<Name>/`:
   - `report.txt`: Ausgabe von LinkServer (min/avg/max, Leistung, Energie)
   - `raw.zip`: Rohdaten, 50 000 Samples/s. Wieder ansehen mit
     `LinkServer measure gui --offline raw.zip`
   - `info.txt`: Git-Commit und Takt-Einstellung zum Zeitpunkt der Messung

## 5. Resultate

Messdauer je 10 s, Versorgung 3,31 V über MCU-Link Pro.

| # | Einstellung | avg Strom | avg Leistung | Energie | min / max | Ordner |
|---|---|---|---|---|---|---|
| 1 | HSRUN 120 MHz (Basis) | 32,07 mA | 106,0 mW | 307,6 µWh | 27,4 / 36,8 mA | `results/2026-12-09_0935_hsrun_120mhz` |
| 2 | RUN 80 MHz | | | | | |
| 3 | VLPR 4 MHz | | | | | |

### Plausibilität Basis (Datenblatt `K22P121M120SF7`, Tabelle 6)

| HSRUN 120 MHz, Code aus Flash, 3,0 V | typisch |
|---|---|
| alle Peripherie-Takte aus | 25,7 mA |
| alle Peripherie-Takte an | 35,6 mA |
| **gemessen (ganzes Board)** | **32,1 mA** |

Der Messwert liegt zwischen beiden Datenblattwerten. Gemessen wird das ganze Board
inklusive LEDs, deshalb die Spitzen bis ca. 37 mA.

Erwartung laut Datenblatt für die nächsten Schritte: RUN 80 MHz ca. 17–23 mA, VLPR 4 MHz ca. 0,8–1,2 mA.

## 6. Massnahmen

### 6.1 Takt senken (Teil 5, Folien „Clock“ und „Gear Shifting“)

Statt der generierten Voreinstellung (HSRUN, 120 MHz) wählt `src/main.c` je nach
`PL_CONFIG_CLOCK` eine der drei Takt-Funktionen aus `board/clock_config.c`
(`BOARD_BootClockHSRUN`, `BOARD_BootClockRUN`, `BOARD_BootClockVLPR`).
Die Wartezeiten bleiben gleich lang, weil `McuWait` zur Laufzeit mit `SystemCoreClock` rechnet.

## 7. Stolpersteine

| Symptom | Ursache / Lösung |
|---|---|
| `cmake --build` in PowerShell: `CMakeCache … different directory`, `ninja` fehlt | Build läuft nur im Container (Prompt `vscode ➜ /workspace $`). In VS Code „Reopen in Container“ oder `docker run …` (Abschnitt 4) |
| `LinkServer … Error: No such command 'measure'` | alte LinkServer-Version 1.6.133 erwischt, v26.9.130 verwenden |
| VS Code F5: `could not connect … host.docker.internal:2331` | J-Link GDB-Server läuft nicht: `start_tinyK22.bat` starten, Fenster offen lassen |
| Programm geflasht, LEDs dunkel, solange der GDB-Server läuft | GDB-Server hält beim Verbinden die CPU an. Zum Messen nicht nötig, Reset drücken oder Board neu versorgen |
| Messung zeigt nur 2–25 µA, LEDs dunkel | tinyK22 hängt nicht im Messpfad (gelbes/graues Kabel, Steckbrett-Reihe). Ein laufender K22 braucht mehrere mA |
| J-Link: nach `erase` wird „Cortex-M0“ erkannt, Laden schlägt fehl | Löschen und Laden in getrennten J-Link-Sitzungen ausführen (`flash.ps1` löscht nicht separat) |
