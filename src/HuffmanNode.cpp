#include "HuffmanNode.h"

using namespace std;

HuffmanNode::HuffmanNode(const string& nodeSymbol, uint64_t nodeFrequency, int nodeOrder) {
    symbol = nodeSymbol;
    frequency = nodeFrequency;
    order = nodeOrder;
    left = nullptr;
    right = nullptr;
}

HuffmanNode::HuffmanNode(uint64_t nodeFrequency, int nodeOrder, HuffmanNode* leftChild, HuffmanNode* rightChild) {
    symbol = "";
    frequency = nodeFrequency;
    order = nodeOrder;
    left = leftChild;
    right = rightChild;
}

bool HuffmanNode::isLeaf() const {
    return left == nullptr && right == nullptr;
}
