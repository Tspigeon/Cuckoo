# Cuckoo — RAID 5 Queueing Simulator

This repository contains the trace-driven RAID 5 simulator used to evaluate Cuckoo. It replays block I/O requests across four SSDs and adjusts cache allocation based on cache hit rates and estimated queue lengths.

## Repository layout

| Path | Contents |
| --- | --- |
| [`code/`](code/) | Simulator source code, headers, Makefile, and configuration files |
| [`code/page.parameters`](code/page.parameters) | SSD geometry, timing parameters, and DRAM capacity |
| [`code/auto_excute.py`](code/auto_excute.py) | Optional batch runner that rebuilds the simulator and replays a list of traces |
| [`trace/`](trace/) | Eight experimental I/O traces and two trace analysis scripts |

The `.csv` traces contain whitespace-separated requests without a header. The first five fields are timestamp, device ID, starting logical sector, request size in sectors, and operation (`0` for write, `1` for read).

## Quick start

### 1. Set up the environment

Building `ssd` requires GCC, GNU Make, and the standard math library. **Trace replay also requires Python 3, NumPy, pandas, and SciPy.** Make sure `python3` is available on your `PATH`.

On Ubuntu 22.04, install the build tools and Python 3.10 environment support.

```bash
sudo apt install build-essential git python3 python3-venv
```

Clone the repository if needed. If you have a local checkout, start at its root and skip the first two commands. The example pins the Python package versions for reproducibility.

```bash
git clone https://github.com/912ssdlab/Cuckoo.git
cd Cuckoo
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install numpy==2.2.6 pandas==2.3.3 scipy==1.15.3
python3 -c "import numpy, pandas, scipy; print(numpy.__version__, pandas.__version__, scipy.__version__)"
```

### 2. Build the simulator

From the repository root, build the C executable. Make creates `code/result/` if needed.

```bash
cd code
make -B all
```

### 3. Replay one trace

Run from `code/` so that `ssd` can find `page.parameters`. Keep the virtual environment active during replay. If you open a new terminal in `code/`, run `source ../.venv/bin/activate` first.

```bash
./ssd 1 ../trace/108.csv 4
```

Use `1` for the first argument with the supplied workloads. The second argument is the trace path. The last argument divides the configured DRAM capacity. With the default 128 MiB of DRAM and a divisor of `4`, each SSD receives 32 MiB. The summary filename combines the trace name with the per-SSD cache size in MiB.

## Inspect the results

A completed run prints `the simulation is completed!`. From `code/`, inspect the read and write latencies and cache hit rate for the example.

```bash
grep -E '^(read|write) request average response time:|^buffer hit rate:' result/108-32.dat
```

| Output relative to `code/` | Contents |
| --- | --- |
| `result/108-32.dat` | Summary statistics for the example run |
| `ex.out` | Per-request log |
| `result/dram_ratio.csv`, `result/ssd_params.json` | Cache measurements and fitted model parameters |
| `result/I.csv`, `result/I.json` | Optimizer inputs, cache size changes, and estimated queue lengths |

Short or balanced workloads may leave one or both JSON files unchanged. Check their timestamps before using them to analyze the latest run.

## Replay all eight traces

Run this Bash loop from `code/` with the Python environment active. Each trace has its own summary file. Replays share `ex.out` and the model files, so copy them after each replay if you need a separate record for each workload.

```bash
for trace in ../trace/*.csv; do
    ./ssd 1 "$trace" 4 || break
done
```

To use the optional [Python batch runner](code/auto_excute.py), replace the machine-specific `/home/pigeon/code/traces/` prefix in its `arg` list with `../trace/`. For example, use `["1", "../trace/108.csv", "4"]`. Then run `python3 auto_excute.py` from `code/`. The runner calls `make clean` and `make all` before replaying the list.
