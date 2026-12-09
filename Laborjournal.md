# Laborjournal EPP Power: Energie pro workerJob

Team: <!-- TODO: Namen eintragen --> …
Modul EPP, HS 2026. Stand: 09.12.2026.

Alle Messdaten (`.bin.zip`, `.csv`), der Code und das ausführliche Messprotokoll mit Einzelwerten und Belegen (`Messprotokoll.md`) liegen im Team-Repository. Die IDs in diesem Journal (z. B. `JV-T4`) verweisen auf die Messungen dort.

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
- Wiederholbarkeit: Streuung der Fenster einer Messung höchstens ±2 %, Wiederholung derselben Firmware +0.2 % (JV-T1/JV-T1b).
- Vorgehen: pro Messung genau **eine** Änderung gegenüber der Vorgängermessung.

<!-- TODO: Foto Messaufbau tinyK22 am MCU-Link Pro, z. B. ![Aufbau tinyK22](docs/aufbau_tinyk22.jpg) -->
<!-- TODO: Foto Messaufbau LPC804 -->
<!-- TODO: Screenshot Stromverlauf eines Fensters (Sortieren, Schlaf, Aufwachen) -->

## 3. Ergebnisse tinyK22

| Aufbau | Ausgang | bester Stand | Reduktion |
|---|---|---|---|
| Board und MCU-Link Jan | JV-T0, Original: 55.71 mJ | JV-T10: 1.993 mJ | −96.4 % |
| Board und MCU-Link Felix | FK-T10 (Firmware wie JV-T10): 1.233 mJ | FK-T17: 0.685 mJ | −44 % zusätzlich |

![tinyK22: Energie pro workerJob je Schritt](docs/tinyk22_energie.png)

Dieselbe Firmware ergibt auf den beiden Aufbauten 1.993 bzw. 1.233 mJ. Die Differenz liegt vollständig im Schlafstrom (0.68 gegen 0.24 mA), die aktive Phase ist gleich. Darum werden Änderungen nur innerhalb desselben Aufbaus verglichen.

### Übernommene Massnahmen

| Schritt | Massnahme | Wirkung | Warum |
|---|---|---|---|
| JV-T1 | Release-Build `-Os` statt Debug `-O0` | −5 % | Sortierphase 17 → 7 ms. Wenig, weil im Original ca. 97 % der Energie aktives Warten sind |
| JV-T2 | 80 MHz (RUN) statt 120 MHz (HSRUN) | −35 % | weniger Strom beim Warten; vor allem Voraussetzung: aus HSRUN erlaubt der K22 keinen Low-Power-Modus |
| JV-T3 | 500 ms in WAIT statt aktiv warten, Timer LPTMR weckt | −41 % | CPU-Kern angehalten |
| JV-T4 | VLPS statt WAIT, nach dem Aufwachen PLL wieder auf 80 MHz | −83 % | fast der ganze Chip schläft, **grösster Einzelschritt** |
| JV-T7 | VLPS mit `-Os` | −30 % | aktive Phase 28 → 11 ms; sie zählt erst jetzt |
| JV-T10 | LPTMR vom internen 1-kHz-Oszillator (LPO) getaktet, Quarz im Schlaf aus | −19 % | Quarz kostete im Schlaf 0.30 mA |
| JV-T14¹ | Marker-Wartezeiten (3 × 1 ms) in WAIT, Timer PIT weckt | −6.7 % | 11.3 statt 19.7 mA während der Marker; Marker bleiben 1 ms lang |
| FK-T16 | Versorgung 1.8 V statt 3.3 V | −41 % | Strom des K22 hängt kaum von der Spannung ab (interner Regler, Datenblatt Tab. 6), Leistung sinkt linear mit der Spannung |
| FK-T17 | 1.8 V und Marker in WAIT | −44 % gegen FK-T10 | |

¹ JV-T13 und JV-T14 wurden von Jan geplant und auf Felix' Aufbau gemessen; Vergleich gegen FK-T10.

Bei 1.8 V beendet der MCU-Link das Trigger-Fenster ca. 1 ms zu früh, genau beim Stromstoss des Aufwachens. Der fehlende Rest des Stoppmarkers wurde aus einer Aufnahme ohne Trigger bestimmt und addiert (FK-T16: gemessen 0.686, korrigiert 0.726 mJ; FK-T17: 0.661 bzw. 0.685 mJ). Die Funktion selbst läuft dabei unverändert: Schlafdauer und Jobabstand sind gleich wie bei 3.3 V.

### Geprüft und verworfen

| Versuch | Ergebnis | Erkenntnis |
|---|---|---|
| `-O3` statt `-Os` (JV-T6, JV-T12) | ±0 bis +2.5 % | weniger Befehle, aber nicht schneller |
| Sortieren aus dem RAM (JV-T13¹) | +7.6 % | gleich schnell, mehr Strom: der Flash ist nicht der Engpass |
| Debug-Pins im Schlaf abschalten (JV-T8) | ±0 | nicht Ursache des Schlafstroms |
| LPTMR vom 32-kHz-Oszillator (JV-T9) | wacht nicht auf | verworfen, stattdessen LPO (JV-T10) |
| unbenutzte Modultakte abschalten | nicht gemessen | Register ausgelesen: es laufen nur die benötigten Takte |
| 4 MHz (VLPR) statt 80 MHz (JV-T5) | schlechter als Schlafen | pro Takt fast doppelt so viel Energie wie bei 80 MHz |

## 4. Ergebnisse LPC804

| ID | Änderung | Energie pro Job | Δ |
|---|---|---|---|
| FK-L0 | Original, 3.29 V | 6.056 mJ | – |
| FK-L1 | Versorgung 1.8 V | 2.777 mJ | −54 % |

Auch beim LPC804 speist VDD einen internen Regler: Der Strom sinkt nur um 16 %, die Energie wegen der tieferen Spannung um 54 %.

<!-- TODO: LPC804 FK-L3 (500 ms schlafen, WKT weckt) ist gebaut, aber nicht gemessen. Entweder messen und hier eintragen oder den nächsten Satz stehen lassen. -->
Nächster Schritt wäre wie beim tinyK22 das Schlafen während der 500 ms (Wecken mit dem Self-Wake-up-Timer, Code vorbereitet), danach der Release-Build.

## 5. Gleiche Funktion

| Prüfpunkt | Wie geprüft |
|---|---|
| 500 × Sortieren läuft | Maschinencode: Schleife mit 500 Aufrufen bleibt in jedem Build erhalten; Sortierphase im Stromverlauf sichtbar |
| 500 ms Wartezeit | Fensterdauer jeder Messung (tinyK22 513–529 ms je nach Build; Abweichungen kommen vom Takt des Weck-Timers, beobachtet bis ca. 1.5 %) |
| LED-Marker je 1 ms | Stromstufe der LED im Verlauf sichtbar, Marker in WAIT weiterhin 1.0 ms |
| LED bei 1.8 V | leuchtet schwächer, Blinken sichtbar (Sichtprüfung) |
| Ablauf | Fenster in regelmässigem Abstand von 3.53 s, also kein Neustart und kein Hängenbleiben |

## 6. Erkenntnisse und Reflexion

1. **Zuerst messen, wo die Energie hingeht.** Im Original ist fast alles aktives Warten. Der Compiler bringt erst etwas, wenn das Warten durch Schlaf ersetzt ist (−5 % vorher, −30 % nachher).
2. **Schnell arbeiten, dann tief schlafen.** Ein tieferer Takt spart nur beim Warten. Für die Arbeit selbst ist 80 MHz effizienter als 4 MHz.
3. **Massnahmen hängen voneinander ab.** Ohne Taktwechsel kein Schlafmodus, ohne Weckquelle kein Schlaf, ohne PLL-Rückschaltung falscher Takt nach dem Aufwachen.
4. **Spannung wirkt linear, nicht quadratisch.** Die U²-Regel gilt für die Kernspannung; beide Mikrocontroller erzeugen diese intern.
5. **Messaufbau und Messgerät prüfen.** Gleiche Firmware ergibt auf zwei Aufbauten verschiedene Werte; Messbereich-Jumper wirken erst nach Neustart des MCU-Link; bei 1.8 V endet das Trigger-Fenster zu früh.
6. **Hypothesen einzeln testen.** So wurden plausible Vermutungen widerlegt, z. B. „der Flash bremst das Sortieren“ (JV-T13).

Bewusste Grenzen: Der höhere Schlafstrom von Jans Aufbau (ca. 0.44 mA mehr) ist nicht zugeordnet; er liegt nicht am K22 (Messung mit K22 im tiefsten Modus VLLS0, JV-T11). Beim LPC804 sind die Low-Power-Modi noch nicht gemessen.

## Anhang: alle Messungen

Energie pro Job, Mittel über die Fenster. Vdd 3.3 V, wenn nicht anders angegeben. Build: Debug = `-O0`, Release = `-Os`.

| ID | Aufbau | Änderung gegenüber Vorgänger | E pro Job [mJ] |
|---|---|---|---|
| FK-L0 | Felix | LPC804 Original, Debug, 15 MHz | 6.056 |
| FK-L1 | Felix | LPC804 1.8 V | 2.777 |
| FK-T0 | Felix | tinyK22 Original, Debug, 120 MHz | 54.75 |
| JV-T0 | Jan | tinyK22 Original (Wiederholung, anderes Board) | 55.71 |
| JV-T1 | Jan | Release `-Os` | 52.76 |
| JV-T1b | Jan | Wiederholung JV-T1 | 52.87 |
| JV-T6 | Jan | `-O3` statt `-Os` | 54.10 |
| JV-T2 | Jan | 80 MHz statt 120 MHz (Debug) | 36.28 |
| JV-T5 | Jan | 4 MHz VLPR statt 120 MHz (Debug) | 6.350 |
| JV-T3 | Jan | wie JV-T2, 500 ms in WAIT | 21.30 |
| JV-T4 | Jan | VLPS statt WAIT | 3.518 |
| JV-T7 | Jan | wie JV-T4, Release `-Os` | 2.462 |
| JV-T8 | Jan | Debug-Pins im Schlaf aus | 2.464 |
| JV-T9 | Jan | LPTMR vom 32-kHz-Oszillator | ungültig (wacht nicht auf) |
| JV-T10 | Jan | LPTMR vom LPO, Quarz im Schlaf aus | 1.993 |
| JV-T11 | Jan | Diagnose: K22 dauerhaft in VLLS0 | 0.639 mA (kein Job) |
| JV-T12 | Jan | wie JV-T10, `-O3` | 1.979 |
| FK-T10 | Felix | Firmware wie JV-T10 (Bezug für Felix' Aufbau) | 1.233 |
| JV-T13 | Felix | Sortieren aus dem RAM | 1.327 |
| JV-T14 | Felix | Marker in WAIT | 1.150 |
| FK-T16 | Felix | wie FK-T10, 1.8 V | 0.726 (gemessen 0.686) |
| FK-T17 | Felix | wie JV-T14, 1.8 V | 0.685 (gemessen 0.661) |
