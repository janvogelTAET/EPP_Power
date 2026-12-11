# Erzeugt docs/tinyk22_rtos.png: Stromverlauf eines Trigger-Fensters (tinyK22, 3.3 V) fuer die RTOS-Stufen T21, T22, T24
# und bare-metal T12 als Vergleich (T23 deckt sich mit T22). Quelle: tinyK22/measurements/<ID>.csv
# Aufruf: python docs/plot_tinyk22_rtos.py [--folie]
import csv
import pathlib
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
plt.rcParams["font.family"] = ["Palatino Linotype", "DejaVu Serif"]  # wie der Text (Tufte-Layout)

ROOT = pathlib.Path(__file__).resolve().parent.parent
SERIES = [  # (ID, Beschriftung, Farbe, Linienstil)
    ("T21", "T21: Idle Task dreht leer", "#d1495b", "-"),
    ("T22", "T22: Idle Hook, WAIT (T23 gleich)", "#f47230", "-"),
    ("T24", "T24: Tickless, LPTMR, VLPS", "#1baf7a", "-"),
    ("T12", "T12: bare-metal, VLPS (Vergleich)", "#5c5c5c", "--"),
]
TEXT2, GRID = "#5c5c5c", "#e6e6e6"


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
fig, ax = plt.subplots(figsize=(4.6, 3.4) if FOLIE else (7, 3.2), dpi=250)
for sid, label, color, ls in SERIES:
    t, i = window(ROOT / "tinyK22" / "measurements" / f"{sid}.csv")
    ax.plot(t, i, color=color, linewidth=0.8, linestyle=ls, label=label)
ax.set_yscale("log")
ax.set_xlim(0, 530)
ax.set_ylim(0.2, 60)
ax.set_xlabel("Zeit ab Fensterbeginn [ms]", fontsize=9, color=TEXT2)
ax.set_ylabel("Strom [mA], log", fontsize=9, color=TEXT2)
ax.grid(axis="y", which="major", color=GRID, linewidth=0.5)
ax.set_axisbelow(True)
for s in ("top", "right"):
    ax.spines[s].set_visible(False)
for s in ("left", "bottom"):
    ax.spines[s].set_color(GRID)
ax.tick_params(colors=TEXT2, labelsize=8)
ax.legend(fontsize=8, frameon=False, ncol=1 if FOLIE else 2, loc="center", bbox_to_anchor=(0.5, 0.45))
fig.tight_layout()
out = pathlib.Path(__file__).with_name("tinyk22_rtos" + ("_folie" if FOLIE else "") + ".png")
fig.savefig(out)
print(out)
