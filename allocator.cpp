#include "allocator.h"

// ─────────────────────────────────────────────────────────────
//  Helper: strategy name string
// ─────────────────────────────────────────────────────────────
string strategyName(Strategy s) {
    if (s == Strategy::FIRST_FIT) return "First Fit";
    if (s == Strategy::BEST_FIT)  return "Best Fit";
    return "Worst Fit";
}

// ─────────────────────────────────────────────────────────────
//  CONSTRUCTOR
//  Allocates a raw byte array as our "heap".
//  Places one giant free block header at the start.
// ─────────────────────────────────────────────────────────────
MemoryAllocator::MemoryAllocator(size_t poolSizeBytes, Strategy strat)
    : poolSize(poolSizeBytes), strategy(strat)
{
    // Allocate raw memory pool (this is the only real malloc we call)
    pool = new char[poolSize];
    memset(pool, 0, poolSize); // zero out the pool

    // Place the first (and only) block header at the start of the pool
    freeList = reinterpret_cast<BlockHeader*>(pool);
    freeList->size   = poolSize - HEADER_SIZE; // usable space = total - header
    freeList->isFree = true;
    freeList->next   = nullptr;
    freeList->prev   = nullptr;

    cout << "[Allocator] Initialized: " << poolSize << " bytes pool, "
         << "Strategy: " << strategyName(strategy) << "\n";
}

// ─────────────────────────────────────────────────────────────
//  DESTRUCTOR
// ─────────────────────────────────────────────────────────────
MemoryAllocator::~MemoryAllocator() {
    delete[] pool;
}

// ─────────────────────────────────────────────────────────────
//  FIRST FIT
//  Walk the free list, return first block with size >= requested
// ─────────────────────────────────────────────────────────────
BlockHeader* MemoryAllocator::firstFit(size_t size) {
    BlockHeader* cur = freeList;
    while (cur != nullptr) {
        if (cur->isFree && cur->size >= size)
            return cur;
        cur = cur->next;
    }
    return nullptr; // no block found
}

// ─────────────────────────────────────────────────────────────
//  BEST FIT
//  Walk entire free list, return smallest block that still fits
//  Minimizes wasted space but can create tiny fragments
// ─────────────────────────────────────────────────────────────
BlockHeader* MemoryAllocator::bestFit(size_t size) {
    BlockHeader* best = nullptr;
    BlockHeader* cur  = freeList;

    while (cur != nullptr) {
        if (cur->isFree && cur->size >= size) {
            if (best == nullptr || cur->size < best->size)
                best = cur;
        }
        cur = cur->next;
    }
    return best;
}

// ─────────────────────────────────────────────────────────────
//  WORST FIT
//  Pick the largest available free block
//  Idea: after splitting, the leftover is still big enough to be useful
// ─────────────────────────────────────────────────────────────
BlockHeader* MemoryAllocator::worstFit(size_t size) {
    BlockHeader* worst = nullptr;
    BlockHeader* cur   = freeList;

    while (cur != nullptr) {
        if (cur->isFree && cur->size >= size) {
            if (worst == nullptr || cur->size > worst->size)
                worst = cur;
        }
        cur = cur->next;
    }
    return worst;
}

// ─────────────────────────────────────────────────────────────
//  FIND BLOCK — dispatches to correct strategy
// ─────────────────────────────────────────────────────────────
BlockHeader* MemoryAllocator::findBlock(size_t size) {
    if (strategy == Strategy::FIRST_FIT) return firstFit(size);
    if (strategy == Strategy::BEST_FIT)  return bestFit(size);
    return worstFit(size);
}

// ─────────────────────────────────────────────────────────────
//  SPLIT BLOCK
//  If a free block is much larger than needed, split it in two:
//    [ allocated block | new smaller free block ]
//
//  Before split:  [ Header | ........50 bytes........ ]
//  After split:   [ Header | 16 bytes | Header | 30 bytes (free) ]
// ─────────────────────────────────────────────────────────────
void MemoryAllocator::splitBlock(BlockHeader* block, size_t size) {
    // Only split if remaining space after allocation is worth it
    if (block->size < size + HEADER_SIZE + MIN_BLOCK_SIZE)
        return; // not enough leftover — give the whole block, no split

    // Calculate where the new free block starts
    // It starts right after: this header + requested size bytes
    char* newBlockAddr = reinterpret_cast<char*>(block) + HEADER_SIZE + size;
    BlockHeader* newBlock = reinterpret_cast<BlockHeader*>(newBlockAddr);

    // Set up the new free block
    newBlock->size   = block->size - size - HEADER_SIZE;
    newBlock->isFree = true;
    newBlock->next   = block->next;
    newBlock->prev   = block;

    // Update next block's prev pointer if it exists
    if (block->next != nullptr)
        block->next->prev = newBlock;

    // Shrink the allocated block to exactly requested size
    block->size = size;
    block->next = newBlock;
}

// ─────────────────────────────────────────────────────────────
//  COALESCE (merge adjacent free blocks)
//  When we free a block, check if the blocks next to it are also free.
//  If yes, merge them into one bigger block to reduce fragmentation.
//
//  Before:  [ FREE:16 | FREE:32 | FREE:8 ]
//  After:   [ FREE:56+2*HEADER_SIZE      ]  (headers absorbed)
// ─────────────────────────────────────────────────────────────
void MemoryAllocator::coalesce(BlockHeader* block) {
    // Merge with NEXT block if it's free
    if (block->next != nullptr && block->next->isFree) {
        block->size += HEADER_SIZE + block->next->size; // absorb header + data
        block->next  = block->next->next;
        if (block->next != nullptr)
            block->next->prev = block;
    }

    // Merge with PREVIOUS block if it's free
    if (block->prev != nullptr && block->prev->isFree) {
        block->prev->size += HEADER_SIZE + block->size;
        block->prev->next  = block->next;
        if (block->next != nullptr)
            block->next->prev = block->prev;
    }
}

// ─────────────────────────────────────────────────────────────
//  ALLOCATE — like malloc()
//  Returns pointer to usable memory, or nullptr if out of memory
// ─────────────────────────────────────────────────────────────
void* MemoryAllocator::allocate(size_t size) {
    if (size == 0) {
        cout << "[Allocate] Warning: requested 0 bytes.\n";
        return nullptr;
    }

    // Align size to 8 bytes (good practice for memory alignment)
    size_t alignedSize = (size + 7) & ~7;

    BlockHeader* block = findBlock(alignedSize);

    if (block == nullptr) {
        cout << "[Allocate] ERROR: Out of memory! Could not allocate "
             << size << " bytes.\n";
        return nullptr;
    }

    splitBlock(block, alignedSize); // split if block is much bigger

    block->isFree = false;

    // Return pointer to the data region (just after the header)
    void* userPtr = reinterpret_cast<char*>(block) + HEADER_SIZE;

    cout << "[Allocate] " << size << " bytes (aligned: " << alignedSize
         << ") at address offset "
         << (reinterpret_cast<char*>(block) - pool) << "\n";

    return userPtr;
}

// ─────────────────────────────────────────────────────────────
//  DEALLOCATE — like free()
//  Marks the block as free, then coalesces with neighbours
// ─────────────────────────────────────────────────────────────
void MemoryAllocator::deallocate(void* ptr) {
    if (ptr == nullptr) {
        cout << "[Deallocate] Warning: attempted to free nullptr.\n";
        return;
    }

    // Walk back HEADER_SIZE bytes to find the block header
    BlockHeader* block = reinterpret_cast<BlockHeader*>(
        reinterpret_cast<char*>(ptr) - HEADER_SIZE
    );

    // Validate that pointer is inside our pool
    if (reinterpret_cast<char*>(block) < pool ||
        reinterpret_cast<char*>(block) >= pool + poolSize) {
        cout << "[Deallocate] ERROR: Pointer is outside pool! Possible corruption.\n";
        return;
    }

    if (block->isFree) {
        cout << "[Deallocate] Warning: double free detected! Ignoring.\n";
        return;
    }

    cout << "[Deallocate] Freed " << block->size << " bytes at offset "
         << (reinterpret_cast<char*>(block) - pool) << "\n";

    block->isFree = true;
    coalesce(block); // merge with adjacent free blocks
}

// ─────────────────────────────────────────────────────────────
//  DISPLAY POOL
//  Visual map of the entire memory pool
// ─────────────────────────────────────────────────────────────
void MemoryAllocator::displayPool() {
    cout << "\n  ┌─ Memory Pool (" << poolSize << " bytes total) ─────────────\n";

    BlockHeader* cur = freeList;
    int blockNum = 1;

    while (cur != nullptr) {
        string status = cur->isFree ? "FREE  " : "USED  ";
        cout << "  │  Block " << blockNum++
             << " [" << status << "] "
             << "offset: " << (reinterpret_cast<char*>(cur) - pool)
             << "  size: " << cur->size << " bytes\n";
        cur = cur->next;
    }

    cout << "  └────────────────────────────────────────\n\n";
}

// ─────────────────────────────────────────────────────────────
//  DISPLAY STATS
//  Shows usage, fragmentation, block counts
// ─────────────────────────────────────────────────────────────
void MemoryAllocator::displayStats() {
    size_t totalFree    = 0;
    size_t totalUsed    = 0;
    int    freeBlocks   = 0;
    int    usedBlocks   = 0;
    size_t largestFree  = 0;

    BlockHeader* cur = freeList;
    while (cur != nullptr) {
        if (cur->isFree) {
            totalFree += cur->size;
            freeBlocks++;
            if (cur->size > largestFree) largestFree = cur->size;
        } else {
            totalUsed += cur->size;
            usedBlocks++;
        }
        cur = cur->next;
    }

    size_t overhead = (freeBlocks + usedBlocks) * HEADER_SIZE;
    double fragmentation = (totalFree > 0 && freeBlocks > 1)
        ? (1.0 - (double)largestFree / totalFree) * 100.0
        : 0.0;

    cout << "\n  ┌─ Allocator Stats ───────────────────────\n";
    cout << "  │  Strategy     : " << strategyName(strategy) << "\n";
    cout << "  │  Pool size    : " << poolSize << " bytes\n";
    cout << "  │  Used         : " << totalUsed << " bytes (" << usedBlocks << " blocks)\n";
    cout << "  │  Free         : " << totalFree << " bytes (" << freeBlocks << " blocks)\n";
    cout << "  │  Overhead     : " << overhead << " bytes (headers)\n";
    cout << "  │  Largest free : " << largestFree << " bytes\n";
    cout << "  │  Fragmentation: " << fragmentation << "%\n";
    cout << "  └────────────────────────────────────────\n\n";
}

// ─────────────────────────────────────────────────────────────
//  RESET — free everything and start fresh
// ─────────────────────────────────────────────────────────────
void MemoryAllocator::reset() {
    memset(pool, 0, poolSize);
    freeList = reinterpret_cast<BlockHeader*>(pool);
    freeList->size   = poolSize - HEADER_SIZE;
    freeList->isFree = true;
    freeList->next   = nullptr;
    freeList->prev   = nullptr;
    cout << "[Allocator] Reset complete. Pool cleared.\n";
}
