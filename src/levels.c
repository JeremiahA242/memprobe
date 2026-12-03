/* ===========================================================================
 *  levels.c -- cache capacities and latencies. YOU IMPLEMENT cmd_levels.
 *
 *  IDEA: fix the node spacing at one cache line. Sweep the WORKING SET from
 *  about 1 KiB up to 256 MiB, multiplying by 1.25 each step.
 *
 *  WRITE: working_set_bytes,ns_per_access,cycles_per_access,reps
 * ======================================================================== */

#include "memprobe.h"
#include <stdlib.h>

int cmd_levels(const char *csv_path) {
    FILE *csv = open_csv(csv_path,
        "working_set_bytes,ns_per_access,cycles_per_access,reps");

    if (csv_path && !csv) return 1;

    size_t ws;
    size_t max_size;
    size_t alignment;
    size_t stride;
    size_t n_nodes;
    size_t n_accesses;
    int reps;
    double latency;
    double cycles;
    double assumed_GHz;
    void *buf;
    void *start;

    ws = 1024;
    max_size = 256 * 1024 * 1024;
    alignment = 128;
    stride = 64;
    reps = 5;
    assumed_GHz = 3.0;

    pin_to_first_core();

    while (ws <= max_size) {

        n_nodes = ws / stride;
        n_accesses = n_nodes;

        if (n_accesses < 1000000) {
            n_accesses = 1000000;
        }

        buf = aligned_alloc(alignment,
            ((ws + alignment - 1) / alignment) * alignment);

        if (buf == NULL) {

            fprintf(stderr, "Memory allocation error\n");

            if (csv) {
                fclose(csv);
            }

            return 1;
        }

        start = build_chain(buf, n_nodes, stride);

        if (start == NULL) {

            free(buf);

            if (csv) {
                fclose(csv);
            }

            return 1;
        }

        latency = measure_latency(start, n_accesses, reps);

        cycles = latency * assumed_GHz;

        printf("%zu,%.4f,%.4f,%d\n",
            ws, latency, cycles, reps);

        if (csv) {

            fprintf(csv, "%zu,%.4f,%.4f,%d\n",
                ws, latency, cycles, reps);
        }

        free(buf);

        ws = (size_t)(ws * 1.25);
    }

    if (csv) {
        fclose(csv);
    }

    return 0;
}