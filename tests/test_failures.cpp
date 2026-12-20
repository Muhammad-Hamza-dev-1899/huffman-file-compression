#include "HashTable.h"
#include "HuffmanTree.h"
#include <cassert>
#include <iostream>
#include <new>

using namespace std;

// Only this test executable wraps GCC's operator new using the linker's --wrap option.
static int remaining = -1;
extern "C" void* __real__Znwm(size_t size);
extern "C" void* __wrap__Znwm(size_t size) {
    if (remaining == 0) {
        remaining = -1;
        throw bad_alloc();
    }
    if (remaining > 0) {
        remaining--;
    }
    return __real__Znwm(size);
}

template<class Task>
void checkFailures(const char* name, Task run) {
    // First we fail allocation 0, then allocation 1 and so on.
    // Once we complete a run without reaching our counter, we are done.
    for (int i = 0; i < 10000; i++) {
        remaining = i;
        try {
            run();
            if (remaining >= 0) {
                remaining = -1;
                assert(i > 0);
                cout << name << " allocation failure points tested: " << i << '\n';
                return;
            }
        } catch (const bad_alloc&) {
            assert(remaining == -1);
        }
    }
    assert(false);
}

int main() {
    vector<SymbolFrequency> items = {{"a", 5}, {"b", 2}, {"c", 1}, {"d", 1}, {"r", 2}};
    checkFailures("Heap trace", [&]() {
        HuffmanTree tree;
        vector<HeapStep> steps;
        vector<MergeRecord> merges;
        tree.buildWithHeap(items, &merges, &steps);
        assert(tree.getLeafCount() == 5 && merges.size() == 4);
    });
    checkFailures("Hash table", []() {
        HashTable table(2);
        table.increment("cat");
        try {
            table.increment("dog");
        } catch (const bad_alloc&) {
            assert(table.size() == 1 && !table.contains("dog"));
            assert(table.getCount("cat") == 1);
            throw;
        }
        assert(table.size() == 2);
    });
}
