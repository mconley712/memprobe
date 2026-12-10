/* ===========================================================================
 *  line.c -- cache line size by stride sweep.   YOU IMPLEMENT cmd_line.
 *
 *  IDEA: allocate a buffer bigger than the last-level cache. Chase it with
 *  node spacing (stride) of 4, 8, 16 ... 1024 bytes. While the stride is
 *  SMALLER than a cache line, several nodes share one line and one miss, so
 *  the cost per access is low. Once the stride reaches the line size, every
 *  access needs its own line. The curve flattens there.
 *
 *  WHAT YOU EXPECT TO SEE: a rise that levels off at 64 bytes on x86-64 and
 *  on most Arm server parts, and at 128 bytes on Apple Silicon. Do not
 *  assume -- measure it, then compare with what `memprobe verify` reports.
 *
 *  WRITE one CSV row per stride:   stride_bytes,ns_per_access,reps
 * ======================================================================== */

#include "memprobe.h"
#include <stdio.h>
#include <stdlib.h>

int cmd_line(const char *csv_path)
{
    FILE *csv = open_csv(csv_path, "stride_bytes,ns_per_access,reps");
    if (csv_path != NULL && csv == NULL) {
        return 1;
    }
    // 256 MiB: bigger than any cache, so every hop goes to slow main memory
    const size_t buffer_size = 256u * 1024u * 1024u;
    const size_t min_accesses = 16u * 1024u * 1024u;
 
    // Ask for the big chunk ONE time and reuse it
    void *buffer = alloc_aligned(4096, buffer_size);
    if (buffer == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        if (csv != NULL) {
            fclose(csv);
        }
        return 1;
    }
    // Gap between pieces: 8, 16, 32, ... 1024 bytes
    // (starts at 8 because each piece must hold an 8-byte address)
    for (size_t stride = sizeof(void *); stride <= 1024; stride *= 2) {
        size_t n_nodes = buffer_size / stride; // smaller gap = more pieces
        if (n_nodes == 0) {
            continue;
        }
        // Re-link the same memory in random order with this gap
        void *start = build_chain(buffer, n_nodes, stride);
        if (start == NULL) {                                // failed: clean up, quit
            fprintf(stderr, "Could not build pointer chain\n");
            free_aligned(buffer);
            if (csv != NULL) {
                fclose(csv);
            }
            return 1;
        }
             // 16M hops, or one trip through every piece
        size_t accesses = n_nodes < min_accesses ? min_accesses : n_nodes;   // show on screen (5 = reps label)

        // Time it: average nanoseconds per hop
        double ns = chase_ns_per_access(start, accesses);

        printf("%zu,%.3f,5\n", stride, ns);
        if (csv != NULL) {
            fprintf(csv, "%zu,%.3f,5\n", stride, ns);
        }
    }                       // buffer is NOT freed here; the next gap size reuses it

    free_aligned(buffer);     // free once, after all tests are done

    if (csv != NULL) {
        fclose(csv);
    }

    return 0;
}