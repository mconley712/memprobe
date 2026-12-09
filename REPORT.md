# memprobe: Measuring Memory Hierarchies Across Three Processor Architectures

Madison Conley · CS 321 · Fall 2026 · https://github.com/mconley712/memprobe

## 1. What I measured and how

`memprobe` measures memory hierarchy behavior across three cloud runner targets—`x86_64-linux`, `arm64-linux`, and `arm64-apple`—without running on a local computer. Rather than repeating vendor specifications alone, the benchmark evaluates actual timing behavior through two sweeps built around the pointer-chasing code in `src/chase.c`.

The first measurement, the stride sweep (`line`), steps through a buffer across strides of `8`, `16`, `32`, `64`, `128`, `256`, `512`, and `1024` bytes (`reps = 5` in `run-9`'s `line.csv` files) to observe how average access latency behaves as consecutive steps cross cache line boundaries. When a stride is smaller than a cache line, consecutive accesses share a fetched cache line and hit locally; once the stride meets or exceeds the cache line width, each step lands on a new cache line and latency levels off onto a plateau.

The second measurement, the working-set sweep (`levels`), increases the active working set from `1 KiB` up to `256 MiB` using a `1.25x` multiplicative step at each size. Using a `1.25x` step rather than doubling provides finer resolution near smaller cache boundaries, such as L1 data caches, so transitions are not skipped over. As the working set exceeds a cache level's capacity, capacity misses push accesses into deeper cache levels and main memory (DRAM), forming a multi-step staircase of plateaus separated by upward knees.

### Why the pointer chain is cyclic and random

A sequential scan or constant-stride traversal lets modern CPUs trigger hardware stream and stride prefetchers, fetching upcoming blocks before demand loads execute and hiding true memory latency. At the same time, an optimizing compiler (`-O2`) can eliminate or hoist loop work if the result does not appear needed. Building a single cyclic permutation with Sattolo's algorithm in `src/chase.c` links every node into one continuous loop (`n` hops before returning to the start) in pseudorandom order. Because each load reads the address of the next pointer from memory (`p = (void **)*p;`), each step depends on the prior load's value, preventing simple stride prefetchers from running ahead and forcing a true latency measurement. Warming up every node once before timing avoids counting initial page faults in the timed loop, and an inline assembly memory barrier (`__asm__ volatile("" : : "r"(p) : "memory")`) after the loop stops the compiler from treating the pointer chase as dead code.

### Why minimum rather than mean

Because these benchmarks execute on shared virtualized cloud runners, operating-system scheduling, hypervisor preemption, interrupts, and neighboring workloads only add delay—they never make memory physically faster than silicon allows. Taking the minimum across at least five timed repetitions inside a measurement isolates the lowest-interference execution closest to actual hardware latency, whereas taking the mean averages transient scheduling spikes into the result. Across multiple workflow runs, `scripts/analyze.py` plots the median curve alongside a shaded band showing the observed range across runs so spread remains visible.

### Runs collected and when

All pooled metrics in `site/summary.md` come from runs committed under `data/` via the GitHub Actions `measure` workflow between December 6, 2026 (`2026-12-06 22:54:25 +0000`) and December 8, 2026 (`2026-12-08 03:48:56 +0000`). Specifically, the dataset pools 8 runs for `x86_64-linux` (`run-9`, `run-11`, and `run-15` through `run-20`), 8 runs for `arm64-linux` (`run-9`, `run-11`, and `run-15` through `run-20`), and 7 runs for `arm64-apple` (`run-9`, `run-11`, and `run-16` through `run-20`), for 23 runs in total across the three architectures.

---

## 2. Results

Pooled metrics across all 23 committed runs are summarized below.

| Architecture | Line size | First knee | Fastest | Slowest | Ratio | Worst run-to-run spread |
| :--- | :--- | :--- | ---: | ---: | ---: | :--- |
| `x86_64-linux` | 64 B | 28.4 KiB | 1.19 ns | 144.7 ns | 121.4 | 4.4x |
| `arm64-linux` | 64 B | 11.5 MiB | 1.18 ns | 134.7 ns | 114.2 | 20.3x |
| `arm64-apple` | 128 B | 3.0 MiB | 1.06 ns | 155.3 ns | 145.8 | 17.9x |

### `x86_64-linux`

![x86_64-linux stride sweep](site/plots/x86_64-linux-line.png)

![x86_64-linux working-set sweep](site/plots/x86_64-linux-levels.png)

In `run-9/line.csv`, `x86_64-linux` measured `147.426 ns` at an 8-byte stride, `142.829 ns` at 32 bytes, `145.482 ns` at 64 bytes, `148.161 ns` at 128 bytes, `149.028 ns` at 256 bytes, `147.933 ns` at 512 bytes, and `138.604 ns` at 1024 bytes, consistent with a 64-byte cache line regime. Pooled across 8 runs in `site/summary.md`, `x86_64-linux` achieved a fastest access latency of `1.19 ns` and a slowest access latency of `144.7 ns`, a fastest-to-slowest ratio of `121.4`. Its first capacity knee appeared at `28.4 KiB`, consistent with spilling past a compact L1 data cache into deeper cache tiers and DRAM, while its worst run-to-run spread remained relatively tight at `4.4x`.

### `arm64-linux`

![arm64-linux stride sweep](site/plots/arm64-linux-line.png)

![arm64-linux working-set sweep](site/plots/arm64-linux-levels.png)

In `run-9/line.csv`, `arm64-linux` recorded `141.181 ns` at an 8-byte stride, `135.974 ns` at 16 bytes, `147.627 ns` at 32 bytes, `137.479 ns` at 64 bytes, `137.165 ns` at 128 bytes, `145.386 ns` at 256 bytes, `135.563 ns` at 512 bytes, and `144.993 ns` at 1024 bytes, aligning with a 64-byte cache line width. Pooled across 8 runs in `site/summary.md`, `arm64-linux` recorded a fastest access latency of `1.18 ns` and a slowest access latency of `134.7 ns`, a ratio of `114.2`. Its first knee appeared much higher at `11.5 MiB`, and its worst run-to-run spread reached `20.3x`—the widest inter-run variation among the three targets—reflecting noticeable differences across shared Arm64 Linux cloud runs.

### `arm64-apple`

![arm64-apple stride sweep](site/plots/arm64-apple-line.png)

![arm64-apple working-set sweep](site/plots/arm64-apple-levels.png)

In `run-9/line.csv`, `arm64-apple` measured `121.157 ns` at an 8-byte stride, `122.218 ns` at 16 bytes, `123.199 ns` at 32 bytes, `128.817 ns` at 64 bytes, and `134.195 ns` at 128 bytes (followed by `132.723 ns` at 256 bytes, `139.172 ns` at 512 bytes, and `128.660 ns` at 1024 bytes), reflecting Apple Silicon's 128-byte cache line granularity. Pooled across 7 runs in `site/summary.md`, `arm64-apple` achieved the lowest fastest latency at `1.06 ns` and the highest slowest latency at `155.3 ns`, giving a ratio of `145.8`. Its first knee appeared at `3.0 MiB`, with a worst run-to-run spread of `17.9x`.

![Comparison](site/plots/comparison.png)

---

## 3. Comparison

Comparing the three architectures in `site/summary.md` and `site/plots/comparison.png` shows clear differences in how their memory hierarchies behave as working sets grow. On `x86_64-linux`, the first knee appears early at `28.4 KiB` before climbing across deeper cache levels toward `144.7 ns`, whereas `arm64-apple` has its first knee at `3.0 MiB` and reaches `155.3 ns`, and `arm64-linux` has its first knee at `11.5 MiB` and reaches `134.7 ns`. Apple Silicon's large per-cluster L2 cache and lack of a conventional separate L3 cache tier—compared with multi-level server cache designs on x86-64 and Arm server processors—shape how plateaus and knees appear across working-set sizes, producing fewer distinct cache steps on Apple Silicon than on traditional three-level server hierarchies.

At the fast end of the sweep, `arm64-apple` (`1.06 ns`) is slightly faster than `arm64-linux` (`1.18 ns`) and `x86_64-linux` (`1.19 ns`), while at the slow end `arm64-linux` (`134.7 ns`) is lower than `x86_64-linux` (`144.7 ns`) and `arm64-apple` (`155.3 ns`). Separating genuine hardware design choices from measurement noise depends on contrasting structural cache properties against inter-run variability. Cache line sizes (`64 B` on `x86_64-linux` and `arm64-linux` versus `128 B` on `arm64-apple`) and cache hierarchy organization reflect real hardware design choices that remain visible even inside shared VMs. By contrast, the sharp difference in worst run-to-run spread—`4.4x` on `x86_64-linux` versus `17.9x` on `arm64-apple` and `20.3x` on `arm64-linux` - largely reflects virtual-machine scheduling and shared-host contention across runs rather than an intrinsic flaw in Arm silicon.

---

## 4. Average memory access time

Following Null and Lobur (§6.4), Average Memory Access Time (AMAT) is computed as:

`AMAT = Hit Time + Miss Rate × Miss Penalty`

Using `x86_64-linux` as an example with a hit time of `1.19 ns` (fastest measured latency) and a miss penalty of `144.7 ns` (slowest measured latency), and assuming a **95% hit rate** (`Miss Rate = 0.05`):

- `Miss penalty contribution = 0.05 × 144.7 ns = 7.235 ns`
- `AMAT = 1.19 ns + 7.235 ns = 8.425 ns`

At a nominal clock rate of `2.5 GHz` (`0.4 ns` per cycle, so `cycles ≈ ns × 2.5`), `1.19 ns` is about `2.98 cycles`, `144.7 ns` is about `361.75 cycles`, and `8.425 ns` is about `21.06 cycles`.

### Sensitivity to the hit-rate assumption

Because the miss penalty (`144.7 ns`) is `121.4x` larger than the `1.19 ns` hit time, AMAT is strongly sensitive to the assumed hit rate. Even a five-percentage-point drop from a 95% hit rate to a 90% hit rate nearly doubles AMAT on `x86_64-linux`:

| Assumed Hit Rate | Assumed Miss Rate | `x86_64-linux` AMAT | Approx. Cycles @ 2.5 GHz |
| ---: | ---: | :--- | :--- |
| 99% | 0.01 | `1.19 + (0.01 × 144.7) = 2.64 ns` | `6.59` |
| 95% | 0.05 | `1.19 + (0.05 × 144.7) = 8.43 ns` | `21.06` |
| 90% | 0.10 | `1.19 + (0.10 × 144.7) = 15.66 ns` | `39.15` |
| 80% | 0.20 | `1.19 + (0.20 × 144.7) = 30.13 ns` | `75.33` |

When hit rates drop to 80%, AMAT exceeds `30 ns` (`75.33 cycles` at `2.5 GHz`), showing how quickly cache misses drive effective access time once working sets spill beyond fast caches.

---

## 5. What these measurements cannot support

Because every measurement ran on shared GitHub Actions virtual machines rather than dedicated bare-metal hardware, the shaded bands on the plots are direct evidence of what this dataset can and cannot support. The overall separation between small-working-set latencies (`1.06–1.19 ns`) and large-working-set latencies (`134.7–155.3 ns`, ratios of `114.2` to `145.8`) holds across all 23 runs, and cache line widths (`64 B` versus `128 B`) reflect fixed silicon block sizes.

By contrast, exact knee positions (`28.4 KiB`, `3.0 MiB`, `11.5 MiB`) and upper-end latencies are suggestive rather than exact hardware constants. In `site/plots/comparison.png` and the individual `levels` plots, the shaded bands stay relatively narrow on the left where small working sets fit in lower caches, but widen sharply on the right in larger and shared cache/DRAM regions—matching worst run-to-run spreads of `4.4x` (`x86_64-linux`), `17.9x` (`arm64-apple`), and `20.3x` (`arm64-linux`). Because neighboring tenants sharing the host CPU and last-level cache can evict lines or perturb timing between runs, upper-end numbers carry real uncertainty, and virtualized two-stage guest-to-host page table walks at large footprints (`256 MiB`) further inflate tail latency beyond bare-metal DRAM access alone.

Finally, claims requiring dedicated hardware and instrumentation we do not have—such as exact physical cache capacities, set associativity, exact instantaneous core frequencies, hardware prefetcher triggers, and hardware performance counter (PMC) miss counts—cannot be established from shared VM wall-clock timing alone without bare-metal access and hardware counters.

---

## 6. References

1. Null, L., & Lobur, J. *The Essentials of Computer Organization and Architecture* (Null, §§6.1–6.4, including AMAT).
2. Bryant, R. E., & O'Hallaron, D. R. *Computer Systems: A Programmer's Perspective* (CS:APP, §§6.1–6.2 and §6.6).
3. Sattolo, S. (1986). An algorithm to generate a random cyclic permutation. *Information Processing Letters*, 22(6), 315–317. https://doi.org/10.1016/0020-0190(86)90073-6
