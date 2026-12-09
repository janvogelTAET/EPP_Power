#!/usr/bin/env bash
# Teilt eine LinkServer-CSV (timestamp_us,A,power_W; nur Samples bei Trigger high)
# an Zeitlücken in einzelne Messfenster auf und gibt pro Fenster Dauer, Energie und Strom aus.
# Aufruf: bash analyze_windows.sh <messung.csv>
# CSV erzeugen: LinkServer measure report --offline <messung.bin.zip> --output-csv <messung.csv>
#
# Endet die Messung mitten in einem Fenster, ist das letzte Fenster abgeschnitten.
# Es wird angezeigt, aber nicht gemittelt, wenn es mehr als 2 % kürzer ist als das
# kürzeste der übrigen Fenster.
set -euo pipefail
awk -F, '
function out() {
  if (c == 0) return
  n++; dur[n] = (prev - st + dt) / 1000; en[n] = e; ist[n] = ia / c; sta[n] = st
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
  cut = 0
  if (n > 1) {
    mind = dur[1]
    for (i = 2; i < n; i++) if (dur[i] < mind) mind = dur[i]
    if (dur[n] < 0.98 * mind) cut = 1
  }
  for (i = 1; i <= n; i++) {
    printf "Fenster %d: start %8.3f s  dauer %8.1f ms  E %8.3f mJ  Iavg %7.3f mA%s\n", i, sta[i]/1e6, dur[i], en[i]*1000, ist[i]*1000, (cut && i == n) ? "  (abgeschnitten, nicht gemittelt)" : ""
  }
  m = n - cut
  for (i = 1; i <= m; i++) { se += en[i]; sd += dur[i] }
  if (m > 0) printf "Mittel: %d Fenster, dauer %.1f ms, E pro Fenster %.3f mJ (= %.3f uWh)\n", m, sd/m, se/m*1000, se/m*1000/3.6
}' "$1"
