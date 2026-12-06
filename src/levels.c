/* ===========================================================================
 *  levels.c -- cache capacities and latencies.  YOU IMPLEMENT cmd_levels.
 *
 *  IDEA: fix the node spacing at one cache line. Sweep the WORKING SET from
 *  about 1 KiB up to 256 MiB, multiplying by 1.25 each step (doubling is too
 *  coarse to locate a 32 KiB L1). Plot ns per access against working set.
 *
 *  WHAT YOU EXPECT TO SEE: flat PLATEAUS where the working set still fits in
 *  a level, separated by KNEES where it stops fitting. Plateau height is
 *  that level's latency; knee position is roughly that level's capacity.
 *
 *  A REAL HIERARCHY SPANS A LARGE RANGE -- roughly 1 ns in L1 up to 80-100 ns
 *  in DRAM. If your fastest and slowest differ by less than about 3x, the
 *  prefetcher is still winning and your chain is probably not random.
 *
 *  WRITE:  working_set_bytes,ns_per_access,cycles_per_access,reps
 *  (cycles = ns * assumed_GHz; state the frequency you assumed in REPORT.md)
 * ======================================================================== */
#include "memprobe.h"
#include <stdlib.h>

int cmd_levels(const char *csv_path) {
    FILE *csv = open_csv(csv_path,
        "working_set_bytes,ns_per_access,cycles_per_access,reps");
    if (csv_path && !csv) return 1;

    const size_t stride = 64;
    const size_t min_ws = 1024;
    const size_t max_ws = 256u * 1024u * 1024u;
    const size_t min_accesses = 16u * 1024u * 1024u;
    const double assumed_ghz = 2.5;
    const int reps = 5;

    for (double ws_d = (double)min_ws; ws_d <= (double)max_ws; ws_d *= 1.25) {
        size_t ws = (size_t)ws_d;
        if (ws > max_ws) break;

        size_t n_nodes = ws / stride;
        if (n_nodes < 2) continue;

        size_t alloc_size = n_nodes * stride;
        if (alloc_size < 4096) alloc_size = 4096;

        void *buf = alloc_aligned(4096, alloc_size);
        if (!buf) {
            fprintf(stderr, "Memory allocation failed for %zu bytes\n", ws);
            if (csv) fclose(csv);
            return 1;
        }

        void *start = build_chain(buf, n_nodes, stride);
        if (!start) {
            fprintf(stderr, "Could not build pointer chain for %zu bytes\n", ws);
            free_aligned(buf);
            if (csv) fclose(csv);
            return 1;
        }

        size_t accesses = n_nodes < min_accesses ? min_accesses : n_nodes;
        double ns = chase_ns_per_access(start, accesses);
        double cycles = ns * assumed_ghz;

        printf("%zu,%.3f,%.3f,%d\n", ws, ns, cycles, reps);
        if (csv) {
            fprintf(csv, "%zu,%.3f,%.3f,%d\n", ws, ns, cycles, reps);
        }

        free_aligned(buf);
    }

    if (csv) fclose(csv);
    return 0;
}