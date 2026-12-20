#include "BitWriter.h"
#include <stdexcept>

using namespace std;

BitWriter::BitWriter() {
    currentByte = 0;
    bitCount = 0;
}

void BitWriter::writeBit(int bit) {
    if (bit != 0 && bit != 1) {
        throw invalid_argument("Bit value must be 0 or 1, got " + to_string(bit) + ".");
    }

    // We pack bits most significant bit first, so the first bit written to a
    // byte sits at bit position 7 and the eighth sits at position 0.
    if (bit == 1) {
        currentByte = static_cast<uint8_t>(currentByte | (1u << (7 - bitCount)));
    }
    bitCount++;

    if (bitCount == 8) {
        buffer.push_back(currentByte);
        currentByte = 0;
        bitCount = 0;
    }
}

void BitWriter::writeBits(const string& bitString) {
    for (size_t i = 0; i < bitString.size(); i++) {
        char ch = bitString[i];
        if (ch == '0') {
            writeBit(0);
        } else if (ch == '1') {
            writeBit(1);
        } else {
            throw invalid_argument(
                string("Invalid bit character '") + ch + "' at index " + to_string(i) + "."
            );
        }
    }
}

void BitWriter::writeByte(uint8_t byteValue) {
    // We emit the byte from bit 7 down to bit 0 so partial-byte alignment
    // works identically to individual bit writes.
    for (int shift = 7; shift >= 0; shift--) {
        int bit = (byteValue >> shift) & 1;
        writeBit(bit);
    }
}

void BitWriter::flush() {
    // E.g. if we have written only 101, we still have to store this last byte (10100000).
    if (bitCount > 0) {
        // Remaining lower bits in currentByte were initialized to 0, so pushing
        // currentByte pads the trailing bits with zeros automatically.
        buffer.push_back(currentByte);
        currentByte = 0;
        bitCount = 0;
    }
}

const vector<uint8_t>& BitWriter::getBytes() const {
    return buffer;
}

size_t BitWriter::getTotalBits() const {
    return buffer.size() * 8 + static_cast<size_t>(bitCount);
}

void BitWriter::clear() {
    buffer.clear();
    currentByte = 0;
    bitCount = 0;
}
