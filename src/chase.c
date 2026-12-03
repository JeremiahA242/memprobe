/* ===========================================================================
 *  chase.c  --  THE CORE OF THE PROJECT. THIS FILE IS YOURS TO WRITE.
 *
 *  Two functions. Everything else in the repository already works.
 * ======================================================================== */
#include "memprobe.h"
#include <stdlib.h>

/* TODO 1 -- build_chain */

void *build_chain(void *buf, size_t n_nodes, size_t stride) {

    // Check for invalid input
    if (buf == NULL || n_nodes == 0) {
        return NULL;
    }

    if (stride < sizeof(void *)) {
        return NULL;
    }

    // Create the order array
    size_t *order = malloc(n_nodes * sizeof(size_t));

    if (order == NULL) {
        return NULL;
    }

    // Initialize the order array
    for (size_t i = 0; i < n_nodes; i++) {
        order[i] = i;
    }

    // Sattolo's Algorithm
    for (size_t i = n_nodes - 1; i > 0; i--) {

        size_t j = rand() % i;

        size_t temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }

    // Connect the memory nodes
    for (size_t i = 0; i < n_nodes; i++) {

        void *current = (char *)buf + (i * stride);

        void *next = (char *)buf + (order[i] * stride);

        // Store the address of the next node
        *(void **)current = next;
    }

    // Free the order array
    free(order);

    return buf;
}


/* TODO 2 -- chase_ns_per_access */

double chase_ns_per_access(void *start, size_t n_accesses) {

    // Check for invalid input
    if (start == NULL || n_accesses == 0) {
        return 0.0;
    }

    // Declare variables
    void *p;
    double begin_time;
    double end_time;
    double elapsed_time;
    double latency;
    double min_latency = 0.0;

    p = start;

    // Warm up the memory
    do {
        p = *(void **)p;
    } while (p != start);

    // Compiler barrier
    __asm__ volatile("" : : "r"(p) : "memory");

    // Repeat the measurement five times
    for (int trial = 0; trial < 5; trial++) {

        p = start;

        begin_time = now_seconds();

        // Walk through the memory nodes
        for (size_t i = 0; i < n_accesses; i++) {

            p = *(void **)p;
        }

        // Compiler barrier
        __asm__ volatile("" : : "r"(p) : "memory");

        end_time = now_seconds();

        // Calculate elapsed time
        elapsed_time = end_time - begin_time;

        // Calculate nanoseconds per access
        latency = (elapsed_time * 1000000000.0)
                  / n_accesses;

        // Keep the smallest latency
        if (trial == 0 || latency < min_latency) {

            min_latency = latency;
        }
    }

    return min_latency;
}
