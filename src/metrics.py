"""Read results/raw_timings.csv and compute parallel performance metrics."""
import csv
import statistics
from collections import defaultdict
from pathlib import Path

RESULTS = Path(__file__).resolve().parent.parent / "results"
FIELDS = ["n", "p", "T_S", "T_P", "speedup", "efficiency", "cost",
          "overhead", "serial_fraction"]


def speedup(ts, tp):
    return ts / tp


def efficiency(s, p):
    return s / p


def cost(p, tp):
    return p * tp


def total_overhead(p, tp, ts):
    return p * tp - ts


def serial_fraction(s, p):
    if p == 1:
        return float("nan")  # the formula divides by zero when p = 1
    return (1 / s - 1 / p) / (1 - 1 / p)


def median_times():
    """Return {(workload, n, p): median time over all runs}."""
    times = defaultdict(list)
    with open(RESULTS / "raw_timings.csv", newline="") as f:
        for row in csv.DictReader(f):
            key = (row["workload"], int(row["n"]), int(row["p"]))
            times[key].append(float(row["time_sec"]))
    return {key: statistics.median(values) for key, values in times.items()}


def compute_metrics():
    medians = median_times()
    rows = []
    for workload, n, p in sorted(medians):
        if workload != "parallel":
            continue
        ts = medians[("serial", n, 1)]
        tp = medians[(workload, n, p)]
        s = speedup(ts, tp)
        rows.append({
            "n": n, "p": p, "T_S": ts, "T_P": tp,
            "speedup": s,
            "efficiency": efficiency(s, p),
            "cost": cost(p, tp),
            "overhead": total_overhead(p, tp, ts),
            "serial_fraction": serial_fraction(s, p),
        })
    return rows


def save_metrics(rows):
    with open(RESULTS / "metrics.csv", "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS)
        writer.writeheader()
        for row in rows:
            writer.writerow({k: round(v, 6) for k, v in row.items()})


def run_metrics():
    rows = compute_metrics()
    save_metrics(rows)
    print(f"Saved {len(rows)} rows to results/metrics.csv")


if __name__ == "__main__":
    run_metrics()
