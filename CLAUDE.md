# Arbeitsregeln für Claude-Sessions (Team-Repo EPP Power)

Gilt für alle drei Teammitglieder. Ziel: gleiche Arbeitsweise, nachvollziehbare Doku.

## Aufgabe

Energie pro `workerJob` (Messfenster = Trigger-Pin high) auf tinyK22 und LPC804 senken, **gleiche Funktion** (`src/application.c`: 500× Selection Sort, 500 ms Warten, LED-Marker). Abgabe: Präsentation + Laborjournal (PDF).

## Belegpflicht

- Keine Annahmen. Jede Aussage im Journal braucht einen Beleg: `Datei:Zeile`, Folie, Datenblatt/Manual (Kapitel/Tabelle), Messdatei oder nachvollziehbare Rechnung.
- Nicht Belegtes kommt unter „Offene Punkte“ oder wird ausdrücklich als Vermutung markiert.
- Zuerst im Code, in den Datenblättern und in den Folien nachsuchen, bevor etwas behauptet wird.

## Messungen

- Ablauf und Befehle: `README.md`. Flashen/Messen/Auswerten nur über `epp.ps1` (findet Werkzeuge selbst, keine festen Pfade einbauen). Messaufbau: `Laborjournal.md` Abschnitt 2.
- Pro Messung genau **eine** Änderung gegenüber der Vorgängermessung.
- Energie pro Job immer mit `analyze_windows.sh` aus der CSV bestimmen, nie aus der LinkServer-Summary.
- Funktions-Check je Messung: Fensterdauer plausibel, LED-Marker vorhanden, Debugger/GDB-Server getrennt.
- Neue Messung = neue Zeile in `Laborjournal.md` Abschnitt 4 mit ID `<Kürzel>-<L|T><Nr>`, Spalte „Wer (Boards)“, `.bin.zip` in `<board>/measurements/` committen.
- Befunde als neuer Abschnitt `B<n>` in Abschnitt 5, mit Beleg.

## Code

- Kleinste robuste Änderung, bestehende Muster der Vorlage (`LowPower.c`, McuLib) nutzen.
- Änderungen per Präprozessor-Schalter umschaltbar halten, damit Varianten messbar bleiben.
- Vor jeder Messung bauen und den Build-Typ (effektives `-O`) im Journal festhalten.
- Safety Belt (`LP_Init()`) nicht entfernen: ohne ihn kann ein Low-Power-Modus den Debugzugriff sperren.

## Git

- Vor der Arbeit `git pull`, nach jeder Messung/Änderung committen und pushen.
- Keine `build/`-Ordner und keine CSVs committen (`.gitignore`).
- Commit-Nachrichten auf Deutsch, knapp: was geändert/gemessen wurde.
