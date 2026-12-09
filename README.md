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

## Messen (Windows)

LinkServer **v26.9.130** verwenden, v1.6.133 kennt `measure` nicht:

```
& "C:\NXP\LinkServer_26.9.130\LinkServer.exe" measure report -s current -t 10 -v auto -i 2
```

tinyK22: Aufbau, Ablauf (bauen, flashen, messen), Skripte und Resultate stehen im
Laborjournal [`tinyK22/measurements/README.md`](tinyK22/measurements/README.md).

## Anpassungen gegenüber der Vorlage

- `.devcontainer/devcontainer.json`: `mounts` mit `/dev/bus/usb` entfernt
  (gibt es unter Docker Desktop/Windows nicht) und
  `--add-host=host.docker.internal:172.17.0.1` auskommentiert.
- J-Link-GDB-Server braucht `-nolocalhostonly`, sonst kommt der
  Container nicht durch (fehlt auf Folie 8).
