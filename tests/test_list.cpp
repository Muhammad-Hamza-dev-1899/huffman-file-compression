#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "HuffmanTree.h"
#include "MinHeap.h"
#include "SortedList.h"

using namespace std;

uint64_t nextPseudoRandom(uint64_t& state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state;
}

void testEmptySortedListThrows() {
    cout << "=== Empty SortedList Error Check ===\n";
    SortedList list;
    assert(list.isEmpty());
    assert(list.size() == 0);

    bool threwEmpty = false;
    try {
        list.extractMin();
    } catch (const exception& e) {
        threwEmpty = true;
        cout << "Caught error    : " << e.what() << '\n';
    }
    assert(threwEmpty);

    bool threwNull = false;
    try {
        list.insert(nullptr);
    } catch (const exception& e) {
        threwNull = true;
        cout << "Caught null err : " << e.what() << '\n';
    }
    assert(threwNull);
    cout << "Status          : passed\n\n";
}

void testHeapAndSortedListSameExtractionOrder() {
    cout << "=== MinHeap vs. SortedList Extraction Order ===\n";
    MinHeap heap;
    SortedList list;
    vector<HuffmanNode*> heapNodes;
    vector<HuffmanNode*> listNodes;

    uint64_t seed = 987654321ULL;
    const int COUNT = 1000;

    for (int i = 0; i < COUNT; i++) {
        // Use a small range (1..100) so many nodes share equal frequencies and
        // tie-breaking by order is exercised heavily.
        uint64_t freq = (nextPseudoRandom(seed) % 100) + 1;
        HuffmanNode* a = new HuffmanNode("sym", freq, i);
        HuffmanNode* b = new HuffmanNode("sym", freq, i);
        heapNodes.push_back(a);
        listNodes.push_back(b);
        heap.insert(a);
        list.insert(b);
    }

    assert(heap.size() == COUNT);
    assert(list.size() == COUNT);

    uint64_t prevFreq = 0;
    int prevOrder = -1;
    for (int i = 0; i < COUNT; i++) {
        HuffmanNode* hNode = heap.extractMin();
        HuffmanNode* lNode = list.extractMin();

        assert(hNode->frequency == lNode->frequency);
        assert(hNode->order == lNode->order);

        if (i > 0) {
            assert(lNode->frequency > prevFreq ||
                   (lNode->frequency == prevFreq && lNode->order > prevOrder));
        }
        prevFreq = lNode->frequency;
        prevOrder = lNode->order;
    }

    assert(heap.isEmpty());
    assert(list.isEmpty());

    for (int i = 0; i < COUNT; i++) {
        delete heapNodes[i];
        delete listNodes[i];
    }

    cout << "Matched items   : " << COUNT << '\n';
    cout << "Heap compares   : " << heap.getComparisons() << '\n';
    cout << "List compares   : " << list.getComparisons() << '\n';
    cout << "Status          : passed\n\n";
}

void testTreesBuiltIdentically() {
    cout << "=== Identical Huffman Trees From Both Queues ===\n";
    vector<SymbolFrequency> items;
    uint64_t seed = 2026ULL;
    for (int i = 0; i < 128; i++) {
        SymbolFrequency entry;
        entry.symbol = "w" + to_string(i);
        entry.frequency = (nextPseudoRandom(seed) % 50) + 1;
        items.push_back(entry);
    }

    HuffmanTree heapTree;
    HuffmanTree listTree;
    heapTree.buildWithHeap(items);
    listTree.buildWithSortedList(items);

    assert(heapTree.getLeafCount() == listTree.getLeafCount());
    for (int i = 0; i < heapTree.getLeafCount(); i++) {
        assert(heapTree.getCodeByOrder(i) == listTree.getCodeByOrder(i));
    }

    cout << "Symbols checked : " << heapTree.getLeafCount() << '\n';
    cout << "Status          : passed\n\n";
}

int main() {
    testEmptySortedListThrows();
    testHeapAndSortedListSameExtractionOrder();
    testTreesBuiltIdentically();
    return 0;
}
