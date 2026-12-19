#ifndef SORTED_LIST_H
#define SORTED_LIST_H

#include <cstdint>
#include "HuffmanNode.h"

class SortedList {
private:
    struct ListNode {
        HuffmanNode* data;
        ListNode* next;
    };

    ListNode* head;
    int nodeCount;
    uint64_t comparisons;

    bool isSmaller(const HuffmanNode* first, const HuffmanNode* second);

public:
    SortedList();
    ~SortedList();

    SortedList(const SortedList&) = delete;
    SortedList& operator=(const SortedList&) = delete;

    void insert(HuffmanNode* node);
    HuffmanNode* extractMin();
    int size() const;
    bool isEmpty() const;
    uint64_t getComparisons() const;
};

#endif
