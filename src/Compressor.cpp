#include "Compressor.h"
#include "HuffmanTree.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace std;

namespace {

vector<uint8_t> readBinaryFile(const string& filePath) {
    filesystem::path pathObj(filePath);
    if (!filesystem::exists(pathObj)) {
        throw runtime_error("Input file does not exist: " + filePath);
    }
    if (filesystem::is_directory(pathObj)) {
        throw runtime_error("Input path is a directory, not a file: " + filePath);
    }

    ifstream inputFile(filePath, ios::binary);
    if (!inputFile.is_open()) {
        throw runtime_error("Cannot open input file: " + filePath);
    }

    inputFile.seekg(0, ios::end);
    streamoff fileSize = inputFile.tellg();
    if (fileSize < 0) {
        throw runtime_error("Failed to determine size of input file: " + filePath);
    }
    inputFile.seekg(0, ios::beg);

    vector<uint8_t> bytes(static_cast<size_t>(fileSize));
    if (fileSize > 0) {
        inputFile.read(reinterpret_cast<char*>(bytes.data()), fileSize);
        if (!inputFile) {
            throw runtime_error("Failed to read input file completely: " + filePath);
        }
    }

    return bytes;
}

}

void Compressor::showFile(const string& inputPath) {
    vector<uint8_t> inputBytes = readBinaryFile(inputPath);

    if (inputBytes.empty()) {
        cout << "=== Frequency Table ===\n";
        cout << "Input size      : 0 bytes (empty file)\n";
        return;
    }

    // We count each byte using an unsigned char index into a 256-entry array
    // so byte values 128..255 never become negative indices.
    uint64_t frequencies[256] = {0};
    for (size_t i = 0; i < inputBytes.size(); i++) {
        unsigned char byteValue = static_cast<unsigned char>(inputBytes[i]);
        frequencies[byteValue]++;
    }

    // Leaves are created in increasing byte value (0..255) so tie-breaking
    // order stays deterministic across runs.
    vector<SymbolFrequency> items;
    for (int byteValue = 0; byteValue < 256; byteValue++) {
        if (frequencies[byteValue] > 0) {
            SymbolFrequency entry;
            entry.symbol.assign(1, static_cast<char>(byteValue));
            entry.frequency = frequencies[byteValue];
            items.push_back(entry);
        }
    }

    HuffmanTree tree;
    vector<MergeRecord> merges;
    tree.buildWithHeap(items, &merges);

    cout << "=== Frequency Table ===\n";
    for (size_t i = 0; i < items.size(); i++) {
        cout << left << setw(15) << HuffmanTree::formatSymbol(items[i].symbol)
             << " : " << items[i].frequency << '\n';
    }
    cout << '\n';

    cout << "=== Heap Merges ===\n";
    if (merges.empty()) {
        cout << "No merges (single distinct symbol).\n";
    } else {
        for (size_t i = 0; i < merges.size(); i++) {
            const MergeRecord& m = merges[i];
            string label = "Merge " + to_string(i + 1);
            cout << left << setw(15) << label << " : "
                 << m.leftLabel << " (" << m.leftFrequency << ", order " << m.leftOrder << ") + "
                 << m.rightLabel << " (" << m.rightFrequency << ", order " << m.rightOrder << ") -> "
                 << "#" << m.mergedOrder << " (" << m.mergedFrequency << ")\n";
        }
    }
    cout << '\n';

    cout << "=== Huffman Tree ===\n";
    tree.printSideways(cout);
    cout << '\n';

    cout << "=== Code Table ===\n";
    for (size_t i = 0; i < items.size(); i++) {
        uint8_t byteValue = static_cast<uint8_t>(items[i].symbol[0]);
        cout << left << setw(15) << HuffmanTree::formatSymbol(items[i].symbol)
             << " : " << tree.getCodeByByte(byteValue) << '\n';
    }
}
