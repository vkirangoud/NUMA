CC = gcc
CFLAGS = -fopenmp -O2 -pthread

THREADS ?= 4
STRATEGY ?= compact

all: omp_affinity

omp_affinity: omp_affinity.c
	$(CC) $(CFLAGS) omp_affinity.c -o omp_affinity

run: omp_affinity
	@echo "Running with THREADS=$(THREADS) STRATEGY=$(STRATEGY)"
	OMP_NUM_THREADS=$(THREADS) ./omp_affinity --strategy=$(STRATEGY)

run-all: omp_affinity
	@for t in 1 2 4 8 16; do \
	  echo "---- threads=$$t strategy=$(STRATEGY) ----"; \
	  OMP_NUM_THREADS=$$t ./omp_affinity --strategy=$(STRATEGY); \
	done

clean:
	rm -f omp_affinity *.o

.PHONY: all run run-all clean
