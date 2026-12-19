#ifndef HUFFMAN_TREE_H
#define HUFFMAN_TREE_H

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "HuffmanNode.h"

class BitReader;
class BitWriter;
class HashTable;
class MinHeap;

struct SymbolFrequency {
    std::string symbol;
    uint64_t frequency;
};

struct MergeRecord {
    std::string leftLabel;
    uint64_t leftFrequency;
    int leftOrder;
    std::string rightLabel;
    uint64_t rightFrequency;
    int rightOrder;
    uint64_t mergedFrequency;
    int mergedOrder;
};

struct HeapStep {
    std::string action;
    std::vector<std::string> arrayItems;
};

class HuffmanTree {
private:
    HuffmanNode* root;
    int leafCount;
    std::vector<std::string> codesByOrder;
    std::vector<std::string> byteCodes;

    void destroySubtree(HuffmanNode* node);
    void validateItems(const std::vector<SymbolFrequency>& items) const;
    HuffmanNode* mergeNodes(
        HuffmanNode* leftChild,
        HuffmanNode* rightChild,
        int mergedOrder,
        std::vector<MergeRecord>* mergeLog
    ) const;
    void finalizeTree(int totalLeaves);
    void buildCodeTable(const HuffmanNode* node, const std::string& currentCode);
    void printSubtreeSideways(const HuffmanNode* node, std::ostream& out, int depth, const std::string& branchTag) const;
    void writeNodeToBits(const HuffmanNode* node, BitWriter& writer, bool wordMode) const;
    HuffmanNode* readNodeFromBits(
        BitReader& reader,
        bool wordMode,
        int depth,
        int& nextInternalOrder,
        bool seenBytes[256],
        HashTable& seenWordSymbols,
        int& totalLeaves
    );

public:
    HuffmanTree();
    ~HuffmanTree();

    HuffmanTree(const HuffmanTree&) = delete;
    HuffmanTree& operator=(const HuffmanTree&) = delete;

    void clear();
    uint64_t buildWithHeap(
        const std::vector<SymbolFrequency>& items,
        std::vector<MergeRecord>* mergeLog = nullptr,
        std::vector<HeapStep>* stepLog = nullptr
    );
    uint64_t buildWithSortedList(const std::vector<SymbolFrequency>& items);
    void writeToBits(BitWriter& writer, bool wordMode) const;
    void readFromBits(BitReader& reader, bool wordMode);
    void generateCodeTable();

    const HuffmanNode* getRoot() const;
    int getLeafCount() const;
    bool isEmpty() const;

    const std::string& getCodeByOrder(int leafOrder) const;
    const std::string& getCodeByByte(uint8_t byteValue) const;
    void printSideways(std::ostream& out) const;

    static std::string formatSymbol(const std::string& symbol);
};

#endif
