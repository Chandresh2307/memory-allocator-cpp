#include "benchmark.h"

// ─────────────────────────────────────────────────────────────
//  RUN BENCHMARK
//  Allocates and frees memory in a realistic pattern:
//  - Alloc a bunch of random-sized blocks
//  - Free every other one (creates fragmentation)
//  - Try to alloc again (tests how well strategy handles fragments)
//  - Measure total time using chrono
// ─────────────────────────────────────────────────────────────
void runBenchmark(Strategy strat, size_t poolSize, int operations) {
    cout << "\n  Benchmarking: " << strategyName(strat)
         << " | Pool: " << poolSize << " bytes"
         << " | Ops: " << operations << "\n";
    cout << "  " << string(50, '-') << "\n";

    MemoryAllocator alloc(poolSize, strat);

    vector<void*> ptrs;
    ptrs.reserve(operations);

    int  successAlloc = 0;
    int  failedAlloc  = 0;

    // ── Phase 1: Allocate N blocks of random sizes (8 to 64 bytes) ──
    auto start = chrono::high_resolution_clock::now();

    for (int i = 0; i < operations; i++) {
        size_t sz = (rand() % 57) + 8; // random 8–64 bytes
        void* p   = alloc.allocate(sz);
        if (p != nullptr) {
            ptrs.push_back(p);
            successAlloc++;
        } else {
            failedAlloc++;
        }
    }

    // ── Phase 2: Free every other block (creates fragmentation holes) ──
    for (int i = 0; i < (int)ptrs.size(); i += 2) {
        alloc.deallocate(ptrs[i]);
        ptrs[i] = nullptr;
    }

    // ── Phase 3: Try allocating larger blocks (tests coalescing) ──
    int reuseSuccess = 0;
    for (int i = 0; i < operations / 4; i++) {
        size_t sz = (rand() % 100) + 32; // larger: 32–132 bytes
        void*  p  = alloc.allocate(sz);
        if (p != nullptr) reuseSuccess++;
    }

    auto end = chrono::high_resolution_clock::now();
    double ms = chrono::duration<double, milli>(end - start).count();

    // Cleanup remaining ptrs
    for (void* p : ptrs)
        if (p != nullptr) alloc.deallocate(p);

    cout << "  Allocations succeeded : " << successAlloc << " / " << operations << "\n";
    cout << "  Allocations failed    : " << failedAlloc << "\n";
    cout << "  Post-free reuse       : " << reuseSuccess << " / " << operations / 4 << "\n";
    cout << "  Total time            : " << ms << " ms\n";

    alloc.displayStats();
}

// ─────────────────────────────────────────────────────────────
//  COMPARE ALL STRATEGIES
//  Run same workload on all 3 strategies and compare results
//  THIS IS THE KEY FUNCTION — put these numbers in your resume
// ─────────────────────────────────────────────────────────────
void compareAllStrategies() {
    cout << "\n╔══════════════════════════════════════════════════╗\n";
    cout << "║         STRATEGY COMPARISON BENCHMARK            ║\n";
    cout << "╚══════════════════════════════════════════════════╝\n";

    const size_t POOL = 1024 * 64;  // 64 KB pool
    const int    OPS  = 100;         // 100 allocation operations

    srand(42); // fixed seed for reproducible results
    runBenchmark(Strategy::FIRST_FIT, POOL, OPS);

    srand(42);
    runBenchmark(Strategy::BEST_FIT,  POOL, OPS);

    srand(42);
    runBenchmark(Strategy::WORST_FIT, POOL, OPS);

    cout << "\n  ► First Fit  = fastest, more fragmentation\n";
    cout << "  ► Best Fit   = least waste, slower (scans all)\n";
    cout << "  ► Worst Fit  = best for large future allocations\n\n";
}
