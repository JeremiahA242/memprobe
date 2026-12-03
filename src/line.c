#include "memprobe.h"
#include <stdlib.h>

int cmd_line(const char *csv_path) {
    FILE *csv = open_csv(csv_path, "stride_bytes,ns_per_access,reps");
    if (csv_path && !csv) return 1;

    // Declare variables
    size_t buffer_size;
    size_t alignment;
    size_t stride;
    size_t n_nodes;
    size_t n_accesses;
    int reps;
    double latency;
    void *buf;
    void *start;

    // Initialize variables
    buffer_size = 256 * 1024 * 1024;
    alignment = 128;
    reps = 5;

    pin_to_first_core();

    stride = 4;

    while (stride <= 1024) {

        // Check if stride is supported
        if (stride < sizeof(void *)) {
            printf("Unsupported stride: %zu bytes\n", stride);

            stride = stride * 2;
            continue;
        }

        // Calculate number of nodes and accesses
        n_nodes = buffer_size / stride;
        n_accesses = n_nodes;

        // Allocate aligned memory
        buf = aligned_alloc(alignment, buffer_size);

        // Check if memory allocation failed
        if (buf == NULL) {
            fprintf(stderr, "Memory allocation error\n");

            if (csv != NULL) {
                fclose(csv);
            }

            return 1;
        }

        // Build the pointer chain
        start = build_chain(buf, n_nodes, stride);

        if (start == NULL) {
            free(buf);

            if (csv != NULL) {
                fclose(csv);
            }

            return 1;
        }

        // Measure latency
        latency = chase_ns_per_access(start, n_accesses);

        // Print results
        printf("Stride: %zu bytes, Latency: %.4f ns, Reps: %d\n",
               stride, latency, reps);

        // Write results to CSV file
        if (csv != NULL) {
            fprintf(csv, "%zu,%.4f,%d\n",
                    stride, latency, reps);
        }

        // Free allocated memory
        free(buf);

        // Move to the next stride
        stride = stride * 2;
    }

    // Close CSV file
    if (csv != NULL) {
        fclose(csv);
    }

    return 0;
}