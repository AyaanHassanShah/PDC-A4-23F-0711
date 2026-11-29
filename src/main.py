"""Monte-Carlo estimation of pi (Option 3): serial and parallel benchmark."""
import csv
import statistics
import time
from multiprocessing import Pool
from pathlib import Path

import numpy as np

from metrics import run_metrics
from plot import run_plots

BATCH = 1_000_000  # points generated at a time, keeps memory use small
SIZES = [10**6, 10**7, 10**8]
PROCS = [1, 2, 4, 8]
RUNS = 5
RESULTS = Path(__file__).resolve().parent.parent / "results"


def count_hits(n, seed):
    """Count how many of n random points fall inside the quarter circle."""
    rng = np.random.default_rng(seed)
    hits = 0
    while n > 0:
        m = min(n, BATCH)
        x = rng.random(m, dtype=np.float32)
        y = rng.random(m, dtype=np.float32)
        x *= x
        y *= y
        x += y
        hits += int(np.count_nonzero(x <= 1.0))
        n -= m
    return hits


def serial_pi(n, seed=42):
    return 4.0 * count_hits(n, seed) / n


def parallel_pi(n, p, seed=42):
    """Split n samples over p worker processes and add up their hits."""
    shares = [n // p] * p
    shares[-1] += n % p
    seeds = np.random.SeedSequence(seed).spawn(p)  # independent random streams
    with Pool(p) as pool:
        hits = pool.starmap(count_hits, zip(shares, seeds))
    return 4.0 * sum(hits) / n


def time_runs(writer, workload, n, p, func, *args):
    """Run func RUNS times, save each time and print the median."""
    times = []
    for run in range(1, RUNS + 1):
        start = time.perf_counter()
        pi = func(*args)
        elapsed = time.perf_counter() - start
        times.append(elapsed)
        writer.writerow([workload, n, p, run, f"{elapsed:.6f}"])
    print(f"{workload:<9} n={n:<10} p={p}  pi={pi:.5f}  "
          f"median={statistics.median(times):.4f} s")


def run_benchmark():
    RESULTS.mkdir(exist_ok=True)
    with open(RESULTS / "raw_timings.csv", "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["workload", "n", "p", "run", "time_sec"])
        for n in SIZES:
            time_runs(writer, "serial", n, 1, serial_pi, n)
            for p in PROCS:
                time_runs(writer, "parallel", n, p, parallel_pi, n, p)


if __name__ == "__main__":
    run_benchmark()
    run_metrics()
    run_plots()
