#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "allocator.h"
#include <chrono>
#include <vector>
#include <cstdlib>  // rand
using namespace std;

// Run N alloc+free operations and measure time + fragmentation
// This generates the numbers you put in your resume bullet!
void runBenchmark(Strategy strat, size_t poolSize, int operations);

// Compare all 3 strategies side by side
void compareAllStrategies();

#endif
