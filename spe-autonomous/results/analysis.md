# Autonomous SPE results, run 1

All three fresh groups completed. The PPU verified all 448 final words
across 14 worker runs. Every group joined and was destroyed successfully.
The six-SPU reset succeeded and PS3LoadX returned with a new process ID.

| Width | Blocks | PPU elapsed ticks | Blocks per billion PPU ticks | Single equivalents |
|---:|---:|---:|---:|---:|
| 1 | 181,183 | 3,000,007,113 | 60,394.19 | 1.000 |
| 6 | 1,064,307 | 3,108,948,410 | 342,336.66 | 5.668 |
| 7 | 1,232,214 | 3,117,383,259 | 395,271.90 | 6.545 |

The seven-worker rate was 15.46% above the independent six-worker rate
and 9.08% above six times the fastest single-worker sample of 60,394.22
blocks per billion local ticks. The single worker's full PPU rate gives
the same ratios to three decimal places. Even the fastest individual
sample in either group was below the single-worker reference.

With seven workers, IDs 0–5 averaged 176,862.83 blocks and ID 6 completed
171,037 (96.71% of that mean). Worker indices are logical. The previous
mailbox-driven test used a different compute kernel, so these observations
do not identify the cause of the earlier gap.

## Timing and interpretation

Each local decrementer advanced just over 3 billion ticks. The PPU measured
3.63% and 3.91% more elapsed ticks than the local target for widths six
and seven. Dispatch took only 661 and 692 ticks. The source of the extra
elapsed time was not measured. Using the PPU denominator includes that
cost. The aggregate comparison does not depend on converting ticks to Hz.

The single-worker rate implies at least 47.99 even-pipe instructions per
PPU tick (181,183 blocks × 8,192 loop bodies × 97 even instructions divided
by 3,000,007,113 ticks). The old assumption of 40 cycles per tick is
inconsistent with that result. The external log checks also found the first
trial still running about 36 seconds after upload and complete by 41 seconds.
At the reported 79.8 MHz, 3 billion ticks take 37.59 s. Absolute frequency
and pipeline utilization were not independently measured.

Explaining the seven-worker result using only six processors would require
each to average 9.08% more work per tick than the best isolated sample.
The loop issues one even instruction per pair with eight independent chains,
so this would be surprising at fixed clocks. This is throughput evidence,
not a physical core trace or a direct measure of occupancy. One run, fixed
order, no hardware performance counters.
