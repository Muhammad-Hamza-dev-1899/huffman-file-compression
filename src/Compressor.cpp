#include "Compressor.h"
#include "BitReader.h"
#include "BitWriter.h"
#include "Checksum.h"
#include "HashTable.h"
#include "HuffmanTree.h"
#include "MinHeap.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#include <algorithm>
#include <random>
#else
#include <unistd.h>
#endif
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

using namespace std;

namespace {

const uint8_t MODE_STORED = 0;
const uint8_t MODE_BYTE = 1;
const uint8_t MODE_WORD = 2;
const size_t HEADER_SIZE = 17;

void rejectSameFile(const string& inputPath, const string& outputPath) {
    if (inputPath == outputPath) {
        throw invalid_argument("Input and output cannot be the same file: " + inputPath);
    }

    const auto input = filesystem::u8path(inputPath);
    const auto output = filesystem::u8path(outputPath);
    error_code ec;
    filesystem::path inCanonical = filesystem::weakly_canonical(input, ec);
    filesystem::path outCanonical = filesystem::weakly_canonical(output, ec);
    if (!ec && inCanonical == outCanonical) {
        throw invalid_argument("Input and output refer to the same file: " + outputPath);
    }

    if (filesystem::exists(output, ec) && filesystem::equivalent(input, output, ec)) {
        if (!ec) {
            throw invalid_argument("Input and output link to the same file: " + outputPath);
        }
    }
}

vector<uint8_t> readBinaryFile(const string& filePath) {
    const auto pathObj = filesystem::u8path(filePath);
    if (!filesystem::exists(pathObj)) {
        throw runtime_error("Input file does not exist: " + filePath);
    }
    if (filesystem::is_directory(pathObj)) {
        throw runtime_error("Input path is a directory, not a file: " + filePath);
    }

    ifstream inputFile(pathObj, ios::binary);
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

void writeBinaryFile(const string& filePath, const vector<uint8_t>& bytes) {
    const auto destination = filesystem::u8path(filePath);
    auto status = filesystem::symlink_status(destination);
    if (filesystem::exists(status)) {
#ifdef _WIN32
        const bool writable = _waccess(destination.c_str(), 2) == 0;
#else
        const bool writable = access(filePath.c_str(), W_OK) == 0;
#endif
        if (!filesystem::is_regular_file(status) || !writable) {
            throw runtime_error("Expected a writable regular output file: " + filePath);
        }
    }

    // Let's say our output file already contains 1000 bytes. If we open it with
    // ios::trunc, we lose all 1000 bytes even if our first write fails.
    // So we create a unique temporary file in the SAME directory for rename().
#ifdef _WIN32
    // CREATE_NEW prevents a collision from truncating someone else's file.
    random_device random;
    filesystem::path tempPath;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 32; ++attempt) {
        tempPath = destination.parent_path() / (L".huff-" + to_wstring(random()));
        file = CreateFileW(tempPath.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) break;
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_EXISTS) {
            throw system_error(error, system_category(), "Cannot create temporary file for " + filePath);
        }
    }
    if (file == INVALID_HANDLE_VALUE) {
        throw runtime_error("Cannot create unique temporary file for " + filePath);
    }

    try {
        size_t written = 0;
        while (written < bytes.size()) {
            const DWORD chunk = static_cast<DWORD>(min<size_t>(bytes.size() - written, 1 << 20));
            DWORD count = 0;
            if (!WriteFile(file, bytes.data() + written, chunk, &count, nullptr)) {
                const DWORD error = GetLastError();
                throw system_error(error, system_category(), "Cannot write " + filePath);
            }
            if (count == 0) throw runtime_error("Cannot write " + filePath);
            written += count;
        }
        const BOOL closed = CloseHandle(file);
        file = INVALID_HANDLE_VALUE;
        if (!closed) {
            const DWORD error = GetLastError();
            throw system_error(error, system_category(), "Cannot close " + filePath);
        }
        if (!MoveFileExW(tempPath.c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            const DWORD error = GetLastError();
            throw system_error(error, system_category(), "Cannot replace " + filePath);
        }
    } catch (...) {
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
        DeleteFileW(tempPath.c_str());
        throw;
    }
#else
    string tempPath = (destination.parent_path() / ".huff-XXXXXX").string();
    int fd = mkstemp(tempPath.data());
    if (fd == -1) {
        throw system_error(errno, generic_category(), "Cannot create temporary file for " + filePath);
    }

    try {
        size_t written = 0;
        while (written < bytes.size()) {
            // E.g. if write stores only 60 out of 100 bytes, we start again at index 60.
            ssize_t count = write(fd, bytes.data() + written, bytes.size() - written);
            if (count < 0 && errno == EINTR) {
                continue;
            }
            if (count <= 0) {
                throw system_error(count == 0 ? EIO : errno, generic_category(), "Cannot write " + filePath);
            }
            written += static_cast<size_t>(count);
        }

        // On Linux, even a failed close releases the descriptor. We mustn't close it twice.
        int result = close(fd);
        fd = -1;
        if (result != 0) {
            throw system_error(errno, generic_category(), "Cannot close " + filePath);
        }
        if (rename(tempPath.c_str(), filePath.c_str()) != 0) {
            throw system_error(errno, generic_category(), "Cannot replace " + filePath);
        }
    } catch (...) {
        if (fd != -1) {
            close(fd);
        }
        unlink(tempPath.c_str());
        throw;
    }
#endif
}

vector<uint8_t> buildHeader(uint8_t mode, uint64_t originalSize, uint32_t checksum) {
    vector<uint8_t> header;
    header.reserve(HEADER_SIZE);
    header.push_back('H');
    header.push_back('U');
    header.push_back('F');
    header.push_back('C');
    header.push_back(mode);

    // We write the 64-bit original size and 32-bit CRC-32 byte by byte in
    // little-endian order so the file format stays independent of host endianness.
    for (int i = 0; i < 8; i++) {
        uint8_t byteValue = static_cast<uint8_t>((originalSize >> (8 * i)) & 0xFFu);
        header.push_back(byteValue);
    }
    for (int i = 0; i < 4; i++) {
        uint8_t byteValue = static_cast<uint8_t>((checksum >> (8 * i)) & 0xFFu);
        header.push_back(byteValue);
    }
    return header;
}

string formatModeName(uint8_t mode) {
    if (mode == MODE_STORED) {
        return "stored unchanged (0)";
    }
    if (mode == MODE_BYTE) {
        return "byte Huffman (1)";
    }
    if (mode == MODE_WORD) {
        return "word Huffman (2)";
    }
    return "unknown (" + to_string(static_cast<int>(mode)) + ")";
}

bool isAsciiLetter(uint8_t byteValue) {
    return (byteValue >= 'A' && byteValue <= 'Z') || (byteValue >= 'a' && byteValue <= 'z');
}

string nextWordToken(const vector<uint8_t>& data, size_t& pos) {
    // Let's say our input is 'the cat '. We get 'the', ' ', 'cat' and ' '.
    // Since we want the exact same file back, we have to count both spaces as well.
    if (!isAsciiLetter(data[pos])) {
        string token(1, static_cast<char>(data[pos]));
        pos++;
        return token;
    }

    size_t start = pos;
    // Word-mode symbol lengths are stored in a single unsigned byte, so runs of
    // ASCII letters longer than 255 bytes are split into chunks of at most 255.
    size_t maxEnd = start + 255;
    if (maxEnd > data.size()) {
        maxEnd = data.size();
    }
    while (pos < maxEnd && isAsciiLetter(data[pos])) {
        pos++;
    }
    return string(
        data.begin() + static_cast<ptrdiff_t>(start),
        data.begin() + static_cast<ptrdiff_t>(pos)
    );
}

void printCompressSummary(uint64_t originalSize, size_t compressedSize, uint8_t mode) {
    cout << left << setw(16) << "Original size" << " : " << originalSize << " bytes\n";
    cout << left << setw(16) << "Compressed size" << " : " << compressedSize << " bytes\n";
    if (originalSize == 0) {
        cout << left << setw(16) << "Ratio" << " : n/a\n";
    } else {
        double ratio = (static_cast<double>(compressedSize) * 100.0) / static_cast<double>(originalSize);
        cout << left << setw(16) << "Ratio" << " : " << fixed << setprecision(2) << ratio << "%\n";
    }
    cout << left << setw(16) << "Mode" << " : " << formatModeName(mode) << '\n';
}

vector<SymbolFrequency> countByteFrequencies(const vector<uint8_t>& inputBytes) {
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
    return items;
}

vector<SymbolFrequency> countWordFrequencies(const vector<uint8_t>& inputBytes, HashTable& wordCounts) {
    size_t pos = 0;
    while (pos < inputBytes.size()) {
        string token = nextWordToken(inputBytes, pos);
        wordCounts.increment(token);
    }

    vector<SymbolFrequency> items;
    items.reserve(static_cast<size_t>(wordCounts.size()));
    for (int i = 0; i < wordCounts.size(); i++) {
        SymbolFrequency entry;
        entry.symbol = wordCounts.getKeyAt(i);
        entry.frequency = wordCounts.getCountAt(i);
        items.push_back(entry);
    }
    return items;
}

void encodeBytes(const vector<uint8_t>& inputBytes, const HuffmanTree& tree, BitWriter& writer) {
    for (size_t i = 0; i < inputBytes.size(); i++) {
        writer.writeBits(tree.getCodeByByte(inputBytes[i]));
    }
    writer.flush();
}

void encodeWords(
    const vector<uint8_t>& inputBytes,
    const HashTable& wordCounts,
    const HuffmanTree& tree,
    BitWriter& writer
) {
    size_t pos = 0;
    while (pos < inputBytes.size()) {
        string token = nextWordToken(inputBytes, pos);
        // E.g. if 'cat' was our third distinct token, its index is 2.
        // Now we use this same index to get its code, even if we resized the hash table.
        int order = wordCounts.getOrder(token);
        writer.writeBits(tree.getCodeByOrder(order));
    }
    writer.flush();
}

struct FileHeader {
    uint8_t mode;
    uint64_t originalSize;
    uint32_t checksum;
};

FileHeader parseHeader(const vector<uint8_t>& compressedBytes) {
    if (compressedBytes.size() < HEADER_SIZE) {
        throw runtime_error(
            "Damaged file: expected at least " + to_string(HEADER_SIZE) +
            " header bytes, got " + to_string(compressedBytes.size()) + "."
        );
    }

    if (compressedBytes[0] != 'H' || compressedBytes[1] != 'U' ||
        compressedBytes[2] != 'F' || compressedBytes[3] != 'C') {
        ostringstream sigHex;
        sigHex << hex << setfill('0')
               << setw(2) << static_cast<int>(compressedBytes[0]) << " "
               << setw(2) << static_cast<int>(compressedBytes[1]) << " "
               << setw(2) << static_cast<int>(compressedBytes[2]) << " "
               << setw(2) << static_cast<int>(compressedBytes[3]);
        throw runtime_error("Invalid file signature (expected HUFC, got bytes: " + sigHex.str() + ").");
    }

    uint8_t mode = compressedBytes[4];
    if (mode != MODE_STORED && mode != MODE_BYTE && mode != MODE_WORD) {
        throw runtime_error("Unknown compression mode: " + to_string(static_cast<int>(mode)) + ".");
    }

    FileHeader header;
    header.mode = mode;
    header.originalSize = 0;
    for (int i = 0; i < 8; i++) {
        header.originalSize |= (static_cast<uint64_t>(compressedBytes[5 + i]) << (8 * i));
    }

    header.checksum = 0;
    for (int i = 0; i < 4; i++) {
        header.checksum |= (static_cast<uint32_t>(compressedBytes[13 + i]) << (8 * i));
    }
    return header;
}

void appendSymbolBytes(vector<uint8_t>& outputBytes, const string& symbol, uint64_t originalSize) {
    if (outputBytes.size() + symbol.size() > originalSize) {
        throw runtime_error("Damaged file: decoded output exceeds stated original size.");
    }
    for (size_t i = 0; i < symbol.size(); i++) {
        outputBytes.push_back(static_cast<uint8_t>(symbol[i]));
    }
}

vector<uint8_t> decodeStoredPayload(const vector<uint8_t>& compressedBytes, uint64_t originalSize) {
    uint64_t payloadSize = static_cast<uint64_t>(compressedBytes.size() - HEADER_SIZE);
    if (payloadSize != originalSize) {
        throw runtime_error(
            "Damaged stored file: header states " + to_string(originalSize) +
            " bytes, but payload has " + to_string(payloadSize) + " bytes."
        );
    }
    return vector<uint8_t>(compressedBytes.begin() + HEADER_SIZE, compressedBytes.end());
}

vector<uint8_t> decodeHuffmanPayload(const vector<uint8_t>& compressedBytes, const FileHeader& header) {
    if (header.originalSize == 0) {
        throw runtime_error("Damaged file: compressed mode cannot have original size 0.");
    }

    vector<uint8_t> payload(compressedBytes.begin() + HEADER_SIZE, compressedBytes.end());
    BitReader reader(payload);

    HuffmanTree tree;
    tree.readFromBits(reader, header.mode == MODE_WORD);
    reader.alignToByte("Huffman tree");

    const HuffmanNode* root = tree.getRoot();
    if (root == nullptr) {
        throw runtime_error("Damaged file: decoded Huffman tree is empty.");
    }

    // We never call outputBytes.reserve(header.originalSize) because a damaged
    // header could claim an arbitrarily large size and trigger bad_alloc.
    vector<uint8_t> outputBytes;

    if (root->isLeaf()) {
        while (outputBytes.size() < header.originalSize) {
            int bit = reader.readBit();
            if (bit != 0) {
                throw runtime_error("Damaged file: unexpected 1 bit in single-symbol code stream.");
            }
            appendSymbolBytes(outputBytes, root->symbol, header.originalSize);
        }
    } else {
        while (outputBytes.size() < header.originalSize) {
            const HuffmanNode* currentNode = root;
            // Because Huffman codes are prefix-free and only leaves hold symbols,
            // reaching a leaf always marks the end of one complete codeword.
            while (!currentNode->isLeaf()) {
                int bit = reader.readBit();
                currentNode = (bit == 0) ? currentNode->left : currentNode->right;
            }
            appendSymbolBytes(outputBytes, currentNode->symbol, header.originalSize);
        }
    }

    reader.alignToByte("compressed data");
    if (reader.hasMoreBits()) {
        throw runtime_error(
            "Damaged file: extra trailing bytes after compressed data (" +
            to_string(payload.size() - reader.getBytePosition()) + " byte(s) remaining)."
        );
    }

    return outputBytes;
}

void printHeapStepsSection(const vector<HeapStep>& heapSteps, size_t distinctCount) {
    cout << "=== Heap Steps ===\n";
    if (distinctCount > 16) {
        cout << "Skipped (input has " << distinctCount
             << " distinct symbols; heap steps are shown for at most 16).\n";
        return;
    }

    for (size_t i = 0; i < heapSteps.size(); i++) {
        cout << left << setw(13) << heapSteps[i].action << "[";
        for (size_t j = 0; j < heapSteps[i].arrayItems.size(); j++) {
            if (j > 0) {
                cout << ", ";
            }
            cout << heapSteps[i].arrayItems[j];
        }
        cout << "]\n";
    }
}

vector<HuffmanNode*> selectTopTenWords(const HashTable& wordCounts) {
    const int TOP_LIMIT = 10;
    MinHeap topHeap;
    vector<HuffmanNode*> selected;
    // We can have at most 10 nodes. Let's reserve these slots before removing
    // any node from the heap so push_back won't have to allocate more memory.
    selected.reserve(TOP_LIMIT);

    try {
        for (int i = 0; i < wordCounts.size(); i++) {
            // MinHeap removes smaller order values first on frequency ties.
            // Storing -i as order makes later-appearing words smaller than earlier
            // ones, so the heap evicts later ties first and keeps earlier ones.
            HuffmanNode* candidate = new HuffmanNode(
                wordCounts.getKeyAt(i),
                wordCounts.getCountAt(i),
                -i
            );
            try {
                topHeap.insert(candidate);
            } catch (...) {
                delete candidate;
                throw;
            }
            if (topHeap.size() > TOP_LIMIT) {
                delete topHeap.extractMin();
            }
        }

        while (!topHeap.isEmpty()) {
            selected.push_back(topHeap.extractMin());
        }
    } catch (...) {
        while (!topHeap.isEmpty()) {
            delete topHeap.extractMin();
        }
        for (size_t i = 0; i < selected.size(); i++) {
            delete selected[i];
        }
        throw;
    }

    // Reverse in place so the highest-frequency (and earliest-appearing) word is first.
    size_t left = 0;
    size_t right = selected.size();
    while (left + 1 < right) {
        right--;
        HuffmanNode* temp = selected[left];
        selected[left] = selected[right];
        selected[right] = temp;
        left++;
    }

    return selected;
}

}

void Compressor::compressFile(const string& inputPath, const string& outputPath, bool wordMode) {
    vector<uint8_t> inputBytes = readBinaryFile(inputPath);
    rejectSameFile(inputPath, outputPath);

    uint64_t originalSize = static_cast<uint64_t>(inputBytes.size());
    uint32_t checksum = computeCrc32(inputBytes);
    size_t storedTotalSize = HEADER_SIZE + inputBytes.size();

    if (inputBytes.empty()) {
        vector<uint8_t> outputBytes = buildHeader(MODE_STORED, 0, checksum);
        writeBinaryFile(outputPath, outputBytes);
        printCompressSummary(originalSize, outputBytes.size(), MODE_STORED);
        return;
    }

    HuffmanTree tree;
    BitWriter treeWriter;
    BitWriter dataWriter;

    if (wordMode) {
        HashTable wordCounts;
        vector<SymbolFrequency> items = countWordFrequencies(inputBytes, wordCounts);
        tree.buildWithHeap(items);
        tree.writeToBits(treeWriter, true);
        treeWriter.flush();
        encodeWords(inputBytes, wordCounts, tree, dataWriter);
    } else {
        vector<SymbolFrequency> items = countByteFrequencies(inputBytes);
        tree.buildWithHeap(items);
        tree.writeToBits(treeWriter, false);
        treeWriter.flush();
        encodeBytes(inputBytes, tree, dataWriter);
    }

    const vector<uint8_t>& treeBytes = treeWriter.getBytes();
    const vector<uint8_t>& dataBytes = dataWriter.getBytes();
    // For 'abracadabra', we have 49 tree bits and 23 data bits.
    // Since we pad each part separately, we get 7 + 3 bytes, i.e. 10 bytes instead of 9.
    size_t huffmanTotalSize = HEADER_SIZE + treeBytes.size() + dataBytes.size();

    // If Huffman coding does not produce a strictly smaller file than storing
    // the raw bytes after the 17-byte header, we fall back to mode 0.
    if (huffmanTotalSize >= storedTotalSize) {
        vector<uint8_t> outputBytes = buildHeader(MODE_STORED, originalSize, checksum);
        outputBytes.insert(outputBytes.end(), inputBytes.begin(), inputBytes.end());
        writeBinaryFile(outputPath, outputBytes);
        printCompressSummary(originalSize, outputBytes.size(), MODE_STORED);
        return;
    }

    uint8_t activeMode = wordMode ? MODE_WORD : MODE_BYTE;
    vector<uint8_t> outputBytes = buildHeader(activeMode, originalSize, checksum);
    outputBytes.insert(outputBytes.end(), treeBytes.begin(), treeBytes.end());
    outputBytes.insert(outputBytes.end(), dataBytes.begin(), dataBytes.end());
    writeBinaryFile(outputPath, outputBytes);
    printCompressSummary(originalSize, outputBytes.size(), activeMode);
}

void Compressor::decompressFile(const string& inputPath, const string& outputPath) {
    vector<uint8_t> compressedBytes = readBinaryFile(inputPath);
    rejectSameFile(inputPath, outputPath);

    FileHeader header = parseHeader(compressedBytes);
    vector<uint8_t> outputBytes = (header.mode == MODE_STORED)
        ? decodeStoredPayload(compressedBytes, header.originalSize)
        : decodeHuffmanPayload(compressedBytes, header);

    uint32_t actualChecksum = computeCrc32(outputBytes);
    if (actualChecksum != header.checksum) {
        ostringstream err;
        err << "Damaged file: CRC-32 checksum mismatch (expected 0x"
            << hex << setw(8) << setfill('0') << header.checksum
            << ", got 0x" << setw(8) << setfill('0') << actualChecksum << ").";
        throw runtime_error(err.str());
    }

    // All decoding and checksum validation succeeded in memory, so only now do we
    // open and write the output file.
    writeBinaryFile(outputPath, outputBytes);

    cout << left << setw(16) << "Compressed size" << " : " << compressedBytes.size() << " bytes\n";
    cout << left << setw(16) << "Original size" << " : " << outputBytes.size() << " bytes\n";
    cout << left << setw(16) << "Mode" << " : " << formatModeName(header.mode) << '\n';
}

void Compressor::showFile(const string& inputPath, bool showSteps) {
    vector<uint8_t> inputBytes = readBinaryFile(inputPath);

    if (inputBytes.empty()) {
        cout << "=== Frequency Table ===\n";
        cout << "Input size      : 0 bytes (empty file)\n";
        return;
    }

    vector<SymbolFrequency> items = countByteFrequencies(inputBytes);

    HuffmanTree tree;
    vector<MergeRecord> merges;
    vector<HeapStep> heapSteps;
    if (showSteps && items.size() <= 16) {
        tree.buildWithHeap(items, &merges, &heapSteps);
    } else {
        tree.buildWithHeap(items, &merges);
    }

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

    if (showSteps) {
        printHeapStepsSection(heapSteps, items.size());
        cout << '\n';
    }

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

void Compressor::showWordsReport(const string& inputPath) {
    vector<uint8_t> inputBytes = readBinaryFile(inputPath);

    if (inputBytes.empty()) {
        cout << "=== Hash Table Report ===\n";
        cout << "Input size      : 0 bytes (empty file)\n";
        return;
    }

    HashTable wordCounts;
    vector<SymbolFrequency> items = countWordFrequencies(inputBytes, wordCounts);

    HuffmanTree tree;
    tree.buildWithHeap(items);

    cout << "=== Hash Table Report ===\n";
    cout << left << setw(16) << "Distinct words" << " : " << wordCounts.size() << '\n';
    cout << left << setw(16) << "Buckets" << " : " << wordCounts.getBucketCount() << '\n';
    cout << left << setw(16) << "Load factor" << " : " << fixed << setprecision(4) << wordCounts.loadFactor() << '\n';
    cout << left << setw(16) << "Buckets in use" << " : " << wordCounts.getBucketsInUse() << '\n';
    cout << left << setw(16) << "Longest chain" << " : " << wordCounts.getLongestChain() << '\n';
    cout << '\n';

    vector<HuffmanNode*> topWords = selectTopTenWords(wordCounts);
    cout << "=== Top 10 Words ===\n";
    try {
        for (size_t i = 0; i < topWords.size(); i++) {
            int appearanceIndex = -topWords[i]->order;
            string label = to_string(i + 1) + ". " + HuffmanTree::formatSymbol(topWords[i]->symbol);
            cout << left << setw(16) << label << " : "
                 << "freq=" << topWords[i]->frequency
                 << ", code=" << tree.getCodeByOrder(appearanceIndex) << '\n';
        }
    } catch (...) {
        for (size_t i = 0; i < topWords.size(); i++) {
            delete topWords[i];
        }
        throw;
    }

    for (size_t i = 0; i < topWords.size(); i++) {
        delete topWords[i];
    }
}
