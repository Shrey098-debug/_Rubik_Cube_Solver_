// NibbleArray.h
// ============================================================================
// WHAT IS A NIBBLE ARRAY?
// ============================================================================
//
// A "nibble" is 4 bits (half a byte). A NibbleArray stores N values, each
// between 0 and 15, packed two per byte. This halves the memory compared to
// using a full byte per value.
//
// Why do we need this?
//
// The Corner Pattern Database has 88,179,840 entries (see CornerPatternDB.h
// for why). Each entry is a "number of moves" value (0 through about 11).
// That fits in 4 bits (0..15). If we used one byte per entry, the database
// would be ~88 MB. With nibble packing, it's ~44 MB.
//
// HOW THE PACKING WORKS:
//
// Byte layout:   [ high nibble | low nibble ]
//                 [ entry at even index | entry at odd index ]
//
//   byte[i/2] stores entry[i] in its high nibble (if i is even)
//                             or its low  nibble (if i is odd).
//
// To read entry at position pos:
//   byte_index = pos / 2
//   if pos is even → return upper 4 bits  → (byte >> 4)
//   if pos is odd  → return lower 4 bits  → (byte & 0x0F)
//
// To write value val at position pos:
//   if pos is even → clear upper 4 bits, write val << 4
//   if pos is odd  → clear lower 4 bits, write val & 0x0F
// ============================================================================

#ifndef NIBBLE_ARRAY_H
#define NIBBLE_ARRAY_H

#include <cstdint>
#include <cstddef>
#include <vector>

class NibbleArray {
public:
    // Create an array that can hold 'count' nibble values, all initialized to
    // initVal (default 0xFF = 15 in each nibble = "unvisited" marker).
    NibbleArray(size_t count, uint8_t initVal = 0xFF);

    // Read the 4-bit value at position pos.
    uint8_t get(size_t pos) const;

    // Write a 4-bit value at position pos. Only the low 4 bits of val are used.
    void set(size_t pos, uint8_t val);

    // Raw pointer to the underlying byte array (for file I/O).
    uint8_t*       data()       { return bytes.data(); }
    const uint8_t* data() const { return bytes.data(); }

    // Number of bytes in the backing store.
    size_t storageSize() const { return bytes.size(); }

    // Set every byte to initVal (resets the entire array).
    void reset(uint8_t initVal = 0xFF);

private:
    size_t count;                 // number of nibble entries
    std::vector<uint8_t> bytes;   // packed storage, count/2 + 1 bytes
};

#endif
