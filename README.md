# EPP – Embedded Power

Projektvorlagen aus `epp-template-projects.zip` (ILIAS), je ein
eigenständiges Projekt mit eigenem DevContainer.

```
tinyK22/   K22FN512 (Cortex-M4F)   ->  start_tinyK22.bat
lpc804/    LPC804   (Cortex-M0+)   ->  start_lpc804.bat
```

## Nicht im Repo

`sdk/` und `McuLib/` sind per `.gitignore` ausgeschlossen. Nach einem
frischen Klonen die beiden Ordner aus `epp-template-projects.zip` in
`tinyK22/` und `lpc804/` kopieren, sonst baut nichts.

## Starten

1. Board anschliessen.
2. Doppelklick auf `start_tinyK22.bat` bzw. `start_lpc804.bat`. Das startet
   Docker Desktop, den GDB-Server auf Windows und VS Code direkt im
   DevContainer. **Das Fenster des GDB-Servers offen lassen.**
3. Oben im Titel muss `[Dev Container: …]` stehen. Sonst unten links `><`
   → **Reopen in Container**.
4. Run and Debug: **J-Link cortex-debug with Host GDB Server** (tinyK22)
   bzw. **LinkServer cortex-debug with Host GDB Server** (LPC804), `F5`.

## Bauen von Hand (im Container)

| Board | Configure | Build |
|---|---|---|
| tinyK22 | `cmake --preset debug` | `cmake --build --preset debug` |
| lpc804 | `cmake --preset Debug` | `cmake --build --preset app-debug` |

## Flashen, Messen, Auswerten (Windows-PowerShell im Repo-Ordner)

Voraussetzung: **NXP LinkServer ≥ 26.9**. Ältere Versionen (z. B. 1.6.133) kennen den Befehl `measure` nicht. `epp.ps1` sucht die neueste Version in `C:\nxp\LinkServer_*` und J-Link in `C:\Program Files\SEGGER\JLink*` selbst (Override: `$env:EPP_LINKSERVER`, `$env:EPP_JLINK_DIR`). Für die Auswertung braucht es `bash` aus Git for Windows. GDB-Server vor dem Messen schliessen.

```powershell
powershell -ExecutionPolicy Bypass -File .\epp.ps1 flash lpc804            # oder: flash lpc804 release
powershell -ExecutionPolicy Bypass -File .\epp.ps1 flash tinyk22           # USB an tinyK22-PRG-Buchse, J9-Out-Kabel vorher ab!
powershell -ExecutionPolicy Bypass -File .\epp.ps1 measure lpc804 L04    # misst 15 s, speichert measurements\L04.bin.zip, wertet aus
powershell -ExecutionPolicy Bypass -File .\epp.ps1 analyze lpc804 L04    # Auswertung erneut
```

Messaufbau (Verdrahtung, Jumper): `Messprotokoll.md`, Abschnitt 2. Die Summary-Energie von LinkServer **nicht** verwenden (bezieht sich auf die ganze Laufzeit inkl. Pausen); massgebend ist „E pro Fenster“ aus der Auswertung. Ergebnis als Zeile in `Laborjournal.md`, Abschnitt 4, eintragen.

Ohne `epp.ps1` (Pfad an eigene LinkServer-Version anpassen; ohne `--trigger` misst das den Durchschnitt inkl. Pause, nicht die Energie pro Job):

```
& "C:\NXP\LinkServer_26.9.130\LinkServer.exe" measure report -s current -t 10 -v auto -i 2
```

tinyK22: ausführliche Aufbau- und Ablaufnotizen sowie die Skripte `flash.ps1`/`measure.ps1` in
[`tinyK22/measurements/README.md`](tinyK22/measurements/README.md).

## Doku und Zusammenarbeit

| Datei | Inhalt |
|---|---|
| `Laborjournal.md` / `.pdf` | **Abgabe-Fassung** des Laborjournals (kurz, beide Boards); PDF mit `python docs/build_pdf.py` |
| `Praesentation.pdf` | **Abgabe-Präsentation** (9 Folien, 16:9); Quelle `docs/praesentation.html`, PDF mit `python docs/build_praesentation.py`, Folien-Grafiken mit `python docs/plot_*.py --folie` |
| `Messprotokoll.md` | Ausführliches Protokoll (beide Boards): Messaufbau, alle Messungen mit Einzelwerten, Befunde mit Belegen. Neue Messungen hier eintragen |
| `tinyK22/measurements/README.md`, `flash.ps1`, `measure.ps1`, `results/` | tinyK22: Aufbau- und Ablaufnotizen und Skripte von Jan (Resultate zusätzlich in `Messprotokoll.md`, Abschnitt 4) |
| `epp.ps1`, `analyze_windows.sh` | Flashen/Messen/Auswerten, Energie pro Trigger-Fenster |
| `*/measurements/<ID>.bin.zip` | Rohdaten der Messungen (CSV lokal erzeugen, nicht committen) |

- Vor dem Arbeiten `git pull`, kleine Commits, danach `git push`.
- Mess-IDs: `T<Nr>` (tinyK22) bzw. `L<Nr>` (LPC804), nächste freie Nummer nach `git pull` nehmen, damit keine Konflikte im Journal entstehen.
- Jede Person misst auf ihren eigenen Boards; Δ immer gegen die Baseline desselben Boards.

## Anpassungen gegenüber der Vorlage

- `.devcontainer/devcontainer.json`: `mounts` mit `/dev/bus/usb` entfernt
  (gibt es unter Docker Desktop/Windows nicht) und
  `--add-host=host.docker.internal:172.17.0.1` auskommentiert.
- J-Link-GDB-Server braucht `-nolocalhostonly`, sonst kommt der
  Container nicht durch (fehlt auf Folie 8).
