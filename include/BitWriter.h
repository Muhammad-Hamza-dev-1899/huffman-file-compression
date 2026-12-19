#ifndef BIT_WRITER_H
#define BIT_WRITER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class BitWriter {
private:
    std::vector<uint8_t> buffer;
    uint8_t currentByte;
    int bitCount;

public:
    BitWriter();

    void writeBit(int bit);
    void writeBits(const std::string& bitString);
    void writeByte(uint8_t byteValue);
    void flush();

    const std::vector<uint8_t>& getBytes() const;
    std::size_t getTotalBits() const;
    void clear();
};

#endif
