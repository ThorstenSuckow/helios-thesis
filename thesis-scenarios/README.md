# thesis-scenarios – Program Options

All variants use the same command-line options.

```
<executable> [--n <objects>] [--warmup <frames>] [--measure <frames>]
             [--worker-wait <ms>] [--spin-duration <n>] [--max-polling <n>]
             [--threads <count>]
```

| Option | Default | Description |
|---|---|---|
| `--n <objects>` | `90000` (300 × 300) | Total number of GameObjects. Must be a perfect square and > 0. |
| `--warmup <frames>` | `1000` | Number of warm-up frames (not measured), > 0. |
| `--measure <frames>` | `10000` | Number of measured frames, > 0. |
| `--threads <count>` | `hardware_concurrency - 1` | Number of ThreadPool worker threads (`0` = no workers). |
| `--worker-wait <ms>` | `60` | Time in milliseconds an idle worker that holds a polling slot keeps yielding (after its spin phase) before it goes to sleep (`0` = sleep right after spinning). |
| `--spin-duration <n>` | `1024` | Number of busy-spin iterations of a polling worker before it enters the `--worker-wait` phase. |
| `--max-polling <n>` | `1` | Maximum number of idle workers polling for work simultaneously; workers without a polling slot sleep immediately. |

All values are non-negative integers. On unknown, missing or invalid values (or a `--n` that is
not a perfect square), a message is printed to `stderr` and the program exits with code `2`.

## Values used in the thesis

The measurements in the thesis (chapter "Konfiguration der Messung") use:

| Option | Value |
|---|---|
| `--n` | `144`, `256`, `576`, `1024`, `2304`, `4096`, `6400`, `9216`, `12544`, `16384`, `25600`, `36864`, `50176`, `65536`, `76176`, `87616`, `99856`, `112896`; control measurements: `1024`, `16384`, `112896` |
| `--warmup` | `1000` |
| `--measure` | `10000` |
| `--worker-wait` | `60` (ms) |
| `--max-polling` | not set (default `1`) |
| `--spin-duration` | not set (default `1024`) |
| `--threads` | not set (default `hardware_concurrency - 1`; `31` on the test system with 32 logical processors) |

Each variant is run 10 times per `n` (5 times for the ablation run), with a pause of at least 20 s between runs.

## Examples

```
# Windows
.\v5_main.exe --n 16384 --warmup 1000 --measure 10000 --threads 7

# macOS
./v5_main --n 112896 --threads 0
```

## Output

Measurements are written as CSV files (e.g. `schedule_timings.csv`, `m_col_timings.csv`,
`p_det_timings.csv`, `collision_pairs_found_go.csv`, …) to
`<working directory>/measurements/<YYYY-MM-DD_HH-MM-SS>/`. Set the environment variable
`HELIOS_MEASUREMENTS_DIR` to write to a different directory instead.

The program runs `--warmup + --measure` frames. The per-frame CSVs contain only the
`--measure` frames (warm-up frames are skipped); `position_*.csv` / `velocity_*.csv` contain the
final positions and velocities of the GameObjects and particles.
