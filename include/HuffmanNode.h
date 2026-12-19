#ifndef HUFFMAN_NODE_H
#define HUFFMAN_NODE_H

#include <cstdint>
#include <string>

struct HuffmanNode {
    std::string symbol;
    uint64_t frequency;
    int order;
    HuffmanNode* left;
    HuffmanNode* right;

    HuffmanNode(const std::string& nodeSymbol, uint64_t nodeFrequency, int nodeOrder);
    HuffmanNode(uint64_t nodeFrequency, int nodeOrder, HuffmanNode* leftChild, HuffmanNode* rightChild);
    bool isLeaf() const;
};

#endif
