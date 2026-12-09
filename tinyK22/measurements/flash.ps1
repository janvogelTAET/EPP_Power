# tinyK22 ueber den eingebauten J-Link (Stecker PRG/J1) flashen und starten.
#
# Aufruf (PowerShell, im Ordner tinyK22):
#   .\measurements\flash.ps1
#
# Voraussetzungen: PRG-USB am tinyK22 eingesteckt, MCU-Link vom USB getrennt,
# Firmware gebaut (build\debug\epp-tinyK22.hex).

param(
  [string]$JLink = "C:\Program Files\SEGGER\JLink_V818\JLink.exe"
)

$projectDir = Split-Path -Parent $PSScriptRoot

# Ein laufender J-Link GDB-Server belegt die Probe und haelt die CPU an
Get-Process JLinkGDBServerCL -ErrorAction SilentlyContinue | Stop-Process -Force

Push-Location $projectDir
try {
  & $JLink -device MK22FN512xxx12 -if SWD -speed 4000 -autoconnect 1 -NoGui 1 `
    -CommandFile (Join-Path $PSScriptRoot "flash.jlink")
} finally {
  Pop-Location
}
