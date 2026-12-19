#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <cstdint>
#include <vector>
#include "HuffmanNode.h"

class MinHeap {
private:
    std::vector<HuffmanNode*> nodes;
    uint64_t comparisons;

    void siftUp(int index);
    void siftDown(int index);
    bool isSmaller(const HuffmanNode* first, const HuffmanNode* second);

public:
    MinHeap();

    void insert(HuffmanNode* node);
    HuffmanNode* extractMin();
    int size() const;
    bool isEmpty() const;
    uint64_t getComparisons() const;
    const std::vector<HuffmanNode*>& getNodes() const;
};

#endif
