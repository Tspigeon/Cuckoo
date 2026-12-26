# Cuckoo — RAID 5 Queueing Simulator

This repository contains the trace-driven RAID 5 simulator used to evaluate Cuckoo. The simulator replays block I/O requests, fits a cache hit rate model for each SSD, and uses estimated queue lengths to adjust cache allocation across four SSDs.

## Repository layout

| Path | Contents |
| --- | --- |
| [`code/`](code/) | C simulator, headers, Makefile, and Python helpers |
| [`code/page.parameters`](code/page.parameters) | SSD geometry, timing parameters, and DRAM capacity |
| [`code/calculate_kc.py`](code/calculate_kc.py) | Fits the per-SSD relationship between cache size and hit rate |
| [`code/adjust_c.py`](code/adjust_c.py) | Computes cache size adjustments using the queueing model |
| [`trace/`](trace/) | Eight experimental I/O traces and two trace analysis scripts |

The `.csv` traces contain whitespace-separated requests without a header. The first five fields are timestamp, device ID, starting logical sector, request size in sectors, and operation (`0` for write, `1` for read).

## Quick start

The example was tested on Ubuntu 22.04 with GCC, GNU Make, Python 3.10, NumPy 2.2.6, pandas 2.3.3, and SciPy 1.15.3. On Ubuntu, install the build and Python tools if needed.

```bash
sudo apt install build-essential git python3 python3-venv
```

Clone the repository and set up the Python environment. If you already have a checkout, start at its root and skip the first two commands.

```bash
git clone https://github.com/912ssdlab/Cuckoo.git
cd Cuckoo
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install numpy pandas scipy
```

Build the simulator and replay `108.csv`. Run from `code/` so the simulator can find `page.parameters` and invoke both Python helpers through `python3`. Keep the virtual environment active during replay.

```bash
cd code
mkdir -p result/tail
make all
./ssd 1 ./././../trace/108.csv 4
```

The first argument is the replay setting. Use `1` for the supplied workloads. The last argument divides the configured DRAM capacity. With the default 128 MiB and a divisor of `4`, each SSD starts with a 32 MiB allocation.

**Keep the `./././../trace/` prefix.** The current [filename parser](code/initialize.c) extracts the trace name after the fifth slash. The extra `./` segments let it find the correct name regardless of the checkout location. To replay another trace, change only the filename.

## Inspect the results

A completed run prints `the simulation is completed!`. From `code/`, check the read and write latencies, cache hit rate, and per-SSD model output for the example.

```bash
grep -E '^(read|write) request average response time:|^buffer hit rate:' result/108-32.dat
python3 -m json.tool result/I.json
```

| Output relative to `code/` | Contents |
| --- | --- |
| `result/108-32.dat` | Summary statistics for the example run |
| `ex.out` | Per-request log |
| `result/tail/` | Latency samples for tail analysis |
| `result/dram_ratio.csv`, `result/ssd_params.json` | Cache measurements and fitted model parameters |
| `result/I.csv`, `result/I.json` | Optimizer inputs, cache size changes, and estimated queue lengths |

The JSON files are produced when replay reaches the corresponding modeling steps. If no blocks are erased, the `avg block` diagnostic can print `nan` because its denominator is zero.

## Replay all eight traces

Run this Bash loop from `code/`. The simulator reuses `ex.out` and the model files between runs. Copy them after each replay if you need a separate record for each workload.

```bash
for trace in ./././../trace/*.csv; do
    ./ssd 1 "$trace" 4 || break
done
```

The loop works with the bundled traces. To use [`auto_excute.py`](code/auto_excute.py) instead, update its `arg` list first. It contains machine-specific paths and references workloads outside this checkout.
