#include "MinHeap.h"
#include <stdexcept>

using namespace std;

MinHeap::MinHeap() {
    comparisons = 0;
}

bool MinHeap::isSmaller(const HuffmanNode* first, const HuffmanNode* second) {
    comparisons++;
    if (first->frequency != second->frequency) {
        return first->frequency < second->frequency;
    }
    // When two nodes have the same frequency, we break ties by creation order
    // so that identical inputs always build the exact same tree.
    return first->order < second->order;
}

void MinHeap::siftUp(int index) {
    // We stop as soon as the node reaches the root (index 0) or is no longer
    // smaller than its parent at (index - 1) / 2.
    while (index > 0) {
        int parentIndex = (index - 1) / 2;
        if (!isSmaller(nodes[index], nodes[parentIndex])) {
            break;
        }
        HuffmanNode* temp = nodes[index];
        nodes[index] = nodes[parentIndex];
        nodes[parentIndex] = temp;
        index = parentIndex;
    }
}

void MinHeap::siftDown(int index) {
    int totalNodes = static_cast<int>(nodes.size());

    // We push the node down until none of its existing children is smaller.
    while (true) {
        int leftChild = 2 * index + 1;
        int rightChild = 2 * index + 2;
        int smallest = index;

        if (leftChild < totalNodes && isSmaller(nodes[leftChild], nodes[smallest])) {
            smallest = leftChild;
        }
        // By now, smallest can already be the left child's index.
        // E.g. for parent 8 and children 3 and 5, we compare 5 with 3 here, not with 8.
        if (rightChild < totalNodes && isSmaller(nodes[rightChild], nodes[smallest])) {
            smallest = rightChild;
        }
        if (smallest == index) {
            break;
        }

        HuffmanNode* temp = nodes[index];
        nodes[index] = nodes[smallest];
        nodes[smallest] = temp;
        index = smallest;
    }
}

void MinHeap::insert(HuffmanNode* node) {
    if (node == nullptr) {
        throw invalid_argument("Cannot insert a null HuffmanNode pointer into MinHeap.");
    }

    nodes.push_back(node);
    // The new element sits at the last index (size - 1), so we sift it up.
    siftUp(static_cast<int>(nodes.size()) - 1);
}

HuffmanNode* MinHeap::extractMin() {
    if (nodes.empty()) {
        throw runtime_error("Cannot extract minimum from an empty MinHeap (size is 0).");
    }

    HuffmanNode* minimumNode = nodes[0];
    // We move the last element into slot 0 before shrinking, then restore the
    // heap property downwards if at least one node remains.
    nodes[0] = nodes.back();
    nodes.pop_back();

    if (!nodes.empty()) {
        siftDown(0);
    }

    return minimumNode;
}

int MinHeap::size() const {
    return static_cast<int>(nodes.size());
}

bool MinHeap::isEmpty() const {
    return nodes.empty();
}

uint64_t MinHeap::getComparisons() const {
    return comparisons;
}

const vector<HuffmanNode*>& MinHeap::getNodes() const {
    return nodes;
}
