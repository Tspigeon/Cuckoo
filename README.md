# Cuckoo — RAID 5 Queueing Simulator

This repository contains the trace-driven RAID 5 simulator used to evaluate Cuckoo. The simulator replays block I/O requests, fits a cache hit rate model for each SSD, and uses estimated queue lengths to adjust cache allocation across four SSDs.

## Repository layout

| Path | Contents |
| --- | --- |
| [`code/`](code/) | C simulator, headers, Makefile, and optional batch replay script |
| [`code/page.parameters`](code/page.parameters) | SSD geometry, timing parameters, and DRAM capacity |
| [`code/cache_fit.c`](code/cache_fit.c) | Fits a hit rate curve for each SSD |
| [`code/adjust_c.c`](code/adjust_c.c) | Computes cache size adjustments using the queueing model |
| [`code/cache_model.c`](code/cache_model.c) | Reads measurements from CSV and writes model results to JSON |
| [`code/model_cli.c`](code/model_cli.c) | Runs either model step on saved measurements |
| [`trace/`](trace/) | Eight experimental I/O traces and two trace analysis scripts |

The `.csv` traces contain whitespace-separated requests without a header. The first five fields are timestamp, device ID, starting logical sector, request size in sectors, and operation (`0` for write, `1` for read).

## Quick start

The simulator and both model steps use C and the standard math library (`libm`). Python is only needed for the optional batch replay and trace analysis scripts. On Ubuntu, install the build tools and Git if needed.

```bash
sudo apt install build-essential git
```

Clone the repository or start at the root of an existing checkout.

```bash
git clone https://github.com/912ssdlab/Cuckoo.git
cd Cuckoo
```

Build the simulator and replay `108.csv`. Run from `code/` so the simulator can find `page.parameters`. It calls the fitting and optimization functions directly during replay.

```bash
cd code
mkdir -p result
make all
./ssd 1 ./././../trace/108.csv 4
```

The first argument is the replay setting. Use `1` for the supplied workloads. The last argument divides the configured DRAM capacity. With the default 128 MiB and a divisor of `4`, each SSD starts with a 32 MiB allocation.

**Keep the `./././../trace/` prefix.** The current [filename parser](code/initialize.c) extracts the trace name after the fifth slash. The extra `./` segments let it find the correct name regardless of the checkout location. To replay another trace, change only the filename.

## Inspect the results

A completed run prints `the simulation is completed!`. From `code/`, check the read and write latencies, cache hit rate, and per-SSD model output for the example.

```bash
grep -E '^(read|write) request average response time:|^buffer hit rate:' result/108-32.dat
cat result/ssd_params.json result/I.json
```

| Output relative to `code/` | Contents |
| --- | --- |
| `result/108-32.dat` | Summary statistics for the example run |
| `ex.out` | Per-request log |
| `result/dram_ratio.csv`, `result/ssd_params.json` | Cache measurements and fitted model parameters |
| `result/I.csv`, `result/I.json` | Optimizer inputs, cache size changes, and estimated queue lengths |

The JSON files are produced when replay reaches the corresponding modeling steps. If no blocks are erased, the `avg block` diagnostic can print `nan` because its denominator is zero.

## Use saved measurements

From `code/`, the standalone tool can repeat either step without replaying a trace. The commands below write separate output files so the original results are preserved.

```bash
make cache_model
./cache_model fit result/dram_ratio.csv result/fit.json
./cache_model adjust result/I.csv result/adjust.json
```

- `fit` reads headerless rows of `SSD ID, cache size, hit rate`. It fits `1 - exp(k * size^c)` by constrained least squares with `k <= 0` and `c >= 0`. The JSON field `e` is the mean absolute error.
- `adjust` reads four headerless rows of `queue length, k, c, arrival rate, cache size` in SSD order. It uses bisection to minimize the relative queue length gap between the longest and second-shortest queues. Each of the two shortest queues gives up `x`, the longest gains `x`, and the fourth allocation stays fixed. The upper bound on `x` is `0.2`. If no feasible adjustment exists, the tool reports zero changes and the input queue lengths.

The JSON field `cache_size` is a signed change. The simulator applies half of each reported change, as in the original replay logic. The native solvers can produce slightly different values from earlier SciPy results. To check the model functions independently, use `make test` in `code/`.

## Replay all eight traces

Run this Bash loop from `code/`. The simulator reuses `ex.out` and the model files between runs. Copy them after each replay if you need a separate record for each workload.

```bash
for trace in ./././../trace/*.csv; do
    ./ssd 1 "$trace" 4 || break
done
```

The loop works with the bundled traces. To use [`auto_excute.py`](code/auto_excute.py) instead, update its `arg` list first. It contains machine-specific paths and references workloads outside this checkout.
