# Erzeugt docs/lpc804_fenster.png: Stromverlauf eines Trigger-Fensters (LPC804, 1.8 V) fuer L03b, L05, L06.
# Quelle: lpc804/measurements/<ID>.csv (aus .bin.zip mit epp.ps1 analyze lpc804 <ID>). Aufruf: python docs/plot_lpc804_fenster.py
import csv
import pathlib
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
plt.rcParams["font.family"] = ["Palatino Linotype", "DejaVu Serif"]  # wie der Text (Tufte-Layout)

ROOT = pathlib.Path(__file__).resolve().parent.parent
SERIES = [  # (ID, Beschriftung, Farbe, Position Direktbeschriftung (ms, mA))
    ("L03b", "L03b: 500 ms aktiv warten, -O0", "#257de0", (420, 1.30)),
    ("L05", "L05: Deep-sleep, -O0", "#f47230", (130, 1.86)),
    ("L06", "L06: Deep-sleep, -Os", "#1baf7a", (40, 1.38)),
]
TEXT, TEXT2, GRID = "#1f1f1f", "#5c5c5c", "#e6e6e6"


def window(csv_path, n=1):
    """n-tes Fenster (Samples mit Luecke > 1 ms trennen): Zeit ab Fensterbeginn [ms], Strom [mA]."""
    rows = [(float(r[0]) / 1e3, float(r[1]) * 1e3) for r in list(csv.reader(open(csv_path)))[1:] if r]
    wins = [[rows[0]]]
    for a, b in zip(rows, rows[1:]):
        if b[0] - a[0] > 1:
            wins.append([])
        wins[-1].append(b)
    w = wins[n]
    return [t - w[0][0] for t, _ in w], [i for _, i in w]


FOLIE = "--folie" in sys.argv  # Fassung fuer die Praesentation: kleinere Flaeche, Schrift relativ groesser
fig, ax = plt.subplots(figsize=tuple(x / (1.45 if FOLIE else 1) for x in (7, 3.2)), dpi=250)
for sid, label, color, (lx, ly) in SERIES:
    t, i = window(ROOT / "lpc804" / "measurements" / f"{sid}.csv")
    ax.plot(t, i, color=color, linewidth=0.8, label=label)
    ax.text(lx, ly, sid, color=TEXT, fontsize=8, va="center")
ax.text(400, 0.22, "Deep-sleep ca. 145 µA (L05, L06)", color=TEXT2, fontsize=8, ha="center")
ax.set_xlim(0, 710)
ax.set_ylim(0, 2.0)
ax.set_xlabel("Zeit ab Fensterbeginn [ms]", fontsize=9, color=TEXT2)
ax.set_ylabel("Strom [mA]", fontsize=9, color=TEXT2)
ax.grid(axis="y", color=GRID, linewidth=0.5)
ax.set_axisbelow(True)
for s in ("top", "right"):
    ax.spines[s].set_visible(False)
for s in ("left", "bottom"):
    ax.spines[s].set_color(GRID)
ax.tick_params(colors=TEXT2, labelsize=8)
ax.legend(fontsize=8, frameon=False, loc="center", bbox_to_anchor=(0.6, 0.40))
fig.tight_layout()
out = pathlib.Path(__file__).with_name("lpc804_fenster" + ("_folie" if FOLIE else "") + ".png")
fig.savefig(out)
print(out)
