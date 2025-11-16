#!/usr/bin/env bash
# Simple helper to build and run the omp_affinity example with multiple strategies and thread counts
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
cd "$here"

gcc -fopenmp -O2 -pthread omp_affinity.c -o omp_affinity

strategies=(compact stride numa)
threads=(1 2 4 8)

for s in "${strategies[@]}"; do
  for t in "${threads[@]}"; do
    echo "\n=== strategy=$s threads=$t ==="
    OMP_NUM_THREADS=$t ./omp_affinity --strategy=$s
  done
done
