# Erzeugt docs/tinyk22_energie.png aus den Werten in Messprotokoll.md Abschnitt 4.
# Aufruf: python docs/plot_tinyk22.py
import pathlib
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
plt.rcParams["font.family"] = ["Palatino Linotype", "DejaVu Serif"]  # wie der Text (Tufte-Layout)
import matplotlib.ticker

# (ID, Kurzbeschreibung, E pro Job [mJ], Aufbau) aus Messprotokoll.md Abschnitt 4
# Fuer T17/T19 der korrigierte Wert (Fensterende bei 1.8 V zu frueh, siehe Abschnitt 4).
DATA = [
    ("T02",  "Original: 120 MHz, aktives Warten, -O0",   55.71, "Jan"),
    ("T03",  "Release-Build -Os",                        52.76, "Jan"),
    ("T05",  "80 MHz statt 120 MHz",                     36.28, "Jan"),
    ("T07",  "500 ms in WAIT (LPTMR weckt)",             21.30, "Jan"),
    ("T08",  "500 ms in VLPS statt WAIT",                 3.518, "Jan"),
    ("T09",  "VLPS + -Os",                                2.462, "Jan"),
    ("T12", "LPTMR am LPO, Quarz im Schlaf aus",         1.993, "Jan"),
    ("T15", "gleiche Firmware wie T12",               1.233, "Felix"),
    ("T18", "Marker-Wartezeiten in WAIT",                1.150, "Felix"),
    ("T17", "1.8 V statt 3.3 V (korr.)",                 0.726, "Felix"),
    ("T19", "1.8 V + Marker in WAIT (korr.)",            0.685, "Felix"),
]

COLORS = {"Jan": "#257de0", "Felix": "#f47230"}  # Kategorien-Slots 1/2, validiert
TEXT, TEXT2, GRID = "#1f1f1f", "#5c5c5c", "#e6e6e6"

labels = [f"{i}  {d}" for i, d, _, _ in DATA]
values = [v for _, _, v, _ in DATA]
colors = [COLORS[a] for *_, a in DATA]

FOLIE = "--folie" in sys.argv  # Fassung fuer die Praesentation: kleinere Flaeche, Schrift relativ groesser
fig, ax = plt.subplots(figsize=tuple(x / (1.45 if FOLIE else 1) for x in (7, 3.9)), dpi=250)
y = range(len(DATA))[::-1]
# Punktdiagramm statt Balken: auf log-Achse hat eine Balkenlaenge keine Bedeutung
ax.scatter(values, list(y), s=70, color=colors, edgecolor="white", linewidth=2, zorder=3)
ax.set_xscale("log")
ax.set_xlim(0.4, 120)
ax.set_yticks(list(y))
ax.set_yticklabels(labels, fontsize=8.5, color=TEXT)
for yi, v in zip(y, values):
    ax.text(v * (1.2 if FOLIE else 1.12), yi, f"{v:.3g} mJ", va="center", fontsize=8, color=TEXT)
ax.set_xlabel("Energie pro workerJob [mJ], logarithmisch", fontsize=9, color=TEXT2)
ax.grid(axis="x", which="major", color=GRID, linewidth=0.6)
ax.grid(axis="y", color=GRID, linewidth=0.4)
ax.set_axisbelow(True)
for s in ("top", "right", "left"):
    ax.spines[s].set_visible(False)
ax.spines["bottom"].set_color(GRID)
ax.tick_params(axis="x", colors=TEXT2, labelsize=8)
ticks = [0.5, 1, 2, 5, 10, 20, 50, 100]
ax.set_xticks(ticks)
ax.set_xticklabels([f"{t:g}" for t in ticks])
ax.xaxis.set_minor_formatter(matplotlib.ticker.NullFormatter())
ax.tick_params(axis="y", length=0)
handles = [plt.Line2D([], [], marker="o", linestyle="", markersize=8, color=c) for c in COLORS.values()]
ax.legend(handles, ["Aufbau Jan", "Aufbau Felix"] if FOLIE else ["Aufbau Jan (Board + MCU-Link)", "Aufbau Felix (Board + MCU-Link)"],
          fontsize=8, frameon=False, loc="lower right")
fig.tight_layout()
out = pathlib.Path(__file__).with_name("tinyk22_energie" + ("_folie" if FOLIE else "") + ".png")
fig.savefig(out)
print(out)
