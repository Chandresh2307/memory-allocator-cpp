#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <iostream>
#include <string>
#include <cstring>   // memset
#include <cstddef>   // size_t
using namespace std;

// ─────────────────────────────────────────────────────────────
//  BLOCK HEADER
//  Every chunk of memory we manage starts with this struct.
//  It sits BEFORE the usable memory the user gets back.
//
//  Memory layout in our pool:
//  [ BlockHeader | ...user data... | BlockHeader | ...user data... ]
// ─────────────────────────────────────────────────────────────
struct BlockHeader {
    size_t      size;       // size of usable data region (NOT including this header)
    bool        isFree;     // is this block available?
    BlockHeader* next;      // next block in the free list (linked list)
    BlockHeader* prev;      // previous block (for coalescing)
};

// Size of the header itself — we need to account for this in every allocation
static const size_t HEADER_SIZE = sizeof(BlockHeader);

// Minimum block size to bother splitting (avoid tiny useless fragments)
static const size_t MIN_BLOCK_SIZE = 16;

// ─────────────────────────────────────────────────────────────
//  ALLOCATION STRATEGIES
//  First Fit  — pick the first free block that fits (fast)
//  Best Fit   — pick the smallest free block that fits (less waste)
//  Worst Fit  — pick the largest free block (keeps big blocks available)
// ─────────────────────────────────────────────────────────────
enum class Strategy {
    FIRST_FIT,
    BEST_FIT,
    WORST_FIT
};

string strategyName(Strategy s);

// ─────────────────────────────────────────────────────────────
//  MEMORY ALLOCATOR CLASS
// ─────────────────────────────────────────────────────────────
class MemoryAllocator {
private:
    char*        pool;          // raw memory pool (fixed-size byte array)
    size_t       poolSize;      // total size of the pool
    BlockHeader* freeList;      // head of the free block linked list
    Strategy     strategy;      // allocation strategy

    // Internal helpers
    BlockHeader* firstFit(size_t size);
    BlockHeader* bestFit(size_t size);
    BlockHeader* worstFit(size_t size);
    BlockHeader* findBlock(size_t size);

    void splitBlock(BlockHeader* block, size_t size);
    void coalesce(BlockHeader* block);

public:
    MemoryAllocator(size_t poolSizeBytes, Strategy strat = Strategy::FIRST_FIT);
    ~MemoryAllocator();

    void*  allocate(size_t size);       // like malloc()
    void   deallocate(void* ptr);       // like free()
    void   displayPool();               // visualize memory pool state
    void   displayStats();              // fragmentation + usage stats
    void   reset();                     // free everything, start fresh
};

#endif
