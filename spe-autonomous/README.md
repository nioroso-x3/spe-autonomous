# SPE Autonomous

Standalone PSL1GHT application. Run `./build.sh test` on the host, then
set PS3DEV to your toolchain directory and run `./build.sh`. The output
is `build/spe-autonomous.self`. If the SDK has a separate prefix, set
PSL1GHT too. Launch with PS3LoadX and read the last BEGIN block of
`/dev_hdd0/tmp/spe-autonomous.log`. The screen may stay blank for about
two minutes. Seven workers exceed the documented range and could hang
the console. This benchmark makes no firmware changes.

## Experiment

One process calls sysSpuInitialize(N,0) for N = 1, 6 and 7 in that order.
Each trial imports the worker, creates a fresh normal group of exactly N
threads, starts and joins it, checks the exit statuses, destroys the group
and closes the image. No smaller fallback group is used. On success it
requests six again and attempts to reload PS3LoadX.

Every worker signals readiness. The PPU starts its timer and sends one
mailbox command per worker. During computation the workers need no PPU
assistance, main memory transfers or per-job synchronization. Each runs
for 3 billion local decrementer ticks, recording six consecutive samples
in local storage. At the reported 79.8 MHz this is about 37.6 s.
The PPU measures from the first dispatch through receipt of every result.
Dispatch, final DMA and any scheduling delays count toward wall time.
The decrementer is an elapsed timer and does not report issue utilization.

Each block advances eight vectors of four unsigned words for 16,384
xorshift32 steps. Every two steps issue 96 useful vector instructions on
the even pipe and one loop counter update. The intervening independent
chains hide shift and XOR dependencies. The odd pipe handles the branch
and hint, with the other slots padded. This stresses the even pipe only.
The PPU checks every final word against the seed and completed block
count by composing the scalar recurrence, outside the measured window.

SUMMARY compares full group rates in verified blocks per billion PPU
ticks. The single-worker reference is the fastest of six local samples
in blocks per billion decrementer ticks. Compare WALL against dec_ticks
before interpreting that ratio. The two timers must advance at the same
rate. Use the full-width seven-to-six wall ratio for the direct speedup.
These measurements describe available throughput, not physical IDs,
scheduler policy, or proof of a particular firmware change.
