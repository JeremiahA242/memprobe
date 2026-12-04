
# memprobe: Measuring Memory Hierarchies Across Three Processor Architectures

**Jeremiah Adderley** · CS 321 · Fall 2026 · [Repository](https://github.com/JeremiahA242/memprobe)

## 1. What I measured and how

The purpose of this project was to investigate how the memory hierarchy affects the amount of time a processor takes to access data. I wanted to see whether cache line sizes, cache capacities and memory access latencies could be identified through experiments instead of relying only on hardware specifications. I tested three environments: x86-64 Linux, ARM64 Linux and ARM64 Apple macOS. This allowed me to compare the behavior of different processor platforms using the same benchmarking program.

The first part of the project was implementing the pointer chain in `chase.c`. I used Sattolo's algorithm to create a randomized permutation that forms a single cycle. Each node contains the address of the next node, and the next memory access depends on the result of the previous access. This dependency is important because it prevents the processor from executing many independent memory loads at the same time. Randomizing the chain also makes it harder for the hardware prefetcher to predict which memory location will be accessed next. If the chain were sequential, prefetching could hide much of the latency that I was trying to measure.

Before timing the chain, the program travels through the entire cycle once. This warm-up reduces the effect of initial page faults. I used a compiler barrier after the pointer-chasing loop to prevent the compiler from removing the loop because its result appears unused. The program uses a monotonic clock and converts elapsed seconds into nanoseconds per access by multiplying by one billion and dividing by the number of accesses.

Each measurement is repeated five times, as recorded in the `reps` column of the CSV files. I kept the minimum because interruptions and scheduling delays can increase elapsed time. However, the minimum does not remove every source of experimental error.

The first experiment was the stride sweep in `line.c`. The program allocated a 256 MiB buffer and changed the distance between nodes. The recorded strides ranged from 8 to 1024 bytes, doubling each step. The intended 4-byte stride was skipped because it cannot hold a full pointer on these platforms. The goal was to identify a change in latency when the stride reached the cache line size. Smaller strides place multiple nodes within the same cache line, while larger strides separate them.

The second experiment was the working-set sweep in `levels.c`. The program started with a working set of 1024 bytes and increased it by a factor of 1.25 until reaching the configured 256 MiB limit. It used a fixed 64-byte stride and at least one million timed accesses per trial. Increasing the working set gradually helped reveal changes in latency as the data stopped fitting within smaller caches.

The program also recorded estimated cycles per access using an assumed frequency of 3.0 GHz. This frequency is an assumption in the code, not a measured clock speed; the cycle column in the committed `levels.csv` files reflects this conversion.

All measurements were collected using GitHub Actions runners rather than my personal computer. The final dataset contained 17 architecture-specific measurement sets:

- x86-64 Linux: 6 runs
- ARM64 Linux: 6 runs
- ARM64 Apple: 5 runs

The analysis script calculated the median of the available run results at each working-set size or stride. The shaded regions in the graphs represent the lowest and highest observed values across those runs. This is different from the five internal timing repetitions used to produce each individual CSV result.

One measurement attempt experienced a GitHub-hosted Apple runner availability problem. This resulted in unequal numbers of successful measurements across the three environments. However, the final dataset contains at least five successful measurements for each platform.

## 2. Results

![Comparison of memory hierarchies](site/plots/comparison.png)

The working-set experiments showed that memory access became slower as the amount of data increased. All three environments had a low-latency region for small working sets and much higher latencies for large working sets.

The following table summarizes the final pooled measurement results. The line sizes are reported by the operating systems, not successfully determined from the stride plots.

| Architecture | Runs | Line size (OS-reported) | First knee (script estimate) | Fastest (ns) | Slowest (ns) | Latency ratio | Worst run-to-run spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| x86_64-linux | 6 | 64 B | 28.4 KiB | 1.24 | 130.0 | 104.9x | 7.6x |
| arm64-linux | 6 | 64 B | 1009.2 KiB | 1.18 | 136.8 | 116.1x | 3.5x |
| arm64-apple | 5 | 128 B | 3.0 MiB | 1.02 | 168.7 | 166.0x | 14.1x |

Source: `site/summary.md` and the experimental data stored in the `data/` directories.

The knee column reproduces the analysis script's label, but the script actually selects the largest proportional increase between adjacent median measurements, not necessarily the first physical cache boundary. The latency ratios are reproduced from the generated summary and may differ slightly from calculations using rounded latency values.

### x86-64 Linux

![x86-64 working-set sweep](site/plots/x86_64-linux-levels.png)

![x86-64 stride sweep](site/plots/x86_64-linux-line.png)

The x86-64 environment produced a fastest median latency of 1.24 ns and a slowest median latency of 130.0 ns across six measurement runs. The reported ratio was 104.9 times. Its estimated knee of 28.4 KiB was reasonably close to the 32 KiB L1 data cache reported in runs 2 and 3.

Run 4 reported a different AMD processor with a 48 KiB L1 data cache, so the pooled knee cannot represent every machine equally.

In the original three-run analysis, the median latency at a working set of 88,772 bytes was approximately 3.76 ns. At 1,291,785 bytes, it increased to 14.21 ns. These changes suggest transitions between different levels of the memory hierarchy.

The original stride sweep stayed relatively flat. At a stride of 64 bytes, the median latency was 125.07 ns, compared with 124.09 ns at 8 bytes. This difference was too small relative to the observed spread to identify the line size independently. The machine files examined reported a 64-byte line size.

The final worst run-to-run spread was 7.6 times, showing that the measurements were affected by variability between runner environments.

### ARM64 Linux

![ARM64 Linux working-set sweep](site/plots/arm64-linux-levels.png)

![ARM64 Linux stride sweep](site/plots/arm64-linux-line.png)

The ARM64 Linux environment reported an ARM Neoverse-N2 processor in the original three measurement runs. Across the final six runs, its fastest median latency was 1.18 ns, while its slowest was 136.8 ns, giving a reported ratio of approximately 116.1 times.

The script identified a knee at 1009.2 KiB, which is close to the reported 1 MiB L2 cache capacity rather than the first cache level.

The operating system information examined reported a 64 KiB L1 data cache, a 1 MiB L2 cache and a 128 MiB L3 cache.

In the original three-run analysis, the median latency at 88,772 bytes was 4.03 ns, compared with 1.18 ns at 36,362 bytes. This earlier change is consistent with exceeding the reported L1 capacity. At 1,291,785 bytes the latency was 13.98 ns. The later increases were less clearly separated into individual cache levels.

The original stride plot remained almost flat, with median values of 135.72 ns at 8 bytes and 138.22 ns at 64 bytes. The 64-byte line size is therefore supported by the machine information but not conclusively measured by the stride sweep.

ARM64 Linux had the lowest worst run-to-run spread of the three environments at 3.5 times. This made it the most consistent environment according to this measure, although some variability was still present.

### ARM64 Apple

![Apple ARM64 working-set sweep](site/plots/arm64-apple-levels.png)

![Apple ARM64 stride sweep](site/plots/arm64-apple-line.png)

The Apple environment had the lowest fastest median latency at 1.02 ns, but the highest slowest median latency at 168.7 ns across five measurement runs. The reported ratio was 166 times.

The operating system information examined reported a 128 KiB L1 data cache, a 12 MiB L2 cache and a 128-byte cache line. It did not report an L3 cache in the recorded cache-size entries.

In the original three-run analysis, the median latency at 88,772 bytes was 1.07 ns, but at 216,727 bytes it was 6.64 ns. This is consistent with a transition out of the reported L1 data cache.

The script's estimated knee was 3.0 MiB, which does not match the reported L2 capacity.

The original stride graph also fluctuated instead of showing a clear knee at 128 bytes. For example, its median latency at 32 bytes was 171.40 ns, compared with 157.65 ns at 128 bytes. I cannot use this graph alone to confirm the reported line size.

The Apple environment also had the largest worst run-to-run spread at 14.1 times. This makes its exact cache boundaries and absolute latency measurements less certain.

## 3. Comparison

The three platforms all demonstrated a memory hierarchy, but they did not behave identically. The Linux machines examined reported three cache levels, while the Apple environment exposed two in its recorded cache-size information.

Based on the available operating-system information, the Linux hierarchies appear deeper. This does not prove that the Apple processor has no additional system-level cache or other memory structures that were not exposed to the virtual machine.

Apple had the lowest observed fastest median latency at 1.02 ns, followed by ARM64 Linux at 1.18 ns and x86-64 Linux at 1.24 ns.

At the larger end of the working-set sweep, x86-64 Linux had the lowest maximum median latency at 130.0 ns. ARM64 Linux followed at 136.8 ns, while Apple reached 168.7 ns.

However, these results do not mean that one processor is faster in every situation.

In the original three-run analysis, at 216,727 bytes, x86-64 Linux recorded 3.75 ns, ARM64 Linux recorded 4.11 ns and Apple recorded 6.64 ns. At 88,772 bytes, Apple was still near its low-latency region, while both Linux platforms had already experienced an increase. These differences are consistent with the different reported L1 capacities.

The reported line sizes also reflect a difference in the exposed hardware configuration. Both Linux platforms reported 64-byte lines, while Apple reported 128-byte lines.

A larger cache line can bring more neighboring data into the cache during a transfer, which may help programs with spatial locality. However, it may also transfer data that a program does not need. My random-access benchmark does not establish which line size is better for ordinary applications.

The final results also demonstrated substantial differences in measurement consistency:

- ARM64 Linux: 3.5x worst run-to-run spread.
- x86-64 Linux: 7.6x worst run-to-run spread.
- ARM64 Apple: 14.1x worst run-to-run spread.

ARM64 Linux was the most consistent environment according to the worst run-to-run spread, while Apple experienced the greatest variability.

The most convincing result is the large increase in latency across working-set sizes on every platform. All three environments produced latency ratios exceeding 100 times.

The exact rankings of deeper cache latencies are less certain because the shaded ranges can overlap, the hardware differs, and the experiment does not isolate each cache level. I can compare measured access times at particular working sets, but I cannot confidently assign a winning processor to every physical cache level.

## 4. Average memory access time

Average memory access time (AMAT) combines access latency with the probability of a cache hit or miss.

For this example, I used a simplified two-outcome model with the fastest and slowest median latencies from the final x86-64 working-set measurements as representative fast and slow access times. These are end-to-end measured latencies rather than separate incremental cache penalties.

`AMAT = hit rate × fast latency + miss rate × slow latency`

Using an assumed hit rate of 95% and a miss rate of 5%:

`AMAT = (0.95 × 1.24) + (0.05 × 130.0)`

`AMAT = 1.178 + 6.5`

`AMAT = 7.678 ns ≈ 7.68 ns`

The following calculations show how sensitive the result is to the assumed hit rate. All three platforms use the same hypothetical rates and their own final measured fastest and slowest median latencies.

| Assumed hit rate | x86-64 Linux | ARM64 Linux | ARM64 Apple |
|---|---:|---:|---:|
| 90% | 14.12 ns | 14.74 ns | 17.79 ns |
| 95% | 7.68 ns | 7.96 ns | 9.40 ns |
| 99% | 2.53 ns | 2.54 ns | 2.70 ns |

The hit rates are assumptions for illustration, not measurements from the CSV files. The results show that even a small percentage of slow accesses can significantly increase average access time.

For example, increasing the assumed x86-64 cache hit rate from 90% to 99% reduces the estimated average memory access time from 14.12 ns to approximately 2.53 ns.

A more complete multilevel AMAT model would require conditional hit rates and incremental miss penalties for each cache level. My benchmark did not measure those values separately, so this calculation should not be treated as the actual AMAT of a real application.

## 5. What these measurements cannot support

One of the main limitations of this project is that the experiments were performed using shared GitHub Actions environments. I did not have exclusive control over the physical processors, memory traffic, scheduling or cache occupancy.

Although I repeated the measurements and used the minimum timing result, those precautions cannot eliminate all interference.

The final worst run-to-run spreads calculated from the working-set measurements were 7.6 times for x86-64 Linux, 3.5 times for ARM64 Linux and 14.1 times for Apple.

For example, in the original three-run analysis, at a working set of 18,797,928 bytes, the x86 measurements ranged from 20.14 to 120.12 ns. Such a wide range makes it difficult to identify an exact last-level cache boundary.

The shaded bands represent observed ranges from the available runs, not statistical confidence intervals.

Another limitation is that the x86 runner changed processors. Runs 2 and 3 reported an AMD EPYC 7763 with a 32 KiB L1 data cache and 512 KiB L2 cache. Run 4 reported an AMD EPYC 9V45 with a 48 KiB L1 data cache and 1 MiB L2 cache.

Combining these measurements is useful for comparing the available runner environments, but it is not equivalent to repeating an experiment on identical hardware.

The stride-sweep method also has a limitation. Randomly visiting nodes that share a cache line does not guarantee that the line remains cached until another node in that line is accessed. With a large buffer, the line may already have been evicted. This could explain why the stride curves remained flat or irregular.

Additionally, the working-set sweep used a fixed 64-byte stride even on Apple, whose reported line size was 128 bytes. That difference may affect the comparison.

Another issue encountered during the project was the availability of GitHub-hosted runners. One Apple measurement job was cancelled because GitHub could not assign a hosted runner. A subsequent attempt also encountered a Git push conflict while committing measurement results.

These problems demonstrate some of the challenges of using automated cloud environments for experiments. Despite these issues, the final dataset contained six x86-64 Linux measurements, six ARM64 Linux measurements and five Apple ARM64 measurements.

I also cannot separate cache misses from address-translation costs or confidently identify the slowest measurements as pure DRAM latency. The frequency used to estimate cycles was assumed rather than measured. Core pinning was only a best-effort request on Linux and was not implemented for macOS in the supplied timing code.

Overall, I am confident that the experiment demonstrates the importance of the memory hierarchy and the increase in access latency with larger working sets. Every tested environment produced a latency ratio exceeding 100 times between its fastest and slowest median measurements.

The approximate cache transitions are suggestive, but exact capacities and individual cache-level latencies would require more controlled experiments.

If I repeated the project, I would use dedicated hardware, record actual clock frequencies, separate results by processor model and use a cache-line experiment that deliberately controls reuse within each line.

These improvements would help distinguish hardware design differences from measurement noise.

## 6. References

- Null, Linda, and Julia Lobur. *The Essentials of Computer Organization and Architecture*. Section 6.4, as assigned in the course. (Course edition not specified.)
- Bryant, Randal E., and David R. O'Hallaron. *Computer Systems: A Programmer's Perspective*. Memory hierarchy chapter.
- Sattolo, Sandra. "An Algorithm to Generate a Random Cyclic Permutation." *Information Processing Letters*, 1986.
- Project source code: `src/chase.c`, `src/line.c`, `src/levels.c`, `src/timing.c` and `scripts/analyze.py`.
- Experimental data: `data/x86_64-linux/`, `data/arm64-linux/` and `data/arm64-apple/`, including `levels.csv`, `line.csv` and `machine.txt` in the committed measurement directories.
- Final measurement summary: `site/summary.md`.
- Generated experimental graphs: `site/plots/`.
- GitHub Actions workflow execution history: [Actions](https://github.com/JeremiahA242/memprobe/actions).
