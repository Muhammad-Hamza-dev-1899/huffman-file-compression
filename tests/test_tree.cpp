#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "BitReader.h"
#include "BitWriter.h"
#include "HuffmanTree.h"

using namespace std;

bool isPrefix(const string& candidate, const string& fullCode) {
    if (candidate.size() > fullCode.size()) {
        return false;
    }
    return fullCode.compare(0, candidate.size(), candidate) == 0;
}

void assertPrefixFree(const vector<string>& codes) {
    for (size_t i = 0; i < codes.size(); i++) {
        assert(!codes[i].empty());
        for (size_t j = 0; j < codes.size(); j++) {
            if (i != j) {
                assert(!isPrefix(codes[i], codes[j]));
            }
        }
    }
}

void testAbracadabraTree() {
    cout << "=== Abracadabra Tree and Codes ===\n";
    vector<SymbolFrequency> items = {
        {"a", 5},
        {"b", 2},
        {"c", 1},
        {"d", 1},
        {"r", 2}
    };

    HuffmanTree tree;
    vector<MergeRecord> merges;
    tree.buildWithHeap(items, &merges);

    assert(tree.getLeafCount() == 5);
    assert(merges.size() == 4);
    assert(tree.getRoot() != nullptr);
    assert(tree.getRoot()->frequency == 11);

    assert(tree.getCodeByByte('a') == "0");
    assert(tree.getCodeByByte('c') == "100");
    assert(tree.getCodeByByte('d') == "101");
    assert(tree.getCodeByByte('b') == "110");
    assert(tree.getCodeByByte('r') == "111");

    vector<string> codes;
    for (int i = 0; i < tree.getLeafCount(); i++) {
        codes.push_back(tree.getCodeByOrder(i));
    }
    assertPrefixFree(codes);

    cout << "Codes matched   : a=0, c=100, d=101, b=110, r=111\n";
    cout << "Status          : passed\n\n";
}

void testSingleSymbolTree() {
    cout << "=== Single Symbol Tree ===\n";
    vector<SymbolFrequency> items = {{"a", 1000}};
    HuffmanTree tree;
    tree.buildWithHeap(items);

    assert(tree.getRoot() != nullptr);
    assert(tree.getRoot()->isLeaf());
    assert(tree.getCodeByByte('a') == "0");
    assert(tree.getCodeByOrder(0) == "0");

    cout << "Single code     : " << tree.getCodeByByte('a') << '\n';
    cout << "Status          : passed\n\n";
}

void testEntropyAndPrefixFree() {
    cout << "=== Entropy Bound and Prefix-Free Property ===\n";
    vector<SymbolFrequency> items;
    uint64_t total = 0;

    // We build a skewed 256-symbol distribution so code lengths span many depths.
    for (int byteValue = 0; byteValue < 256; byteValue++) {
        uint64_t freq = static_cast<uint64_t>((byteValue % 17) + 1) * static_cast<uint64_t>((byteValue / 16) + 1);
        SymbolFrequency entry;
        entry.symbol.assign(1, static_cast<char>(byteValue));
        entry.frequency = freq;
        items.push_back(entry);
        total += freq;
    }

    HuffmanTree tree;
    tree.buildWithHeap(items);

    vector<string> codes;
    double entropy = 0.0;
    double averageLength = 0.0;

    for (size_t i = 0; i < items.size(); i++) {
        const string& code = tree.getCodeByOrder(static_cast<int>(i));
        codes.push_back(code);
        double probability = static_cast<double>(items[i].frequency) / static_cast<double>(total);
        entropy -= probability * log2(probability);
        averageLength += probability * static_cast<double>(code.size());
    }

    assertPrefixFree(codes);
    assert(averageLength >= entropy - 1e-9);
    assert(averageLength < entropy + 1.0);

    cout << "Entropy (bits)  : " << entropy << '\n';
    cout << "Avg code length : " << averageLength << '\n';
    cout << "Status          : passed\n\n";
}

void testErrorAndFormattingCases() {
    cout << "=== Tree Errors and Unprintable Byte Formatting ===\n";
    HuffmanTree tree;

    bool threwEmpty = false;
    try {
        tree.buildWithHeap({});
    } catch (const exception& e) {
        threwEmpty = true;
        cout << "Empty error     : " << e.what() << '\n';
    }
    assert(threwEmpty);

    bool threwZeroFreq = false;
    try {
        tree.buildWithHeap({{"x", 0}});
    } catch (const exception& e) {
        threwZeroFreq = true;
        cout << "Zero freq error : " << e.what() << '\n';
    }
    assert(threwZeroFreq);

    assert(HuffmanTree::formatSymbol(string(1, '\0')) == "0x00");
    assert(HuffmanTree::formatSymbol(string(1, '\n')) == "0x0a");
    assert(HuffmanTree::formatSymbol(string(1, static_cast<char>(0xff))) == "0xff");
    assert(HuffmanTree::formatSymbol(" ") == "' '");
    assert(HuffmanTree::formatSymbol("a") == "'a'");

    cout << "Status          : passed\n\n";
}

void testTreeSerializationRoundTrip() {
    cout << "=== Tree Serialization Round-Trip ===\n";
    vector<SymbolFrequency> items = {
        {"a", 5},
        {"b", 2},
        {"c", 1},
        {"d", 1},
        {"r", 2}
    };

    HuffmanTree original;
    original.buildWithHeap(items);

    BitWriter writer;
    original.writeToBits(writer, false);
    writer.flush();

    const vector<uint8_t>& bytes = writer.getBytes();
    assert(bytes.size() == 7);
    uint8_t expectedBytes[] = {0x58, 0x4b, 0x1d, 0x91, 0x62, 0xb9, 0x00};
    for (size_t i = 0; i < 7; i++) {
        assert(bytes[i] == expectedBytes[i]);
    }

    BitReader reader(bytes);
    HuffmanTree decoded;
    decoded.readFromBits(reader, false);
    decoded.generateCodeTable();

    assert(decoded.getLeafCount() == 5);
    assert(decoded.getCodeByByte('a') == "0");
    assert(decoded.getCodeByByte('c') == "100");
    assert(decoded.getCodeByByte('d') == "101");
    assert(decoded.getCodeByByte('b') == "110");
    assert(decoded.getCodeByByte('r') == "111");

    // Verify a tree deeper than 92 throws cleanly without leaking memory.
    BitWriter deepWriter;
    for (int i = 0; i < 93; i++) {
        deepWriter.writeBit(0);
    }
    deepWriter.writeBit(1);
    deepWriter.writeByte('a');
    deepWriter.flush();

    BitReader deepReader(deepWriter.getBytes());
    HuffmanTree deepTree;
    bool threwDeep = false;
    try {
        deepTree.readFromBits(deepReader, false);
    } catch (const exception& e) {
        threwDeep = true;
        cout << "Deep tree error : " << e.what() << '\n';
    }
    assert(threwDeep);
    assert(deepTree.isEmpty());

    // Verify truncated tree throws cleanly without leaking memory.
    vector<uint8_t> truncated(bytes.begin(), bytes.begin() + 4);
    BitReader shortReader(truncated);
    HuffmanTree badTree;
    bool threwTruncated = false;
    try {
        badTree.readFromBits(shortReader, false);
    } catch (const exception& e) {
        threwTruncated = true;
        cout << "Truncated error : " << e.what() << '\n';
    }
    assert(threwTruncated);
    assert(badTree.isEmpty());

    // Verify duplicate word symbol throws cleanly.
    BitWriter dupWordWriter;
    dupWordWriter.writeBit(0); // root internal
    dupWordWriter.writeBit(1);
    dupWordWriter.writeByte(2);
    dupWordWriter.writeByte('h');
    dupWordWriter.writeByte('i');
    dupWordWriter.writeBit(1);
    dupWordWriter.writeByte(2);
    dupWordWriter.writeByte('h');
    dupWordWriter.writeByte('i');
    dupWordWriter.flush();

    BitReader dupReader(dupWordWriter.getBytes());
    HuffmanTree dupTree;
    bool threwDupWord = false;
    try {
        dupTree.readFromBits(dupReader, true);
    } catch (const exception& e) {
        threwDupWord = true;
        cout << "Dup word error  : " << e.what() << '\n';
    }
    assert(threwDupWord);
    assert(dupTree.isEmpty());

    cout << "Serialized bytes: 7 (exact hex match)\n";
    cout << "Status          : passed\n\n";
}

void testHeapStepsLog() {
    cout << "=== Heap Steps Array Trace ===\n";
    vector<SymbolFrequency> items = {
        {"a", 5},
        {"b", 2},
        {"c", 1},
        {"d", 1},
        {"r", 2}
    };

    HuffmanTree tree;
    vector<MergeRecord> merges;
    vector<HeapStep> steps;
    tree.buildWithHeap(items, &merges, &steps);

    assert(steps.size() == 18);
    assert(steps[0].action == "insert 'a'");
    assert(steps[0].arrayItems == vector<string>{"'a':5"});
    assert(steps[4].action == "insert 'r'");
    assert(steps[4].arrayItems == (vector<string>{"'c':1", "'d':1", "'b':2", "'a':5", "'r':2"}));
    assert(steps[5].action == "extract 'c'");
    assert(steps[5].arrayItems == (vector<string>{"'d':1", "'r':2", "'b':2", "'a':5"}));
    assert(steps[7].action == "insert #5");
    assert(steps[7].arrayItems == (vector<string>{"'b':2", "'r':2", "'a':5", "#5:2"}));
    assert(steps[16].action == "insert #8");
    assert(steps[16].arrayItems == vector<string>{"#8:11"});
    assert(steps[17].action == "extract #8");
    assert(steps[17].arrayItems.empty());

    cout << "Steps recorded  : " << steps.size() << '\n';
    cout << "Status          : passed\n\n";
}

int main() {
    testAbracadabraTree();
    testSingleSymbolTree();
    testEntropyAndPrefixFree();
    testErrorAndFormattingCases();
    testTreeSerializationRoundTrip();
    testHeapStepsLog();
    return 0;
}
