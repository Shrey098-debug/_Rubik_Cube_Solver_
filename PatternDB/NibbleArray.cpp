// NibbleArray.cpp

#include "NibbleArray.h"
#include <algorithm>

NibbleArray::NibbleArray(size_t count, uint8_t initVal)
    : count(count), bytes(count / 2 + 1, initVal) {
    // count/2 + 1 bytes is enough: each byte holds 2 entries.
    // The +1 handles the case when count is odd.
}

uint8_t NibbleArray::get(size_t pos) const {
    // Which byte in the vector holds this entry?
    size_t byteIndex = pos / 2;

    uint8_t byte = bytes[byteIndex];

    if (pos % 2 == 0) {
        // Even position → stored in the HIGH nibble (bits 7..4).
        return byte >> 4;
    } else {
        // Odd position → stored in the LOW nibble (bits 3..0).
        return byte & 0x0F;
    }
}

void NibbleArray::set(size_t pos, uint8_t val) {
    size_t byteIndex = pos / 2;

    uint8_t current = bytes[byteIndex];

    if (pos % 2 == 0) {
        // Clear the high nibble, then write val into it.
        // (current & 0x0F) keeps the low nibble untouched.
        // (val << 4)        puts val into the high nibble.
        bytes[byteIndex] = (current & 0x0F) | (uint8_t)(val << 4);
    } else {
        // Clear the low nibble, then write val into it.
        // (current & 0xF0) keeps the high nibble untouched.
        // (val & 0x0F)      ensures only 4 bits are used.
        bytes[byteIndex] = (current & 0xF0) | (val & 0x0F);
    }
}

void NibbleArray::reset(uint8_t initVal) {
    std::fill(bytes.begin(), bytes.end(), initVal);
}
