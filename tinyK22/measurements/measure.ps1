# Strommessung tinyK22 mit MCU-Link Pro (LinkServer) -- reproduzierbar abgelegt.
#
# Aufruf (PowerShell, im Ordner tinyK22):
#   .\measurements\measure.ps1 -Name hsrun_120mhz
#   .\measurements\measure.ps1 -Name run_80mhz -Seconds 20
#   .\measurements\measure.ps1 -Name hsrun_120mhz_trig -Trigger
#
# -Trigger: nur messen, solange PTE1 (tinyK22 Pin 37) High ist.
#           Verkabelung: Pin 37 -> MCU-Link J19 Pin 13 (Energy Measurement trigger).
#
# Ergebnis in measurements\results\<Datum>_<Name>\ :
#   report.txt   Konsolenausgabe von LinkServer (min/avg/max, Leistung, Energie)
#   raw.zip      Rohdaten, wieder oeffnen mit:
#                LinkServer measure gui --offline raw.zip
#                LinkServer measure report --offline raw.zip
#   info.txt     Firmware-Stand (Git-Commit, Takt-Einstellung) zur Messung

param(
  [Parameter(Mandatory = $true)][string]$Name,
  [double]$Seconds = 10,
  [switch]$Trigger,
  [string]$LinkServer = "C:\NXP\LinkServer_26.9.130\LinkServer.exe"
)

$ErrorActionPreference = "Stop"
$projectDir = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $PSScriptRoot ("results\{0}_{1}" -f (Get-Date -Format "yyyy-MM-dd_HHmm"), $Name)
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$commit = (git -C $projectDir rev-parse --short HEAD 2>$null)
$dirty = (git -C $projectDir status --porcelain -- src 2>$null)
$clock = (Select-String -Path (Join-Path $projectDir "src\platform.h") -Pattern "^#define PL_CONFIG_CLOCK\s").Line
@(
  "Datum:       $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
  "Git-Commit:  $commit$(if ($dirty) { ' (mit lokalen Aenderungen in src/)' })"
  "Takt:        $clock"
  "LinkServer:  $(& $LinkServer --version)"
  "Messdauer:   $Seconds s"
  "Trigger:     $(if ($Trigger) { 'level-high (PTE1 -> J19 Pin 13)' } else { 'keiner, durchgehend gemessen' })"
) | Set-Content -Encoding utf8 (Join-Path $outDir "info.txt")

# LinkServer schreibt Info-Zeilen auf stderr: in PowerShell 5.1 nicht als Fehler werten
$ErrorActionPreference = "Continue"
# LinkServer gibt in Codepage 1252 aus: so gelesen bleibt das Mikro-Zeichen erhalten
[Console]::OutputEncoding = [System.Text.Encoding]::GetEncoding(1252)
$triggerArgs = if ($Trigger) { @("--trigger", "level-high") } else { @() }
& $LinkServer measure report -s current -t $Seconds -v auto -i 2 @triggerArgs `
  --output-bin (Join-Path $outDir "raw.zip") 2>&1 |
  ForEach-Object { $line = "$_"; Write-Host $line; $line } |
  Set-Content -Encoding utf8 (Join-Path $outDir "report.txt")

Write-Host "`nAbgelegt in: $outDir"
