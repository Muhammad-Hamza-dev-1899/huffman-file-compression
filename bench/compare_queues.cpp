#include <cassert>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "HuffmanTree.h"

using namespace std;

uint64_t nextPseudoRandom(uint64_t& state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state;
}

vector<SymbolFrequency> makeRandomSymbols(int symbolCount, uint64_t seed) {
    vector<SymbolFrequency> items;
    items.reserve(static_cast<size_t>(symbolCount));
    for (int i = 0; i < symbolCount; i++) {
        SymbolFrequency entry;
        entry.symbol = "s" + to_string(i);
        entry.frequency = (nextPseudoRandom(seed) % 100000ULL) + 1ULL;
        items.push_back(entry);
    }
    return items;
}

int main() {
    const int SIZES[] = {16, 64, 256, 1024, 4096, 16384};
    const int NUM_SIZES = 6;
    const uint64_t FIXED_SEED = 20260901ULL;

    cout << "=== Priority Queue Benchmark: MinHeap vs. SortedList ===\n";
    cout << left
         << setw(8) << "k"
         << right
         << setw(14) << "Heap Comp"
         << setw(16) << "List Comp"
         << setw(16) << "Heap Time (ms)"
         << setw(16) << "List Time (ms)" << '\n';
    cout << string(70, '-') << '\n';

    for (int idx = 0; idx < NUM_SIZES; idx++) {
        int k = SIZES[idx];
        vector<SymbolFrequency> items = makeRandomSymbols(k, FIXED_SEED + static_cast<uint64_t>(k));

        // For small k, a single build finishes in less than a microsecond, so we
        // average multiple builds to measure timing cleanly above clock jitter.
        int repeats = 1;
        if (k <= 64) {
            repeats = 500;
        } else if (k <= 256) {
            repeats = 100;
        } else if (k <= 1024) {
            repeats = 10;
        }

        uint64_t heapComparisons = 0;
        auto heapStart = chrono::steady_clock::now();
        for (int r = 0; r < repeats; r++) {
            HuffmanTree tree;
            heapComparisons = tree.buildWithHeap(items);
        }
        auto heapEnd = chrono::steady_clock::now();
        double heapMs = chrono::duration<double, milli>(heapEnd - heapStart).count() / static_cast<double>(repeats);

        uint64_t listComparisons = 0;
        auto listStart = chrono::steady_clock::now();
        for (int r = 0; r < repeats; r++) {
            HuffmanTree tree;
            listComparisons = tree.buildWithSortedList(items);
        }
        auto listEnd = chrono::steady_clock::now();
        double listMs = chrono::duration<double, milli>(listEnd - listStart).count() / static_cast<double>(repeats);

        cout << left
             << setw(8) << k
             << right
             << setw(14) << heapComparisons
             << setw(16) << listComparisons
             << fixed << setprecision(4)
             << setw(16) << heapMs
             << setw(16) << listMs << '\n';
    }

    return 0;
}
