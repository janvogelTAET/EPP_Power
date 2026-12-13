# Laborjournal EPP Power

## 1. Aufgabe und Messgrösse

Ziel ist es, die Energie des vorgegebenen Blinky-Projekts auf dem tinyK22 (NXP K22FN512) und dem LPC804 zu senken, ohne die Funktion zu verändern. Die Funktion ist auf beiden Boards der `workerJob()` in `src/application.c`. Der Ablauf des workerJobs ist unten dargestellt.

1. Trigger-Pin auf high setzen, die Messung beginnt
2. 1 ms warten
3. Startmarker: LED einschalten, 1 ms warten, LED ausschalten
4. 500 × Selection Sort auf einem Array mit 15 Elementen
5. 500 ms warten
6. Stoppmarker: LED einschalten, 1 ms warten, LED ausschalten
7. Trigger-Pin auf low setzen, die Messung endet
8. 3 s Pause (ausserhalb der Messung)

**Messgrösse: Energie pro workerJob.** Das ist die Leistung, die das Board über die Zeit aufnimmt, um die Schritte 1 bis 7 einmal abzuarbeiten, also die Energie, solange der Trigger-Pin high ist.

## 2. Messaufbau und Methode

### 2.1 Messaufbau

- **tinyK22:** Der MCU-Link Pro speist den tinyK22 über den Stecker J9 (Pin Out/Target) und misst dabei den Strom mit 50 000 Samples/s, also alle 20 µs einen Messwert (Zeitstempel in der CSV in 20-µs-Schritten). Ein LED-Marker von 1 ms umfasst damit 50 Messwerte. Der Eingang von J9 hängt am 3V3-Pin von J10, GND von J9 ist mit GND des tinyK22 (Pin 40) verbunden. Der Trigger-Eingang des MCU-Link (J19 Pin 13) ist mit Pin 37 des tinyK22 verbunden. Messbereich 350 mA, während der Messung ist kein USB am Board.
- **LPC804:** Der LPC804 sitzt direkt auf dem MCU-Link Pro. Der Jumper J10 ist entfernt, damit der Strom durch den Messpfad fliesst: J10 3.3 V geht an J9 In, J9 Out an den mittleren Pin von J10 (VDD_LPC804). Der Trigger-Pin PIO0_9 ist ebenfalls mit J19 Pin 13 verbunden. Messbereich 50 mA.

<figure class="pair"><img src="docs/aufbau_tinyk22.jpg" alt="Messaufbau tinyK22"><img src="docs/aufbau_lpc804.jpg" alt="Messaufbau LPC804"><figcaption>Links der tinyK22 am MCU-Link Pro, rechts der LPC804 direkt auf dem MCU-Link Pro. Beide werden über den Strommesspfad J9 gespeist, der Trigger liegt an J19.</figcaption></figure>

### 2.2 Messung und Auswertung

- **Messung:** Jede Messung läuft 15 s mit `LinkServer measure … --trigger level-high`. Gemessen wird nur, solange der Trigger-Pin high ist. So enthält eine Messung meist 4 workerJobs (2 bis 6).
- **Auswertung:** Aus den CSV-Dateien wird für jedes Trigger-Fenster die Energie ∫ P dt berechnet und über die Fenster gemittelt. Die Summen-Energie, die LinkServer am Ende ausgibt, gilt für die ganze Messdauer inklusive Pausen und wird nicht verwendet.
- **Wiederholbarkeit:** Die Fenster einer Messung streuen um höchstens ±2 %. Dieselbe Firmware ein zweites Mal gemessen ergab +0.2 % (T03 und T03b).

### 2.3 Vorgehen im Team

Wir haben die Messungen im Team aufgeteilt und parallel auf mehreren Boards gemessen. Code, Messdaten (`.bin.zip`, `.csv`) und ein ausführliches Messprotokoll mit allen Einzelwerten und Belegen liegen in einem gemeinsamen Team-Repository.

Jede Messung hat eine ID: `T` steht für den tinyK22, `L` für den LPC804, die Nummer zählt die Messungen fortlaufend. Ein Buchstabe dahinter (z. B. `T03b`) bezeichnet eine Wiederholung. Alle Messungen sind im Anhang aufgelistet.

Pro Messung wurde genau **eine** Änderung gegenüber einer Bezugsmessung gemacht, immer auf demselben Aufbau. So lässt sich die Wirkung jeder einzelnen Massnahme sauber zuordnen.

Beim tinyK22 gibt es zwei Aufbauten (Board und MCU-Link): Jan (T02–T14, T21–T24) und Felix (T01, T15–T19). Dieselbe Firmware ergibt auf Felix' Aufbau 1.233 mJ (T15) statt 1.993 mJ (T12). Aktive Phase und Strom beim Sortieren sind gleich, nur der Schlafstrom ist mit 0.24 mA statt 0.68 mA tiefer. Der Unterschied liegt also im Aufbau und nicht im Code. Darum vergleichen wir Messungen nur innerhalb desselben Aufbaus, und Felix' Reihe hat mit T15 eine eigene Bezugsmessung.

## 3. Ergebnisse tinyK22

Auf Felix' Aufbau sinkt die Energie vom Original (T01, **54.75 mJ** pro workerJob) mit allen übernommenen Massnahmen auf **0.685 mJ** (T19), das sind rund **−98.7 %** (Faktor 80). Die Schritte dazwischen stammen zum Teil von Jans Aufbau (T02–T12) und sind dort jeweils gegen ihre eigene Bezugsmessung bewertet.

![tinyK22: Energie pro workerJob nach jedem übernommenen Schritt, logarithmische Achse. Der graue Punkt T15 ist dieselbe Firmware wie T12 und dient als Bezug für die zweite Messreihe ab T18. T17 und T19 mit korrigiertem Fensterende.](docs/tinyk22_energie.png)

### Übernommene Massnahmen

Die Wirkung bezieht sich auf die Messung in der Spalte «gegen», immer auf demselben Aufbau.

| Schritt | Massnahme | gegen | Wirkung | Warum |
|---|---|---|---|---|
| T03 | Release-Build `-Os` statt Debug `-O0` | T02 | −5 % | Die Sortierphase sinkt von 17 auf 7 ms. Das bringt wenig, weil im Original ca. 97 % der Energie auf das aktive Warten entfallen |
| T05 | 80 MHz (RUN) statt 120 MHz (HSRUN), Debug | T02 | −35 % | Weniger Strom beim Warten. Vor allem ist es die Voraussetzung für alles Weitere, denn aus HSRUN erlaubt der K22 keinen Low-Power-Modus |
| T07 | 500 ms in WAIT statt aktiv warten, der Timer LPTMR weckt | T05 | −41 % | Der CPU-Kern ist angehalten |
| T08 | VLPS statt WAIT, nach dem Aufwachen PLL wieder auf 80 MHz | T07 | −83 % | Fast der ganze Chip schläft, **grösster Einzelschritt** |
| T09 | VLPS mit `-Os` | T08 | −30 % | Die aktive Phase sinkt von 28 auf 11 ms. Sie fällt erst jetzt ins Gewicht |
| T12 | LPTMR vom internen 1-kHz-Oszillator (LPO) getaktet, Quarz im Schlaf aus | T09 | −19 % | Der Quarz kostete im Schlaf 0.30 mA |
| T18 | Marker-Wartezeiten (3 × 1 ms) in WAIT, der Timer PIT weckt | T15 | −6.7 % | Während der Marker fliessen 11.3 statt 19.7 mA, die Marker bleiben 1 ms lang |
| T17 | Versorgung 1.8 V statt 3.3 V | T15 | −41 % | Der Strom des K22 hängt kaum von der Spannung ab (interner Regler, Datenblatt Tab. 6). Die Leistung sinkt darum linear mit der Spannung |
| T19 | 1.8 V und Marker in WAIT kombiniert | T15 | −44 % | Endstand 0.685 mJ |

Bei 1.8 V beendet der MCU-Link das Messfenster etwa 1 ms zu früh, genau in dem Moment, in dem der Chip aufwacht. Dadurch fehlt ein Teil des Stoppmarkers in der Messung. Diesen Rest haben wir mit einer zusätzlichen Aufnahme ohne Trigger bestimmt und dazugezählt. So wird aus 0.686 mJ für T17 ein Wert von 0.726 mJ und aus 0.661 mJ für T19 ein Wert von 0.685 mJ. Die Funktion selbst ist dabei unverändert, denn Schlafdauer und Abstand der Jobs sind gleich wie bei 3.3 V.

### Geprüft und verworfen

| Versuch | Ergebnis | Erkenntnis |
|---|---|---|
| `-O3` statt `-Os` (T04, T14) | ±0 bis +2.5 % | weniger Befehle, aber nicht schneller |
| Sortieren aus dem RAM (T16) | +7.6 % | gleich schnell, aber mehr Strom. Der Flash ist nicht der Engpass |
| Debug-Pins im Schlaf abschalten (T10) | ±0 | nicht die Ursache des Schlafstroms |
| LPTMR vom 32-kHz-Oszillator (T11) | wacht nicht auf | verworfen, stattdessen LPO (T12) |
| unbenutzte Modultakte abschalten | nicht gemessen | Register ausgelesen, es laufen nur die benötigten Takte |
| 4 MHz (VLPR) statt 120 MHz (T06) | schlechter als Schlafen | pro Takt fast doppelt so viel Energie wie bei 80 MHz |
| FreeRTOS statt bare-metal (T21–T24) | bestenfalls 2.30 mJ, +15 % gegen T12 | siehe nächster Abschnitt |

<div style="break-before: page"></div>

### FreeRTOS statt bare-metal (T21–T24)

Zusätzlich haben wir untersucht, was ein RTOS an Energie kostet. Aufbau, Board und Firmware entsprechen T12 (Release `-Os`, 80 MHz), aber der workerJob läuft als FreeRTOS-Task, und alle Wartezeiten laufen über `vTaskDelay`, damit der Idle Task schlafen kann. Die Stufe wird beim Konfigurieren mit `-DEPP_RTOS_LP=<0..3>` gewählt, ohne diesen Schalter bleibt der Build bare-metal.

| ID | Stufe | Schlaf im Leerlauf | Strom im Fenster | E pro Job | Δ zu T21 |
|---|---|---|---|---|---|
| T21 | 0: Idle Task dreht leer | keiner | 23.3 mA | 39.56 mJ | – |
| T22 | 1: Idle Hook mit `wfi` | WAIT, SysTick weckt jede ms | 12.0 mA | 20.41 mJ | −48 % |
| T23 | 2: Tickless Idle, SysTick | WAIT | 12.0 mA | 20.42 mJ | −48 % |
| T24 | 3: Tickless Idle, Tick vom LPTMR (LPO 1 kHz) | VLPS, danach PLL wieder auf 80 MHz | 1.32 mA | 2.299 mJ | −94 % |
| T12 | bare-metal zum Vergleich | VLPS | 1.16 mA | 1.993 mJ | |

![tinyK22 bei 3.3 V: Stromverlauf eines workerJob (jeweils zweites Trigger-Fenster) für die RTOS-Stufen und bare-metal T12, logarithmische Achse. T23 deckt sich mit T22 und ist nicht eingezeichnet.](docs/tinyk22_rtos.png)

- **T21:** Ohne Hook dreht der Idle Task leer. Mit 23.3 mA braucht er mehr als aktives Warten bare-metal bei 80 MHz (T05, 20.7 mA, allerdings Debug-Build).
- **T22 und T23:** WAIT halbiert den Strom. Tickless Idle mit SysTick bringt gegenüber dem Idle Hook nichts Messbares. Die 1000 Aufwachvorgänge pro Sekunde kosten also kaum, der WAIT-Strom dominiert.
- **T24:** Erst mit dem LPTMR als RTOS-Tick ist VLPS möglich, denn der SysTick steht im VLPS still. Der Schlafstrom ist mit 0.68 mA gleich wie bare-metal. Trotzdem braucht T24 15 % mehr Energie als T12: Die aktive Phase dauert ca. 13 ms bei ca. 22 mA statt 11.4 ms bei 20.3 mA (Scheduler und Taskwechsel), und am Fensterende kommen ca. 4 ms für das Aufwachen aus VLPS (PLL-Neustart) und den Stoppmarker dazu. Die Marker warten mit `vTaskDelay(1)`, also weniger als die 2 Ticks, ab denen FreeRTOS in Tickless Idle geht (`configEXPECTED_IDLE_TIME_BEFORE_SLEEP`). Während der Marker dreht der Idle Task darum leer, statt wie bare-metal in WAIT zu warten.
- **Funktion:** `vTaskDelay(1)` wartet nur bis zum nächsten Tick, die Marker dauern darum 0 bis 1 ms statt 1 ms.

**Fazit:** Mit FreeRTOS lässt sich über Tickless Idle derselbe Schlafmodus erreichen wie bare-metal, der bare-metal-Weg bleibt auf diesem Aufbau aber sparsamer. Auf dem LPC804 wurde kein RTOS untersucht.

<div style="break-before: page"></div>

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

Die Warteschleife des LPC804 zählt NOP-Befehle. Ohne Korrektur dauert jedes Warten 1.575 × zu lange (500 ms → 790 ms). Die Korrektur der Vorlage (Faktor 6/10) machte die Wartezeiten 5 % zu kurz (L03), darum Faktor 7/11: Die 3-s-Pause dauert jetzt 3.02 s. Der Strom bleibt gleich, die Ersparnis kommt allein aus der korrekten Wartezeit. Damit erfüllt der LPC804 die geforderte Funktion (500 ms), und die folgenden Schritte vergleichen gegen diesen Stand.

L04: Während der 500 ms schläft der Kern, der Self-Wake-up-Timer (WKT, 1-MHz-Low-Power-Oszillator) weckt nach 499.4 ms. Strom in dieser Phase 0.71 statt 1.57 mA.

L05: Im Deep-sleep sind zusätzlich die Takte und der Flash abgeschaltet, nur der Low-Power-Oszillator für den WKT läuft. Strom im Schlaf 145 µA statt 0.71 mA. Damit entfallen nur noch 18 % der Energie auf den Schlaf, 82 % auf die 192 ms Sortieren im Debug-Build. Bei Deep-sleep endet das Trigger-Fenster beim Aufwachen ca. 1.4 ms zu früh. Der fehlende Stoppmarker (ca. 4 µJ) ist im Wert 0.730 mJ eingerechnet (gemessen 0.726 mJ).

L06: Der Release-Build war wegen eines `-O0` in `CMakeLists.txt` bisher gar nicht optimiert. Korrigiert auf `-Os` mit Link-Time-Optimierung schrumpft das Sortieren von 192 auf 121 ms.

![LPC804 bei 1.8 V: Stromverlauf eines workerJob (jeweils zweites Trigger-Fenster der Messung). L03b wartet die 500 ms aktiv, L05 schläft sie im Deep-sleep, L06 sortiert zusätzlich mit optimiertem Code schneller.](docs/lpc804_fenster.png)

Von L03b zu L05 bleibt die aktive Phase gleich, die 500 ms Warten fallen von 1.57 mA auf 145 µA. L06 verkürzt danach die aktive Phase. Gesamt gegenüber dem Original bei 3.3 V (L01, 6.056 mJ): −92 %.

## 5. Gleiche Funktion

| Prüfpunkt | Wie geprüft |
|---|---|
| 500 × Sortieren läuft | Im Maschinencode bleibt die Schleife mit 500 Aufrufen in jedem Build erhalten. Die Sortierphase ist zudem im Stromverlauf sichtbar. |
| 500 ms Wartezeit | Die Dauer jedes Messfensters wurde kontrolliert. Ein Fenster besteht aus den 500 ms Warten und der aktiven Phase (Sortieren, Marker, Aufwachen). Beim tinyK22 liegt es darum je nach Build zwischen 509 und 529 ms. Ab T12 weckt der LPO, dessen Takt leicht abweicht: Der Schlaf dauert dann je nach Board bis etwa 513 ms statt 500 ms. Beim LPC804 dauert die 3-s-Pause ab L03b 3.02 s, die Wartezeiten stimmen also. |
| LED-Marker je 1 ms | tinyK22: Der Strom der LED ist im Verlauf als Stufe sichtbar. Auch mit den Markern in WAIT dauert sie weiterhin 1.0 ms.<br>LPC804: Der LED-Strom fliesst nicht durch den Messpfad. Die Marker laufen über die NOP-Warteschleife, deren Dauer je nach Build um bis zu etwa 7 % abweicht. |
| LED bei 1.8 V | Die LED leuchtet schwächer, das Blinken ist aber gut sichtbar. |
| Ablauf | Die Messfenster folgen in regelmässigem Abstand (tinyK22 3.53 s, LPC804 3.7 bis 3.9 s). Der Controller startet also nicht neu und bleibt nicht hängen. |

## 6. Erkenntnisse und Reflexion

1. **Zuerst messen, wo die Energie hingeht.** Im Original ist fast alles aktives Warten. Der Compiler bringt erst etwas, wenn das Warten durch Schlaf ersetzt ist (−5 % vorher, −30 % nachher).
2. **Schnell arbeiten, dann tief schlafen.** Ein tieferer Takt spart nur beim Warten. Für die Arbeit selbst ist 80 MHz effizienter als 4 MHz.
3. **Massnahmen hängen voneinander ab.** Ohne Taktwechsel kein Schlafmodus, ohne Weckquelle kein Schlaf, ohne PLL-Rückschaltung falscher Takt nach dem Aufwachen.
4. **Spannung wirkt linear, nicht quadratisch.** Die U²-Regel gilt für die Kernspannung, und beide Mikrocontroller erzeugen diese intern.
5. **Messaufbau und Messgerät prüfen.** Messbereich-Jumper wirken erst nach einem Neustart des MCU-Link, und bei 1.8 V endet das Trigger-Fenster zu früh. Solche Effekte muss man erkennen, bevor man Werte vergleicht.
6. **Hypothesen einzeln testen.** So wurden plausible Vermutungen widerlegt, z. B. „der Flash bremst das Sortieren“ (T16).
7. **Ein RTOS schläft nur, wenn man es lässt.** Der Idle Task dreht ohne Hook leer (39.6 mJ). Mit Tickless Idle und VLPS erreicht FreeRTOS fast den bare-metal-Wert, bleibt aber 15 % darüber (T24 gegen T12).

<div style="break-before: page"></div>

## Anhang: alle Messungen

Energie pro Job als Mittelwert über alle Messfenster einer Messung.  
Versorgung 3.3 V, wenn nicht anders angegeben.  
Build: Debug = `-O0`, Release = `-Os`.  
T = tinyK22, L = LPC804.

| ID | Änderung | E pro Job [mJ] |
|---|---|---|
| L01 | LPC804 Original, Debug, 15 MHz | 6.056 |
| L02 | LPC804 1.8 V | 2.777 |
| L03 | Wartezeiten korrigiert, Faktor 6/10 (5 % zu kurz, verworfen) | 1.901 |
| L03b | Wartezeiten korrigiert, Faktor 7/11 | 1.981 |
| L04 | 500 ms im Sleep-Modus, WKT weckt | 1.242 |
| L05 | Deep-sleep statt Sleep | 0.730 (gemessen 0.726) |
| L06 | Release-Build `-Os` | 0.474 (gemessen 0.470) |
| T01 | tinyK22 Original, Debug, 120 MHz | 54.75 |
| T02 | tinyK22 Original, Wiederholung auf zweitem Board | 55.71 |
| T03 | Release `-Os` | 52.76 |
| T03b | Wiederholung T03 | 52.87 |
| T04 | `-O3` statt `-Os` | 54.10 |
| T05 | 80 MHz statt 120 MHz (Debug) | 36.28 |
| T06 | 4 MHz VLPR statt 120 MHz (Debug) | 6.350 |
| T07 | wie T05, 500 ms in WAIT | 21.30 |
| T08 | VLPS statt WAIT | 3.518 |
| T09 | wie T08, Release `-Os` | 2.462 |
| T10 | Debug-Pins im Schlaf aus | 2.464 |
| T11 | LPTMR vom 32-kHz-Oszillator | ungültig (wacht nicht auf) |
| T12 | LPTMR vom LPO, Quarz im Schlaf aus | 1.993 |
| T13 | Diagnose: K22 dauerhaft in VLLS0 | 0.639 mA (kein Job) |
| T14 | wie T12, `-O3` | 1.979 |
| T15 | Firmware wie T12 auf Felix' Aufbau, Bezug für T16–T19 | 1.233 |
| T16 | Sortieren aus dem RAM | 1.327 |
| T17 | wie T15, 1.8 V | 0.726 (gemessen 0.686) |
| T18 | wie T15, Marker in WAIT | 1.150 |
| T19 | wie T18, 1.8 V | 0.685 (gemessen 0.661) |
| T20 | Grundstrom von Jans Aufbau (geplant) | nicht gemessen |
| T21 | FreeRTOS, Idle Task dreht leer | 39.56 |
| T22 | FreeRTOS, Idle Hook mit WFI (WAIT) | 20.41 |
| T23 | FreeRTOS, Tickless Idle mit SysTick (WAIT) | 20.42 |
| T24 | FreeRTOS, Tickless Idle mit LPTMR (VLPS) | 2.299 |
