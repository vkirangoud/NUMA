/*
 * Simple OpenMP program that sets per-thread CPU affinity using
 * pthread_setaffinity_np and prints the affinity before and after.
 *
 * Compile: gcc -fopenmp -O2 -pthread omp_affinity.c -o omp_affinity
 * Run: OMP_NUM_THREADS=4 ./omp_affinity
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <errno.h>
#include <omp.h>
#include <getopt.h>

/* Data structures for NUMA topology */
typedef struct {
    int socket_id;
    int *cores;
    int ncores;
} socket_info_t;

static socket_info_t *sockets = NULL;
static int nsockets = 0;

static void free_topology(void)
{
    if (!sockets) return;
    for (int i = 0; i < nsockets; ++i) {
        free(sockets[i].cores);
    }
    free(sockets);
    sockets = NULL;
    nsockets = 0;
}

/* Read physical_package_id for each cpu and build sockets array. */
static void build_topology(int nprocs)
{
    free_topology();
    int *pkg = calloc(nprocs, sizeof(int));
    if (!pkg) return;
    int maxpkg = -1;
    for (int cpu = 0; cpu < nprocs; ++cpu) {
        char path[256];
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/topology/physical_package_id", cpu);
        FILE *f = fopen(path, "r");
        if (!f) {
            pkg[cpu] = 0; /* fallback to single socket */
            continue;
        }
        int id = 0;
        if (fscanf(f, "%d", &id) != 1) id = 0;
        fclose(f);
        pkg[cpu] = id;
        if (id > maxpkg) maxpkg = id;
    }

    nsockets = (maxpkg >= 0) ? (maxpkg + 1) : 1;
    sockets = calloc(nsockets, sizeof(socket_info_t));
    if (!sockets) { free(pkg); nsockets = 0; return; }
    for (int i = 0; i < nsockets; ++i) {
        sockets[i].socket_id = i;
        sockets[i].ncores = 0;
        sockets[i].cores = NULL;
    }

    /* Count cores per socket */
    for (int cpu = 0; cpu < nprocs; ++cpu) {
        int id = pkg[cpu];
        if (id < 0 || id >= nsockets) id = 0;
        sockets[id].ncores++;
    }

    for (int i = 0; i < nsockets; ++i) {
        if (sockets[i].ncores > 0) sockets[i].cores = malloc(sizeof(int) * sockets[i].ncores);
        sockets[i].ncores = 0;
    }

    /* Fill cores */
    for (int cpu = 0; cpu < nprocs; ++cpu) {
        int id = pkg[cpu];
        if (id < 0 || id >= nsockets) id = 0;
        int idx = sockets[id].ncores++;
        sockets[id].cores[idx] = cpu;
    }

    free(pkg);
}

/* Map a thread id to a core according to selected strategy */
static int map_thread_to_core(const char *strategy, int tid, int nthreads, int nprocs)
{
    if (nprocs <= 0) return 0;
    if (!strategy) strategy = "compact";

    if (strcmp(strategy, "compact") == 0) {
        /* place threads on consecutive cores starting at 0 */
        return tid % nprocs;
    }

    if (strcmp(strategy, "stride") == 0 || strcmp(strategy, "scatter") == 0) {
        int stride = nprocs / nthreads;
        if (stride < 1) stride = 1;
        return (tid * stride) % nprocs;
    }

    if (strcmp(strategy, "numa") == 0) {
        if (nsockets <= 0 || sockets == NULL) return tid % nprocs;
        /* Round-robin across sockets, then within socket fill cores */
        int sock = tid % nsockets;
        int idx = (tid / nsockets) % sockets[sock].ncores;
        return sockets[sock].cores[idx];
    }

    /* default fallback */
    return tid % nprocs;
}

static void print_cpuset(const char *label, cpu_set_t *set, int nproc)
{
    printf("%s: ", label);
    int first = 1;
    for (int i = 0; i < nproc; ++i) {
        if (CPU_ISSET(i, set)) {
            if (!first) printf(",");
            printf("%d", i);
            first = 0;
        }
    }
    if (first) printf("(none)");
    printf("\n");
}

int main(int argc, char **argv)
{
    int nprocs = sysconf(_SC_NPROCESSORS_ONLN);
    if (nprocs <= 0) nprocs = 1;

    printf("System reports %d logical processors\n", nprocs);

    const char *strategy = "compact";
    int opt;
    static struct option long_options[] = {
        {"strategy", required_argument, 0, 's'},
        {"threads", required_argument, 0, 't'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "s:t:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 's': strategy = optarg; break;
            case 't': {
                int t = atoi(optarg);
                if (t > 0) omp_set_num_threads(t);
                break;
            }
            case 'h':
            default:
                fprintf(stderr, "Usage: %s [--strategy compact|stride|numa] [--threads N]\n", argv[0]);
                return 1;
        }
    }

    build_topology(nprocs);

    /* Let OpenMP decide thread count from OMP_NUM_THREADS or --threads if set. */
    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        pthread_t self = pthread_self();
        cpu_set_t before, after;

        CPU_ZERO(&before);
        if (pthread_getaffinity_np(self, sizeof(cpu_set_t), &before) != 0) {
            fprintf(stderr, "thread %d: pthread_getaffinity_np failed: %s\n", tid, strerror(errno));
        }

        #pragma omp critical
        {
            printf("[T%02d] pthread %lu - before affinity: ", tid, (unsigned long)self);
            print_cpuset("", &before, nprocs);
        }

        /* Choose a core for this thread according to selected strategy */
        int core = map_thread_to_core(strategy, tid, nthreads, nprocs);
        CPU_ZERO(&after);
        CPU_SET(core, &after);

        if (pthread_setaffinity_np(self, sizeof(cpu_set_t), &after) != 0) {
            fprintf(stderr, "thread %d: pthread_setaffinity_np failed: %s\n", tid, strerror(errno));
        }

        /* Read back and print */
        CPU_ZERO(&before);
        if (pthread_getaffinity_np(self, sizeof(cpu_set_t), &before) != 0) {
            fprintf(stderr, "thread %d: pthread_getaffinity_np (after) failed: %s\n", tid, strerror(errno));
        }

        #pragma omp critical
        {
            printf("[T%02d] pthread %lu - requested core %d, after affinity: ", tid, (unsigned long)self, core);
            print_cpuset("", &before, nprocs);
        }

        /* Do a tiny workload so threads stick around briefly */
        for (volatile int i = 0; i < 10000000; ++i) ;
    }

    return 0;
}
