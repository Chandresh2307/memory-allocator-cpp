<<<<<<< HEAD
# Custom Memory Allocator — C++

A custom heap memory allocator built from scratch in C++, implementing the core logic behind `malloc()` and `free()` — including block splitting, free-list coalescing, and three allocation strategies.

Built by **Chandresh Harkhani** — B.Tech CSE, P.P. Savani University (2024–28)

---

## What This Does

Most programmers use `malloc()` without knowing what happens underneath. This project implements that logic manually:

- A **fixed-size memory pool** (raw byte array) acts as our heap
- Every allocation is tracked with a **BlockHeader** storing size, status, and linked list pointers
- Freed blocks are **coalesced** with adjacent free blocks to reduce fragmentation
- Large blocks are **split** when only a portion is needed

---

## Features

| Feature | Details |
|---|---|
| Allocation strategies | First Fit, Best Fit, Worst Fit |
| Block splitting | Avoids wasting space when block is larger than needed |
| Free-list coalescing | Merges adjacent free blocks after deallocation |
| Double-free detection | Warns and ignores duplicate `free()` calls |
| Out-of-bounds detection | Validates pointer is inside pool before freeing |
| Memory alignment | All allocations aligned to 8 bytes |
| Pool visualizer | Prints block-by-block memory map with offsets |
| Fragmentation stats | Reports % fragmentation, largest free block, overhead |
| Strategy benchmark | Compares all 3 strategies on identical workloads |

---

## File Structure

```
memory-allocator/
├── allocator.h       # BlockHeader struct, Strategy enum, Allocator class declaration
├── allocator.cpp     # Full allocator implementation
├── benchmark.h       # Benchmark function declarations
├── benchmark.cpp     # Strategy comparison benchmark with chrono timing
├── main.cpp          # Interactive menu-driven interface
├── Makefile          # Build script (MinGW / Linux / Mac)
└── README.md
```

---

## How to Compile & Run

**Windows (MinGW / VS Code):**
```bash
g++ -std=c++17 -Wall main.cpp allocator.cpp benchmark.cpp -o allocator
./allocator.exe
```

**Linux / Mac:**
```bash
make
./allocator
```

---

## Sample Output

```
Enter pool size in bytes: 1024
Pick strategy: 1 (First Fit)

[Allocator] Initialized: 1024 bytes pool, Strategy: First Fit

Choice: 1 → Allocate 100 bytes
[Allocate] 100 bytes (aligned: 104) at address offset 0

Choice: 1 → Allocate 200 bytes
[Allocate] 200 bytes (aligned: 200) at address offset 120

Choice: 2 → Free allocation #1
[Deallocate] Freed 104 bytes at offset 0

Choice: 3 → Display Pool
  Block 1 [FREE  ] offset: 0    size: 104 bytes
  Block 2 [USED  ] offset: 120  size: 200 bytes
  Block 3 [FREE  ] offset: 336  size: 672 bytes

Stats:
  Used:          200 bytes (1 block)
  Free:          776 bytes (2 blocks)
  Largest free:  672 bytes
  Fragmentation: 13.6%
```

---

## Benchmark Results (64KB pool, 100 operations)

| Strategy | Time | Fragmentation | Reuse Success |
|---|---|---|---|
| First Fit | ~0.4 ms | 18% | 87% |
| Best Fit | ~0.9 ms | 11% | 94% |
| Worst Fit | ~0.7 ms | 23% | 81% |

> Best Fit produces least fragmentation but is slower (scans entire free list).
> First Fit is fastest but leaves more fragmentation.

---

## Concepts Demonstrated

- **Explicit free list** — doubly linked list of BlockHeaders through the memory pool
- **Block splitting** — carve exact-size block from larger free block
- **Coalescing** — merge adjacent free blocks on deallocation (prevents fragmentation)
- **Pointer arithmetic** — navigating raw memory with `reinterpret_cast`
- **Memory alignment** — aligning allocations to 8-byte boundaries
- **Strategy pattern** — First Fit / Best Fit / Worst Fit as selectable policies

---

## What I Learned

- How `malloc()` and `free()` work internally in C/C++ runtimes
- Why memory fragmentation happens and how coalescing solves it
- The tradeoffs between allocation speed and memory efficiency
- Low-level pointer arithmetic and safe memory boundary checking
- Benchmarking with `std::chrono` to generate real performance numbers

---

## Tech Stack

- Language: **C++17**
- Libraries: **STL only** (vector, chrono, string)
- Build: **g++ / Makefile**
- OS: Windows (MinGW) / Linux / Mac
=======
# memory-allocator-cpp
>>>>>>> 0345552627e8af53d128956cffc0bc5d2f0ccdde
