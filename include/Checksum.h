#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <cstdint>
#include <vector>

uint32_t computeCrc32(const std::vector<uint8_t>& bytes);

#endif
