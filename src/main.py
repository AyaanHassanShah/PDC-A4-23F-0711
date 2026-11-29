"""Monte-Carlo estimation of pi (Option 3)."""
import time

import numpy as np

BATCH = 1_000_000  # points generated at a time, keeps memory use small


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


if __name__ == "__main__":
    n = 10**7
    start = time.perf_counter()
    pi = serial_pi(n)
    print(f"n={n}  pi={pi:.6f}  time={time.perf_counter() - start:.4f} s")
