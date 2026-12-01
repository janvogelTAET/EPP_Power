@echo off
REM ================================================================
REM  LPC804 starten: Docker Desktop, LinkServer GDB-Server, VS Code
REM  Doppelklick genuegt. Das LinkServer-Fenster offen lassen!
REM ================================================================

REM 1. Docker Desktop starten, falls es nicht laeuft
tasklist /FI "IMAGENAME eq Docker Desktop.exe" | find /I "Docker Desktop.exe" >nul || start "" "D:\Programme\Docker\Docker Desktop.exe"

REM 2. LinkServer GDB-Server starten (--allow-remote: sonst kommt der Container nicht durch)
start "LinkServer GDB-Server LPC804 - offen lassen" "C:\nxp\LinkServer_1.6.133\LinkServer.exe" gdbserver --keep-alive --allow-remote LPC804:LPCXpresso804

REM 3. VS Code im Profil EPP mit dem LPC804-Workspace oeffnen
call code --profile EPP "%~dp0lpc804\EPP_lpc804.code-workspace"
