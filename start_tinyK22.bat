@echo off
REM ================================================================
REM  tinyK22 starten: Docker Desktop, J-Link GDB-Server, VS Code
REM  Doppelklick genuegt. Das J-Link-Fenster offen lassen!
REM ================================================================

REM 1. Docker Desktop starten, falls es nicht laeuft
tasklist /FI "IMAGENAME eq Docker Desktop.exe" | find /I "Docker Desktop.exe" >nul || start "" "D:\Programme\Docker\Docker Desktop.exe"

REM 2. J-Link GDB-Server starten, falls er nicht laeuft
tasklist /FI "IMAGENAME eq JLinkGDBServerCL.exe" | find /I "JLinkGDBServerCL.exe" >nul || start "J-Link GDB-Server tinyK22 - offen lassen" "C:\Program Files\SEGGER\JLink_V818\JLinkGDBServerCL.exe" -select USB -device MK22FN512xxx12 -endian little -if SWD -rtos GDBServer/RTOSPlugin_FreeRTOS -nolocalhostonly

REM 3. VS Code im Profil EPP mit dem tinyK22-Workspace oeffnen
call code --profile EPP "%~dp0tinyK22\EPP_tinyK22.code-workspace"
