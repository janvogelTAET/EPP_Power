# Messprotokoll EPP Power (ausführlich): Energie pro workerJob

Team: Felix Kaufmann, Jan Vogel, Tom Walker
Ziel laut Aufgabe (Folien Teil 1): Energie der Blinky-Projekte auf tinyK22 (K22FN512) und LPC804 bei **gleicher Funktion** senken, gemessen mit MCU-Link Pro / LinkServer.

Konvention in diesem Dokument: Jede Aussage hat einen **Beleg** (Datei:Zeile, Folie, Manual, Messdatei oder Rechnung). Was nicht belegt ist, steht unter „Offene Punkte“.

Mess-IDs: `T<Nr>` = tinyK22, `L<Nr>` = LPC804, fortlaufend in der Reihenfolge der Messungen (z. B. `L01` = LPC804 Original). Ein Buchstabe hinter der Nummer kennzeichnet eine Wiederholung oder Variante (`T03b`). Wer auf welchem Aufbau gemessen hat, steht in der Spalte „Wer (Boards)“. Jede Person misst auf ihren eigenen Boards; Vergleiche (Δ zur Baseline) immer gegen eine Messung desselben Aufbaus.


---

## 0. Zusammenfassung (Stand 09.12.2026)

Dieser Abschnitt fasst die Ergebnisse zusammen. Die Belege stehen in den Abschnitten 4 (Messungen) und 5 (Befunde); die IDs verweisen dorthin.

### 0.1 Ergebnis tinyK22

| Aufbau | Ausgangspunkt | bester Stand | Reduktion |
|---|---|---|---|
| Jan (Board + MCU-Link) | T02, Original: **55.71 mJ** | T14: 1.979 mJ (T12: 1.993 mJ) | **−96.4 %** |
| Felix (Board + MCU-Link) | T15, Firmware wie T12: **1.233 mJ** | T19: **ca. 0.685 mJ** (gemessen 0.661 mJ, Fensterende korrigiert) | **−44 %** zusätzlich |

Gegen die Original-Messung auf Felix' Board (T01, 54.75 mJ) entspricht T19 einer Reduktion um ca. **98.7 %** (Faktor ca. 80). Ob T01 mit demselben MCU-Link gemessen wurde wie T15…T17, ist noch zu bestätigen (B11: Werte hängen vom Aufbau ab).

Funktion in allen übernommenen Schritten unverändert: 500 × Selection Sort, 500 ms Wartezeit, LED-Marker je 1 ms. Geprüft über Fensterdauer, Stromverlauf (Marker-Stufen, Sortierphase) und Disassembly (Abschnitt 4 und B10).

![tinyK22: Energie pro workerJob je Schritt](docs/tinyk22_energie.png)

Grafik erzeugt mit `python docs/plot_tinyk22.py` aus den Werten von Abschnitt 4.

### 0.2 Übernommene Massnahmen (tinyK22)

| Schritt | Massnahme | Wirkung | Warum es wirkt | Belege |
|---|---|---|---|---|
| 1 | Release-Build `-Os` | −5 % | kürzere Sortierphase (17 → 7 ms); klein, weil das Warten dominiert | T03, B10 |
| 2 | 80 MHz RUN statt 120 MHz HSRUN | −35 % | weniger Strom beim aktiven Warten; vor allem **Voraussetzung**: aus HSRUN ist kein Low-Power-Modus erreichbar | T05, B9 |
| 3 | 500 ms in WAIT statt aktiv warten, LPTMR weckt | −41 % zu Schritt 2 | Core-Takt aus, PLL/Bus/Flash laufen weiter | T07 |
| 4 | VLPS statt WAIT, danach PLL zurück auf PEE | −83 % zu Schritt 3 | fast alles schläft; **grösster Einzelschritt** | T08 |
| 5 | VLPS mit `-Os` | −30 % zu Schritt 4 | aktive Phase 28 → 11 ms, sie zählt jetzt | T09 |
| 6 | LPTMR am LPO statt am Quarz, Quarz im Schlaf aus | −19 % zu Schritt 5 | Quarz kostete im Schlaf ca. 0.30 mA | T12 |
| 7 | Marker-Wartezeiten (3 × 1 ms) in WAIT, PIT weckt | −6.7 % | 3 ms bei 11.3 statt 19.7 mA; VLPS ungeeignet (LPO zu grob, PLL-Neustart ca. 1 ms) | T18 |
| 8 | Vdd 1.8 V statt 3.3 V | ca. −41 % | K22-Strom fast unabhängig von Vdd (interner Regler), Leistung sinkt linear mit Vdd | T17, B12 |
| 7 + 8 | beides | ca. −44 % zu T15 | | T19 |

### 0.3 Geprüft, aber ohne Nutzen (verworfen)

| Versuch | Ergebnis | Erkenntnis | Belege |
|---|---|---|---|
| `-O3` statt `-Os` | ±0 bis +2.5 % | weniger Befehle, aber nicht schneller | T04, T14 |
| `selectionSort` aus dem RAM | +7.6 % | gleich schnell, +16 % Strom; Flash-Wartezyklen sind nicht der Engpass | T16 gegen T15 |
| Debug-Pins PTA0–4 im Schlaf abschalten | ±0 | nicht die Ursache des Schlafstroms | T10 |
| LPTMR am Slow IRC (32 kHz) | Firmware wacht nicht auf | nur ohne Debugger sichtbar | T11 |
| Modultakte abschalten | nicht gemessen | Register zeigen: Takte sind schon minimal (nur VREF/DMA offen) | B13 |
| 4 MHz VLPR statt 80 MHz | 6.35 statt 36.3 mJ (bei aktivem Warten) | spart nur beim Warten; pro Takt kostet 4 MHz fast doppelt so viel Energie wie 80 MHz | T06 |

### 0.4 Erkenntnisse und Reflexion

1. **Erst messen, wo die Energie hingeht.** Im Original sind ca. 97 % aktives Warten (B8). Compiler-Optimierung bringt erst etwas, wenn das Warten weg ist (T03 −5 %, T09 −30 %).
2. **Schnell arbeiten, dann tief schlafen (Race-to-Sleep).** Langsamer Takt lohnt sich nicht: Grundstrom und statische Anteile laufen während der längeren aktiven Zeit mit (T06).
3. **Abhängigkeiten zwischen Massnahmen:** Ohne Taktwechsel 120 → 80 MHz kein VLPS (B9), ohne Weckquelle kein Schlaf, ohne PLL-Rückschaltung falscher Takt nach dem Aufwachen (T08).
4. **U²-Faustregel gilt für die Core-Spannung, nicht für die Speisung.** Beide MCUs haben einen internen Regler; der Strom bleibt bei 1.8 V fast gleich, die Leistung sinkt etwa linear mit Vdd (B6, B12).
5. **Messwerte hängen vom Aufbau ab.** Gleiche Firmware: 1.993 mJ (Jan) gegen 1.233 mJ (Felix), Unterschied ganz im Schlafstrom (0.68 gegen 0.24 mA). Vergleiche nur innerhalb eines Aufbaus (B11).
6. **Messtechnik selbst prüfen:** LinkServer-Summary-Energie ist bei Trigger-Messung unbrauchbar (Abschnitt 3); Range-Jumper wirken erst nach Neustart des MCU-Link (Abschnitt 4, T03b); im 50-mA-Bereich treten beim tinyK22 Strompulse auf (T16-50mA); bei 1.8 V endet das Trigger-Fenster zu früh (T17/T17, Korrektur mit Aufnahme ohne Trigger).
7. **Hypothesen mit genau einer Änderung pro Messung prüfen.** So wurden zwei plausible Vermutungen widerlegt (Flash als Engpass, Offset des 350-mA-Bereichs).

### 0.5 Stand LPC804

| ID | Änderung | E pro Job | Δ |
|---|---|---|---|
| L01 | Original, 3.29 V | 6.056 mJ | – |
| L02 | Vdd 1.8 V | 2.777 mJ | −54 % |
| L03b | Wartezeiten korrigiert (NOP-Faktor 7/11, B1) | 1.981 mJ | −29 % zu L02 |
| L04 | 500 ms schlafen (Sleep), WKT weckt | 1.242 mJ | −37 % zu L03b |
| L05 | Deep-sleep statt Sleep | 0.726 mJ (korrigiert ca. 0.730) | −41 % zu L04 |
| L06 | Release-Build, effektiv -Os | 0.470 mJ (korrigiert ca. 0.474) | −35 % zu L05 |

Gelöst: Timing der Warteschleife (B1, L03b), Release-Build (B2, B16, L06). Offen: Ursache B15, Hypothese B14, Power-down (L07, Abschnitt 7).

### 0.6 Für die Abgabe

- Abgabe-Fassung: `Laborjournal.md` / `Laborjournal.pdf` (Teamnamen, Fotos, LPC804 L01–L06, RTOS-Reihe T21–T24 eingetragen).
- Präsentation (10 min + 5 min Fragen) nach den Kriterien Technik, Resultate, Kompetenz, Überzeugungskraft, Reflexion, Präsentationstechnik (Teil 1, Folie 8).
- Nicht gemessen und als offen ausgewiesen: L07 Power-down, T20 Board-Grundstrom.

---

## 1. Messgrösse: was ist „ein workerJob“?

Ablauf laut `src/application.c` (in beiden Projekten identisch, geprüft mit `diff`):

| Schritt | Code | Beleg |
|---|---|---|
| Trigger-Pin high (Messung startet) | `Trigger_Assert()` | `lpc804/src/application.c:18` |
| 1 ms warten, LED an, 1 ms warten, LED aus | `McuWait_WaitOSms(1)` ×2 | `application.c:19,26` |
| 500× Selection Sort auf 15 Elementen | `for(int i=0; i<500; i++)` | `application.c:48` |
| 500 ms warten | `McuWait_WaitOSms(500)` | `application.c:51` |
| LED an, 1 ms, LED aus, Trigger low (Messung endet) | `Trigger_Deassert()` | `application.c:26,33` |
| 3000 ms Pause (ausserhalb Messfenster) | `McuWait_WaitOSms(3000)` | `application.c:66` |

Gemessen wird nur, solange der Trigger high ist (`--trigger level-high`). **Messgrösse = Energie pro Trigger-Fenster = Energie pro workerJob.**

### Warten ist aktives Warten

- `McuLib_CONFIG_SDK_USE_FREERTOS` ist 0, also bare-metal (`lpc804/src/IncludeMcuLibConfig.h:22`).
- Ohne RTOS ist `McuWait_WaitOSms(ms)` als `McuWait_Waitms(ms)` definiert (`McuLib/src/McuWait.h:231`), die Kommentarzeile dort lautet „busy/blocking wait“.
- `McuWait_Waitms` wiederholt `ms`-mal eine Zyklen-Warteschleife von 1 ms, berechnet aus `SystemCoreClock` (`McuLib/src/McuWait.c:342-356`, `McuWait.h:109`).
- Die vorhandene Low-Power-Funktion `LP_EnterLowPowerMode()` wird nirgends im Ablauf aufgerufen. Einziger Aufruf aus dem LowPower-Modul ist `LP_Init()` (`platform.c:35`); `lp_loop()` ist mit `#if 0` deaktiviert (`lpc804/src/LowPower.c`, Ende von `LP_Init`).

---

## 2. Messaufbau

### 2.1 LPC804 (auf dem MCU-Link Pro): aufgebaut und verifiziert am 08.12.2026

| Verbindung | Zweck | Beleg |
|---|---|---|
| Jumper J10 entfernt | sonst Speisung direkt, an der Messung vorbei | J10 = VDDIO-Auswahl LPC804, 1-2 = 3.3 V, 2-3 = 1.8 V (UM11673 Kap. 4.8, Tab. 1) |
| J10 3.3-V-Pin → J9 Pin 1 („In“) | Speisung in den Messpfad | J9 Pin 1 = Speisungsseite, Pin 3 = Targetseite (UM11673 Kap. 4.4) |
| J9 Pin 3 („Out“) → J10 mittlerer Pin (VDD_LPC804) | gemessener Strom zum LPC804 | Schema MCU-Link Pro: J10 Pin 2 = VDD_LPC804; Foto Folie 18 (Teil 2) |
| LPC804 PIO0_9 (J12) → J19 Pin 13 „Trg“ | Trigger | Trigger-Pin PIO0_9: `lpc804/src/trigger.c:15-16`; J19 Pin 13 = „Energy Measurement trigger“ (UM11673 Tab. 2) |
| J6 („Trgt Pwr“) offen | sonst Speisung über SWD-Kabel möglich | J6 = „Insert to power target from MCU-Link Pro“ (UM11673 Tab. 1, Kap. 4.2); Schema-Kommentar zu J10: „or leave open and power via JTAG debug interface connector“ |
| Range-Jumper J16/J17/J18 auf 50 mA | Auflösung 200 nA bis 400 µA, 5 µA darüber, 1 % | UM11673 Tab. 3 |
| Flachbandkabel J7 („Target“) ↔ J11 („LPC804“) | SWD zum Flashen | J7 = SWD zum Target, J11 = SWD des LPC804 (UM11673 Tab. 1) |

**Verifikation des Aufbaus:** LinkServer meldet `Target voltage (auto-read): 3.29 V`, und der LPC804 läuft mit offenem J6 (Messung L01 enthält Trigger-Fenster). Der LPC804 wird also über den J9-Pfad gespeist.

**Stolperstein:** Die Beschriftung „1V8“ steht beim mittleren Pin von J10, gehört aber zum äusseren Pin. Der mittlere Pin ist VDD_LPC804 (Schema).

### 2.2 tinyK22: aufgebaut und verifiziert am 08.12.2026

Laut Folie 19 (Teil 2): J10-Jumper weg (LPC804 stromlos), J10 3.3 V → J9 In, J9 Out → tinyK22 Pin 41 (+3V3), J9 GND → tinyK22 Pin 40 (GND); Pinbelegung laut Folie 15. Zusätzlich: Trigger PTE1 (`tinyK22/src/trigger.c:22-23`) = tinyK22 Pin 37 (Folie 15) → J19 Pin 13. Range-Jumper 350 mA. Kein USB am tinyK22 während der Messung. Verifikation: `Target voltage (auto-read): 3.28 V`, 6 Trigger-Fenster in T01.

Was an der gemessenen +3V3-Leitung hängt (Schema Folie 14, Teil 2): K22 (VDD, VDDA, VBAT über Diode D3). Der Debug-Chip K20 (IC1) hängt an einer **eigenen** Leitung +3V3_PRG aus seinem internen Regler (VOUT33), gespeist vom PRG-USB; er ist ohne PRG-USB also nicht im Messpfad. JP1 („Cut for low power (no programmer)“) verbindet die PRG-USB-5V mit der Board-5V. Ob über die SWD-Leitungen zwischen K22 und dem stromlosen K20 Strom fliesst (Schutzdioden, Folien Teil 4 „Speisung: interne Schutzdioden“), ist nicht geprüft: **offen**. Die Folie zeigt Board V1.3; ob euer Board (USB-C-Version) identisch verdrahtet ist, ist nicht geprüft.

### 2.3 Werkzeuge

- LinkServer 26.9.130, MCU-Link Pro Firmware CMSIS-DAP V3.174 (Flash-Log 08.12.)
- Build im DevContainer: `cmake --preset Debug` + `cmake --build --preset app-debug` (LPC804); `cmake --preset debug` + `cmake --build --preset debug` (tinyK22)
- Flashen LPC804: `LinkServer flash LPC804 load build/Debug/epp-lpc804.s19`

---

## 3. Messmethode und Auswertung

1. Messen: `LinkServer measure report -s current -t 15 -v auto --trigger level-high -i 1 --output-bin <ID>.bin`
2. CSV erzeugen: `LinkServer measure report --offline <ID>.bin.zip --output-csv <ID>.csv`
3. Pro Fenster auswerten: `bash analyze_windows.sh <ID>.csv`. Das Skript trennt die Samples an Zeitlücken > 1 ms (die CSV enthält nur Samples bei Trigger high) und integriert P·dt pro Fenster. Seit 09.12.2026 wird ein erstes oder letztes Fenster, das mehr als 2 % kürzer ist als das längste der Aufnahme, als „abgeschnitten, nicht gemittelt“ markiert (Messbeginn oder Messende mitten im Job; vorher z. B. T03b-50mA: Mittel 47.33 statt 52.29 mJ, T08: 3.052 statt 3.518 mJ). Geprüft an L01, L02, T01, T02 bis T04: Mittelwerte unverändert, ausser bei den Aufnahmen mit abgeschnittenem Fenster. Das bekannte um ca. 0.4 % kürzere Fenster (Abschnitt 6) fällt nicht darunter.

**Die Summary-Energie von LinkServer ist bei Trigger-Messung nicht die Energie der Fenster.** Nachgerechnet an L01:

| Grösse | Wert | Herkunft |
|---|---|---|
| Samples mit Trigger high | 147 907 bei 50 kS/s = 2.958 s | LinkServer-Summary |
| Ø Leistung | 6.14 mW | LinkServer-Summary |
| 6.14 mW × 2.958 s | 18.16 mJ = **5.05 µWh** | gleich dem letzten Periodenwert `E = 5.05 µWh` im Live-Output |
| 6.14 mW × 12.409 s (Gesamtdauer) | 76.2 mJ = 21.2 µWh | entspricht ungefähr der Summary `E = 21.64 µWh` (live) bzw. 21.33 µWh (offline) |
| Summe der 3 Fenster aus CSV | 3 × 6.056 mJ = 18.17 mJ | `analyze_windows.sh` |

Fazit: Die Summary-Energie skaliert mit der Gesamtdauer (inklusive Pausen ohne Samples) und wird **nicht verwendet**. Verwendet wird die Energie pro Fenster aus der CSV. Umrechnung: 1 µWh = 3.6 mJ.

---

## 4. Messungen

| ID | Datum | Wer (Boards) | Board | Änderung | Build (effektiv) | Takt | Vdd | Fenster | Fensterdauer [ms] | Ø I [mA] | **E pro Job [mJ]** | Δ zu Baseline | Dateien |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| L01 | 08.12.2026 | Felix | LPC804 | Baseline, Originalcode | Debug, -O0 | 15 MHz | 3.29 V | 3 | 986.0 | 1.865 | **6.056** | – | `lpc804/measurements/L01.bin.zip` (CSV lokal erzeugen) |
| L02 | 08.12.2026 | Felix | LPC804 | Vdd 1.8 V (J9 In an J10 1V8-Pin), Code/Build wie L01 | Debug, -O0 | 15 MHz | 1.81 V | 2 | 985.8 | 1.559 | **2.777** | **−54.1 %** | `lpc804/measurements/L02.bin.zip` (CSV lokal erzeugen) |
| L03 | 09.12.2026 | Felix | LPC804 | NOP-Korrektur der Warteschleife an, Faktor 6/10 aus der Vorlage (`lpc804/src/IncludeMcuLibConfig.h:71-77`), sonst wie L02 | Debug, -O0 | 15 MHz | 1.81 V | 5 | 670.4 | 1.570 | 1.901 | Wartezeiten 0.948 × zu kurz, **nicht verwendet** | `lpc804/measurements/L03.bin.zip` |
| L03b | 09.12.2026 | Felix | LPC804 | wie L03, Faktor 7/11 statt 6/10 | Debug, -O0 | 15 MHz | 1.80 V | 4 | 700.4 | 1.569 | **1.981** | **−28.7 % zu L02** | `lpc804/measurements/L03b.bin.zip` |
| L04 | 09.12.2026 | Felix | LPC804 | 500 ms im Job im Sleep-Modus statt aktiv warten, WKT (LPOsc 1 MHz) weckt (`LP_CONFIG_SLEEP_IN_JOB 1`), sonst wie L03b | Debug, -O0 | 15 MHz | 1.80 V | 4 | 696.4 | 0.990 | **1.242** | **−37.3 % zu L03b** | `lpc804/measurements/L04.bin.zip` |
| L05 | 09.12.2026 | Felix | LPC804 | Deep-sleep statt Sleep (`LP_LOW_POWER_MODE LP_MODE_DEEP_SLEEP`, LPOsc bleibt an: `kPDSLEEPCFG_DeepSleepLPOscActive`), sonst wie L04 | Debug, -O0 | 15 MHz | 1.80 V | 4 | 691.4 | 0.582 | **0.726** (Fensterende beim Aufwachen, korrigiert ca. 0.730) | **−41.5 % zu L04** | `lpc804/measurements/L05.bin.zip`, `L05-ohneTrigger.bin.zip` |
| L06 | 09.12.2026 | Felix | LPC804 | Release-Build effektiv `-Os -flto` (`-O0` in `lpc804/CMakeLists.txt` nur noch ausserhalb Release, B2) und `main` `noinline` (B16), sonst wie L05 | release, -Os, LTO | 15 MHz | 1.80 V | 4 | 620.3 | 0.421 | **0.470** (Fensterende beim Aufwachen wie L05, korrigiert ca. 0.474) | **−35 % zu L05** (korrigiert) | `lpc804/measurements/L06.bin.zip` |
| T01 | 08.12.2026 | Felix | tinyK22 | Baseline, Originalcode | debug, -O0 | 120 MHz (HSRUN) | 3.28 V | 6 | 519.9 | 32.11 | **54.75** | – | `tinyK22/measurements/T01.bin.zip` (CSV lokal erzeugen) |
| T02 | 09.12.2026 | Jan | tinyK22 | Baseline, Originalcode (Takt-Schalter auf HSRUN) | debug, -O0 | 120 MHz (HSRUN) | 3.31 V | 4 | 519.9 | 32.42 | **55.71** | – | `tinyK22/measurements/T02.bin.zip` (CSV lokal erzeugen) |
| T03 | 09.12.2026 | Jan | tinyK22 | Release-Build (`cmake --preset release`), sonst wie T02 | release, -Os | 120 MHz (HSRUN) | 3.31 V | 5 | 509.6 | 31.31 | **52.76** | **−5.3 %** | `tinyK22/measurements/T03.bin.zip` (CSV lokal erzeugen) |
| T03b | 09.12.2026 | Jan | tinyK22 | Wiederholung T03 (gleiches Binary) | release, -Os | 120 MHz (HSRUN) | 3.31 V | 4 | 510.0 | 31.36 | **52.87** | **−5.1 %** | `tinyK22/measurements/T03b.bin.zip` (CSV lokal erzeugen) |
| T04 | 09.12.2026 | Jan | tinyK22 | Release-Build mit `-O3` statt `-Os` (`cmake --preset release -B build/release-o3 -DEPP_OPT=-O3`, B10), sonst wie T03 | release, -O3 | 120 MHz (HSRUN) | 3.31 V | 5 | 509.4 | 32.12 | **54.10** | **−2.9 %** | `tinyK22/measurements/T04.bin.zip` (CSV lokal erzeugen) |
| T05 | 09.12.2026 | Jan | tinyK22 | `PL_CONFIG_CLOCK PL_CLOCK_RUN_80_MHZ`, sonst wie T02 | debug, -O0 | 80 MHz (RUN) | 3.31 V | 4 | 528.8 | 20.72 | **36.28** | **−34.9 %** | `tinyK22/measurements/T05.bin.zip` (CSV lokal erzeugen) |
| T06 | 09.12.2026 | Jan | tinyK22 | `PL_CONFIG_CLOCK PL_CLOCK_VLPR_4_MHZ`, sonst wie T02 | debug, -O0 | 4 MHz (VLPR) | 3.32 V | 5 | 1011.1 | 1.89 | **6.350** | **−88.6 %** | `tinyK22/measurements/T06.bin.zip` (CSV lokal erzeugen) |
| T07 | 09.12.2026 | Jan | tinyK22 | wie T05, aber die 500 ms im Job in WAIT statt aktivem Warten, Wecken per LPTMR0 (`LP_CONFIG_USE_LP_TIMER 1`) | debug, -O0 | 80 MHz (RUN), 500 ms WAIT | 3.31 V | 4 | 528.5 | 12.17 | **21.30** | **−61.8 %** (−41.3 % zu T05) | `tinyK22/measurements/T07.bin.zip` (CSV lokal erzeugen) |
| T08 | 09.12.2026 | Jan | tinyK22 | wie T07, aber VLPS statt WAIT (`LP_LOW_POWER_MODE LP_VLPS_MODE`), Quarz bleibt im Stop an, PLL nach dem Aufwachen wieder auf PEE | debug, -O0 | 80 MHz (RUN), 500 ms VLPS | 3.31 V | 4 (+1 abgeschnitten) | 529.0 | 2.01 | **3.518** | **−93.7 %** (−83.5 % zu T07) | `tinyK22/measurements/T08.bin.zip` (CSV lokal erzeugen) |
| T09 | 09.12.2026 | Jan | tinyK22 | wie T08, aber Release-Build (`cmake --preset release`, `EPP_OPT` leer) | release, -Os | 80 MHz (RUN), 500 ms VLPS | 3.31 V | 4 | 513.6 | 1.45 | **2.462** | **−95.6 %** (−30.0 % zu T08) | `tinyK22/measurements/T09.bin.zip` (CSV lokal erzeugen) |
| T10 | 09.12.2026 | Jan | tinyK22 | wie T09, zusätzlich PTA0–PTA4 (SWD/JTAG/NMI) während VLPS abgeschaltet (`LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP 1`) | release, -Os | 80 MHz (RUN), 500 ms VLPS | 3.31 V | 5 | 513.6 | 1.45 | **2.464** | −95.6 % (±0 zu T09) | `tinyK22/measurements/T10.bin.zip` |
| T11 | 09.12.2026 | Jan | tinyK22 | wie T09, LPTMR-Takt Slow IRC 32 kHz (MCGIRCLK, `IRCLKEN`+`IREFSTEN`), Quarz in VLPS aus | release, -Os | 80 MHz (RUN), VLPS | 3.29 V | 0 | – | – | **ungültig** | Firmware wacht nicht auf | keine Datei (Trigger blieb High) |
| T12 | 09.12.2026 | Jan | tinyK22 | wie T09, LPTMR-Takt LPO 1 kHz (`LP_CONFIG_LPTMR_CLK LP_LPTMR_CLK_LPO`), Quarz in VLPS aus | release, -Os | 80 MHz (RUN), 500 ms VLPS (LPO) | 3.31 V | 4 | 521.1 | 1.16 | **1.993** | **−96.4 %** (−19.0 % zu T09) | `tinyK22/measurements/T12.bin.zip` |
| T13 | 09.12.2026 | Jan | tinyK22 | Diagnose: nach Sicherheitsgurt dauerhaft VLLS0 (`LP_CONFIG_DIAG_VLLS0 1`), keine Jobs; ohne Trigger, 10 s, Start ca. 7 s nach Einstecken | release, -Os | VLLS0 | 3.32 V | – | – | **0.639** | – (kein Job) | Grundstrom Board | `tinyK22/measurements/T13.bin.zip` |
| T14 | 09.12.2026 | Jan | tinyK22 | wie T12, aber `-O3` (`cmake --preset release -B build/release-O3 -DEPP_OPT=-O3`, flashen mit `epp.ps1 flash tinyk22 release-O3`) | release, -O3 | 80 MHz (RUN), 500 ms VLPS (LPO) | 3.31 V | 5 | 521.1 | 1.15 | **1.979** | −96.4 % (−0.7 % zu T12) | `tinyK22/measurements/T14.bin.zip` |
| T15 | 09.12.2026 | Felix (eigenes Board + eigener MCU-Link) | tinyK22 | Kontrollmessung: Firmware wie T12 (`SORT_CONFIG_RUN_FROM_RAM 0`, gebaut in `build/release-flash`), aber **anderer Aufbau** (B11). Bezugsmessung für Felix' Aufbau | release, -Os | 80 MHz (RUN), 500 ms VLPS (LPO) | 3.29 V | 4 | 526.3 | 0.71 | **1.233** | nicht mit T02–T14 vergleichbar (anderer Aufbau, B11) | `tinyK22/measurements/T15.bin.zip` |
| T16 | 09.12.2026 | Felix (eigenes Board + eigener MCU-Link) | tinyK22 | `selectionSort` aus dem RAM (`SORT_CONFIG_RUN_FROM_RAM 1`, `52d9f08`), sonst wie T15 | release, -Os | 80 MHz (RUN), 500 ms VLPS (LPO) | 3.29 V | 4 | 526.1 | 0.77 | **1.327** | **+7.6 % zu T15** (schlechter) | `tinyK22/measurements/T16.bin.zip` |
| T17 | 09.12.2026 | Felix (eigenes Board + eigener MCU-Link) | tinyK22 | Vdd 1.8 V statt 3.3 V (J9 In an J10 Pin 3 = 1V8), Firmware und Aufbau wie T15 (B12) | release, -Os | 80 MHz (RUN), 500 ms VLPS (LPO) | 1.80 V | 5 | 520.5 | 0.73 | **0.686** (Fensterende zu früh, korrigiert ca. 0.72–0.75) | **−44 %** zu T15 (korrigiert ca. −39 … −42 %) | `tinyK22/measurements/T17.bin.zip`, `T17-ohneTrigger.bin.zip` |
| T18 | 09.12.2026 | Felix (eigenes Board + eigener MCU-Link) | tinyK22 | Marker-Wartezeiten (3 × 1 ms) in WAIT statt aktivem Warten, PIT weckt (`LP_CONFIG_MARKER_WAIT 1`, `40b594d`), sonst wie T15 (3.3 V) | release, -Os | 80 MHz (RUN), 500 ms VLPS (LPO), Marker WAIT | 3.29 V | 4 (+1 abgeschnitten) | 526.7 | 0.66 | **1.150** | **−6.7 % zu T15** | `tinyK22/measurements/T18.bin.zip` |
| T19 | 09.12.2026 | Felix (eigenes Board + eigener MCU-Link) | tinyK22 | Vdd 1.8 V (wie T17), Firmware wie T18 (Marker in WAIT) | release, -Os | 80 MHz (RUN), 500 ms VLPS (LPO), Marker WAIT | 1.80 V | 4 (+1 abgeschnitten) | 522.1 | 0.70 | **0.661** (Fensterende zu früh, korrigiert ca. 0.685) | **−46 %** zu T15 (korrigiert ca. −44 %); korrigiert ca. −5.6 % zu T17 | `tinyK22/measurements/T19.bin.zip`, `T19-ohneTrigger.bin.zip` |
| T21 | 09.12.2026 | Jan | tinyK22 | **RTOS** Stufe 0: FreeRTOS, Idle Task dreht leer (`-DEPP_RTOS_LP=0`, `build/rtos-0`), Wartezeiten per `vTaskDelay` | release, -Os | 80 MHz (RUN), kein Low-Power | 3.31 V | 4 | 513.6 | 23.27 | **39.555** | Bezug RTOS | `tinyK22/measurements/T21.bin.zip` |
| T22 | 09.12.2026 | Jan | tinyK22 | RTOS Stufe 1: Idle Hook mit WFI (WAIT), SysTick 1 kHz weckt (`build/rtos-1`) | release, -Os | 80 MHz (RUN), WAIT | 3.32 V | 4 | 513.6 | 11.99 | **20.411** | −48.4 % zu T21 | `tinyK22/measurements/T22.bin.zip` |
| T23 | 09.12.2026 | Jan | tinyK22 | RTOS Stufe 2: Tickless Idle mit SysTick, WFI (WAIT) (`build/rtos-2`) | release, -Os | 80 MHz (RUN), WAIT tickless | 3.32 V | 4 (+1 abgeschnitten) | 513.7 | 11.99 | **20.422** | −48.4 % zu T21 (±0 zu T22) | `tinyK22/measurements/T23.bin.zip` |
| T24 | 09.12.2026 | Jan | tinyK22 | RTOS Stufe 3: Tickless Idle, Tick vom LPTMR0 (LPO 1 kHz), Schlaf in VLPS (`build/rtos-3`) | release, -Os | 80 MHz (RUN), VLPS tickless | 3.32 V | 4 | 524.0 | 1.32 | **2.299** | −94.2 % zu T21; +15.4 % zu T12 (bare-metal, gleicher Aufbau) | `tinyK22/measurements/T24.bin.zip` |

L01 Einzelwerte (`analyze_windows.sh`): 6.059 / 6.054 / 6.056 mJ, Dauer 986.2 / 985.9 / 986.0 ms. Streuung ±0.05 %.
L02 Einzelwerte: 2.777 / 2.777 mJ, Dauer 985.9 / 985.6 ms, Pause 4.724 s.
L03 Einzelwerte: 1.901 / 1.902 / 1.901 / 1.901 / 1.900 mJ, Dauer 670.4 / 670.7 / 670.4 / 670.4 / 670.1 ms. Fensterabstand 3.513 s, Pause 3.513 − 0.670 = 2.843 s statt 3.000 s → Faktor 0.948 (vorhergesagt aus B1: 1.575 × 6/10 = 0.945). Wartezeiten zu kurz, darum Faktor nachgestellt (L03b).
L03b Einzelwerte: 1.981 / 1.982 / 1.982 / 1.981 mJ, Dauer 700.5 / 700.5 / 700.5 / 700.1 ms. Fensterabstand 3.722 s, Pause 3.022 s → Faktor 1.007 (vorhergesagt 1.575 × 7/11 = 1.002). Fenster: 503 ms × 1.007 = 507 ms Warten + 194 ms Sortieren = 701 ms (Sortieranteil wie in B1 abgeleitet). Strom unverändert (1.569 gegen 1.559 mA in L02): die Ersparnis kommt allein aus der kürzeren, jetzt korrekten Wartezeit.
L04 Einzelwerte: 1.243 / 1.242 / 1.242 / 1.242 mJ, Dauer 696.6 / 696.3 / 696.3 / 696.3 ms. Phasen im Fenster (CSV, Schwelle 1.2 mA): 195.8 ms aktiv (Startmarker 2 ms + Sortieren, Strom ca. 1.71 mA), **499.4 ms Schlaf (ca. 0.71 mA)**, 1.4 ms Stoppmarker. Der WKT trifft die 500 ms auf 0.1 %. Fensterabstand 3.926 s, Pause 3.230 s statt 3.022 s in L03b (siehe B14).
L05 Einzelwerte: 0.726 / 0.725 / 0.726 / 0.726 mJ, Dauer 691.5 / 691.2 / 691.5 / 691.4 ms. Phasen: 191.8 ms aktiv (1.73 mA), **499.4 ms Deep-sleep (145 µA)**. Energie im Fenster: Schlaf 131 µJ (18 %), aktive Phase ca. 594 µJ (82 %). **Der Stoppmarker fehlt:** Das Fenster endet mit dem letzten Schlaf-Sample (0.137 mA), in L04 folgen nach dem Schlaf noch 1.4 ms aktiv. Kontrolle ohne Trigger (`L05-ohneTrigger.bin.zip`, 8 s, direkt mit `LinkServer measure report` ohne `--trigger`): Schlaf 499.3 / 499.5 ms bei 145.4 µA wie mit Trigger, beim Aufwachen **keine Stromspitze** (max. 1.86 mA in den 3 ms danach, Mittel 1.59 mA). Korrektur: fehlender Stoppmarker ca. 1.4 ms (Dauer aus L04) × 1.59 mA × 1.81 V = ca. 4 µJ → ca. 0.730 mJ (+0.6 %). Die aktive Phase ist 4 ms kürzer als in L04 (191.8 gegen 195.8 ms), wieder ohne Änderung am Sortiercode (vgl. B14).
L06 Einzelwerte: 0.470 / 0.471 / 0.471 / 0.470 mJ, Dauer 620.5 / 620.5 / 620.2 / 620.0 ms. Phasen: **120.7 ms aktiv** (1.55 mA; L05: 191.8 ms bei 1.73 mA), 499.6 ms Deep-sleep (145 µA). Energie: aktiv 339 µJ (72 %), Schlaf 131 µJ (28 %). Stoppmarker fehlt wie in L05 (B15), Korrektur ca. 1.4 ms × 1.55 mA × 1.80 V = 4 µJ. Fensterabstand 3.711 s, Pause 3.091 s (Binary verschoben, vgl. B14). Kontrolle Maschinencode (objdump, LTO inlinet alles in `main`): Zähler 500 (`movs r3,#250; lsls r3,r3,#1` bei 0x84e), Suchschleife über 15 Elemente mit Vergleich und Tausch (0x85e–0x890), danach Schlaf; das Sortieren ist also nicht wegoptimiert. Code 16.7 KB (Debug) → 4.6 KB.
Verworfener erster Versuch L06 (ohne `noinline`, Dateien gelöscht): kein Fenster, konstant 3.55 mA, Firmware im HardFault (B16).

T01 Einzelwerte: 54.730 / 55.421 / 54.926 / 54.734 / 53.695 / 54.976 mJ (Streuung −1.9 % / +1.2 % um den Mittelwert), Dauer 520.3 ms (Fenster 5: 518.1 ms), Pausen 3.004 s (vor Fenster 5: 2.104 s). Fenster 5 weicht ab, Ursache unbekannt; Mittel ohne Fenster 5: 54.957 mJ (+0.4 %). Verwendet wird der Mittelwert über alle 6 Fenster. Die grössere Streuung als beim LPC804 passt zum 350-mA-Bereich (oberhalb 1.5 mA: 20 µA Auflösung, 5 % Genauigkeit statt 1 %, UM11673 Tab. 3).
T02 Einzelwerte: 56.458 / 56.120 / 55.426 / 54.850 mJ (Streuung −1.6 % / +1.3 %), Dauer 520.6 / 520.3 / 520.3 / 518.3 ms, Pausen 3.004 / 3.005 / **2.105** s. Gegenüber T01 (anderes Board) +1.8 %.
T03 Einzelwerte: 52.509 / 53.365 / 52.922 / 53.283 / 51.703 mJ (Streuung −2.0 % / +1.2 %), Dauer 510.1 / 510.1 / 510.1 / 509.8 / 508.0 ms, Pausen 3.004 / 3.004 / 3.004 / **2.204** s. Build: `-O3 -O3 -O3 -Os` in der Kompilierzeile von `application.c`, `SelectionSort.c`, `McuWait.c` (`tinyK22/build/release/build.ninja`), effektiv -Os; Code `m_text` 4260 B statt 9908 B (T02). Aufteilung der −5.3 %: Fenster 10.3 ms kürzer (−2.0 %, Sortierphase ca. 17 → 7 ms), Ø Strom 3.4 % tiefer. Dass der Strom auch während der 500 ms aktivem Warten sinkt, liegt vermutlich am anders übersetzten Warte-Code (bei -O0 liegen Schleifenvariablen im RAM, bei -Os in Registern); nicht nachgeprüft.
T03b Einzelwerte: 52.777 / 52.570 / 53.235 / 52.891 mJ (Streuung −0.6 % / +0.7 %), Dauer 510.1 / 510.1 / 510.1 / 509.7 ms. Gegenüber T03 +0.2 %: T03 ist reproduzierbar.
T04 Einzelwerte: 54.358 / 54.253 / 54.439 / 53.267 / 54.157 mJ (Streuung −1.5 % / +0.6 %), Dauer 510.1 / 509.8 / 509.8 / 507.8 / 509.8 ms, Pausen 3.004 / 3.004 / **2.208** / 3.004 s. Kompilierzeile `-O3 -O3 -O3 -O3` (effektiv -O3), `m_text` 4428 B (T03: 4260 B). Fenster gleich lang wie mit -Os: -O3 macht die Sortierphase nicht schneller. Energie pro Job 2.3 % (gegen T03) bzw. 2.5 % (gegen T03b) höher als mit -Os, nur wegen des höheren Stroms (32.12 statt 31.31/31.36 mA). Die normalen Fenster überlappen nicht (-Os 52.5–53.4 mJ über T03 und T03b, -O3 54.2–54.4 mJ). Ursache offen: Die Warteschleife ist in beiden Builds praktisch gleich (`objdump`: je 3 Befehle `ldr` vom Zykluszähler, `cmp`, Rücksprung; -O3 hat nur `McuWait_WaitCycles` in `McuWait_Waitms` eingebaut). Die Vermutung zur Warteschleife bei T03 erklärt also den Unterschied -Os/-O3 nicht.
Verworfene Aufnahmen (nicht verwenden, nur zur Nachvollziehbarkeit abgelegt): `T03b-50mA.bin.zip`: Range-Jumper waren auf 50 mA, LinkServer meldet `[50mA range]`, Vdd am Board 3.25 V statt 3.31 V (grösserer Shunt). `T03b-ungueltig.bin.zip`: Jumper auf 350 mA umgesteckt, MCU-Link aber nicht neu gestartet; LinkServer meldet weiter `[50mA range]` und misst 4.38 mA statt ca. 31 mA (Faktor ≈ 7 = 350/50). Erst nach USB-Neustart des MCU-Link wieder `[350mA range]` (T03b). Folgerung: Range-Jumper J16/J17/J18 nur stromlos ändern, alle drei gleich (UM11673 Abschnitt 4.4.1), danach MCU-Link neu einstecken und im Log `[350mA range]` prüfen.
Build für T04: gebaut wurde mit einem eigenen Schalter `OPT_LEVEL` (ersetzte das `-Os` in `flags.cmake`), parallel zu B10 entstanden. Das Image ist byte-gleich mit `cmake --preset release -B build/release-o3 -DEPP_OPT=-O3` (verglichen per `objcopy -O binary` und `cmp`), `OPT_LEVEL` wurde deshalb wieder entfernt; es gilt nur `EPP_OPT`. Entgegen dem Kommentar bei `add_compile_options` wirkt `EPP_OPT` auch auf die SDK-Treiber (`fsl_clock.c` mit `-O3` in `build.ninja`). Für Builds in eigenem Ordner (`-B`) legt `tinyK22/CMakeLists.txt` `.s19/.hex/.bin` jetzt im jeweiligen Build-Ordner ab (`EXECUTABLE_OUTPUT_PATH = CMAKE_BINARY_DIR`); vorher landeten sie immer in `build/<CMAKE_BUILD_TYPE>`, ein Build mit `-B build/release-o3` überschrieb also `build/release`. Geprüft: debug und release ergeben dieselben Images wie vorher, jede `.s19` enthält dasselbe Image wie die `.elf` im gleichen Ordner. Flashen: `epp.ps1 flash tinyk22 release-o3`.
T05 Einzelwerte: 36.414 / 36.370 / 36.331 / 36.006 mJ (Streuung −0.8 % / +0.4 %), Dauer 529.0 / 528.6 / 529.0 / 528.5 ms, Pausen 3.005 s. Fenster 8.9 ms länger als T02: Sortierphase ca. 17 ms × 120/80 ≈ 26 ms.
T07 Einzelwerte: 21.315 / 21.324 / 21.288 / 21.284 mJ (Streuung ±0.1 %), Dauer 528.6 / 528.6 / 528.3 / 528.3 ms, Pausen 3.005 s. Fensterdauer gleich wie T05 (−0.3 ms): Die 500 ms per LPTMR stimmen, Funktion unverändert. Min. Strom 8.44 mA (im WAIT), Datenblatt K22P121M120SF7 Tab. 6: I_DD_WAIT 9.3 mA typ. bei 80 MHz, alle Peripherie-Takte aus. Abschätzung (nicht direkt gemessen): ca. 28 ms Sortieren/Marker mit ca. 20.7 mA (wie T05), dann bleiben für die 500 ms WAIT ca. 11.7 mA im Mittel. In WAIT ist nur der Core-Takt aus, PLL, Bus und Flash laufen weiter.
T07 Umsetzung (`tinyK22/src/LowPower.c`, `LowPower.h`, `application.c`, `cmake/config.cmake`): `LP_LOW_POWER_MODE LP_WAIT_MODE` (vorher STOP, ohne Weckquelle, siehe B9), `LP_CONFIG_USE_LP_TIMER 1`. `LP_SleepMs(500)` ersetzt im `workerJob()` das `McuWait_WaitOSms(500)`; die 3 s Pause bleiben aktives Warten (ausserhalb des Triggers). LPTMR0: Takt OSCERCLK (8-MHz-Quarz) / 256 = 31 250 Hz, Vergleichswert 15 625 − 1, Interrupt `LPTMR0_IRQHandler` setzt ein Flag; geschlafen wird mit SLEEPDEEP = 0 und `wfi`, bis das Flag gesetzt ist. LPTMR-Treiber in `config.cmake` ergänzt (`CONFIG_USE_driver_lptmr`). `LowPower.c` bricht beim Kompilieren ab, wenn HSRUN gewählt ist (B9) oder ein anderer Modus als WAIT. Auf dem Target geprüft (J-Link, PRG-USB): LPTMR0 PSR = 0x3B (Quelle 3 = OSCERCLK, Teiler 256), CMR = 0x3D08, CSR = 0x40 (Interrupt an); PC-Stichprobe in `LP_EnterWaitMode` (schläft), spätere Stichproben wieder in der 3-s-Warteschleife (wacht auf). Mit `LP_CONFIG_USE_LP_TIMER 0` wieder Originalverhalten.
T08 Einzelwerte: Fenster 1 abgeschnitten (341.4 ms, Messbeginn im Job, nicht gemittelt), dann 3.512 / 3.537 / 3.517 / 3.507 mJ (Streuung −0.3 % / +0.5 %), Dauer 529.0 / 529.3 / 529.0 / 528.9 ms, Pausen 3.005 s. Fensterdauer gleich wie T05/T07: LPTMR-Zeit und Takt nach dem Aufwachen stimmen. Stromverlauf Fenster 2 (20-ms-Mittel aus der CSV): 0–20 ms 20.5 mA (Marker, Sortieren), 20–40 ms 8.0 mA (Sortierende, Einschlafen), **40–520 ms konstant 0.975 mA (VLPS)**, 520–540 ms 3.5 mA (Aufwachen, PLL, Marker). Min. 157.6 µA (Einzelsample).
T08 Umsetzung (`LowPower.c/.h`): `LP_EnterVlpsMode()`: `SMC_PreEnterStopModes()`, `SMC_SetPowerModeVlps(SMC)` (Rückgabe `kStatus_SMC_StopAbort` bei schon hängendem Interrupt ist kein Fehler, die Schleife in `LP_SleepMs` schläft dann erneut), danach PLL: MCG steht nach Stop aus PEE in PBE, warten auf `kMCG_Pll0LockFlag`, `CLOCK_SetPeeMode()`, erst dann `SMC_PostExitStopModes()` (die LPTMR-ISR läuft also schon mit 80 MHz). In `LP_InitTimer()`: OSCERCLK mit `kOSC_ErClkEnableInStop` (EREFSTEN), sonst steht der LPTMR im Stop; `SMC_SetPowerModeProtection(SMC, kSMC_AllowPowerModeAll)` (PMPROT nach Reset einmal beschreibbar, `BOARD_BootClockRUN()` setzt es nicht). Auf dem Target geprüft (J-Link, PRG-USB): PC-Stichprobe bei 0x1FFF0016 (`SMC_EnterStopRamFunc` im RAM, also in VLPS), danach MCG_S = 0x6E (LOCK0, PLLST, CLKST = PLL), SMC_PMSTAT = 0x01 (RUN), Zykluszähler +80 037 421 in 1 s (80 MHz).
T08 Schlafstrom: Datenblatt Tab. 6 I_DD_VLPS 8.7 µA typ. (25 °C) plus Tab. 7 Quarz im Stop (EREFSTEN) 228 µA typ. (für 4 MHz angegeben, 8 MHz nicht aufgeführt) ≈ 0.24 mA. Gemessen 0.975 mA: **ca. 0.7 mA kommen nicht vom K22-Kern** (siehe Abschnitt 6). Bei T06 (VLPR) lag der Messwert ebenfalls ca. 0.6 mA über dem Datenblatt.
T09 Einzelwerte: 2.479 / 2.465 / 2.462 / 2.444 mJ (Streuung −0.7 % / +0.7 %), Dauer 513.9 / 513.6 / 513.6 / 513.4 ms, Pausen 3.004 s. Fenster 15.4 ms kürzer als T08. Stromverlauf Fenster 2 (4-ms-Mittel): 0–8 ms 20.3–20.6 mA, 8–12 ms 16.4 mA, ab 12 ms 0.97 mA (VLPS). Aktive Phase also ca. 11 ms statt ca. 28 ms. Aufteilung (Abschätzung aus dem Verlauf): aktiv ca. 11 ms × 20.4 mA × 3.31 V ≈ 0.74 mJ (30 %), VLPS ca. 500 ms × 0.97 mA × 3.31 V ≈ 1.61 mJ (65 %), Rest Aufwachen/Marker. Der Schlafstrom ist damit der grösste Posten. Auf dem Target geprüft wie T08: PC-Stichprobe in VLPS (0x1FFF0016), MCG_S = 0x6E, Zykluszähler +79 996 482 in 1 s. Maschinencode `LP_SleepMs` (-Os): Weck-Flag wird in der Schleife jedes Mal neu gelesen (`ldrb` vor `cbz`).

T10 Einzelwerte: 2.480 (erstes Fenster, Messbeginn) / 2.463 / 2.458 / 2.461 / 2.457 mJ, Dauer 513.6 ms. Versuch zu Offener Punkt (b)/(c): Vor dem Schlafen werden die PCR von PTA0–PTA4 gesichert und auf 0 gesetzt (Pin aus, kein Pull-up), nach dem Aufwachen wiederhergestellt. Auf dem Target geprüft: PCR nach dem Aufwachen wieder 0x742/0x743 (ALT7), SWD funktioniert, MCG_S = 0x6E. Ergebnis: Energie gleich wie T09 (Unterschied 0.1 %, innerhalb der Streuung), Mittel aller Samples zwischen 0.3 und 2 mA (VLPS-Stufe, auch Pausen ausserhalb Trigger): T10 0.974 mA, T09 0.973 mA. Die Debug-Pins zum K20 sind nicht die Ursache des Schlafstroms. Schalter danach wieder auf 0.

T11: Ohne Trigger-Gating gemessen (6 s): konstant 0.68 mA (min 0.59, max 0.72 mA), keine Aktivität. Der Chip schläft im ersten Job ein und wacht nicht mehr auf, der Trigger bleibt High, LinkServer schreibt keine Datei. Mit angestecktem Debugger (PRG) läuft dieselbe Firmware: `MCG_C1 = 0x03` (IRCLKEN, IREFSTEN), `MCG_S = 0x6E`, `LPTMR0_PSR = 0x04` (MCGIRCLK, Prescaler umgangen), `LPTMR0_CMR = 0x3FFF` (16384 Ticks = 500 ms). Der Debugger verhindert, dass VLPS die Takte wirklich abschaltet, darum tritt der Fehler nur ohne Debugger auf. Hinweis: LPTMR-Register werden nur bei Power-On zurückgesetzt, nicht beim Debugger-Reset (nach dem Flashen stand noch der CMR-Wert der alten Firmware). Ursache durch T12 eingegrenzt: mit LPO und ebenfalls abgeschaltetem Quarz läuft alles, also startet der Quarz nach VLPS korrekt wieder an. Es liegt am Slow IRC als LPTMR-Takt in VLPS (genauer Grund nicht geklärt). Nebenbefund: 0.68 mA Schlafstrom ohne Quarz.

T12 Einzelwerte: 1.999 / 1.995 / 2.004 / 1.975 mJ, Dauer 521.3 / 521.0 / 521.6 / 520.6 ms. Stromverlauf: aktiv 11.4 ms (wie T09), danach VLPS mit 0.678 mA (Mittel aller Samples zwischen 0.1 und 2 mA, T09: 0.973 mA). Der Quarz im Stop kostete also ca. 0.30 mA (Datenblatt-Schätzung war 0.23 mA). Das Fenster ist 7.5 ms (1.5 %) länger als T09, weil der LPO ungenau ist (hier ca. 985 Hz statt 1000 Hz). Der längere Schlaf kostet ca. 7.5 ms × 0.678 mA × 3.31 V ≈ 0.017 mJ; der Vergleich mit T09 ist also eher ungünstig für T12. Aufteilung: aktiv ca. 0.85 mJ (43 %), VLPS ca. 509.7 ms × 0.678 mA × 3.31 V ≈ 1.14 mJ (57 %).

T13: Der K22 braucht in VLLS0 laut Datenblatt weniger als 1 µA. Gemessen: Mittel 0.639 mA, min 0.285, max 0.854 mA (Rauschen im 350-mA-Bereich). Der Schlafstrom von T12 (0.678 mA) besteht also zu ca. 0.64 mA aus Board bzw. Messaufbau und nur zu ca. 0.04 mA aus dem K22 in VLPS. Der VLPS-Schlaf ist damit auf MCU-Seite praktisch ausgereizt; der Grundstrom ist in jedem Fenster gleich enthalten (ca. 521 ms × 0.64 mA × 3.31 V ≈ 1.10 mJ, also ca. 55 % von T12). Nicht geprüft: Offset bzw. Genauigkeit des 350-mA-Bereichs bei < 1 mA (Kontrolle im kleineren Messbereich steht aus) und welches Bauteil den Grundstrom zieht (Schema: K20-OpenSDA-Teil, Pegelwandler, LEDs, Pull-ups).

Aktive Phase T12 (Fenster 2, 0.5-ms-Mittel): 0–2 ms Startmarker (1 ms aktives Warten, dann 1 ms LED an, LED nur ca. +0.7 mA), 2–10.8 ms 500 × Selection Sort bei 20.3 mA (ca. 0.59 mJ, grösster aktiver Posten), am Fensterende ca. 1 ms Aufwachen (PLL-Neustart, 0.8 → 8.5 mA) und 1 ms Stoppmarker bei 20.7 mA. Rechnung: 500 × 105 Vergleiche in ca. 8.8 ms = ca. 13 Takte pro Vergleich bei 80 MHz.

T14 Einzelwerte: 1.996 (erstes Fenster) / 1.967 / 1.985 / 1.964 / 1.984 mJ, Dauer 521.1 ms, VLPS 0.678 mA. Maschinencode `selectionSort`: -Os lädt `arr[min_idx]` in jeder Iteration neu und hat zwei Sprünge pro Iteration, -O3 hält das Minimum im Register (1 Load, 1 Rücksprung, ca. 25 % weniger Befehle). Trotzdem sinkt die aktive Phase nur von 11.44 auf 11.30 ms. Die Befehlszahl ist also nicht der Engpass; Verdacht: Flash-Wartezyklen (Flash 26.7 MHz bei 80 MHz Kern) → T16.
T15 Einzelwerte: 1.216 / 1.248 / 1.211 / 1.259 mJ, Dauer 526.7 / 526.7 / 525.8 / 525.8 ms. Aktive Phase (Strom > 2.5 mA) 11.46 / 11.38 / 11.26 / 11.34 ms, Strom beim Sortieren (2.5–9 ms nach Fensterbeginn) 19.7 mA, Schlafstrom (Mittel aller Samples < 2 mA) **0.244 mA** (Jans Aufbau bei gleicher Firmware: 0.678 mA, T12). Fenster 5 ms länger als T12 (LPO dieses Boards etwas langsamer).
T16 Einzelwerte: 1.353 / 1.300 / 1.337 / 1.316 mJ, Dauer 526.4 / 526.1 / 526.1 / 525.9 ms. Aktive Phase 11.48 / 11.26 / 11.36 / 11.38 ms (**gleich wie T15**), Strom beim Sortieren **22.8 mA** (T15: 19.7 mA, +3.1 mA bzw. +16 %), Schlafstrom 0.242 mA (gleich). Symbol `selectionSort` bei `0x1FFF0070` (SRAM_L), Aufruf über einen Veneer (`arm-none-eabi-nm`). Rechnung: ca. 9 ms × 3.1 mA × 3.29 V ≈ 0.09 mJ mehr, gemessen +0.094 mJ. **Ergebnis: Code aus dem RAM ist nicht schneller, braucht aber mehr Strom. Die Flash-Wartezyklen sind nicht der Engpass (Verdacht aus T14 widerlegt).** Vermutung, nicht geprüft: Der Flash-Cache/Prefetch des K22 verdeckt die Wartezyklen bei der kleinen Sortierschleife bereits. Schalter danach wieder auf 0.
Verworfene Aufnahme `T16-50mA.bin.zip`: gleiche Firmware wie T16, aber Range-Jumper auf 50 mA (Log `[50mA range]`), 7.875 mJ. Schlafstrom dort 0.245 mA (gleich wie im 350-mA-Bereich, also **kein Offset des 350-mA-Bereichs** bei < 1 mA auf diesem Aufbau), aber zusätzlich ca. 20 Strompulse je 2–3 ms bis 35 mA während der 500 ms Schlaf, im 350-mA-Bereich mit gleicher Firmware keine. Ursache der Pulse offen (Vermutung: Wechselwirkung des grösseren Shunts im 50-mA-Bereich mit dem Board, nicht geprüft). Folgerung: tinyK22 nur im 350-mA-Bereich messen.
T17 Einzelwerte: 0.691 / 0.681 / 0.684 / 0.691 / 0.682 mJ, Dauer 521.9 / **515.5** / 521.6 / 521.9 / 521.5 ms, `Target voltage 1.80 V`. Strom beim Sortieren 20.0–20.2 mA (T15 bei 3.29 V: 19.7 mA): **der Strom bleibt praktisch gleich, die Leistung sinkt mit der Spannung** (bestätigt B12 und Datenblatt Tab. 6). Aktive Phase am Fensteranfang 11.32–11.48 ms (gleich wie T15). Schlafstrom 0.293 mA (T15: 0.244 mA, also etwas höher, Leistung im Schlaf trotzdem 0.53 statt 0.80 mW). VLPS-Dauer 510.1–510.3 ms (T15: 512.8–513.6 ms), der LPO läuft bei 1.8 V also ca. 0.6 % schneller; im 2. Fenster nur 504.0 ms (Ursache offen, vgl. Abschnitt 6, abweichendes Fenster).
**Fensterende zu früh:** In T15 endet jedes Fenster 1.5–1.7 ms nach dem Aufwachen (Strom > 2.5 mA: PLL, Stoppmarker), in T17 schon 0.0–0.16 ms danach, genau bei der Stromspitze des Aufwachens (bis 30 mA im Fenster). Kontrolle ohne Trigger (`T17-ohneTrigger.bin.zip`, 8 s): Schlaf 510.2/510.4 ms wie mit Trigger, Aufwachen mit Spitze 38.9 mA, nach 0.75 ms stabil ca. 20 mA (Stoppmarker, danach aktives Warten der Pause). Der K22 setzt nicht zurück (Fenster weiter alle 3.526 s, kein Sicherheitsgurt). Vermutung, nicht geprüft: Die Stromspitze lässt Vdd bzw. den Trigger-Pegel (1.8 V) kurz unter die Erkennungsschwelle des MCU-Link fallen, die Messung erkennt eine fallende Flanke, die Firmware ist unverändert. Dadurch fehlen am Fensterende ca. 1.0–1.7 ms × ca. 20 mA × 1.8 V ≈ 0.04–0.06 mJ; korrigiert ca. 0.72–0.75 mJ pro Job, also ca. −39 % bis −42 % gegen T15.
T18 Einzelwerte: 1.170 / 1.137 / 1.150 / 1.143 mJ (Fenster 5 am Messende abgeschnitten, nicht gemittelt), Dauer 526.7 ms (T15: 525.8–526.7 ms). Stromverlauf Fensteranfang (0.25-ms-Mittel): 0–1 ms 11.2 mA (WAIT, LED aus), 1–2 ms 11.9 mA (WAIT, LED an, +0.7 mA), ab 2.0 ms Sortieren mit 20.0 mA; T15: 19.6 / 20.3 mA, Sortierbeginn ebenfalls bei 2.0 ms. Fensterende: Stoppmarker 11.9 mA statt 20.0 mA. **Marker-Zeiten unverändert (je 1 ms, LED-Stufe sichtbar), Funktion gleich.** Ersparnis: 3 ms × (19.7 − 11.3) mA × 3.29 V ≈ 0.083 mJ, gemessen 1.233 − 1.150 = 0.083 mJ. Weniger als erwartet (0.12 mJ), weil WAIT hier ca. 11.3 mA zieht, nicht 8.4 mA wie die Minimalwerte in T07 (anderer Aufbau) bzw. 9.3 mA laut Datenblatt Tab. 6 (dort alle Peripherietakte aus; hier laufen u. a. PIT, Ports, LPTMR; Ursache der Differenz nicht geprüft). Schlafstrom 0.242 mA (unverändert).
T19 Einzelwerte: 0.665 / 0.658 / 0.659 / 0.661 mJ, Dauer 521.9–522.2 ms. Startmarker in WAIT 11.5 mA (statt 20.0 mA aktiv), Sortieren 20.4 mA ab 2.0 ms, Schlafstrom 0.294 mA. Wie bei T17 endet das Trigger-Fenster beim Aufwachen zu früh (0.02–0.24 ms danach). Die Aufnahme ohne Trigger (`T19-ohneTrigger.bin.zip`) zeigt das wahre Ende, weil der Stoppmarker jetzt eine eigene Stromstufe hat: Aufwachen ca. 0.4 ms, dann **1.0 ms WAIT bei 11.5 mA (Stoppmarker, Länge unverändert)**, dann Sprung auf 20 mA (aktives Warten der Pause, Trigger tief). Fehlender Anteil im Trigger-Fenster ca. (0.2 ms × 8 mA + 1.0 ms × 11.5 mA) × 1.8 V ≈ 0.024 mJ, korrigiert ca. 0.685 mJ. Gleiche Korrektur für T17 mit dessen Aufnahme ohne Trigger (Aufwachen ca. 0.5 ms, dann 20 mA; Stoppmarker 1 ms angenommen wie bei T19): ca. (0.3 ms × 7 mA + 1.0 ms × 20 mA) × 1.8 V ≈ 0.040 mJ, korrigiert ca. 0.726 mJ. Damit T19 gegen T17 ca. −0.041 mJ (−5.6 %); erwartet aus den Stromstufen 2 ms × 8.5 mA × 1.8 V + 1 ms × 8.5 mA × 1.8 V ≈ 0.046 mJ.
T06 Einzelwerte: 6.347 / 6.356 / 6.342 / 6.361 / 6.344 mJ (Streuung ±0.2 %), Dauer 1011.1 ms, Pausen 3.053 s. Gemessen mit `tinyK22/measurements/measure.ps1 -Seconds 20 -Trigger` (gleiche Trigger-Einstellung `level-high`, Report-Intervall 2 s statt 5 s), Datei danach als `T06.bin.zip` abgelegt. Fenster fast doppelt so lang: Sortierphase ca. 17 ms × 120/4 ≈ 510 ms. Pausen 1.8 % länger als bei 120/80 MHz (Ursache nicht untersucht, vermutlich Overhead der Warteschleife bei 4 MHz).
T02 Vorversuch ohne Trigger (`tinyK22/measurements/results/2026-12-09_0935_hsrun_120mhz/`, dazu `…_0939_run_80mhz`, `…_0942_vlpr_4mhz`): Ø über Job und Pause 32.07 / 20.63 / 1.85 mA. Ohne Fenster nicht auswertbar mit `analyze_windows.sh`, daher nur als Plausibilisierung: Die Ø-Ströme stimmen mit den Fenster-Strömen von T02 / T05 / T06 auf 1–2 % überein, weil auch die Pause aktives Warten bei gleichem Takt ist (B8).
Aufbau Jan (T02–T14): wie 2.2 inkl. Trigger-Kabel PTE1 → J19 Pin 13, Range-Jumper 350 mA. Flashen per J-Link über tinyK22-PRG-USB (`epp.ps1 flash tinyk22`, bei T06 `tinyK22/measurements/flash.ps1`), danach PRG-USB ab, MCU-Link an.
T01 Aufbau: wie 2.2, Range-Jumper 350 mA, Flashen vorher per J-Link über tinyK22-USB (Log: „Contents already match“, also war bereits der Originalcode drauf), danach USB getrennt.

Hinweis LinkServer: Mit `-t 15` lief L01 12.4 s (3 Fenster), L02 6.7 s (2 Fenster). Wie `-t` bei Trigger-Messung genau zählt, ist nicht geklärt; für die Auswertung zählt nur die Energie pro Fenster.

Belege für die Build/Takt-Spalten von L01:
- -O0: Debug-Kompilierzeile von `application.c` enthält `-O0 -Og -O0` (`build/Debug/build.ninja`); bei GCC gilt die letzte `-O`-Option.
- 15 MHz: `BOARD_BootClockRUN()` setzt `SystemCoreClock = BOARD_BOOTCLOCKRUN_CORE_CLOCK` = 15000000 (`lpc804/board/clock_config.c:76`, `clock_config.h:41`), Quelle FRO (`clock_config.c:67-69`). Der Wert stammt aus der generierten Clock-Konfiguration; mit einem Oszilloskop nachgemessen ist er nicht.

---

RTOS-Messreihe T21 bis T24 (Folien Teil 6, Jans Board und Aufbau wie T12, Zusammenfassung `tinyK22/measurements/rtos_messreihe_2026-12-09_1446.txt`): gebaut mit `rtos_messreihe.ps1 -NurBauen`, danach jede Stufe einzeln mit `epp.ps1 flash tinyk22 rtos-N` geflasht und mit `epp.ps1 measure tinyk22 <ID>` gemessen (12 s nach dem Einstecken). Einzelwerte T21: 39.546 / 39.514 / 39.600 / 39.559 mJ; T22: 20.415 / 20.412 / 20.411 / 20.406 mJ; T23: 20.448 / 20.410 / 20.418 / 20.413 mJ; T24: 2.315 / 2.290 / 2.289 / 2.300 mJ. Alle Stufen liefen auf dem Target ohne Hänger, auch Stufe 3 mit PLL-Rückschaltung nach jedem VLPS. Befunde: (1) Leerlauf-Task ohne Schlafen kostet mehr als aktives Warten bare-metal (T21 23.3 mA). (2) WAIT halbiert den Strom; Tickless mit SysTick bringt gegenüber dem Idle Hook nichts messbar (T22 = T23), die 1000 Aufwachvorgänge pro Sekunde kosten also kaum, der WAIT-Strom dominiert. (3) Tickless mit LPTMR und VLPS erreicht denselben Schlafstrom wie bare-metal (0.678 mA, gleich T12), ist aber 15 % teurer: aktive Phase ca. 13 ms bei ca. 22 mA (1-ms-Mittel) statt 11.4 ms bei 20.3 mA, dazu am Fensterende ca. 4 ms Aufwachen und Marker (Marker per `vTaskDelay(1)`, jedes Mal VLPS mit PLL-Neustart). Fenster 524.0 ms statt 521.1 ms (LPO-Tick). Fazit: Mit RTOS ist VLPS über Tickless Idle erreichbar, der bare-metal-Weg bleibt auf diesem Aufbau sparsamer. Nachtrag 09.12.2026 (Merge): Standard-Build wieder bare-metal; FreeRTOS wird nur gebaut, wenn `-DEPP_RTOS_LP=<0..3>` gesetzt ist (`tinyK22/src/IncludeMcuLibConfig.h`). Geprüft: Standard ohne FreeRTOS-Symbole, mit `LP_WaitMs`, m_text 5776 B; `-DEPP_RTOS_LP=3` mit `vTaskStartScheduler`, ohne `LP_WaitMs`, m_text 11820 B. IDs beim Merge von JV-T18…T21 auf T21…T24 umbenannt (T18/T19 waren vergeben).

## 5. Befunde

### B1: Auf dem LPC804 dauert jedes Warten Faktor ~1.58 zu lange

**Beobachtung (L01):** Pause zwischen den Fenstern 4.725 s / 4.726 s, Fensterabstand 5.711 s, Fensterdauer 986 ms.

**Herleitung:**
- Zwischen `Trigger_Deassert()` und dem nächsten `Trigger_Assert()` läuft nur `McuWait_WaitOSms(3000)` (`application.c:33, 66, 18`). Faktor k = 4.725 s / 3.000 s = **1.575**.
- Im Fenster liegen 1 + 1 + 500 + 1 = 503 ms nominales Warten (`application.c:19, 26, 51`). Alle Wartezeiten nutzen dieselbe 1-ms-Schleife (`McuWait.c:351-356`), also gilt derselbe Faktor: 503 ms × 1.575 = 792 ms.
- Rest: 986 ms − 792 ms = **~194 ms** für Sortieren plus Funktionsaufrufe (abgeleitet, nicht direkt gemessen).

**Ursache im Code:** Der LPC804 hat keinen Zyklenzähler (Cortex-M0+; Zähler nur ab M3: `McuLib/config/McuWaitconfig.h`, `McuWait_CONFIG_USE_CYCLE_COUNTER`). Die Warteschleife zählt deshalb NOP-Befehle. Die Korrektur dafür ist im Projekt ausgeschaltet:

```c
/* LPC804 is not able to execute a NOP in a single CPU cycle by default */
#if 0
  #define McuWait_CONFIG_NOF_CYCLES_FOR_NOP_MUL   (6)
  #define McuWait_CONFIG_NOF_CYCLES_FOR_NOP_DIV   (10)
#endif
```
(`lpc804/src/IncludeMcuLibConfig.h:71-75`)

Die Richtung (zu langsam) ist damit belegt. Mit aktivierter Korrektur wäre der Faktor 10/6 = 1.67 zu erwarten; gemessen ist 1.575. Den exakten Faktor kann man aus dem Code nicht ableiten.

**Konsequenz:** Die Baseline wartet effektiv ~790 ms statt 500 ms. Ein Ersatz durch einen Hardware-Timer (WKT) verkürzt das Fenster also aus zwei Gründen: korrektes Timing und Schlaf statt aktivem Warten. Im Bericht beides getrennt ausweisen, z. B. mit einer Zwischenmessung „nur Timing korrigiert“.

**Nachtrag 09.12.2026 (L03, L03b):** Bestätigt. Mit der Korrektur der Vorlage (6/10) sind alle Wartezeiten 0.948 × zu kurz, mit 7/11 stimmen sie auf 0.7 % (Pause 3.022 s). Ab L03b ist das die Bezugsmessung für die LPC804-Schritte.

### B2: Release-Build des LPC804 ist effektiv auch -O0

- `CMakeLists.txt:98` setzt `-O0` per `add_compile_options` für alle Build-Typen.
- Release-Flags `-Os -flto` (`arm-none-eabi-gcc.cmake:98`) stehen in der Kompilierzeile **davor**. Geprüft am 08.12. mit `cmake --preset Release`: Kompilierzeile von `application.c` enthält `-O0 -Os -flto -O0`. Die letzte `-O`-Option gilt.
- Für den Compiler-Vergleich muss das `-O0` in `CMakeLists.txt:98` entfernt oder ersetzt werden.
- Zum Vergleich tinyK22 Release: `-O3 -O3 -O3 -Os`, effektiv **-Os** (geprüft mit `cmake --preset release`).

### B3: LED-Strom des LPC804 vermutlich nicht im Messpfad

- LEDs: rot PIO0_12, grün PIO0_13 (`lpc804/src/leds_config.h:17,23`; UM11673 Tab. 5).
- Schema MCU-Link Pro, Kommentar bei den LEDs: „Power LEDs from 3.3V to work when VDD_LPC804 is 1.8V“.
- Die LEDs werden also aus 3.3 V gespeist, nicht aus VDD_LPC804. Die genaue Schaltung ist aus dem Schema-Text nicht ablesbar. Deshalb **offen**, ob ein Teil des LED-Stroms trotzdem über den Pin aus VDD_LPC804 fliesst.

### B4: Vorhandene Low-Power-Unterstützung LPC804

- Modus „Sleep“ gewählt (`lpc804/src/LowPower.h:18`).
- `LP_EnterLowPowerMode()`: WKT-Wake-up konfigurieren, Takt auf FRO18M, schlafen, `BOARD_InitBootClocks()`, WKT stoppen (`lpc804/src/LowPower.c`).
- WKT-Timeout fix 1000 ms (`LowPower.c:45`), für den workerJob wären 500 ms nötig.
- Safety Belt: 5 × 1 s Blinken in `LP_Init()` vor allem anderen (`LowPower.c:355-365`), wird vor `Trigger_Init()` aufgerufen (`platform.c:35,37`), liegt also ausserhalb jedes Messfensters.

### B5: tinyK22 Firmware-Stand (für T-Messungen)

- Takt: `BOARD_InitBootClocks()` ruft `BOARD_BootClockHSRUN()` auf, 120 MHz (`tinyK22/board/clock_config.c:81`, `clock_config.h:110`).
- `LowPower.h`: STOP-Mode gewählt, `LP_CONFIG_USE_LP_TIMER (0)`. Zu diesem Flag gibt es keinen Code (einziges Vorkommen `tinyK22/src/LowPower.h:26`).
- LPTMR-Treiber wird nicht gebaut: `fsl_lptmr.c` fehlt in `build/debug/build.ninja`, `cmake/config.cmake` enthält `driver_smc`, aber kein `driver_lptmr`.
- Seit Commit `84f9f28` (Jan, 09.12.): Takt per `PL_CONFIG_CLOCK` in `tinyK22/src/platform.h` wählbar (HSRUN 120 / RUN 80 / VLPR 4 MHz), Umschaltung in `tinyK22/src/main.c`. **Voreinstellung im Repo: `PL_CLOCK_RUN_80_MHZ`**, für Baseline-Vergleiche auf `PL_CLOCK_HSRUN_120_MHZ` stellen.
- `McuWait` auf dem K22 nutzt den Zyklenzähler (Cortex-M4, `McuWaitconfig.h`), B1 gilt dort also nicht automatisch. Prüfen bei T01.

---

### B6: Vdd 3.3 V → 1.8 V spart 54 %, aber weniger als die U²-Faustregel

| Grösse | L01 (3.29 V) | L02 (1.81 V) | Verhältnis L01/L02 |
|---|---|---|---|
| Spannung | 3.29 V | 1.81 V | 1.82 |
| Ø Strom | 1.865 mA | 1.559 mA | 1.20 |
| Energie pro Job | 6.056 mJ | 2.777 mJ | 2.18 |
| Fensterdauer | 986.0 ms | 985.8 ms | 1.00 |

- Faustregel P_dyn ~ C·U²·f (Folien Teil 4: „Spannung: quadratisch“) würde Faktor 1.82² = 3.3 ergeben. Gemessen: 2.18.
- Erklärung aus dem Datenblatt: VDD versorgt beim LPC804 den **internen Core-Spannungsregler** (LPC804-Datenblatt, Pinbeschreibung VDD und Blockschaltbild „Voltage Regulator“). Der Core läuft also nicht direkt an VDD, seine Spannung ändert sich mit VDD nicht. Damit bleibt der Strom ungefähr gleich und die Leistung skaliert ungefähr linear mit VDD (Faktor 1.82); die U²-Regel gilt für die Core-Spannung, nicht für die Speisung vor einem Regler.
- Der Strom sinkt trotzdem um 16 %. Woher dieser Anteil kommt (I/O, analoge Blöcke, Regler), geht aus dem Datenblatt nicht hervor: **offen**.
- Fensterdauer unverändert: Der Takt (FRO) hängt nicht von VDD ab, die Funktion bleibt zeitlich gleich.

### B7: Referenzwerte aus dem LPC804-Datenblatt (Tabelle 12, typisch, 25 °C, VDD 3.3 V)

| Modus | Bedingung | IDD typ. |
|---|---|---|
| Active | 15 MHz, `while(1){}` aus Flash, Peripherie aus, BOD aus | 1.3 mA |
| Sleep | 15 MHz | 0.6 mA |
| Deep-sleep | | 100 µA |
| Power-down | | 6 µA |
| Deep power-down | | 0.15 µA |

Gemessen in L01: 1.87 mA aktiv. Die Datenblattwerte gelten mit allen Pins als Ausgang low, ohne Pull-ups und ohne aktive Peripherie (Fussnoten 3-6), sind also nicht direkt vergleichbar. Für die Planung von L04: Sleep halbiert den Strom in der Wartephase nur etwa, Deep-sleep/Power-down liegen um Grössenordnungen tiefer.

### B8: tinyK22 Baseline: Timing korrekt, Wartezeit dominiert

- Pause 3.004 s bei nominal 3000 ms: Auf dem K22 stimmt das Timing (Zyklenzähler, Cortex-M4: `McuWaitconfig.h`), B1 tritt hier nicht auf.
- Fenster 520.3 ms bei 503 ms nominalem Warten: ~17 ms für Sortieren und Aufrufe (abgeleitet).
- Der Strom ist im Fenster flach (28–36 mA); damit entfallen grob 503/520 = **~97 % der Job-Energie auf aktives Warten**, ~3 % auf das Sortieren (abgeleitet unter Annahme konstanter Leistung). Compiler-Optimierung allein kann also höchstens etwa diese 3 % beeinflussen, solange gewartet statt geschlafen wird.
- tinyK22 braucht pro Job 54.75 mJ, der LPC804 6.06 mJ (Faktor 9.0).

### B9: tinyK22: aus HSRUN ist kein Low-Power-Modus erreichbar; Vorlage nicht lauffähig für STOP

- Firmware startet in HSRUN 120 MHz: `tinyK22/board/clock_config.c:81` (`BOARD_BootClockHSRUN()`), `clock_config.h:110`.
- Regel laut NXP-SDK-Demo `boards/frdmk22f/demo_apps/power_mode_switch/power_mode_switch.c:267` (SDK_25_06_00_MK22FN512xxx12.zip, gleicher Chip): „If current mode is HSRUN mode, the target mode must be RUN mode.“ WAIT/STOP also erst nach Wechsel HSRUN → RUN.
- Vorhandene Alternative ohne HSRUN: `BOARD_BootClockRUN()` mit 80 MHz (`clock_config.c:171`, `clock_config.h:40`). McuWait rechnet mit `SystemCoreClock`, die Wartezeiten bleiben damit korrekt.
- `LP_EnterLowPowerMode()` (STOP, `LowPower.c`) hat keine Aufweckquelle: `LP_CONFIG_USE_LP_TIMER (0)` ohne Code (`LowPower.h`), `driver_lptmr` fehlt in `cmake/config.cmake` (Treiber im SDK vorhanden: `sdk/devices/MK22F51212/drivers/fsl_lptmr.c`).
- Nach STOP aus PEE (PLL) ist das MCG in PBE und muss per `CLOCK_SetPeeMode()` nach PLL-Lock zurückgeschaltet werden: SDK-Demo `power_mode_switch/hardware_init.c`, `APP_PowerPostSwitchHook`.
- LPTMR läuft im STOP am LPO 1 kHz; Periode = `LPO_CLK_FREQ * t − 1` (SDK-Demo `power_mode_switch.c:207`).
- Hinweis: Das Reference Manual in `Embedded_Power/Datenblaetter/K22P121M120SF5RM.pdf` gilt für MK22FX512/FN1M0 (Titelseite) und enthält kein HSRUN; für den MK22FN512 bräuchte es das RM K22P121M120SF7RM (nicht vorhanden).

### B10: tinyK22 Compiler-Optimierung: Release = -Os, Schalter EPP_OPT

- Preset `release` setzt `-Os` (`tinyK22/cmake/flags.cmake:73`), kein `-flto`. CMake stellt eigene `-O3` voran; in der Kompilierzeile von `application.c` (`build/release/build.ninja`) steht `-Os` zuletzt, bei GCC gilt die letzte `-O`-Option. Anders als beim LPC804 (B2) wird das Release-Profil nicht überschrieben.
- Schalter `EPP_OPT` (`tinyK22/CMakeLists.txt`, nach den globalen `add_compile_options`): `cmake --preset release -DEPP_OPT=-O3` hängt die Stufe zuletzt an (geprüft: `application.c` … `-Os -O3`, `SelectionSort.c` `-O3`). Leer = Preset-Stufe. Der Wert bleibt im CMake-Cache; die Konfigurationsausgabe zeigt `EPP_OPT: '…'`, zurücksetzen mit `-DEPP_OPT=`. Im Journal je Messung die effektive Stufe angeben.
- Funktion unverändert (Disassembly `arm-none-eabi-objdump -d`): bei `-Os` und `-O3` bleibt die Schleife `mov.w r5, #500` → `bl selectionSort` → `subs/bne` erhalten, ebenso `McuWait_Waitms(500)` und `(3000)`. Code-Grösse m_text: debug 9804 B, -Os 4260 B, -O2 4456 B, -O3 4428 B.
- Timing bleibt korrekt, da McuWait mit dem Zyklenzähler und `SystemCoreClock` rechnet (B5).
- Achtung Flashen: `tinyK22/measurements/flash.jlink` lädt fest `build\debug\epp-tinyK22.hex`. Für Release `epp.ps1 flash tinyk22 release` (lädt `build\release\epp-tinyK22.s19`).

### B11: tinyK22 Messwerte hängen vom Aufbau ab, nur innerhalb eines Aufbaus vergleichen

- Gleiche Firmware wie T12 auf Felix' Board und MCU-Link (T15): 1.233 mJ statt 1.993 mJ. Aktive Phase gleich lang (11.3–11.5 ms), Sortierstrom ähnlich (19.7 statt 20.3 mA), aber Schlafstrom **0.244 mA statt 0.678 mA**. Die Differenz von ca. 0.43 mA liegt im Schlaf, den der Code nicht unterscheidet, also am Aufbau (Board-Exemplar, MCU-Link oder Verkabelung).
- Folgerung: Jede Messreihe braucht eine Bezugsmessung auf dem eigenen Aufbau (Felix: T15). Änderungen werden nur gegen diese bewertet; Jans Reihe T02…T12 bleibt in sich gültig. In Abschnitt 4 steht beim Aufbau, wessen Board/MCU-Link verwendet wurde.
- Der in T13 gemessene „Board-Grundstrom“ von 0.64 mA gilt nur für Jans Aufbau. Auf Felix' Aufbau liegt der gesamte Schlafstrom (K22 in VLPS + Board) bei 0.24 mA. Welcher Teil von Jans Aufbau die zusätzlichen ca. 0.43 mA zieht, ist offen (Abschnitt 6, T20).

### B12: tinyK22 mit Vdd 1.8 V: Prüfung vor der Messung (T17)

- K22: Versorgung 1.71–3.6 V inkl. Flash-Schreiben (Datenblatt K22P121M120SF7, Features und Tab. 1 „VDD Supply voltage“). Taktgrenzen (Tab. 10: RUN 80 MHz, HSRUN 120 MHz) sind ohne Spannungsbedingung angegeben.
- Strom des K22 hängt kaum von Vdd ab (Tab. 6, RUN, alle Peripherietakte aus: 16.6 mA @ 1.8 V, 16.8 mA @ 3.0 V; Compute 15.1 mA bei beiden). Wie beim LPC804 (B6) sinkt die Leistung des K22 daher etwa linear mit Vdd, nicht mit U². Erwartung für den K22-Anteil: Faktor 1.8/3.29 ≈ 0.55 (Hypothese, gilt nicht zwingend für den Board-Anteil).
- LVD: Reset-Schwelle „low range“ 1.54–1.66 V (Tab. 2, VLVDL). Bei 1.8 V bleiben ≥ 0.14 V Reserve. Ob der LVD-Reset nach Power-On aktiv ist, steht im RM (nicht geprüft). Ein Reset wäre in der Messung sichtbar (Sicherheitsgurt, fehlende Fenster).
- Versorgung: J10 Pin 3 des MCU-Link führt das Netz 1V8, Regler „1.8V power supply, 500mA“ (MCU-Link-Schema), genug für ca. 23 mA Spitze. Aufbau wie L02: Kabel zu J9 In von J10 Pin 1 (3V3) auf Pin 3 (1V8) umstecken, im Log `Target voltage` ≈ 1.8 V prüfen.
- Trigger: Der MCU-Link hat in L02 die Fenster bei 1.81 V erkannt, also funktioniert der Trigger-Eingang auch mit 1.8-V-Pegel.
- Board (Schema `Schematic_TinyK22_V1_3.pdf`): An +3V3 hängen K22, VBAT über BAS40-05W (D3), Blaue LED D4 über R10 1k an PTC2 (low-aktiv, `tinyK22/src/leds_config.h`), VOUT33 des K22 über JP2, optional U4 (TC1262-33, Bestückung unten) und SD-Halter. Der K20-Programmer hängt an +3V3_PRG (stromlos).
- **Risiko Funktion (T17: LED leuchtet nur noch sehr schwach, Blinken gerade sichtbar):** Eine blaue LED braucht typisch deutlich mehr als 1.8 V Flussspannung (Allgemeinwissen, kein LED-Datenblatt vorhanden). Der LED-Marker bleibt dann vermutlich dunkel, der Trigger markiert das Fenster weiterhin. Beim LPC804 (L02) ist die gleiche Frage offen (Abschnitt 6). Mit dem Team bzw. Dozenten klären, ob das als „gleiche Funktion“ gilt.
- U4 (TC1262-33) ist auf den Team-Boards bestückt (Sichtprüfung Felix, 09.12.2026). Folge: Bei externer Speisung an +3V3 und stromlosem +5V liegt der Reglerausgang an der Messspannung, der Eingang hängt am Netz +5V (dort auch VREGIN des K22, U5, C11/C13). Ob über U4 rückwärts Strom nach +5V fliesst (z. B. über eine Body-Diode), ist ohne Datenblatt des TC1262 nicht belegt. Falls ja, wäre es heute bei 3.3 V schon in allen Messungen enthalten und würde bei 1.8 V eher kleiner (weniger Spannung über der Diode). Für 1.8 V ist U4 also kein Hindernis. Da U4 auf beiden Boards bestückt ist, erklärt seine Bestückung allein den Unterschied aus B11 nicht.

### B13: tinyK22 Modultakte sind schon minimal, Abschalten bringt nichts Messbares

- Code: Die Firmware gibt nur PORTC (LED, `leds_config.h`), PORTE (Trigger, `trigger.c`), LPTMR und PIT (`LowPower.c`) frei; PORTA nur mit `LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP 1` (aus). `BOARD_InitBootPeripherals()` ist leer (`board/peripherals.c`), Debug-Konsole/I2C aus `board.c` werden nicht aufgerufen. `RTC_CR_OSCE: Enabled` steht nur im Konfigurationskommentar von `board/clock_config.c`, kein Code schaltet den RTC-Oszillator ein (RTC-Adder laut Datenblatt Tab. 7 ohnehin 0.36 µA).
- Register am laufenden Board (Firmware T18, J-Link `mem32`, nur gelesen, 09.12.2026), dekodiert mit den Masken aus `sdk/devices/MK22F51212/MK22F51212.h`:
  - `SIM_SCGC4 = 0xF0100030`: nur VREF-Gate (Bit 20) und reservierte Bits; kein UART/I2C/USB/CMP.
  - `SIM_SCGC5 = 0x00042983`: LPTMR, PORTC, PORTE (+ reservierte Bits).
  - `SIM_SCGC6 = 0x40800001`: FTF (Flash, nötig), PIT (+ reserviertes Bit 30); kein FTM/ADC/DAC/SPI/LPUART/RTC.
  - `SIM_SCGC7 = 0x00000002`: DMA-Gate an (DMA nicht benutzt).
  - `SIM_CLKDIV1 = 0x01230000`: Core 80 MHz, Bus 40 MHz, FlexBus 26.7 MHz, Flash 20 MHz.
  - `MCG_C1 = 0x02` (IRCLKEN: Slow IRC als MCGIRCLK im RUN an, nicht im Stop), `MCG_C5 = 0x43`, `MCG_C6 = 0x50` (PLL 8 MHz / 4 × 40 = 80 MHz), `MCG_S = 0x6E`; `OSC_CR = 0x80` (OSCERCLK nur im RUN).
- Folgerung: Ausser den nötigen Takten sind nur das VREF- und das DMA-Gate offen, ohne dass die Module arbeiten. Die Differenz zwischen „alle Peripherietakte aus“ und „alle an“ im Datenblatt (Tab. 6, RUN 80 MHz: 16.6 / 22.8 mA) betrifft ca. 30 Module; Abschalten der zwei offenen Gates und des Slow IRC (Tab. 7: 52 µA) bringt höchstens im µA-Bereich bis wenige 10 µA, gegen ca. 20 mA beim Sortieren nicht messbar. Keine Messung dafür. Dass unser Sortierstrom (ca. 20 mA inkl. ca. 0.24 mA Board) über 16.6 mA liegt, erklären die Gates nicht; das Datenblatt misst mit anderem Code (Ursache nicht geprüft).

### B14: LPC804 NOP-Warteschleife hängt von der Lage im Flash ab (L04)

- Beobachtung: In L04 dauert die 3-s-Pause 3.230 s, in L03b 3.022 s (+6.9 %), obwohl Pause und Faktor 7/11 unverändert sind (`application.c:66`, `IncludeMcuLibConfig.h`).
- Die CPU läuft nicht langsamer: Die Sortierphase im Fenster ist gleich lang (L04 195.8 ms, L03b 194.7 ms aktiv inkl. Marker).
- Unterschied im Binary (objdump, beide Builds aus demselben Stand, nur `LP_CONFIG_SLEEP_IN_JOB` 0/1): Die innere Warteschleife `McuWait_WaitCycles` liegt in L03b bei `0x37e2`, in L04 bei `0x391c`; der Maschinencode von `McuWait_WaitLongCycles` ist identisch, nur verschoben.
- **Vermutung (nicht bewiesen):** Die Dauer der NOP-Schleife hängt davon ab, wie sie im Flash liegt (Ausrichtung zu den Flash-Zugriffen). Die Kalibrierung 7/11 gilt damit nur für das Binary von L03b.
- Wirkung auf die Messgrösse: Im Fenster laufen nur noch die Marker (3 × 1 ms) über diese Schleife, also ca. +0.2 ms; Energie ca. +0.05 %, vernachlässigbar. Die Pause liegt ausserhalb des Fensters.
- Folgerung: Zeitgenaue Wartezeiten nur mit Hardware-Timer. Kandidat: auch die Marker mit dem WKT (wie T18 beim tinyK22).

### B15: LPC804 Trigger-Fenster endet beim Aufwachen aus Deep-sleep (L05)

- In L05 endet jedes Trigger-Fenster genau am Ende des Deep-sleep (letztes Sample 0.137 mA); der Stoppmarker (ca. 1.4 ms) fehlt. In L04 (Sleep) ist er im Fenster.
- Ohne Trigger aufgenommen: kein Stromstoss beim Aufwachen (max. 1.86 mA). Die Erklärung beim tinyK22 (Fensterende bei der Stromspitze, T17) passt hier also nicht.
- Ursache **offen**. Ob der Trigger-Pin PIO0_9 beim Aufwachen kurz low geht oder der MCU-Link das Ende anders erkennt, liesse sich nur mit einem Oszilloskop am Trigger-Pin klären.
- Wirkung: ca. 4 µJ (0.6 %), als Korrektur ausgewiesen.

### B16: LPC804 Release-Build mit LTO hängt im HardFault, Ursache naked ResetISR

- Erster L06-Versuch: kein Trigger-Fenster, Strom konstant 3.55 mA über 10 s.
- GDB (LinkServer gdbserver, `arm-none-eabi-gdb` im DevContainer): CPU steht in `McuHardFault_HandlerC`; gesicherter PC 0x0d0c in `memcpy` (`str r4,[r5,r6]`), aufgerufen aus `McuLED_GetDefaultConfig`, Ziel 0x10000fec, Länge 24 Byte. Das Ziel liegt **über dem Stack-Anfang** 0x10000fe0 (Vektor 0); 0x10000fec + 24 überschreitet das RAM-Ende 0x10001000 → Busfehler.
- Ursache: `ResetISR` ist `__attribute__ ((naked))` (`lpc804/sdk/startup/startup_lpc804.c:283`), hat also keinen Stack-Rahmen. Mit `-flto` wurde `main()` samt Initialisierung in `ResetISR` eingesetzt (Fehlerstelle `ResetISR+216`); lokale Variablen lagen dadurch ohne Platzreservierung über dem Stack.
- Korrektur: `__attribute__((noinline))` an `main` (`lpc804/src/main.c`). Danach ruft `ResetISR` `main` per `bl` auf, `main` beginnt mit `push`. Das SDK bleibt unverändert. Im Debug-Build (ohne LTO, -O0) hat das Attribut keine Wirkung auf den Ablauf.
- Ausserdem bestätigt B2: Mit dem `-O0` aus `CMakeLists.txt` war der Release-Build bisher gar nie optimiert, deshalb trat der Fehler vorher nicht auf.

## 6. Offene Punkte (nicht belegt)

- tinyK22: Im VLPS (T08) fliessen 0.975 mA statt erwartet ca. 0.24 mA (VLPS + Quarz laut Datenblatt). Kandidaten für die ca. 0.7 mA, keiner geprüft: (a) Trigger PTE1 ist während des ganzen Fensters High und treibt J19 Pin 13 des MCU-Link (Last unbekannt); (b) SWD-Leitungen in den stromlosen K20 (2.2); (c) Pins mit Pull-ups/-downs oder schwebende Eingänge (Folien Teil 5 „Pins“); (d) Board-Bauteile an +3V3 (Schema prüfen). Geprüft (a), ohne Trigger-Gating gemessen, Mittel aller Samples < 2 mA (= VLPS-Stufe, ca. 11 % der Zeit, passt zu 0.5 s von 3.5 s): mit Trigger-Kabel 0.973 mA, Kabel abgezogen 0.940 mA. Der Trigger-Eingang kostet also ca. 0.033 mA (z. B. ein Pull-down von ca. 100 kΩ am MCU-Link, nicht geprüft), er erklärt die 0.7 mA nicht. Er gehört zum Messaufbau, nicht zum Board, und ist in allen Trigger-Messungen gleich enthalten. Zu (c): `BOARD_InitPins()` (`tinyK22/board/pin_mux.c`) ist leer, alle Pins stehen auf Reset-Zustand, darunter die SWD-Pins mit internen Pull-ups (PTA1, PTA3), die zum K20 führen (Schema Folie 14, Teil 2). Geprüft (b)/(c) für PTA0–PTA4 mit T10: kein Effekt, ausgeschlossen. Geprüft Quarz in VLPS mit T12 (LPTMR mit LPO): Schlafstrom von 0.973 auf 0.678 mA, also ca. 0.30 mA durch den Quarz. Offen bleiben ca. 0.68 mA, deutlich über dem VLPS-Wert des MCU laut Datenblatt (einige µA). Geprüft mit T13 (K22 dauerhaft in VLLS0): 0.639 mA, der Rest kommt also vom Board bzw. Messaufbau, nicht vom K22. Offen: Kontrolle im kleineren Messbereich (Offset), Verbraucher auf dem Board im Schema suchen. **Nachtrag 09.12.2026 (B11):** Auf Felix' Aufbau beträgt der Schlafstrom mit gleicher Firmware nur 0.244 mA, im 50-mA-Bereich gleich (0.245 mA). Die ca. 0.43 mA Unterschied kommen also von Jans Aufbau (Board-Exemplar, MCU-Link oder Verkabelung), nicht vom Board-Design und nicht von der Firmware. Prüfidee: Jans Board an Felix' MCU-Link messen und umgekehrt (je eine Änderung).
- tinyK22: Strompulse während VLPS nur im 50-mA-Bereich (verworfene Aufnahme `T16-50mA`), Ursache unbekannt.
- tinyK22 bei 1.8 V (T17): Trigger-Fenster endet beim Aufwachen zu früh (Vermutung: Vdd-Einbruch bei der Stromspitze, Trigger-Schwelle des MCU-Link nicht nachgeschaut). Blaue LED bei 1.8 V **leuchtet sehr schwach**, Blinken gerade noch sichtbar (Sichtprüfung Felix, 09.12.2026; erste Beobachtung „dunkel“ korrigiert). Funktion „LED-Marker“ damit erfüllt, aber schlecht sichtbar; ggf. mit Dozent bestätigen. Der LED-Strom selbst ist für die Energie unerheblich (T12: ca. +0.7 mA während 1 ms pro Marker ≈ 2 µJ), die Ersparnis von T17 kommt also nicht vom Wegfall der LED.


- tinyK22: Abweichendes Fenster 5 in T01 (Ursache unbekannt). In T02 (anderes Board) gleiches Muster in Fenster 4: Pause davor 2.105 s statt 3.004 s, Fenster 518.3 statt 520.4 ms. Die Pause ist jeweils genau ca. 0.9 s kürzer, also vermutlich systematisch und kein Zufall. Ebenso in T03, Fenster 5 (Pause 2.204 s, Fenster 508.0 statt 510.1 ms), in T04, Fenster 4 (Pause 2.208 s, Fenster 507.8 ms), und in der verworfenen T03b-50mA, Fenster 4 (507.8 ms). In T05, T06 und T03b nicht beobachtet. Geprüft und verworfen: Abschneiden am Messende. Das abweichende Fenster endet zwar bei T02 und T03 genau am letzten Sample, bei T01 folgt aber noch ein normales Fenster 6, und bei T05 endet ein normales Fenster am letzten Sample. Bisher tritt die Abweichung höchstens einmal pro Aufnahme auf, nach 9.7–13.3 s.
- tinyK22: Strom über SWD-Leitungen in den stromlosen K20 (B8 bzw. 2.2).

- Ursache der 16 % Stromreduktion bei 1.8 V (B6).
- Ob die grüne LED bei 1.8 V noch sichtbar blinkt (Funktion), noch zu bestätigen.

- Exakte Ursache des Faktors 1.575 (B1); direkte Messung der Sortierdauer.
- Ob LED-Strom des LPC804 im Messpfad liegt (B3); Prüfidee: Messung mit/ohne LED-Aufruf.
- Ob am Netz VDD_LPC804 weitere Lasten aktiv sind: Das Schema nennt „Dummy loads so simulate varying current consumption“ im LPC804-Bereich; deren Zustand ist aus dem Schema-Text nicht ablesbar.
- tinyK22: Stromwerte RUN/WAIT/STOP/VLPS aus Datenblatt K22P121M120SF7 noch nachtragen; passendes RM (SF7RM) fehlt (B9).

## 7. Planung der Messungen (Stand 09.12.2026)

Hypothesen vor der jeweiligen Messung, Ergebnisse in Abschnitt 4. Bis auf L07 und T20 sind alle Zeilen gemessen. IDs der frühen Planzeilen nachträglich auf die Messnummern umgestellt.

| ID | Änderung | erwarteter Effekt (Hypothese) |
|---|---|---|
| L02 | Vdd 1.8 V statt 3.3 V (nur Kabel an J9 In umstecken) | Leistung sinkt, P_dyn ~ U² |
| L03 | Nur Timing korrigiert: NOP-Korrektur in `IncludeMcuLibConfig.h:72` aktivieren (`#if 0` → `#if 1`), sonst nichts | Wartezeiten näher an nominal, Fenster kürzer als 986 ms; Energie sinkt ohne Low-Power |
| L04 | **Gemessen 09.12.2026 (Abschnitt 4): −37.3 % zu L03b.** 500 ms im Job per `LP_SleepMs(500)` im Modus Sleep statt `McuWait_WaitOSms(500)` (`LP_CONFIG_SLEEP_IN_JOB 1` in `lpc804/src/LowPower.h`), Wecken per WKT mit LPOsc 1 MHz ±3 % (Datenblatt LPC804 Tab. 17, Fig. 14); LPOsc in `LP_InitWkt()` eingeschaltet (`POWER_DisablePD(kPDRUNCFG_PD_LPOSC)`), WKT-ISR startet den Timer nicht mehr neu, Prüfen/Einschlafen mit gesperrten Interrupts. Debug-Build (-O0, wie L01/L02), Disassembly: `bl LP_SleepMs` statt `McuWait_Waitms(500)`. Vdd 1.8 V, Vergleich mit L03b. Danach L05 Deep-sleep, L06 Power-down (nur `LP_LOW_POWER_MODE` ändern) | Wartephase: Sleep laut Datenblatt Tab. 12 ca. 0.6 mA statt ca. 1.3 mA aktiv, Fenster ca. 290 ms kürzer, weil der WKT genau 500 ms misst statt ca. 790 ms (B1) |
| L06 | Compiler -Os (nach Fix B2) | Sortierphase kürzer |
| T01 | tinyK22 Baseline | Referenz |
| T03 | Release-Build (`-Os`), danach `EPP_OPT=-O2/-O3` (B10); je bei HSRUN 120 MHz und VLPR 4 MHz | Sortierphase (~17 ms) kürzer, kleiner Effekt, da Warten dominiert (B8) |
| T05 | RUN 80 MHz statt HSRUN 120 MHz (`PL_CONFIG_CLOCK PL_CLOCK_RUN_80_MHZ`, Code vorhanden seit `84f9f28`) | Voraussetzung für Low-Power (B9); Strom beim aktiven Warten tiefer, Fensterdauer gleich |
| T07 | 500 ms Warten in WAIT + LPTMR statt aktivem Warten | Strom in Phase B tiefer (Core-Takt aus) |
| T08 | STOP (bzw. VLPS) + LPTMR statt WAIT, inkl. PEE-Rückschaltung | Strom in Phase B nochmals deutlich tiefer |
| T16 | **Gemessen 09.12.2026 (Felix, siehe Abschnitt 4): +7.6 % gegen T15, Sortieren nicht schneller, mehr Strom. Verworfen, Schalter wieder 0.** `selectionSort` aus dem RAM (`SORT_CONFIG_RUN_FROM_RAM 1` in `tinyK22/src/SelectionSort.h`), sonst wie T12 (`-Os`, LPO). Bauen `cmake --build --preset release`, flashen `epp.ps1 flash tinyk22 release`, messen `epp.ps1 measure tinyk22 T16`. Vergleich mit T12 (aktiv 11.44 ms, 1.993 mJ) | Sortierphase (ca. 8.8 ms) deutlich kürzer, falls Flash-Wartezyklen der Engpass sind (T14) |
| T18 | **Gemessen 09.12.2026 (Felix, Abschnitt 4): −6.7 % zu T15, Marker-Zeiten unverändert. Übernommen (Schalter 1).** Marker: die 3 × 1 ms aktives Warten in `blink()` (`application.c`) durch WAIT ersetzt (`LP_CONFIG_MARKER_WAIT 1` in `LowPower.h`, `LP_WaitMs()` in `LowPower.c`). Wecker PIT Kanal 0 am Bustakt (40 MHz bei RUN 80 MHz laut `board/clock_config.c`, OUTDIV2 /2; Periode zur Laufzeit aus `CLOCK_GetFreq(kCLOCK_BusClk)`), da der LPTMR mit LPO (1 kHz) für 1 ms zu grob ist und VLPS pro Aufwachen ca. 1 ms PLL-Neustart kostet. Prüfen und Einschlafen mit gesperrten Interrupts (`cpsid` … `wfi` … `cpsie`), damit kein Interrupt zwischen Prüfen und `wfi` verloren geht. Disassembly: 3 Aufrufe `bl LP_WaitMs` mit `r0 = 1` in `workerJob`, Flag wird in der Schleife jedes Mal neu gelesen. m_text 5784 B (mit Schalter 0: 4808 B, gleich wie T15). Bauen `cmake --build --preset release`, flashen `epp.ps1 flash tinyk22 release`. Vergleich mit T17 (1.8 V) bzw. T15 (3.3 V), genau eine Änderung. Prüfen: Marker weiterhin ca. 1 ms (Stromverlauf) | aktive Phase ca. 3 ms kürzer (Fensterdauer bleibt) |
| T20 | Board-Grundstrom (T13, 0.64 mA) im kleineren MCU-Link-Messbereich kontrollieren (Offset des 350-mA-Bereichs?) und Verbraucher im Schema suchen | Klärt den grössten verbleibenden Posten (ca. 55 % der Energie) |
| T17 | Vdd 1.8 V statt 3.3 V (J9 In an J10 Pin 3), Firmware wie T15 (bereits geflasht), Felix' Aufbau, 350-mA-Bereich (B12) | K22-Anteil ca. −45 %; Board-Anteil unbekannt; LED-Marker vermutlich dunkel |
| T21 | **RTOS-Messreihe (Folien Teil 6), Stufe 0:** FreeRTOS an (`McuLib_CONFIG_SDK_USE_FREERTOS 1`), `RTOS_LP_MODE 0`: Idle Task dreht leer. Wartezeiten per `vTaskDelay` (LPTMR-Schlaf und PIT-Marker im RTOS aus), release `-Os`, RUN 80 MHz. Bauen/flashen/messen: `rtos_messreihe.ps1` | wie aktives Warten, ca. 20 mA im Fenster, E ca. 35 mJ (Grössenordnung T05) |
| T22 | Stufe 1: Idle Hook mit `dsb`/`wfi`/`isb` (WAIT), SysTick 1 kHz weckt jede ms | ca. WAIT-Niveau wie T07 (ca. 12 mA), etwas mehr wegen 1000 Aufwachvorgängen pro Sekunde |
| T23 | Stufe 2: Tickless Idle (`configUSE_TICKLESS_IDLE 1`), SysTick, WFI in `McuRTOS_vOnPreSleepProcessing`, der Idle Hook schläft nicht (sonst doppelt) | leicht unter T22: SysTick (24 Bit bei 80 MHz) weckt nur noch ca. alle 210 ms |
| T24 | Stufe 3: Tickless Idle, RTOS-Tick vom LPTMR0 am LPO 1 kHz (`configSYSTICK_USE_LOW_POWER_TIMER 1`), Schlaf in VLPS (`LP_EnterLowPowerMode()`, PLL danach wieder PEE) | Grössenordnung T12 (ca. 2 mJ) plus RTOS-Overhead, Fenster wegen LPO ca. 1.5 % länger |
| L07 | **Offen, nicht gemessen.** Power-down statt Deep-sleep (`LP_MODE_POWER_DOWN` in `lpc804/src/LowPower.h`) | höchstens die 131 µJ des Schlafs in L06 (28 %) kleiner |

**Umsetzung RTOS-Messreihe (T21 bis T24, gemessen 09.12.2026, Ergebnisse Abschnitt 4):** Stufe beim Konfigurieren mit `-DEPP_RTOS_LP=<0..3>` (`tinyK22/CMakeLists.txt`); nur dann wird FreeRTOS gebaut, ohne den Schalter bare-metal (Stand nach Merge, `tinyK22/src/IncludeMcuLibConfig.h`). Hooks in `tinyK22/src/FreeRtosHooks.c`. Im RTOS-Betrieb sind `LP_CONFIG_USE_LP_TIMER` und `LP_CONFIG_MARKER_WAIT` 0 (`LowPower.h`): alle Wartezeiten laufen über `vTaskDelay`, damit der Idle Task schlafen kann. In Stufe 3 gehört LPTMR0 dem RTOS-Tick. PMPROT für VLPS setzt jetzt `LP_Init()`. SystemView-Hooks aus (`configUSE_SEGGER_SYSTEM_VIEWER_HOOKS 0`), Task-Stack 800 B. Die Marker-Wartezeit `vTaskDelay(1)` dauert bis zum nächsten Tick, also 0–1 ms statt 1 ms. Vorab geprüft: alle vier Stufen kompilieren und linken (arm-none-eabi-gcc 13.2, `-Os`). Im Disassembly hat Stufe 0 kein `wfi`, Stufe 1 `wfi` im Idle Hook, Stufe 2 `wfi` in `McuRTOS_vOnPreSleepProcessing`, Stufe 3 dort den Sprung nach `LP_EnterLowPowerMode` und `LPTMR0_IRQHandler` aus dem FreeRTOS-Port. Auf dem Target geprüft: alle vier Stufen laufen (Messungen T21 bis T24).
