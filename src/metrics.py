"""Read results/raw_timings.csv and compute parallel performance metrics."""
import csv
import math
import os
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


def print_table(rows):
    header = (f"{'n':>10} {'p':>2} {'T_S(s)':>8} {'T_P(s)':>8} {'S':>6} "
              f"{'E':>6} {'Cost(s)':>8} {'T_o(s)':>8} {'f':>7}")
    print("\n" + header)
    print("-" * len(header))
    for r in rows:
        f = "-" if r["p"] == 1 else f"{r['serial_fraction']:.4f}"
        print(f"{r['n']:>10} {r['p']:>2} {r['T_S']:>8.4f} {r['T_P']:>8.4f} "
              f"{r['speedup']:>6.2f} {r['efficiency']:>6.2f} {r['cost']:>8.4f} "
              f"{r['overhead']:>8.4f} {f:>7}")


def print_isoefficiency(rows, target=0.6):
    """Estimate the n needed to keep efficiency >= target for each p."""
    print(f"\nProblem size needed for E >= {target}")
    for p in sorted({r["p"] for r in rows}):
        data = sorted((r for r in rows if r["p"] == p), key=lambda r: r["n"])
        # first measured size from which E stays at or above the target
        first = None
        for i in range(len(data)):
            if all(r["efficiency"] >= target for r in data[i:]):
                first = i
                break

        if first == 0:
            print(f"  p={p}: n = {data[0]['n']:.1e} (smallest tested) is already enough")
        elif first is not None:
            # interpolate on log10(n) between the two sizes around the target
            a, b = data[first - 1], data[first]
            t = (target - a["efficiency"]) / (b["efficiency"] - a["efficiency"])
            log_n = math.log10(a["n"]) + t * math.log10(b["n"] / a["n"])
            print(f"  p={p}: n is about {10 ** log_n:.1e} (interpolated)")
        elif p * target > os.cpu_count():
            print(f"  p={p}: not reachable here, only {os.cpu_count()} logical CPUs")
        else:
            # E = 1 / (1 + T_o/T_S). Assume T_o stays fixed and T_S grows with n.
            big = data[-1]
            needed_ts = target / (1 - target) * big["overhead"]
            n = big["n"] * needed_ts / big["T_S"]
            if n > big["n"]:
                print(f"  p={p}: n is at least {n:.1e} (rough extrapolation)")
            else:
                print(f"  p={p}: not reached by n = {big['n']:.1e}, no reliable estimate")


def run_metrics():
    rows = compute_metrics()
    save_metrics(rows)
    print_table(rows)
    print_isoefficiency(rows)
    print("\nSaved results/metrics.csv")


if __name__ == "__main__":
    run_metrics()
