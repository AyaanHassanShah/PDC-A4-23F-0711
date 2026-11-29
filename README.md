# PDC Assignment 4: parallel performance analyzer

Roll number: 23F-0711

## Description

This project estimates pi with the Monte-Carlo method (Option 3). It draws n random points in a unit square and counts how many fall inside the quarter circle. That fraction times 4 is the estimate. The serial version uses vectorized NumPy on one thread. The parallel version uses Python multiprocessing: the n samples are split across p worker processes, each with its own random stream, and the main process adds up their counts.

The program times n = 10^6, 10^7 and 10^8 with p = 1, 2, 4 and 8, runs each case 5 times and uses the median. It then computes speedup, efficiency, cost, total overhead and serial fraction, and saves the plots. The folders q1/ and q2/ hold the MPI C programs for Questions 1 and 2.

## Machine specs

The tests ran on Ubuntu inside a VMware virtual machine.

- CPU: Intel Core Ultra 5 135H
- Cores / threads: the processor has 14 cores and 18 threads. The VM has 8 virtual CPUs (Ubuntu reports 1 thread per core).
- RAM: 16GB  on the laptop, 7.2 GiB visible to Ubuntu in the VM
- OS: Ubuntu 26.04.1 LTS on VMware, host system Windows 11 pro 26H2

## Install and run

Install the dependencies:

```bash
pip install -r requirements.txt
```

Run everything with one command from the project folder:

```bash
python src/main.py
```

## Results

```
         n  p   T_S(s)   T_P(s)      S      E  Cost(s)   T_o(s)       f
-----------------------------------------------------------------------
   1000000  1   0.0065   0.0256   0.26   0.26   0.0256   0.0191       -
   1000000  2   0.0065   0.0198   0.33   0.16   0.0396   0.0331  5.0670
   1000000  4   0.0065   0.0257   0.25   0.06   0.1029   0.0964  4.9161
   1000000  8   0.0065   0.0328   0.20   0.02   0.2621   0.2556  5.5886
  10000000  1   0.0424   0.0650   0.65   0.65   0.0650   0.0225       -
  10000000  2   0.0424   0.0472   0.90   0.45   0.0945   0.0520  1.2262
  10000000  4   0.0424   0.0492   0.86   0.22   0.1970   0.1545  1.2136
  10000000  8   0.0424   0.0551   0.77   0.10   0.4411   0.3987  1.3420
 100000000  1   0.3997   0.4229   0.95   0.95   0.4229   0.0232       -
 100000000  2   0.3997   0.2460   1.62   0.81   0.4921   0.0924  0.2310
 100000000  4   0.3997   0.1478   2.70   0.68   0.5913   0.1916  0.1598
 100000000  8   0.3997   0.1340   2.98   0.37   1.0720   0.6723  0.2403

Problem size needed for E >= 0.6
  p=1: n is about 7.3e+06 (interpolated)
  p=2: n is about 2.6e+07 (interpolated)
  p=4: n is about 6.8e+07 (interpolated)
  p=8: n is at least 2.5e+08 (rough extrapolation)
```

## Figures

![Execution time vs p](figures/execution_time.png)

![Speedup vs p](figures/speedup.png)

![Efficiency vs p](figures/efficiency.png)

![Total overhead vs p](figures/overhead.png)

![Dashboard](figures/dashboard.png)

## Analysis

For n = 10^8, the best speedup was 2.98 at p = 8, with an efficiency of 0.37. The median time fell from 0.3997 s in the serial version to 0.2460 s with 2 processes, 0.1478 s with 4 and 0.1340 s with 8. For n = 10^6 and n = 10^7, no parallel run beat the serial one. At p = 8, the speedup for n = 10^6 was only 0.20. The random points are independent, so workers share no data while they compute, and the only combining step is adding p integers at the end.

The first overhead source is process creation. Each timed run starts a new multiprocessing pool, so it pays to launch the workers every time. The second is communication, since arguments and results pass between the parent and the workers. The third is idling, because the parent waits for the slowest worker. With one worker and n = 10^6, the parallel version took 0.0256 s against 0.0065 s for serial. At small n, these costs outweigh the time saved.

Efficiency falls as p increases for every problem size. At n = 10^8 it was 0.81 for p = 2, 0.68 for p = 4 and 0.37 for p = 8. Over the same runs, total overhead T_o grew from about 0.09 s to 0.19 s and then 0.67 s. Going from 4 to 8 processes cut the time by only about 9%, while the cost p x T_P rose from 0.59 s to 1.07 s. The likely limits are contention for the host's physical cores, the mix of faster and slower cores in this processor, and VM scheduling. These tests don't measure each effect separately.

The speedup curve for n = 10^8 stays well below the ideal line, and the gap widens as p grows. The experimental serial fraction f (Karp-Flatt metric) was 0.23, 0.16 and 0.24 for p = 2, 4 and 8. It includes overhead and hardware effects as well as truly serial code, so it doesn't mean that this share of the program is serial. Since f does not stay constant, a single Amdahl serial fraction can't fully describe these results. For n = 10^6 and 10^7, f is above 1 because the parallel runs were slower than serial.

For isoefficiency, n has to grow with p to keep E at 0.6 or higher. At p = 2 and p = 4, the target falls between 10^7 and 10^8. At p = 8, even 10^8 is too small. The estimate for p = 8 is an extrapolation that assumes overhead stays fixed, so it is rough.# PDC Assignment 4

MPI programs and a parallel performance analyzer.
