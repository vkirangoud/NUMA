# NUMA Repository

A collection of OpenMP and NUMA-aware programming examples demonstrating thread affinity, CPU binding, and NUMA optimization techniques on Linux systems.

## Contents

- **omp_affinity/** — OpenMP thread affinity example with multiple placement strategies.

## Quick Start

### OpenMP Affinity Example

Build the OpenMP affinity example with multiple thread mapping strategies:

```bash
cd Numa
make
```

Run with different strategies:

```bash
# Compact: place threads on consecutive cores
OMP_NUM_THREADS=4 ./omp_affinity --strategy=compact

# Stride: spread threads across all cores
OMP_NUM_THREADS=4 ./omp_affinity --strategy=stride

# NUMA: distribute across sockets (if available)
OMP_NUM_THREADS=4 ./omp_affinity --strategy=numa
```

Or use the Makefile:

```bash
make run THREADS=4 STRATEGY=stride
make run-all STRATEGY=numa
```

### Debugging

Debug with GDB in VS Code:

1. Press **Ctrl+Shift+B** to build debug binary.
2. Press **F5** to launch GDB debugger.
3. Use standard GDB commands: `break`, `step`, `continue`, etc.

See `BUILD_AND_DEBUG.md` for detailed instructions.

## Features

### Thread Affinity Strategies

1. **Compact**: Place threads on consecutive cores starting from 0.
   - Good for: minimizing cache conflicts within a single NUMA node.
   
2. **Stride (Scatter)**: Spread threads evenly across all available cores.
   - Good for: load distribution and reducing contention on shared resources.
   
3. **NUMA**: Distribute threads round-robin across NUMA sockets.
   - Good for: NUMA-aware applications, minimizing remote memory access.

### CLI Options

```
omp_affinity [OPTIONS]

Options:
  --strategy=<compact|stride|numa>  Thread placement strategy (default: compact)
  --threads=N                       Number of threads (or use OMP_NUM_THREADS)
  --help                            Show this help message
```

## System Requirements

- **Linux** with glibc (for GNU extensions)
- **GCC** with OpenMP support (`-fopenmp`)
- **POSIX threads** (`libpthread`)
- **GDB** (for debugging, optional)

### Check Prerequisites

```bash
# Check for gcc and OpenMP support
gcc --version
gcc -print-file-name=libomp.so

# Check for pthread
pkg-config --cflags --libs libpthread

# Check sysfs topology (for NUMA detection)
ls /sys/devices/system/cpu/cpu*/topology/
```

## Building

### Release Build (optimized)

```bash
make
# or
gcc -fopenmp -O2 -pthread omp_affinity.c -o omp_affinity
```

### Debug Build (with symbols for GDB)

```bash
gcc -fopenmp -g -pthread omp_affinity.c -o affnity.x
```

### Clean

```bash
make clean
```

## Running

### Terminal Examples

```bash
# 4 threads with compact strategy
OMP_NUM_THREADS=4 ./omp_affinity --strategy=compact

# 8 threads with stride strategy
OMP_NUM_THREADS=8 ./omp_affinity --strategy=stride

# 4 threads with NUMA strategy
OMP_NUM_THREADS=4 ./omp_affinity --strategy=numa

# Show system configuration
./omp_affinity --help
```

### Output Example

```
System reports 12 logical processors
[T00] pthread 140362005940160 - before affinity: : 0,1,2,3,4,5,6,7,8,9,10,11
[T01] pthread 140362005935808 - before affinity: : 0,1,2,3,4,5,6,7,8,9,10,11
[T00] pthread 140362005940160 - requested core 0, after affinity: : 0
[T01] pthread 140362005935808 - requested core 1, after affinity: : 1
...
```

Each thread prints:
- Its thread ID and pthread ID
- Affinity mask **before** setting
- Requested core (according to strategy)
- Affinity mask **after** setting

## VS Code Integration

This repository includes VS Code configuration files:

- `.vscode/tasks.json` — Build, run, and debug tasks
- `.vscode/launch.json` — GDB debugger launch configurations

### Using VS Code

1. **Open folder**: `File > Open Folder` → select this directory
2. **Build**: Press **Ctrl+Shift+B** or Tasks > Build
3. **Run task**: Press **Ctrl+Shift+P** > "Tasks: Run Task"
4. **Debug**: Press **F5** to launch GDB
5. **View output**: Select debug configuration and press **F5** again

### Available Tasks

Build:
- `Build: omp_affinity (optimized)` — release build with -O2
- `Build: affnity.x (debug)` — debug build with -g

Run:
- `Run: omp_affinity (compact, 4 threads)`
- `Run: omp_affinity (stride, 8 threads)`
- `Run: omp_affinity (numa, 4 threads)`
- `Run: affnity.x (compact, 2 threads)`

Debug:
- `Debug: affnity.x (compact)` — GDB with compact strategy
- `Debug: affnity.x (stride, 4 threads)` — GDB with stride, 4 threads
- `Debug: affnity.x (numa, 4 threads)` — GDB with NUMA, 4 threads

## Documentation

- `README_omp_affinity.md` — Detailed OpenMP affinity example documentation
- `BUILD_AND_DEBUG.md` — Comprehensive build and debugging guide
- `Makefile` — Build targets and rules
- `run.sh` — Shell script for testing multiple configurations

## Troubleshooting

### Build fails with "omp.h not found"

Install OpenMP development files:

```bash
# Ubuntu/Debian
sudo apt-get install libomp-dev

# Fedora
sudo dnf install libomp-devel

# macOS (Homebrew)
brew install libomp
```

### Affinity not changing

- Ensure you have permission to set affinity (usually yes for regular processes).
- Check `/proc/self/cpuset` to see current process's allowed CPUs.
- Verify sysfs topology is readable: `cat /sys/devices/system/cpu/cpu0/topology/physical_package_id`.

### GDB cannot attach

- Ensure debug binary was built with `-g` flag.
- Check `/usr/bin/gdb` path: `which gdb`.
- May require `ptrace` permissions; try running with `sudo` if needed.

### NUMA strategy shows all cores in one socket

- Your system may be single-socket or NUMA detection may not work.
- Check: `lscpu` and look for "NUMA node".
- The program falls back to single-socket behavior if detection fails.

## Performance Considerations

- **Compact**: Minimizes cache misses within a single NUMA node; good for tightly coupled work.
- **Stride**: Better load distribution; reduces contention on shared memory and caches.
- **NUMA**: For multi-socket systems, avoids remote memory access latency.

Benchmark your specific workload with each strategy to find the best fit.

## License

MIT (example code provided as-is)

## References

- [GNU Pthreads Documentation](https://www.gnu.org/software/libc/manual/html_node/Threads.html)
- [OpenMP Specification](https://www.openmp.org/)
- [Linux CPU Affinity](https://man7.org/linux/man-pages/man2/sched_setaffinity.2.html)
- [NUMA Architecture](https://www.kernel.org/doc/html/latest/vm/numa.html)

