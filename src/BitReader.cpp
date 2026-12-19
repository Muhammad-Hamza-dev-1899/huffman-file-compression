#include "BitReader.h"
#include <stdexcept>
#include <string>

using namespace std;

BitReader::BitReader(const vector<uint8_t>& inputBytes) {
    data = inputBytes;
    byteIndex = 0;
    bitIndex = 0;
}

int BitReader::readBit() {
    if (byteIndex >= data.size()) {
        throw runtime_error("Unexpected end of bit stream at byte offset " + to_string(byteIndex) + ".");
    }

    int bit = (data[byteIndex] >> (7 - bitIndex)) & 1;
    bitIndex++;
    if (bitIndex == 8) {
        bitIndex = 0;
        byteIndex++;
    }
    return bit;
}

uint8_t BitReader::readByte() {
    uint8_t value = 0;
    for (int i = 0; i < 8; i++) {
        int bit = readBit();
        value = static_cast<uint8_t>((value << 1) | bit);
    }
    return value;
}

void BitReader::alignToByte() {
    // If we are in the middle of a byte, we skip the remaining zero-padding
    // bits so the next read starts on a fresh byte boundary.
    if (bitIndex > 0) {
        bitIndex = 0;
        byteIndex++;
    }
}

bool BitReader::hasMoreBits() const {
    return byteIndex < data.size();
}

size_t BitReader::getBytePosition() const {
    return byteIndex;
}
