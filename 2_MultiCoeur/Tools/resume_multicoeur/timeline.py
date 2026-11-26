import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Patch
plt.rcParams["font.family"] = "DejaVu Sans"
GAME, PHOTO, LOCK, DRAW = "#9CCB7A", "#D5E8C4", "#E8B530", "#7CC9B8"
fig, ax = plt.subplots(figsize=(10, 2.4), dpi=220)
yM4, yM7, h = 1.25, 0.25, 0.5
for t in range(0, 50, 10):          # M4 : un pas de Pong toutes les 10 ms, puis publication
    ax.broken_barh([(t, 1.2)], (yM4, h), facecolors=GAME, edgecolor="#4C7A2E", lw=0.6)
    ax.broken_barh([(t + 1.2, 0.8)], (yM4, h), facecolors=PHOTO, edgecolor="#4C7A2E", lw=0.6)
    ax.broken_barh([(t + 2.0, 0.6)], (yM4, h), facecolors=LOCK, edgecolor="#8B6508", lw=0.6)
for t in (3, 19, 35):               # M7 : toutes les 16 ms, copie sous verrou puis dessin
    ax.broken_barh([(t, 0.6)], (yM7, h), facecolors=LOCK, edgecolor="#8B6508", lw=0.6)
    ax.broken_barh([(t + 0.6, 9)], (yM7, h), facecolors=DRAW, edgecolor="#2E7D6B", lw=0.6)
ax.set_yticks([yM7 + h / 2, yM4 + h / 2], ["Cortex-M7\n(affichage)", "Cortex-M4\n(jeu)"], fontsize=10)
ax.set_xlim(-0.5, 50); ax.set_ylim(0, 2.05)
ax.set_xlabel("temps (ms) — durées indicatives", fontsize=9)
ax.tick_params(axis="x", labelsize=8)
ax.tick_params(axis="y", length=0)
for s in ("top", "right", "left"):
    ax.spines[s].set_visible(False)
ax.legend(handles=[Patch(facecolor=GAME, edgecolor="#4C7A2E", label="pas de jeu (tick)"),
                   Patch(facecolor=PHOTO, edgecolor="#4C7A2E", label="photo (View::publish)"),
                   Patch(facecolor=LOCK, edgecolor="#8B6508", label="sous verrou : copie de la Scene"),
                   Patch(facecolor=DRAW, edgecolor="#2E7D6B", label="dessin (Renderer)")],
          loc="upper center", bbox_to_anchor=(0.5, 1.22), ncol=4, fontsize=8, frameon=False)
fig.tight_layout()
fig.savefig("timeline.png")
