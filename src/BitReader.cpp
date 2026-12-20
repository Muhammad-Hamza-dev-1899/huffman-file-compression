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

    // Since bitIndex starts from 0, we shift by 7 to read the first bit.
    // For the last bit, bitIndex = 7, so we shift by 7 - 7 = 0.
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

void BitReader::alignToByte(const string& section) {
    if (bitIndex == 0) {
        return;
    }

    // All unused padding bits up to the next byte boundary must be 0.
    while (bitIndex > 0) {
        size_t offset = byteIndex;
        int paddingBit = readBit();
        if (paddingBit != 0) {
            throw runtime_error(
                "Damaged file: non-zero padding bit after " + section +
                " at byte offset " + to_string(offset) + "."
            );
        }
    }
}

bool BitReader::hasMoreBits() const {
    return byteIndex < data.size();
}

size_t BitReader::getBytePosition() const {
    return byteIndex;
}
