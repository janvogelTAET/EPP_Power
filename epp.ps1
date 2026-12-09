<#
EPP Power: ein Einstieg fuer Flashen, Messen, Auswerten und GDB-Server (Windows-PowerShell, nicht im Container).
Findet LinkServer (>= 26.9) und J-Link selbst; Override per $env:EPP_LINKSERVER bzw. $env:EPP_JLINK_DIR.

Aufruf (im Repo-Ordner):
  powershell -ExecutionPolicy Bypass -File .\epp.ps1 flash     lpc804|tinyk22 [debug|release]
  powershell -ExecutionPolicy Bypass -File .\epp.ps1 measure   lpc804|tinyk22 <ID> [Sekunden]
  powershell -ExecutionPolicy Bypass -File .\epp.ps1 analyze   lpc804|tinyk22 <ID>
  powershell -ExecutionPolicy Bypass -File .\epp.ps1 gdbserver lpc804|tinyk22
#>
param(
  [Parameter(Mandatory = $true)][ValidateSet('flash', 'measure', 'analyze', 'gdbserver')][string]$Action,
  [Parameter(Mandatory = $true)][ValidateSet('lpc804', 'tinyk22')][string]$Board,
  [string]$Arg = '',
  [double]$Seconds = 15
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$boardDir = if ($Board -eq 'lpc804') { Join-Path $root 'lpc804' } else { Join-Path $root 'tinyK22' }
$measDir = Join-Path $boardDir 'measurements'

function Find-LinkServer {
  if ($env:EPP_LINKSERVER) { return $env:EPP_LINKSERVER }
  $best = $null; $bestVer = [version]'0.0'
  foreach ($d in Get-ChildItem 'C:\nxp' -Directory -Filter 'LinkServer_*' -ErrorAction SilentlyContinue) {
    try { $v = [version]($d.Name -replace '^LinkServer_', '') } catch { continue }
    if ($v -gt $bestVer) { $bestVer = $v; $best = $d.FullName }
  }
  if (-not $best -or $bestVer -lt [version]'26.9') {
    throw "LinkServer >= 26.9 nicht gefunden (C:\nxp\LinkServer_*). Installieren oder `$env:EPP_LINKSERVER setzen."
  }
  return (Join-Path $best 'LinkServer.exe')
}

function Find-JLinkDir {
  if ($env:EPP_JLINK_DIR) { return $env:EPP_JLINK_DIR }
  $d = Get-ChildItem "$env:ProgramFiles\SEGGER" -Directory -Filter 'JLink*' -ErrorAction SilentlyContinue |
    Sort-Object Name | Select-Object -Last 1
  if (-not $d) { throw "SEGGER J-Link nicht gefunden ($env:ProgramFiles\SEGGER\JLink*). Installieren oder `$env:EPP_JLINK_DIR setzen." }
  return $d.FullName
}

function Find-Bash {
  $git = Get-Command git -ErrorAction SilentlyContinue
  if ($git) {
    $bash = Join-Path (Split-Path (Split-Path $git.Source)) 'bin\bash.exe'
    if (Test-Path $bash) { return $bash }
  }
  $b = Get-Command bash -ErrorAction SilentlyContinue
  if ($b) { return $b.Source }
  throw 'bash nicht gefunden (kommt mit Git for Windows).'
}

function Get-Image([string]$type) {
  if ($type -eq '') { $type = 'debug' }
  if ($Board -eq 'lpc804') {
    $sub = if ($type -eq 'release') { 'Release' } else { 'Debug' }
    $img = Join-Path $boardDir "build\$sub\epp-lpc804.s19"
  } else {
    $img = Join-Path $boardDir "build\$type\epp-tinyK22.s19"
  }
  if (-not (Test-Path $img)) { throw "Firmware fehlt: $img (zuerst im DevContainer bauen)" }
  return $img
}

function Invoke-Analyze([string]$id) {
  $csv = Join-Path $measDir "$id.csv"
  $zip = Join-Path $measDir "$id.bin.zip"
  if (-not (Test-Path $csv)) {
    if (-not (Test-Path $zip)) { throw "Messdatei fehlt: $zip" }
    & (Find-LinkServer) measure report --offline $zip --output-csv $csv | Out-Null
  }
  & (Find-Bash) (Join-Path $root 'analyze_windows.sh') $csv
}

switch ($Action) {
  'flash' {
    $img = Get-Image $Arg
    Write-Host "Flashe $img"
    if ($Board -eq 'lpc804') {
      & (Find-LinkServer) flash LPC804 load $img
    } else {
      $script = Join-Path $env:TEMP 'epp_flash.jlink'
      Set-Content -Path $script -Encoding ASCII -Value @("loadfile `"$img`"", 'r', 'g', 'exit')
      & (Join-Path (Find-JLinkDir) 'JLink.exe') -device MK22FN512xxx12 -if SWD -speed 4000 -autoconnect 1 -NoGui 1 -CommanderScript $script
    }
  }
  'measure' {
    if ($Arg -eq '') { throw 'Mess-ID fehlt, z. B. FK-L2' }
    if (Test-Path (Join-Path $measDir "$Arg.bin.zip")) { throw "$Arg existiert schon in $measDir. Andere ID waehlen." }
    Push-Location $measDir
    try {
      & (Find-LinkServer) measure report -s current -t $Seconds -v auto --trigger level-high -i 5 --output-bin "$Arg.bin"
    } finally { Pop-Location }
    Invoke-Analyze $Arg
  }
  'analyze' {
    if ($Arg -eq '') { throw 'Mess-ID fehlt' }
    Invoke-Analyze $Arg
  }
  'gdbserver' {
    Write-Host 'GDB-Server laeuft. Vor dem Messen mit Ctrl+C beenden.'
    if ($Board -eq 'lpc804') {
      & (Find-LinkServer) gdbserver --keep-alive --allow-remote LPC804:LPCXpresso804
    } else {
      & (Join-Path (Find-JLinkDir) 'JLinkGDBServerCL.exe') -select USB -device MK22FN512xxx12 -endian little -if SWD -rtos GDBServer/RTOSPlugin_FreeRTOS
    }
  }
}
