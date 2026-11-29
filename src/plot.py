"""Read results/metrics.csv and save the performance plots in figures/."""
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")  # save to files, no window needed
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent
FIGURES = ROOT / "figures"

# file name, CSV column, title, y-axis label
PLOTS = [
    ("execution_time", "T_P", "Execution time vs. p", "Execution time (seconds)"),
    ("speedup", "speedup", "Speedup vs. p", "Speedup T_S/T_P (ratio, no unit)"),
    ("efficiency", "efficiency", "Efficiency vs. p", "Efficiency S/p (ratio, 0 to 1)"),
    ("overhead", "overhead", "Total overhead vs. p", "Total overhead T_o (seconds)"),
]


def load_metrics():
    with open(ROOT / "results" / "metrics.csv", newline="") as f:
        return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]


def draw(ax, rows, column, title, ylabel):
    """Draw one metric against p, with one line for each problem size."""
    procs = sorted({int(r["p"]) for r in rows})
    for n in sorted({int(r["n"]) for r in rows}):
        data = sorted((r for r in rows if r["n"] == n), key=lambda r: r["p"])
        ax.plot([r["p"] for r in data], [r[column] for r in data],
                marker="o", label=f"n = {n:.0e}")
    if column == "speedup":
        ax.plot(procs, procs, "k--", label="Ideal (S = p)")
    if column == "T_P":
        ax.set_yscale("log")  # the times differ by about 100x between sizes
    ax.set_title(title)
    ax.set_xlabel("Number of processes p (count)")
    ax.set_ylabel(ylabel)
    ax.set_xticks(procs)
    ax.grid(True, alpha=0.3)
    ax.legend()


def run_plots():
    FIGURES.mkdir(exist_ok=True)
    rows = load_metrics()
    for name, column, title, ylabel in PLOTS:
        fig, ax = plt.subplots(figsize=(7, 5))
        draw(ax, rows, column, title, ylabel)
        fig.tight_layout()
        fig.savefig(FIGURES / f"{name}.png", dpi=150)
        plt.close(fig)

    # dashboard: the same four plots in one figure
    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    for ax, (_, column, title, ylabel) in zip(axes.flat, PLOTS):
        draw(ax, rows, column, title, ylabel)
    fig.suptitle("Parallel performance dashboard: Monte-Carlo pi")
    fig.tight_layout()
    fig.savefig(FIGURES / "dashboard.png", dpi=150)
    plt.close(fig)
    print("Saved plots to figures/")


if __name__ == "__main__":
    run_plots()
