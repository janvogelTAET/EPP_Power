# Laborjournal EPP Power: Energie pro workerJob

Team: Felix Kaufmann, Jan Vogel, Tom Walker  
Modul EPP, HS 2026. Stand: 09.12.2026.

Alle Messdaten (`.bin.zip`, `.csv`), der Code und das ausführliche Messprotokoll mit Einzelwerten und Belegen (`Messprotokoll.md`) liegen im Team-Repository. Die IDs in diesem Journal (z. B. `T08`) verweisen auf die Messungen dort.

## 1. Aufgabe und Messgrösse

Ziel: die Energie der Blinky-Projekte auf tinyK22 (NXP K22FN512) und LPC804 senken, bei **gleicher Funktion**. Die Funktion ist in beiden Projekten der `workerJob()` in `src/application.c`:

1. Trigger-Pin high, Startmarker: 1 ms warten, LED 1 ms an
2. 500 × Selection Sort auf einem Feld mit 15 Elementen
3. 500 ms warten
4. Stoppmarker: LED 1 ms an, Trigger-Pin low
5. 3 s Pause (ausserhalb der Messung)

**Messgrösse: Energie pro workerJob** = Energie, solange der Trigger-Pin high ist.

## 2. Messaufbau und Methode

- MCU-Link Pro speist das Board über den Strommesspfad J9 und misst mit 50 kS/s. Der Trigger-Pin des Boards ist mit dem Trigger-Eingang J19 Pin 13 verbunden.
- tinyK22: Speisung an +3V3, Messbereich 350 mA, kein USB am Board. LPC804 (auf dem MCU-Link): J10-Jumper entfernt, Speisung über J9 an VDD_LPC804, Messbereich 50 mA.
- Messung: `LinkServer measure … --trigger level-high`, 15 s, also 4–6 Jobs pro Messung.
- Auswertung: Aus der CSV wird pro Trigger-Fenster ∫ P dt berechnet und über die Fenster gemittelt. Die Summen-Energie, die LinkServer am Ende ausgibt, gilt für die ganze Messdauer und wird nicht verwendet.
- Wiederholbarkeit: Streuung der Fenster einer Messung höchstens ±2 %, Wiederholung derselben Firmware +0.2 % (T03/T03b).
- Vorgehen: pro Messung genau **eine** Änderung gegenüber der Vorgängermessung.

<figure class="pair"><img src="docs/aufbau_tinyk22.jpg" alt="Messaufbau tinyK22"><img src="docs/aufbau_lpc804.jpg" alt="Messaufbau LPC804"><figcaption>Links: tinyK22 am MCU-Link Pro (Speisung über den Strommesspfad J9, Trigger an J19). Rechts: LPC804 auf dem MCU-Link Pro (Speisung über J9 und J10, SWD über das Flachbandkabel).</figcaption></figure>

## 3. Ergebnisse tinyK22

| Aufbau | Ausgang | bester Stand | Reduktion |
|---|---|---|---|
| Board und MCU-Link Jan | T02, Original: 55.71 mJ | T12: 1.993 mJ | −96.4 % |
| Board und MCU-Link Felix | T15 (Firmware wie T12): 1.233 mJ | T19: 0.685 mJ | −44 % zusätzlich |

![tinyK22: Energie pro workerJob je übernommenem Schritt, logarithmische Achse. Blau: Board und MCU-Link Jan, orange: Board und MCU-Link Felix; verglichen wird nur innerhalb eines Aufbaus. T17 und T19 mit korrigiertem Fensterende.](docs/tinyk22_energie.png)

Dieselbe Firmware ergibt auf den beiden Aufbauten 1.993 bzw. 1.233 mJ. Die Differenz liegt vollständig im Schlafstrom (0.68 gegen 0.24 mA), die aktive Phase ist gleich. Darum werden Änderungen nur innerhalb desselben Aufbaus verglichen.

### Übernommene Massnahmen

| Schritt | Massnahme | Wirkung | Warum |
|---|---|---|---|
| T03 | Release-Build `-Os` statt Debug `-O0` | −5 % | Sortierphase 17 → 7 ms. Wenig, weil im Original ca. 97 % der Energie aktives Warten sind |
| T05 | 80 MHz (RUN) statt 120 MHz (HSRUN) | −35 % | weniger Strom beim Warten; vor allem Voraussetzung: aus HSRUN erlaubt der K22 keinen Low-Power-Modus |
| T07 | 500 ms in WAIT statt aktiv warten, Timer LPTMR weckt | −41 % | CPU-Kern angehalten |
| T08 | VLPS statt WAIT, nach dem Aufwachen PLL wieder auf 80 MHz | −83 % | fast der ganze Chip schläft, **grösster Einzelschritt** |
| T09 | VLPS mit `-Os` | −30 % | aktive Phase 28 → 11 ms; sie zählt erst jetzt |
| T12 | LPTMR vom internen 1-kHz-Oszillator (LPO) getaktet, Quarz im Schlaf aus | −19 % | Quarz kostete im Schlaf 0.30 mA |
| T18 | Marker-Wartezeiten (3 × 1 ms) in WAIT, Timer PIT weckt | −6.7 % | 11.3 statt 19.7 mA während der Marker; Marker bleiben 1 ms lang |
| T17 | Versorgung 1.8 V statt 3.3 V | −41 % | Strom des K22 hängt kaum von der Spannung ab (interner Regler, Datenblatt Tab. 6), Leistung sinkt linear mit der Spannung |
| T19 | 1.8 V und Marker in WAIT | −44 % gegen T15 | |

Bei 1.8 V beendet der MCU-Link das Trigger-Fenster ca. 1 ms zu früh, genau beim Stromstoss des Aufwachens. Der fehlende Rest des Stoppmarkers wurde aus einer Aufnahme ohne Trigger bestimmt und addiert (T17: gemessen 0.686, korrigiert 0.726 mJ; T19: 0.661 bzw. 0.685 mJ). Die Funktion selbst läuft dabei unverändert: Schlafdauer und Jobabstand sind gleich wie bei 3.3 V.

### Geprüft und verworfen

| Versuch | Ergebnis | Erkenntnis |
|---|---|---|
| `-O3` statt `-Os` (T04, T14) | ±0 bis +2.5 % | weniger Befehle, aber nicht schneller |
| Sortieren aus dem RAM (T16) | +7.6 % | gleich schnell, mehr Strom: der Flash ist nicht der Engpass |
| Debug-Pins im Schlaf abschalten (T10) | ±0 | nicht Ursache des Schlafstroms |
| LPTMR vom 32-kHz-Oszillator (T11) | wacht nicht auf | verworfen, stattdessen LPO (T12) |
| unbenutzte Modultakte abschalten | nicht gemessen | Register ausgelesen: es laufen nur die benötigten Takte |
| 4 MHz (VLPR) statt 80 MHz (T06) | schlechter als Schlafen | pro Takt fast doppelt so viel Energie wie bei 80 MHz |
| FreeRTOS statt bare-metal (T21–T24) | bestenfalls 2.30 mJ, +15 % gegen T12 | Idle Hook mit WAIT halbiert den Strom; erst Tickless Idle mit dem Low-Power-Timer erlaubt VLPS; Tick und Taskwechsel kosten zusätzlich |

## 4. Ergebnisse LPC804

| ID | Änderung | Energie pro Job | Δ |
|---|---|---|---|
| L01 | Original, 3.29 V | 6.056 mJ | – |
| L02 | Versorgung 1.8 V | 2.777 mJ | −54 % |
| L03b | Wartezeiten korrigiert | 1.981 mJ | −29 % |
| L04 | 500 ms im Sleep-Modus, Timer WKT weckt | 1.242 mJ | −37 % |
| L05 | Deep-sleep statt Sleep | 0.730 mJ | −41 % |
| L06 | Release-Build `-Os` | 0.474 mJ | −35 % |

Auch beim LPC804 speist VDD einen internen Regler: Der Strom sinkt nur um 16 %, die Energie wegen der tieferen Spannung um 54 %.

Die Warteschleife des LPC804 zählt NOP-Befehle; ohne Korrektur dauert jedes Warten 1.575 × zu lange (500 ms → 790 ms). Die Korrektur der Vorlage (Faktor 6/10) machte die Wartezeiten 5 % zu kurz (L03), darum Faktor 7/11: Die 3-s-Pause dauert jetzt 3.02 s. Der Strom bleibt gleich, die Ersparnis kommt allein aus der korrekten Wartezeit. Damit erfüllt der LPC804 die geforderte Funktion (500 ms), und die folgenden Schritte vergleichen gegen diesen Stand.

L04: Während der 500 ms schläft der Kern, der Self-Wake-up-Timer (WKT, 1-MHz-Low-Power-Oszillator) weckt nach 499.4 ms. Strom in dieser Phase 0.71 statt 1.57 mA.

L05: Im Deep-sleep sind zusätzlich die Takte und der Flash abgeschaltet; nur der Low-Power-Oszillator für den WKT läuft. Strom im Schlaf 145 µA statt 0.71 mA. Damit entfallen nur noch 18 % der Energie auf den Schlaf, 82 % auf die 192 ms Sortieren im Debug-Build. Bei Deep-sleep endet das Trigger-Fenster beim Aufwachen ca. 1.4 ms zu früh; der fehlende Stoppmarker (ca. 4 µJ) ist im Wert 0.730 mJ eingerechnet (gemessen 0.726 mJ).

L06: Der Release-Build war wegen eines `-O0` in `CMakeLists.txt` bisher gar nicht optimiert. Korrigiert auf `-Os` mit Link-Time-Optimierung schrumpft das Sortieren von 192 auf 121 ms. Der erste Versuch hing im HardFault: Die Startfunktion `ResetISR` hat keinen Stack-Rahmen, und die Link-Time-Optimierung hatte `main` dort hineinkopiert. `main` als `noinline` markiert behebt das.

![LPC804 bei 1.8 V: Stromverlauf eines workerJob (jeweils zweites Trigger-Fenster der Messung). L03b wartet die 500 ms aktiv, L05 schläft sie im Deep-sleep, L06 sortiert zusätzlich mit optimiertem Code schneller.](docs/lpc804_fenster.png)

Von L03b zu L05 bleibt die aktive Phase gleich, die 500 ms Warten fallen von 1.57 mA auf 145 µA. L06 verkürzt danach die aktive Phase. Gesamt gegenüber dem Original bei 3.3 V (L01, 6.056 mJ): −92 %.

Nicht gemessen: Power-down statt Deep-sleep; er kann höchstens die 131 µJ des Schlafs (28 %) verkleinern.

## 5. Gleiche Funktion

| Prüfpunkt | Wie geprüft |
|---|---|
| 500 × Sortieren läuft | Maschinencode: Schleife mit 500 Aufrufen bleibt in jedem Build erhalten; Sortierphase im Stromverlauf sichtbar |
| 500 ms Wartezeit | Fensterdauer jeder Messung (tinyK22 513–529 ms je nach Build; Abweichungen kommen vom Takt des Weck-Timers, beobachtet bis ca. 1.5 %); LPC804 ab L03b: 3-s-Pause dauert 3.02 s |
| LED-Marker je 1 ms | tinyK22: Stromstufe der LED im Verlauf sichtbar, Marker in WAIT weiterhin 1.0 ms. LPC804: LED-Strom liegt nicht im Messpfad; Marker laufen über die NOP-Warteschleife, deren Dauer je nach Build bis ca. 7 % abweicht (Messprotokoll B14) |
| LED bei 1.8 V | leuchtet schwächer, Blinken sichtbar (Sichtprüfung) |
| Ablauf | Fenster in regelmässigem Abstand (tinyK22 3.53 s, LPC804 3.7–3.9 s), also kein Neustart und kein Hängenbleiben |

## 6. Erkenntnisse und Reflexion

1. **Zuerst messen, wo die Energie hingeht.** Im Original ist fast alles aktives Warten. Der Compiler bringt erst etwas, wenn das Warten durch Schlaf ersetzt ist (−5 % vorher, −30 % nachher).
2. **Schnell arbeiten, dann tief schlafen.** Ein tieferer Takt spart nur beim Warten. Für die Arbeit selbst ist 80 MHz effizienter als 4 MHz.
3. **Massnahmen hängen voneinander ab.** Ohne Taktwechsel kein Schlafmodus, ohne Weckquelle kein Schlaf, ohne PLL-Rückschaltung falscher Takt nach dem Aufwachen.
4. **Spannung wirkt linear, nicht quadratisch.** Die U²-Regel gilt für die Kernspannung; beide Mikrocontroller erzeugen diese intern.
5. **Messaufbau und Messgerät prüfen.** Gleiche Firmware ergibt auf zwei Aufbauten verschiedene Werte; Messbereich-Jumper wirken erst nach Neustart des MCU-Link; bei 1.8 V endet das Trigger-Fenster zu früh.
6. **Hypothesen einzeln testen.** So wurden plausible Vermutungen widerlegt, z. B. „der Flash bremst das Sortieren“ (T16).
7. **Ein RTOS schläft nur, wenn man es lässt.** Der Idle Task dreht ohne Hook leer (39.6 mJ). Mit Tickless Idle und VLPS erreicht FreeRTOS fast den bare-metal-Wert, bleibt aber 15 % darüber (T24 gegen T12).

Bewusste Grenzen: Der höhere Schlafstrom von Jans Aufbau (ca. 0.44 mA mehr) ist nicht zugeordnet; er liegt nicht am K22 (Messung mit K22 im tiefsten Modus VLLS0, T13). Beim LPC804 ist Power-down nicht gemessen, und die Ursache des zu frühen Fensterendes bei Deep-sleep ist offen (Messprotokoll B15).

## Anhang: alle Messungen

Energie pro Job, Mittel über die Fenster. Vdd 3.3 V, wenn nicht anders angegeben. Build: Debug = `-O0`, Release = `-Os`.

| ID | Aufbau | Änderung gegenüber Vorgänger | E pro Job [mJ] |
|---|---|---|---|
| L01 | Felix | LPC804 Original, Debug, 15 MHz | 6.056 |
| L02 | Felix | LPC804 1.8 V | 2.777 |
| L03 | Felix | Wartezeiten korrigiert, Faktor 6/10 (5 % zu kurz, verworfen) | 1.901 |
| L03b | Felix | Wartezeiten korrigiert, Faktor 7/11 | 1.981 |
| L04 | Felix | 500 ms im Sleep-Modus, WKT weckt | 1.242 |
| L05 | Felix | Deep-sleep statt Sleep | 0.730 (gemessen 0.726) |
| L06 | Felix | Release-Build `-Os` | 0.474 (gemessen 0.470) |
| T01 | Felix | tinyK22 Original, Debug, 120 MHz | 54.75 |
| T02 | Jan | tinyK22 Original (Wiederholung, anderes Board) | 55.71 |
| T03 | Jan | Release `-Os` | 52.76 |
| T03b | Jan | Wiederholung T03 | 52.87 |
| T04 | Jan | `-O3` statt `-Os` | 54.10 |
| T05 | Jan | 80 MHz statt 120 MHz (Debug) | 36.28 |
| T06 | Jan | 4 MHz VLPR statt 120 MHz (Debug) | 6.350 |
| T07 | Jan | wie T05, 500 ms in WAIT | 21.30 |
| T08 | Jan | VLPS statt WAIT | 3.518 |
| T09 | Jan | wie T08, Release `-Os` | 2.462 |
| T10 | Jan | Debug-Pins im Schlaf aus | 2.464 |
| T11 | Jan | LPTMR vom 32-kHz-Oszillator | ungültig (wacht nicht auf) |
| T12 | Jan | LPTMR vom LPO, Quarz im Schlaf aus | 1.993 |
| T13 | Jan | Diagnose: K22 dauerhaft in VLLS0 | 0.639 mA (kein Job) |
| T14 | Jan | wie T12, `-O3` | 1.979 |
| T15 | Felix | Firmware wie T12 (Bezug für Felix' Aufbau) | 1.233 |
| T16 | Felix | Sortieren aus dem RAM | 1.327 |
| T18 | Felix | Marker in WAIT | 1.150 |
| T17 | Felix | wie T15, 1.8 V | 0.726 (gemessen 0.686) |
| T19 | Felix | wie T18, 1.8 V | 0.685 (gemessen 0.661) |
| T21 | Jan | FreeRTOS, Idle Task dreht leer | 39.56 |
| T22 | Jan | FreeRTOS, Idle Hook mit WFI (WAIT) | 20.41 |
| T23 | Jan | FreeRTOS, Tickless Idle mit SysTick (WAIT) | 20.42 |
| T24 | Jan | FreeRTOS, Tickless Idle mit LPTMR (VLPS) | 2.299 |
