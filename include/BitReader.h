#ifndef BIT_READER_H
#define BIT_READER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class BitReader {
private:
    std::vector<uint8_t> data;
    std::size_t byteIndex;
    int bitIndex;

public:
    explicit BitReader(const std::vector<uint8_t>& inputBytes);

    int readBit();
    uint8_t readByte();
    void alignToByte(const std::string& section = "bit stream");
    bool hasMoreBits() const;
    std::size_t getBytePosition() const;
};

#endif
