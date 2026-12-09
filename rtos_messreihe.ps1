<#
RTOS-Messreihe tinyK22 (Folien Teil 6): baut die vier RTOS-Low-Power-Stufen, flasht sie nacheinander
und misst jede mit Trigger. Windows-PowerShell im Repo-Ordner, Docker Desktop muss laufen.

  0  RTOS_LP_NONE           Idle Task dreht leer
  1  RTOS_LP_IDLE_HOOK      Idle Hook mit WFI (WAIT), SysTick weckt jede 1 ms
  2  RTOS_LP_TICKLESS       Tickless Idle mit SysTick, WFI (WAIT)
  3  RTOS_LP_TICKLESS_VLPS  Tickless Idle, Tick vom LPTMR (LPO 1 kHz), Schlaf in VLPS

Aufruf:
  powershell -ExecutionPolicy Bypass -File .\rtos_messreihe.ps1                 # bauen, flashen, messen: T21..T24
  powershell -ExecutionPolicy Bypass -File .\rtos_messreihe.ps1 -NurBauen       # nur die vier Images bauen
  powershell -ExecutionPolicy Bypass -File .\rtos_messreihe.ps1 -OhneBauen -Stufen 3 -StartId 25   # eine Stufe nochmals (naechste freie Nummer)

Ablauf pro Stufe (das Skript fragt jeweils nach):
  1. MCU-Link vom USB trennen, PRG-USB am tinyK22 einstecken -> Enter -> flashen
  2. PRG-USB abziehen, MCU-Link einstecken -> Enter -> 12 s warten (Sicherheitsgurt), messen, auswerten
#>
param(
  [int[]]$Stufen = @(0, 1, 2, 3),
  [int]$StartId = 25,
  [string]$Prefix = 'T',
  [double]$Seconds = 15,
  [switch]$NurBauen,
  [switch]$OhneBauen,
  [string]$Image = 'erichstyger/nxp-mcuxpresso-image:latest'
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$boardDir = Join-Path $root 'tinyK22'
$epp = Join-Path $root 'epp.ps1'
$names = @('Idle Task dreht leer', 'Idle Hook WFI (WAIT)', 'Tickless SysTick (WAIT)', 'Tickless LPTMR (VLPS)')

function Build-Stufe([int]$n) {
  Write-Host "`n=== Bauen: Stufe $n ($($names[$n])) -> build/rtos-$n" -ForegroundColor Cyan
  $cmd = "cmake --preset release -B build/rtos-$n -DEPP_RTOS_LP=$n -DEPP_OPT= && cmake --build build/rtos-$n"
  docker run --rm -v "${boardDir}:/workspace" -w /workspace $Image bash -c $cmd
  if ($LASTEXITCODE -ne 0) { throw "Build Stufe $n fehlgeschlagen (Docker Desktop gestartet?)" }
  $img = Join-Path $boardDir "build\rtos-$n\epp-tinyK22.s19"
  if (-not (Test-Path $img)) { throw "Image fehlt nach dem Build: $img" }
}

if (-not $OhneBauen) { foreach ($n in $Stufen) { Build-Stufe $n } }
if ($NurBauen) { Write-Host "`nFertig gebaut." -ForegroundColor Green; return }

$summary = Join-Path $boardDir ("measurements\rtos_messreihe_{0}.txt" -f (Get-Date -Format 'yyyy-MM-dd_HHmm'))
$commit = (git -C $root rev-parse --short HEAD 2>$null)
"RTOS-Messreihe $(Get-Date -Format 'yyyy-MM-dd HH:mm'), Git $commit, release (-Os), RUN 80 MHz, $Seconds s mit Trigger" |
  Set-Content -Encoding utf8 $summary

$i = 0
foreach ($n in $Stufen) {
  $id = '{0}{1:D2}' -f $Prefix, ($StartId + $i); $i++
  if (Test-Path (Join-Path $boardDir "measurements\$id.bin.zip")) { throw "$id existiert schon. Andere -StartId waehlen." }
  Write-Host "`n=== Stufe $n ($($names[$n])) -> Messung $id" -ForegroundColor Cyan

  Read-Host '1) MCU-Link vom USB trennen, PRG-USB am tinyK22 einstecken, dann Enter'
  Get-Process JLinkGDBServerCL -ErrorAction SilentlyContinue | Stop-Process -Force
  & $epp -Action flash -Board tinyk22 -Arg "rtos-$n"

  Read-Host '2) PRG-USB abziehen, MCU-Link einstecken, dann Enter'
  Write-Host 'Warte 12 s (Sicherheitsgurt 5 s blau, dann erste Jobs) ...'
  Start-Sleep -Seconds 12
  # kein 2>&1: LinkServer schreibt Info-Zeilen auf stderr, PowerShell 5.1 wuerde sie als Fehler werten
  & $epp -Action measure -Board tinyk22 -Arg $id -Seconds $Seconds | Tee-Object -Variable out
  $mittel = ($out | ForEach-Object { "$_" } | Select-String -Pattern '^Mittel').Line
  if (-not $mittel) { $mittel = 'kein Mittelwert (Trigger-Fenster pruefen)' }
  "$id  Stufe $n  $($names[$n])  ->  $mittel" | Add-Content -Encoding utf8 $summary
}

Write-Host "`n=== Zusammenfassung ($summary)" -ForegroundColor Green
Get-Content $summary
