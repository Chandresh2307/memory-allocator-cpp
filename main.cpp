#include <iostream>
#include <string>
#include <vector>
#include "allocator.h"
#include "benchmark.h"
using namespace std;

void printMenu() {
    cout << "\n╔══════════════════════════════════════════╗\n";
    cout << "║      CUSTOM MEMORY ALLOCATOR v1.0        ║\n";
    cout << "╠══════════════════════════════════════════╣\n";
    cout << "║  1. Allocate memory                      ║\n";
    cout << "║  2. Deallocate memory                    ║\n";
    cout << "║  3. Display pool (visual map)            ║\n";
    cout << "║  4. Display stats (fragmentation etc.)   ║\n";
    cout << "║  5. Run benchmark (all 3 strategies)     ║\n";
    cout << "║  6. Reset allocator                      ║\n";
    cout << "║  0. Exit                                 ║\n";
    cout << "╚══════════════════════════════════════════╝\n";
    cout << "  Choice: ";
}

Strategy pickStrategy() {
    cout << "\n  Pick allocation strategy:\n";
    cout << "  1. First Fit  (fast, scans from start)\n";
    cout << "  2. Best Fit   (min waste, scans all)\n";
    cout << "  3. Worst Fit  (max leftover, scans all)\n";
    cout << "  Choice (1/2/3): ";
    int c; cin >> c;
    if (c == 2) return Strategy::BEST_FIT;
    if (c == 3) return Strategy::WORST_FIT;
    return Strategy::FIRST_FIT;
}

int main() {
    cout << "\n╔══════════════════════════════════════════╗\n";
    cout << "║      CUSTOM MEMORY ALLOCATOR v1.0        ║\n";
    cout << "║  malloc/free implemented from scratch     ║\n";
    cout << "║      Built by Chandresh Harkhani          ║\n";
    cout << "╚══════════════════════════════════════════╝\n\n";

    cout << "  Enter pool size in bytes (e.g. 1024): ";
    size_t poolSize;
    cin >> poolSize;

    if (poolSize < 128) {
        cout << "  [Error] Pool too small. Minimum 128 bytes.\n";
        return 1;
    }

    Strategy strat = pickStrategy();
    MemoryAllocator alloc(poolSize, strat);

    // Keep track of allocations so user can free by index
    vector<void*> allocations;
    vector<size_t> allocSizes;

    int choice;
    do {
        printMenu();
        cin >> choice;

        switch (choice) {

            case 1: {
                size_t sz;
                cout << "  Enter bytes to allocate: ";
                cin >> sz;
                void* p = alloc.allocate(sz);
                if (p != nullptr) {
                    allocations.push_back(p);
                    allocSizes.push_back(sz);
                    cout << "  Stored as allocation #" << allocations.size() << "\n";
                }
                break;
            }

            case 2: {
                if (allocations.empty()) {
                    cout << "  No allocations to free yet!\n";
                    break;
                }
                cout << "  Current allocations:\n";
                for (int i = 0; i < (int)allocations.size(); i++) {
                    if (allocations[i] != nullptr)
                        cout << "    #" << i+1 << " → " << allocSizes[i] << " bytes\n";
                }
                cout << "  Enter allocation # to free (0 to cancel): ";
                int idx; cin >> idx;
                if (idx < 1 || idx > (int)allocations.size()) {
                    cout << "  Cancelled.\n"; break;
                }
                idx--; // convert to 0-indexed
                if (allocations[idx] == nullptr) {
                    cout << "  Already freed!\n"; break;
                }
                alloc.deallocate(allocations[idx]);
                allocations[idx] = nullptr;
                break;
            }

            case 3:
                alloc.displayPool();
                break;

            case 4:
                alloc.displayStats();
                break;

            case 5:
                compareAllStrategies();
                break;

            case 6:
                alloc.reset();
                allocations.clear();
                allocSizes.clear();
                cout << "  All allocations cleared.\n";
                break;

            case 0:
                cout << "\n  Exiting. Goodbye!\n\n";
                break;

            default:
                cout << "  [Error] Invalid choice.\n";
        }

    } while (choice != 0);

    return 0;
}
