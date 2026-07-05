// CornerPatternDB.cpp
// Implementation of the corner pattern database indexing and I/O.
// The actual BFS that builds the database is in CornerDBBuilder.cpp.

#include "CornerPatternDB.h"
#include <fstream>
#include <stdexcept>
#include <bitset>

// ============================================================================
// Constructor — precompute the tables
// ============================================================================

CornerPatternDB::CornerPatternDB()
    : database(CORNER_DB_SIZE, 0xFF),   // all entries start as 0xF (15 = unvisited)
      numFilled(0) {

    // --- Precompute factorials ---
    // We need the "partial factorial" for the Lehmer rank.
    // For a full permutation of 8 elements, the Lehmer digit at position i is
    // multiplied by (7-i)! (which is also written as pick(7-i, 7-i) = (7-i)!).
    //
    // factorials[0] = 7! = 5040
    // factorials[1] = 6! = 720
    // factorials[2] = 5! = 120
    // factorials[3] = 4! = 24
    // factorials[4] = 3! = 6
    // factorials[5] = 2! = 2
    // factorials[6] = 1! = 1
    // factorials[7] = 0! = 1
    uint32_t f = 1;
    factorials[7] = 1;   // 0! = 1
    for (int i = 6; i >= 0; i--) {
        f *= (uint32_t)(7 - i);  // multiply by 1, 2, 3, ..., 7
        factorials[i] = f;
    }

    // --- Precompute ones-count (popcount) table ---
    // For each number 0..255, how many bits are set?
    // This is used in the Lehmer rank computation to efficiently count how
    // many "already seen" elements come before the current one.
    for (int i = 0; i < 256; i++) {
        onesCount[i] = (uint32_t)std::bitset<8>(i).count();
    }
}

// ============================================================================
// lehmerRank — convert a permutation of 8 elements to its rank
// ============================================================================
//
// This is the core mathematical operation. See the header for the full
// explanation of Lehmer codes.
//
// The key optimization (from the original project): instead of scanning left
// to compute "how many smaller unseen elements are to my right", we keep a
// bitset of "seen" elements and use popcount to figure out how many smaller
// elements have already been placed.
//
// Lehmer digit at position i = perm[i] - (number of elements < perm[i] that
//                                          we have already seen).
//
// Then: rank = sum of (lehmerDigit[i] * factorials[i]).

uint32_t CornerPatternDB::lehmerRank(const uint8_t perm[8]) const {
    // This bitset tracks which elements (0..7) we have seen so far.
    // We use a uint8_t since we only have 8 elements. Bit i is set when
    // element i has been "used up".
    uint8_t seen = 0;

    uint32_t rank = 0;

    for (int i = 0; i < 8; i++) {
        // Mark this element as seen.
        seen |= (1 << (7 - perm[i]));
        // The "seen" bits are stored in big-endian order (element 0 at bit 7)
        // so that when we right-shift past perm[i]'s bit position, the remaining
        // bits are exactly the seen elements that are SMALLER than perm[i].

        // How many elements < perm[i] have we already seen?
        // We shift 'seen' right by (8 - perm[i]) to keep only the bits for
        // elements 0..perm[i]-1, then count the ones.
        uint32_t numSmallerSeen = 0;
        if (perm[i] > 0) {
            numSmallerSeen = onesCount[ seen >> (8 - perm[i]) ];
        }

        // Lehmer digit = perm[i] - numSmallerSeen
        uint32_t lehmerDigit = perm[i] - numSmallerSeen;

        rank += lehmerDigit * factorials[i];
    }

    return rank;
}

// ============================================================================
// getDatabaseIndex — the combined index
// ============================================================================

uint32_t CornerPatternDB::getDatabaseIndex(const CubeBitboard& cube) const {
    // Step 1: Get the corner permutation (which cubie is in which slot).
    uint8_t perm[8];
    for (int i = 0; i < 8; i++) {
        perm[i] = cube.getCornerIndex(i);
    }

    // Step 2: Compute the Lehmer rank of this permutation.
    uint32_t rank = lehmerRank(perm);

    // Step 3: Compute the orientation number (base-3 encoding of 7 orientations).
    // We only need 7 because the 8th is determined by the constraint that the
    // sum of all 8 orientations must be 0 mod 3.
    //
    // orientationNum = o0*729 + o1*243 + o2*81 + o3*27 + o4*9 + o5*3 + o6
    //
    // These multipliers are just powers of 3: 3^6, 3^5, ..., 3^0.
    static const uint32_t pow3[7] = {729, 243, 81, 27, 9, 3, 1};
    uint32_t orientationNum = 0;
    for (int i = 0; i < 7; i++) {
        orientationNum += cube.getCornerOrientation(i) * pow3[i];
    }

    // Step 4: Combine. The total number of orientations is 3^7 = 2187.
    return rank * 2187 + orientationNum;
}

// ============================================================================
// getNumMoves / setNumMoves
// ============================================================================

uint8_t CornerPatternDB::getNumMoves(const CubeBitboard& cube) const {
    return database.get(getDatabaseIndex(cube));
}

bool CornerPatternDB::setNumMoves(uint32_t index, uint8_t numMoves) {
    uint8_t oldMoves = database.get(index);

    // If this entry was previously unvisited (0xF), count it as a new item.
    if (oldMoves == 0xF) {
        numFilled++;
    }

    // Only update if the new value is actually better (fewer moves).
    if (numMoves < oldMoves) {
        database.set(index, numMoves);
        return true;
    }
    return false;
}

bool CornerPatternDB::setNumMoves(const CubeBitboard& cube, uint8_t numMoves) {
    return setNumMoves(getDatabaseIndex(cube), numMoves);
}

// ============================================================================
// File I/O
// ============================================================================

void CornerPatternDB::saveToFile(const std::string& path) const {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("Could not open file for writing: " + path);
    }
    out.write(reinterpret_cast<const char*>(database.data()),
              (std::streamsize)database.storageSize());
    out.close();
}

bool CornerPatternDB::loadFromFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return false;

    // Check the file size matches.
    size_t fileSize = (size_t)in.tellg();
    if (fileSize != database.storageSize()) {
        in.close();
        return false;
    }

    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(database.data()),
            (std::streamsize)database.storageSize());
    in.close();

    numFilled = CORNER_DB_SIZE;   // assume all entries are valid after loading
    return true;
}
