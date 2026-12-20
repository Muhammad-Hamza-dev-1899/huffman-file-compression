#include "HuffmanTree.h"
#include "BitReader.h"
#include "BitWriter.h"
#include "HashTable.h"
#include "MinHeap.h"
#include "SortedList.h"
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

string describeHeapNode(const HuffmanNode* node) {
    if (node->isLeaf()) {
        return HuffmanTree::formatSymbol(node->symbol);
    }
    return "#" + to_string(node->order);
}

void recordHeapStep(const char* action, const HuffmanNode* node, const MinHeap& heap, vector<HeapStep>* stepLog) {
    if (stepLog == nullptr) {
        return;
    }

    HeapStep step;
    // Since we only need these strings for show --steps, we create them after checking stepLog.
    step.action = action + describeHeapNode(node);
    const vector<HuffmanNode*>& nodes = heap.getNodes();
    step.arrayItems.reserve(nodes.size());
    for (size_t i = 0; i < nodes.size(); i++) {
        step.arrayItems.push_back(describeHeapNode(nodes[i]) + ":" + to_string(nodes[i]->frequency));
    }
    stepLog->push_back(step);
}

}

HuffmanTree::HuffmanTree() {
    root = nullptr;
    leafCount = 0;
    byteCodes.assign(256, "");
}

HuffmanTree::~HuffmanTree() {
    clear();
}

void HuffmanTree::destroySubtree(HuffmanNode* node) {
    if (node == nullptr) {
        return;
    }
    destroySubtree(node->left);
    destroySubtree(node->right);
    delete node;
}

void HuffmanTree::clear() {
    destroySubtree(root);
    root = nullptr;
    leafCount = 0;
    codesByOrder.clear();
    byteCodes.assign(256, "");
}

void HuffmanTree::buildCodeTable(const HuffmanNode* node, const string& currentCode) {
    if (node == nullptr) {
        return;
    }

    if (node->isLeaf()) {
        // When there is only one distinct symbol, the root itself is a leaf, so
        // currentCode is empty and we assign the single-bit code "0".
        string assignedCode = currentCode.empty() ? "0" : currentCode;
        if (node->order >= 0 && node->order < static_cast<int>(codesByOrder.size())) {
            codesByOrder[node->order] = assignedCode;
        }
        if (node->symbol.size() == 1) {
            unsigned char byteValue = static_cast<unsigned char>(node->symbol[0]);
            byteCodes[byteValue] = assignedCode;
        }
        return;
    }

    // We always walk left with '0' and right with '1' in one preorder pass.
    buildCodeTable(node->left, currentCode + "0");
    buildCodeTable(node->right, currentCode + "1");
}

void HuffmanTree::validateItems(const vector<SymbolFrequency>& items) const {
    if (items.empty()) {
        throw invalid_argument("Cannot build HuffmanTree from an empty symbol list.");
    }

    for (size_t i = 0; i < items.size(); i++) {
        if (items[i].symbol.empty()) {
            throw invalid_argument("Cannot build HuffmanTree with an empty symbol at index " + to_string(i) + ".");
        }
        if (items[i].frequency == 0) {
            throw invalid_argument("Symbol frequency must be greater than 0 at index " + to_string(i) + ".");
        }
    }
}

HuffmanNode* HuffmanTree::mergeNodes(
    HuffmanNode* leftChild,
    HuffmanNode* rightChild,
    int mergedOrder,
    vector<MergeRecord>* mergeLog
) const {
    uint64_t combinedFrequency = leftChild->frequency + rightChild->frequency;

    // We record the merge before allocating the parent node so that if pushing
    // to mergeLog throws, the caller still cleans up leftChild and rightChild cleanly.
    if (mergeLog != nullptr) {
        MergeRecord record;
        record.leftLabel = leftChild->isLeaf()
            ? formatSymbol(leftChild->symbol)
            : ("#" + to_string(leftChild->order));
        record.leftFrequency = leftChild->frequency;
        record.leftOrder = leftChild->order;
        record.rightLabel = rightChild->isLeaf()
            ? formatSymbol(rightChild->symbol)
            : ("#" + to_string(rightChild->order));
        record.rightFrequency = rightChild->frequency;
        record.rightOrder = rightChild->order;
        record.mergedFrequency = combinedFrequency;
        record.mergedOrder = mergedOrder;
        mergeLog->push_back(record);
    }

    return new HuffmanNode(combinedFrequency, mergedOrder, leftChild, rightChild);
}

void HuffmanTree::finalizeTree(int totalLeaves) {
    leafCount = totalLeaves;
    codesByOrder.assign(leafCount, "");
    byteCodes.assign(256, "");
    buildCodeTable(root, "");
}

void HuffmanTree::generateCodeTable() {
    if (root == nullptr) {
        throw runtime_error("Cannot generate code table for an empty HuffmanTree.");
    }
    finalizeTree(leafCount);
}

uint64_t HuffmanTree::buildWithHeap(
    const vector<SymbolFrequency>& items,
    vector<MergeRecord>* mergeLog,
    vector<HeapStep>* stepLog
) {
    validateItems(items);

    clear();
    if (mergeLog != nullptr) {
        mergeLog->clear();
    }
    if (stepLog != nullptr) {
        stepLog->clear();
    }

    MinHeap heap;
    int nextOrder = 0;

    // We build inside a try block so that any exception cleans up every node
    // already placed in the heap without leaking memory.
    try {
        for (size_t i = 0; i < items.size(); i++) {
            HuffmanNode* leaf = new HuffmanNode(items[i].symbol, items[i].frequency, nextOrder);
            nextOrder++;
            try {
                heap.insert(leaf);
            } catch (...) {
                delete leaf;
                throw;
            }
            recordHeapStep("insert ", leaf, heap, stepLog);
        }

        // We take the two smallest nodes from the heap because they belong at the
        // deepest unused level of the tree, giving rare symbols the longest codes.
        // The first extracted node becomes the left child (bit 0) and the second
        // becomes the right child (bit 1) so ties stay deterministic across runs.
        // E.g. if we start with 5 leaves, after each merge we have 4, 3, 2 and finally 1 node in the heap.
        // So for k leaves, we have to perform exactly k - 1 merges.
        while (heap.size() > 1) {
            HuffmanNode* leftChild = heap.extractMin();
            HuffmanNode* rightChild = nullptr;
            HuffmanNode* parentNode = nullptr;
            try {
                // We have already removed leftChild. If saving this step fails,
                // we have to delete it ourselves since the heap no longer has it.
                recordHeapStep("extract ", leftChild, heap, stepLog);
                rightChild = heap.extractMin();
                recordHeapStep("extract ", rightChild, heap, stepLog);
                parentNode = mergeNodes(leftChild, rightChild, nextOrder, mergeLog);
                nextOrder++;
                heap.insert(parentNode);
            } catch (...) {
                if (parentNode != nullptr) {
                    // parentNode owns both children, so destroying it frees all three once.
                    destroySubtree(parentNode);
                } else {
                    destroySubtree(leftChild);
                    destroySubtree(rightChild);
                }
                throw;
            }
            // Now the heap contains parentNode. If saving the step fails here,
            // the outer catch will delete the parent and both children exactly once.
            recordHeapStep("insert ", parentNode, heap, stepLog);
        }

        root = heap.extractMin();
        recordHeapStep("extract ", root, heap, stepLog);
    } catch (...) {
        while (!heap.isEmpty()) {
            destroySubtree(heap.extractMin());
        }
        clear();
        throw;
    }

    finalizeTree(static_cast<int>(items.size()));
    return heap.getComparisons();
}

uint64_t HuffmanTree::buildWithSortedList(const vector<SymbolFrequency>& items) {
    validateItems(items);
    clear();

    SortedList sortedQueue;
    int nextOrder = 0;

    try {
        for (size_t i = 0; i < items.size(); i++) {
            HuffmanNode* leaf = new HuffmanNode(items[i].symbol, items[i].frequency, nextOrder);
            nextOrder++;
            try {
                sortedQueue.insert(leaf);
            } catch (...) {
                delete leaf;
                throw;
            }
        }

        while (sortedQueue.size() > 1) {
            HuffmanNode* leftChild = sortedQueue.extractMin();
            HuffmanNode* rightChild = nullptr;
            HuffmanNode* parentNode = nullptr;
            try {
                rightChild = sortedQueue.extractMin();
                parentNode = mergeNodes(leftChild, rightChild, nextOrder, nullptr);
                nextOrder++;
                sortedQueue.insert(parentNode);
            } catch (...) {
                if (parentNode != nullptr) {
                    destroySubtree(parentNode);
                } else {
                    destroySubtree(leftChild);
                    destroySubtree(rightChild);
                }
                throw;
            }
        }

        root = sortedQueue.extractMin();
    } catch (...) {
        while (!sortedQueue.isEmpty()) {
            destroySubtree(sortedQueue.extractMin());
        }
        clear();
        throw;
    }

    finalizeTree(static_cast<int>(items.size()));
    return sortedQueue.getComparisons();
}

const HuffmanNode* HuffmanTree::getRoot() const {
    return root;
}

int HuffmanTree::getLeafCount() const {
    return leafCount;
}

bool HuffmanTree::isEmpty() const {
    return root == nullptr;
}

const string& HuffmanTree::getCodeByOrder(int leafOrder) const {
    if (leafOrder < 0 || leafOrder >= static_cast<int>(codesByOrder.size())) {
        throw out_of_range("Leaf order out of range: " + to_string(leafOrder));
    }
    return codesByOrder[leafOrder];
}

const string& HuffmanTree::getCodeByByte(uint8_t byteValue) const {
    if (byteCodes[byteValue].empty()) {
        throw out_of_range("No Huffman code exists for byte value " + to_string(static_cast<int>(byteValue)));
    }
    return byteCodes[byteValue];
}

void HuffmanTree::printSubtreeSideways(const HuffmanNode* node, ostream& out, int depth, const string& branchTag) const {
    if (node == nullptr) {
        return;
    }

    // We print the right subtree first so the tree reads naturally when tilted
    // 90 degrees counter-clockwise on screen.
    printSubtreeSideways(node->right, out, depth + 1, "1-- ");

    for (int i = 0; i < depth; i++) {
        out << "    ";
    }
    out << branchTag;
    if (node->isLeaf()) {
        out << formatSymbol(node->symbol) << " : " << node->frequency;
    } else {
        out << "[" << node->frequency << "]";
    }
    out << '\n';

    printSubtreeSideways(node->left, out, depth + 1, "0-- ");
}

void HuffmanTree::printSideways(ostream& out) const {
    if (root == nullptr) {
        out << "(empty tree)\n";
        return;
    }
    printSubtreeSideways(root, out, 0, "");
}

void HuffmanTree::writeNodeToBits(const HuffmanNode* node, BitWriter& writer, bool wordMode) const {
    if (node->isLeaf()) {
        writer.writeBit(1);
        if (wordMode) {
            if (node->symbol.empty() || node->symbol.size() > 255) {
                throw runtime_error("Word-mode symbol length out of range (1..255): " + to_string(node->symbol.size()));
            }
            writer.writeByte(static_cast<uint8_t>(node->symbol.size()));
            for (size_t i = 0; i < node->symbol.size(); i++) {
                writer.writeByte(static_cast<uint8_t>(node->symbol[i]));
            }
        } else {
            writer.writeByte(static_cast<uint8_t>(node->symbol[0]));
        }
        return;
    }

    writer.writeBit(0);
    writeNodeToBits(node->left, writer, wordMode);
    writeNodeToBits(node->right, writer, wordMode);
}

void HuffmanTree::writeToBits(BitWriter& writer, bool wordMode) const {
    if (root == nullptr) {
        throw runtime_error("Cannot serialize an empty HuffmanTree.");
    }
    writeNodeToBits(root, writer, wordMode);
}

HuffmanNode* HuffmanTree::readNodeFromBits(
    BitReader& reader,
    bool wordMode,
    int depth,
    int& nextInternalOrder,
    bool seenBytes[256],
    HashTable& seenWordSymbols,
    int& totalLeaves
) {
    // Reaching depth d in a Huffman tree requires at least F(d + 2) total
    // frequency, and F(94) > 2^64 - 1, so no valid 64-bit input exceeds depth 92.
    const int MAX_TREE_DEPTH = 92;
    if (depth > MAX_TREE_DEPTH) {
        throw runtime_error("Damaged file: Huffman tree depth exceeds limit (" + to_string(MAX_TREE_DEPTH) + ").");
    }

    int nodeTypeBit = reader.readBit();
    if (nodeTypeBit == 1) {
        string symbol;
        if (wordMode) {
            uint8_t symbolLength = reader.readByte();
            if (symbolLength == 0) {
                throw runtime_error("Damaged file: zero-length symbol in Huffman tree.");
            }
            symbol.resize(symbolLength);
            for (int i = 0; i < static_cast<int>(symbolLength); i++) {
                symbol[i] = static_cast<char>(reader.readByte());
            }
            if (seenWordSymbols.contains(symbol)) {
                throw runtime_error("Damaged file: duplicate symbol in word-mode Huffman tree.");
            }
            seenWordSymbols.increment(symbol);
        } else {
            uint8_t byteValue = reader.readByte();
            if (seenBytes[byteValue]) {
                throw runtime_error("Damaged file: duplicate byte symbol in Huffman tree (" + to_string(static_cast<int>(byteValue)) + ").");
            }
            seenBytes[byteValue] = true;
            symbol.assign(1, static_cast<char>(byteValue));
        }

        int leafOrder = totalLeaves;
        totalLeaves++;
        return new HuffmanNode(symbol, 0, leafOrder);
    }

    HuffmanNode* leftChild = readNodeFromBits(reader, wordMode, depth + 1, nextInternalOrder, seenBytes, seenWordSymbols, totalLeaves);
    HuffmanNode* rightChild = nullptr;
    try {
        rightChild = readNodeFromBits(reader, wordMode, depth + 1, nextInternalOrder, seenBytes, seenWordSymbols, totalLeaves);
        int internalOrder = nextInternalOrder;
        nextInternalOrder++;
        return new HuffmanNode(0, internalOrder, leftChild, rightChild);
    } catch (...) {
        destroySubtree(leftChild);
        destroySubtree(rightChild);
        throw;
    }
}

void HuffmanTree::readFromBits(BitReader& reader, bool wordMode) {
    clear();

    bool seenBytes[256] = {false};
    HashTable seenWordSymbols;
    int totalLeaves = 0;
    int nextInternalOrder = 0;

    root = readNodeFromBits(reader, wordMode, 0, nextInternalOrder, seenBytes, seenWordSymbols, totalLeaves);
    // The decoder walks the tree directly and never needs the code table, so we
    // leave codesByOrder and byteCodes empty here to avoid wasted memory.
    leafCount = totalLeaves;
}

string HuffmanTree::formatSymbol(const string& symbol) {
    if (symbol.size() == 1) {
        unsigned char byteValue = static_cast<unsigned char>(symbol[0]);
        if (byteValue >= 32 && byteValue <= 126) {
            return string("'") + static_cast<char>(byteValue) + "'";
        }
        ostringstream hexStream;
        hexStream << "0x" << hex << setw(2) << setfill('0') << static_cast<int>(byteValue);
        return hexStream.str();
    }

    ostringstream out;
    out << '"';
    for (size_t i = 0; i < symbol.size(); i++) {
        unsigned char byteValue = static_cast<unsigned char>(symbol[i]);
        if (byteValue >= 32 && byteValue <= 126) {
            out << static_cast<char>(byteValue);
        } else {
            out << "\\x" << hex << setw(2) << setfill('0') << static_cast<int>(byteValue);
        }
    }
    out << '"';
    return out.str();
}
