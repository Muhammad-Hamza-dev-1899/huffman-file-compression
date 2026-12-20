#include "Checksum.h"

using namespace std;

uint32_t computeCrc32(const vector<uint8_t>& bytes) {
    if (bytes.empty()) {
        return 0;
    }

    const uint32_t POLYNOMIAL = 0xEDB88320U;
    uint32_t crc = 0xFFFFFFFFU;

    // We process each byte bit by bit with the reflected polynomial 0xEDB88320
    // instead of keeping a lookup table.
    for (size_t i = 0; i < bytes.size(); i++) {
        // Now we process all 8 bits of the current byte, even if the byte itself is 0.
        crc ^= static_cast<uint32_t>(bytes[i]);
        for (int bit = 0; bit < 8; bit++) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1) ^ POLYNOMIAL;
            } else {
                crc >>= 1;
            }
        }
    }

    return crc ^ 0xFFFFFFFFU;
}
