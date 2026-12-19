#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "MinHeap.h"

using namespace std;

// We use a simple deterministic LCG so random heap tests repeat identically
// without relying on standard sorting or external generators.
uint64_t nextPseudoRandom(uint64_t& state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state;
}

void testEmptyHeapThrows() {
    cout << "=== Empty MinHeap Error Check ===\n";
    MinHeap heap;
    assert(heap.isEmpty());
    assert(heap.size() == 0);

    bool threw = false;
    try {
        heap.extractMin();
    } catch (const exception& e) {
        threw = true;
        cout << "Caught error    : " << e.what() << '\n';
    }
    assert(threw);

    threw = false;
    try {
        heap.insert(nullptr);
    } catch (const exception& e) {
        threw = true;
        cout << "Caught null err : " << e.what() << '\n';
    }
    assert(threw);
    cout << "Status          : passed\n\n";
}

void testRandomKeysSorted() {
    cout << "=== Random 1000 Keys Sorted ===\n";
    MinHeap heap;
    vector<HuffmanNode*> allocated;
    uint64_t seed = 42;
    const int COUNT = 1000;

    for (int i = 0; i < COUNT; i++) {
        uint64_t freq = (nextPseudoRandom(seed) % 500) + 1;
        HuffmanNode* node = new HuffmanNode("s", freq, i);
        allocated.push_back(node);
        heap.insert(node);
    }

    assert(heap.size() == COUNT);
    assert(!heap.isEmpty());

    uint64_t previousFreq = 0;
    int previousOrder = -1;
    int extractedCount = 0;

    while (!heap.isEmpty()) {
        HuffmanNode* current = heap.extractMin();
        if (extractedCount > 0) {
            assert(current->frequency > previousFreq ||
                   (current->frequency == previousFreq && current->order > previousOrder));
        }
        previousFreq = current->frequency;
        previousOrder = current->order;
        extractedCount++;
    }

    assert(extractedCount == COUNT);
    assert(heap.isEmpty());

    for (HuffmanNode* node : allocated) {
        delete node;
    }

    cout << "Extracted count : " << extractedCount << '\n';
    cout << "Comparisons     : " << heap.getComparisons() << '\n';
    cout << "Status          : passed\n\n";
}

void testEqualKeysOrderTieBreak() {
    cout << "=== Equal Keys Order Tie-Break ===\n";
    MinHeap heap;
    vector<HuffmanNode*> allocated;

    // We insert nodes with the same frequency in scrambled order values so the
    // heap must sort strictly by order ascending.
    int orders[] = {9, 2, 7, 0, 5, 3, 8, 1, 6, 4};
    const int COUNT = 10;

    for (int i = 0; i < COUNT; i++) {
        HuffmanNode* node = new HuffmanNode("x", 100, orders[i]);
        allocated.push_back(node);
        heap.insert(node);
    }

    for (int expectedOrder = 0; expectedOrder < COUNT; expectedOrder++) {
        HuffmanNode* current = heap.extractMin();
        assert(current->frequency == 100);
        assert(current->order == expectedOrder);
    }

    for (HuffmanNode* node : allocated) {
        delete node;
    }

    cout << "Tie-break count : " << COUNT << '\n';
    cout << "Status          : passed\n\n";
}

int main() {
    testEmptyHeapThrows();
    testRandomKeysSorted();
    testEqualKeysOrderTieBreak();
    return 0;
}
