#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "BitReader.h"
#include "BitWriter.h"
#include "Checksum.h"

using namespace std;

void testBitPackingAndZeroPadding() {
    cout << "=== Bit Packing and Zero Padding ===\n";
    BitWriter writer;
    // We write 11 bits: 10110011 101 -> bytes 0xB3 and 0xA0 after zero padding.
    writer.writeBits("10110011101");
    assert(writer.getTotalBits() == 11);
    writer.flush();

    const vector<uint8_t>& packed = writer.getBytes();
    assert(packed.size() == 2);
    assert(packed[0] == 0xB3);
    assert(packed[1] == 0xA0);

    BitReader reader(packed);
    string expected = "10110011101";
    for (size_t i = 0; i < expected.size(); i++) {
        int bit = reader.readBit();
        assert(bit == (expected[i] - '0'));
    }

    // The remaining 5 padding bits in byte 1 must all be zero.
    for (int i = 0; i < 5; i++) {
        assert(reader.readBit() == 0);
    }
    assert(!reader.hasMoreBits());

    cout << "Packed bytes    : 2 (0xB3, 0xA0)\n";
    cout << "Status          : passed\n\n";
}

void testUnalignedBytesAndAlignment() {
    cout << "=== Unaligned Bytes and Byte Alignment ===\n";
    BitWriter writer;
    writer.writeBit(0);
    writer.writeBit(1);
    writer.writeByte(0x61); // 'a' = 01100001
    writer.flush();

    // Bits: 0 1 011000 | 01 000000 -> 0x58, 0x40
    const vector<uint8_t>& treeBytes = writer.getBytes();
    assert(treeBytes.size() == 2);
    assert(treeBytes[0] == 0x58);
    assert(treeBytes[1] == 0x40);

    // Now we append a second flushed section simulating tree + data.
    BitWriter dataWriter;
    dataWriter.writeBits("01101110"); // 0x6E
    dataWriter.flush();

    vector<uint8_t> combined = treeBytes;
    combined.insert(combined.end(), dataWriter.getBytes().begin(), dataWriter.getBytes().end());

    BitReader reader(combined);
    assert(reader.readBit() == 0);
    assert(reader.readBit() == 1);
    assert(reader.readByte() == 0x61);
    reader.alignToByte();
    assert(reader.getBytePosition() == 2);
    assert(reader.readByte() == 0x6E);
    assert(!reader.hasMoreBits());

    cout << "Aligned offset  : 2\n";
    cout << "Status          : passed\n\n";
}

void testReadPastEndAndInvalidBitThrows() {
    cout << "=== BitReader End-of-Stream and Bad Bit Checks ===\n";
    BitWriter writer;

    bool threwBadBit = false;
    try {
        writer.writeBit(2);
    } catch (const exception& e) {
        threwBadBit = true;
        cout << "Bad bit error   : " << e.what() << '\n';
    }
    assert(threwBadBit);

    bool threwBadChar = false;
    try {
        writer.writeBits("01x");
    } catch (const exception& e) {
        threwBadChar = true;
        cout << "Bad char error  : " << e.what() << '\n';
    }
    assert(threwBadChar);

    BitReader emptyReader({});
    bool threwEmptyRead = false;
    try {
        emptyReader.readBit();
    } catch (const exception& e) {
        threwEmptyRead = true;
        cout << "Empty read err  : " << e.what() << '\n';
    }
    assert(threwEmptyRead);

    BitReader shortReader({0xFF});
    assert(shortReader.readBit() == 1);
    bool threwTruncatedByte = false;
    try {
        shortReader.readByte();
    } catch (const exception& e) {
        threwTruncatedByte = true;
        cout << "Short byte err  : " << e.what() << '\n';
    }
    assert(threwTruncatedByte);

    BitReader badPadReader({0x81});
    assert(badPadReader.readBit() == 1);
    bool threwBadPadding = false;
    try {
        badPadReader.alignToByte("test section");
    } catch (const exception& e) {
        threwBadPadding = true;
        cout << "Bad pad error   : " << e.what() << '\n';
    }
    assert(threwBadPadding);

    cout << "Status          : passed\n\n";
}

void testCrc32Values() {
    cout << "=== CRC-32 Check Values ===\n";
    vector<uint8_t> empty;
    assert(computeCrc32(empty) == 0U);

    string digits = "123456789";
    vector<uint8_t> digitBytes(digits.begin(), digits.end());
    uint32_t crcDigits = computeCrc32(digitBytes);
    assert(crcDigits == 0xCBF43926U);

    string abra = "abracadabra";
    vector<uint8_t> abraBytes(abra.begin(), abra.end());
    uint32_t crcAbra = computeCrc32(abraBytes);
    assert(crcAbra == 0x17EAF9B7U);

    cout << "CRC empty       : 0\n";
    cout << "CRC 123456789   : 0x" << hex << uppercase << crcDigits << dec << '\n';
    cout << "CRC abracadabra : 0x" << hex << uppercase << crcAbra << dec << '\n';
    cout << "Status          : passed\n\n";
}

int main() {
    testBitPackingAndZeroPadding();
    testUnalignedBytesAndAlignment();
    testReadPastEndAndInvalidBitThrows();
    testCrc32Values();
    return 0;
}
