OpenMP thread affinity example
=================================

This example demonstrates how to set per-thread CPU affinity from within an OpenMP parallel region
using `pthread_setaffinity_np`. It prints each thread's affinity mask before and after setting it.

Features
--------

- **Three affinity strategies**:
  - **compact**: Place threads on consecutive cores (0, 1, 2, ...).
  - **stride** (scatter): Spread threads evenly across all cores.
  - **numa**: Distribute threads across NUMA sockets (if available on the system).

- **CLI arguments**:
  - `--strategy=<compact|stride|numa>` — select affinity strategy (default: compact).
  - `--threads=N` — set number of threads (or use OMP_NUM_THREADS).

Files
-----

- `omp_affinity.c` — main program source.
- `omp_affinity` — optimized binary (compiled with -O2).
- `affnity.x` — debug binary (compiled with -g for GDB debugging).
- `Makefile` — build and run targets.
- `run.sh` — helper script to test multiple strategies and thread counts.

Build
-----

Using make:

    make

Or directly with gcc:

    gcc -fopenmp -O2 -pthread omp_affinity.c -o omp_affinity

For debug build:

    gcc -fopenmp -g -pthread omp_affinity.c -o affnity.x

Run
---

Examples:

    # Compact strategy with 4 threads
    OMP_NUM_THREADS=4 ./omp_affinity --strategy=compact

    # Stride strategy with 8 threads
    OMP_NUM_THREADS=8 ./omp_affinity --strategy=stride

    # NUMA strategy with 4 threads
    OMP_NUM_THREADS=4 ./omp_affinity --strategy=numa

Or use the Makefile target:

    make run THREADS=4 STRATEGY=compact

Debugging
---------

Use VS Code with the `.vscode/tasks.json` and `.vscode/launch.json` configuration:

1. Open the folder in VS Code.
2. Press **Ctrl+Shift+B** to build.
3. Press **F5** to debug (select a debug configuration).
4. Use GDB commands: `break`, `step`, `continue`, etc.

Notes
-----

- Requires Linux with glibc (uses GNU extensions like `pthread_setaffinity_np` and `/sys/devices/system/cpu/` topology files).
- NUMA strategy reads physical package IDs from sysfs; falls back to single-socket if unavailable.
- Each thread prints its affinity before and after the mapping, plus the requested core.
---
# Build and Debug Instructions

## Issue Fixed

The original `omp_affinity.c` had the mapping strategies defined but not integrated into the parallel region. The code was still using the hardcoded `tid % nprocs` assignment. This has been fixed:

- ✅ `map_thread_to_core()` function now properly called in the parallel region.
- ✅ Strategy argument parsing works correctly.
- ✅ All three strategies (compact, stride, numa) are now functional.
- ✅ No compilation warnings or errors.

## Building from VS Code

### Quick Build (Ctrl+Shift+B)

1. Open `/home/vkiran/projects/Numa` in VS Code.
2. Press **Ctrl+Shift+B** — this will run the default build task.
3. The build task uses `make omp_affinity` to compile the optimized binary.

### Build Specific Target

Press **Ctrl+Shift+P** and type "Tasks: Run Task" to see all available tasks:

- **Build: omp_affinity (optimized)** — compile with -O2 (recommended).
- **Build: affnity.x (debug)** — compile with -g for GDB debugging.
- **Clean** — remove binaries.

### Building from Terminal

From `/home/vkiran/projects/Numa`:

```bash
# Quick build
make

# Or directly
gcc -fopenmp -O2 -pthread omp_affinity.c -o omp_affinity

# Debug build
gcc -fopenmp -g -pthread omp_affinity.c -o affnity.x
```

## Running

### From Terminal

```bash
# Compact strategy (consecutive cores)
OMP_NUM_THREADS=4 ./omp_affinity --strategy=compact

# Stride strategy (spread across cores)
OMP_NUM_THREADS=8 ./omp_affinity --strategy=stride

# NUMA strategy (round-robin across sockets)
OMP_NUM_THREADS=4 ./omp_affinity --strategy=numa

# Using Makefile
make run THREADS=4 STRATEGY=compact
make run THREADS=8 STRATEGY=stride
```

### From VS Code Tasks

Press **Ctrl+Shift+P** > "Tasks: Run Task" and select one of:

- **Run: omp_affinity (compact, 4 threads)**
- **Run: omp_affinity (stride, 8 threads)**
- **Run: omp_affinity (numa, 4 threads)**
- **Run: affnity.x (compact, 2 threads)**

Output appears in the integrated terminal.

## Debugging

### Quick Debug (F5)

1. Press **F5** or **Ctrl+Shift+D** to open the Debug panel.
2. Select a debug configuration (e.g., "GDB: affnity.x (compact)").
3. Click the Play button or press **F5** again.

Available debug configurations:

- **GDB: affnity.x (compact)** — debug with 2 threads, compact strategy.
- **GDB: affnity.x (stride, 4 threads)** — debug with 4 threads, stride strategy.
- **GDB: affnity.x (numa, 4 threads)** — debug with 4 threads, numa strategy.

### GDB Commands in Debug Console

Once debugging:

```gdb
# Set breakpoint at line 190
break omp_affinity.c:190

# Continue execution
continue

# Step into function
step

# Step over (next line)
next

# Print variable
print tid

# Print array contents
print *sockets[0].cores@sockets[0].ncores

# Exit debugger
quit
```

### Running GDB from Terminal

```bash
gdb --args ./affnity.x --strategy=compact
# In gdb:
# (gdb) set environment OMP_NUM_THREADS 2
# (gdb) break main
# (gdb) run
```

## Troubleshooting

### "Build: omp_affinity (optimized)" fails in VS Code

- Check that you're in the `/home/vkiran/projects/Numa` folder.
- Check that `/usr/bin/gcc` exists: `which gcc`.
- Try building from terminal first: `cd /home/vkiran/projects/Numa && make`.
- Check for typos in the compiler path (should be `/usr/bin/gcc`).

### Debugger doesn't start

- Ensure `affnity.x` was built with `-g` flag (debug symbols).
- Check that `/usr/bin/gdb` exists: `which gdb`.
- If using a different debugger (LLDB), edit `.vscode/launch.json` and change "MIMode": "gdb" to "MIMode": "lldb".

### Program crashes or shows unexpected affinity

- Check `OMP_NUM_THREADS` is set or use `--threads N`.
- Try with fewer threads first: `OMP_NUM_THREADS=1 ./omp_affinity --strategy=compact`.
- Check sysfs topology is available: `ls /sys/devices/system/cpu/cpu0/topology/`.

## Summary

| Task | Command | Keyboard |
|------|---------|----------|
| Build | `make` | Ctrl+Shift+B |
| Run (example) | `OMP_NUM_THREADS=4 ./omp_affinity --strategy=compact` | Ctrl+Shift+P > Run Task |
| Debug | F5 (after selecting config) | F5 |
| Clean | `make clean` | Ctrl+Shift+P > Run Task > Clean |

