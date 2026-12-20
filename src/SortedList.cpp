#include "SortedList.h"
#include <stdexcept>

using namespace std;

SortedList::SortedList() {
    head = nullptr;
    nodeCount = 0;
    comparisons = 0;
}

SortedList::~SortedList() {
    ListNode* current = head;
    while (current != nullptr) {
        ListNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    head = nullptr;
    nodeCount = 0;
}

bool SortedList::isSmaller(const HuffmanNode* first, const HuffmanNode* second) {
    comparisons++;
    if (first->frequency != second->frequency) {
        return first->frequency < second->frequency;
    }
    // We break equal-frequency ties by order, matching MinHeap exactly.
    return first->order < second->order;
}

void SortedList::insert(HuffmanNode* node) {
    if (node == nullptr) {
        throw invalid_argument("Cannot insert a null HuffmanNode pointer into SortedList.");
    }

    ListNode* newNode = new ListNode{node, nullptr};

    // If the list is empty or the new node belongs before the head, insert at
    // the front; otherwise scan forward until we find the first larger node.
    if (head == nullptr || isSmaller(node, head->data)) {
        newNode->next = head;
        head = newNode;
    } else {
        ListNode* current = head;
        while (current->next != nullptr && !isSmaller(node, current->next->data)) {
            current = current->next;
        }
        newNode->next = current->next;
        current->next = newNode;
    }

    nodeCount++;
}

HuffmanNode* SortedList::extractMin() {
    if (head == nullptr) {
        throw runtime_error("Cannot extract minimum from an empty SortedList (size is 0).");
    }

    ListNode* frontNode = head;
    HuffmanNode* minimumNode = frontNode->data;
    head = head->next;
    // We only delete the list node here. We still need the Huffman node
    // as a child when we merge the two minimum frequencies.
    delete frontNode;
    nodeCount--;

    return minimumNode;
}

int SortedList::size() const {
    return nodeCount;
}

bool SortedList::isEmpty() const {
    return nodeCount == 0;
}

uint64_t SortedList::getComparisons() const {
    return comparisons;
}
