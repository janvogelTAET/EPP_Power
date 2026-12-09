#!/usr/bin/env bash
# Teilt eine LinkServer-CSV (timestamp_us,A,power_W; nur Samples bei Trigger high)
# an Zeitlücken in einzelne Messfenster auf und gibt pro Fenster Dauer, Energie und Strom aus.
# Aufruf: bash analyze_windows.sh <messung.csv>
# CSV erzeugen: LinkServer measure report --offline <messung.bin.zip> --output-csv <messung.csv>
set -euo pipefail
awk -F, '
function out() {
  if (c == 0) return
  n++; d = (prev - st + dt) / 1000
  printf "Fenster %d: start %8.3f s  dauer %8.1f ms  E %8.3f mJ  Iavg %7.3f mA\n", n, st/1e6, d, e*1000, ia/c*1000
  se += e; sd += d
}
NR == 2 { st = $1 }
NR == 3 { dt = $1 - prev }
NR > 1 {
  if (NR > 2 && $1 - prev > 1000) { out(); e = 0; c = 0; ia = 0; st = $1 }
  if (NR > 2) e += $3 * ($1 - prev > 1000 ? dt : $1 - prev) * 1e-6
  ia += $2; c++; prev = $1
}
END {
  out()
  if (n > 0) printf "Mittel: %d Fenster, dauer %.1f ms, E pro Fenster %.3f mJ (= %.3f uWh)\n", n, sd/n, se/n*1000, se/n*1000/3.6
}' "$1"
