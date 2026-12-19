#include "HuffmanTree.h"
#include "MinHeap.h"
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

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

uint64_t HuffmanTree::buildWithHeap(const vector<SymbolFrequency>& items, vector<MergeRecord>* mergeLog) {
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

    clear();
    if (mergeLog != nullptr) {
        mergeLog->clear();
    }

    MinHeap heap;
    int nextOrder = 0;

    // We build inside a try block so that any exception cleans up every node
    // already placed in the heap without leaking memory.
    try {
        for (size_t i = 0; i < items.size(); i++) {
            HuffmanNode* leaf = new HuffmanNode(items[i].symbol, items[i].frequency, nextOrder);
            nextOrder++;
            heap.insert(leaf);
        }

        // Now we merge the two smallest nodes until only one root node remains.
        while (heap.size() > 1) {
            HuffmanNode* leftChild = heap.extractMin();
            HuffmanNode* rightChild = heap.extractMin();
            uint64_t combinedFrequency = leftChild->frequency + rightChild->frequency;
            int mergedOrder = nextOrder;
            nextOrder++;

            HuffmanNode* parentNode = new HuffmanNode(combinedFrequency, mergedOrder, leftChild, rightChild);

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

            heap.insert(parentNode);
        }

        root = heap.extractMin();
    } catch (...) {
        while (!heap.isEmpty()) {
            destroySubtree(heap.extractMin());
        }
        clear();
        throw;
    }

    leafCount = static_cast<int>(items.size());
    codesByOrder.assign(leafCount, "");
    byteCodes.assign(256, "");
    buildCodeTable(root, "");

    return heap.getComparisons();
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
