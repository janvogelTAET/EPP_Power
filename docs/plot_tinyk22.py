# Erzeugt docs/tinyk22_energie.png aus den Werten in Messprotokoll.md Abschnitt 4.
# Aufruf: python docs/plot_tinyk22.py
import pathlib
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker

# (ID, Kurzbeschreibung, E pro Job [mJ], Aufbau) aus Messprotokoll.md Abschnitt 4
# Fuer FK-T16/FK-T17 der korrigierte Wert (Fensterende bei 1.8 V zu frueh, siehe Abschnitt 4).
DATA = [
    ("JV-T0",  "Original: 120 MHz, aktives Warten, -O0",   55.71, "Jan"),
    ("JV-T1",  "Release-Build -Os",                        52.76, "Jan"),
    ("JV-T2",  "80 MHz statt 120 MHz",                     36.28, "Jan"),
    ("JV-T3",  "500 ms in WAIT (LPTMR weckt)",             21.30, "Jan"),
    ("JV-T4",  "500 ms in VLPS statt WAIT",                 3.518, "Jan"),
    ("JV-T7",  "VLPS + -Os",                                2.462, "Jan"),
    ("JV-T10", "LPTMR am LPO, Quarz im Schlaf aus",         1.993, "Jan"),
    ("FK-T10", "gleiche Firmware wie JV-T10",               1.233, "Felix"),
    ("JV-T14", "Marker-Wartezeiten in WAIT",                1.150, "Felix"),
    ("FK-T16", "1.8 V statt 3.3 V (korr.)",                 0.726, "Felix"),
    ("FK-T17", "1.8 V + Marker in WAIT (korr.)",            0.685, "Felix"),
]

COLORS = {"Jan": "#257de0", "Felix": "#f47230"}  # Kategorien-Slots 1/2, validiert
TEXT, TEXT2, GRID = "#1f1f1f", "#5c5c5c", "#e6e6e6"

labels = [f"{i}  {d}" for i, d, _, _ in DATA]
values = [v for _, _, v, _ in DATA]
colors = [COLORS[a] for *_, a in DATA]

fig, ax = plt.subplots(figsize=(9, 5.2), dpi=200)
y = range(len(DATA))[::-1]
# Punktdiagramm statt Balken: auf log-Achse hat eine Balkenlaenge keine Bedeutung
ax.scatter(values, list(y), s=70, color=colors, edgecolor="white", linewidth=2, zorder=3)
ax.set_xscale("log")
ax.set_xlim(0.4, 120)
ax.set_yticks(list(y))
ax.set_yticklabels(labels, fontsize=8.5, color=TEXT)
for yi, v in zip(y, values):
    ax.text(v * 1.12, yi, f"{v:.3g} mJ", va="center", fontsize=8, color=TEXT)
ax.set_xlabel("Energie pro workerJob [mJ], logarithmisch", fontsize=9, color=TEXT2)
ax.set_title("tinyK22: Energie pro workerJob je Optimierungsschritt", fontsize=11, color=TEXT, loc="left")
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
ax.legend(handles, ["Aufbau Jan (Board + MCU-Link)", "Aufbau Felix (Board + MCU-Link)"],
          fontsize=8, frameon=False, loc="lower right")
fig.text(0.01, 0.01, "Vergleiche nur innerhalb eines Aufbaus (B11). Quelle: Messprotokoll.md Abschnitt 4.",
         fontsize=7, color=TEXT2)
fig.tight_layout(rect=(0, 0.03, 1, 1))
out = pathlib.Path(__file__).with_name("tinyk22_energie.png")
fig.savefig(out)
print(out)
