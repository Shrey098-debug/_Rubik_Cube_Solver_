// CornerPatternDB.h
// ============================================================================
// THE CORNER PATTERN DATABASE — THE MOST IMPORTANT PIECE
// ============================================================================
//
// This file is the reason the solver can handle deep scrambles. Let's explain
// the whole idea from scratch.
//
// ---------- THE PROBLEM ----------
//
// IDA* needs a heuristic: "how many moves does this cube need, at minimum?"
// Our old heuristic (counting misplaced stickers) was weak — it could only
// guarantee a lower bound of about 2 for a 7-move scramble. The solver still
// found the answer, but it explored millions of unnecessary nodes.
//
// ---------- THE IDEA ----------
//
// A Rubik's Cube has 8 corners. Each corner can be in any of the 8 slots and
// can be twisted into 3 orientations. If we ignore edges entirely and only
// look at where the 8 corners are and how they're twisted, we can compute:
//
//     Total corner configurations = 8! × 3^7 = 40320 × 2187 = 88,179,840
//
// Why 3^7 and not 3^8?  Because the last corner's orientation is determined
// by the other 7 (the sum of orientations must be 0 mod 3).
//
// Here's the key insight: we can run BFS from the SOLVED state across all
// 88 million corner configurations and record, for each one, the minimum
// number of moves needed to reach it. Since we're only tracking corners (not
// edges), many different full-cube states collapse to the same corner config,
// but the BFS over the corner-only state space is fast.
//
// Once built, this database is a PERFECT heuristic for corners: it tells you
// the exact minimum number of moves to solve all 8 corners. Since solving the
// full cube can only take MORE moves (you also need to fix edges), this value
// is always a safe lower bound → IDA* stays optimal.
//
// ---------- HOW WE INDEX INTO THE DATABASE ----------
//
// We need a function that takes a cube state and returns a single integer in
// the range [0, 88179839]. That integer is the index into our NibbleArray.
//
// The index is computed as:
//
//     index = permutation_rank × 2187 + orientation_number
//
// where:
//   - permutation_rank is the Lehmer-code rank of the 8-corner permutation
//     (a number 0..40319 that uniquely identifies which corners are where).
//   - orientation_number encodes the 7 orientation values (each 0, 1, or 2)
//     as a base-3 number (a number 0..2186).
//
// ---------- WHAT IS A LEHMER CODE? ----------
//
// The Lehmer code is a way to convert a permutation into a unique integer.
//
// Example: the permutation [2, 0, 3, 1] of 4 elements.
//
// Step 1: for each element, count how many SMALLER unseen elements are
//         to its right. That gives the Lehmer digits.
//
//   Position 0: element 2. Unseen smaller elements to the right: 0, 1 → 2 of them.
//               Lehmer digit = 2.
//   Position 1: element 0. Unseen smaller elements to the right: none.
//               Lehmer digit = 0.
//   Position 2: element 3. Unseen smaller elements to the right: 1.
//               Lehmer digit = 1.
//   Position 3: element 1. Lehmer digit = 0 (nothing to the right).
//
//   Lehmer code: [2, 0, 1, 0]
//
// Step 2: convert to a rank using the factorial number system:
//   rank = 2 × 3! + 0 × 2! + 1 × 1! + 0 × 0!
//        = 2 × 6  + 0 × 2  + 1 × 1  + 0 × 1
//        = 12 + 0 + 1 + 0 = 13
//
// So permutation [2,0,3,1] is the 13th permutation in lexicographic order.
// For 8 elements the rank ranges from 0 to 40319 (= 8! - 1).
//
// ---------- THE ORIENTATION NUMBER ----------
//
// Each of the first 7 corners has orientation 0, 1, or 2.
// We encode these as a base-3 number:
//
//   orientationNum = o0×3^6 + o1×3^5 + o2×3^4 + o3×3^3 + o4×3^2 + o5×3^1 + o6
//                  = o0×729 + o1×243 + o2×81 + o3×27 + o4×9 + o5×3 + o6
//
// This gives a number in range [0, 2186].
//
// ---------- BUILDING THE DATABASE ----------
//
// 1) Start with a solved CubeBitboard.
// 2) Compute its corner index → must be 0 (identity perm × zero orientations).
// 3) Set database[0] = 0 (solved state needs 0 moves).
// 4) BFS: for each state at depth d, try all 18 moves. If the resulting
//    corner index hasn't been visited yet, set database[newIndex] = d + 1.
// 5) Continue until all 88,179,840 entries are filled (depth ≤ 11).
//
// This BFS takes ~10 minutes on an M4 Mac and produces a ~44 MB file.
// Once generated, we never rebuild it — we load it from disk in ~1 second.
// ============================================================================

#ifndef CORNER_PATTERN_DB_H
#define CORNER_PATTERN_DB_H

#include "NibbleArray.h"
#include "../Cube/CubeBitboard.h"
#include <string>
#include <cstdint>

// Total number of distinct corner configurations.
// 8! = 40320 permutations × 3^7 = 2187 orientations = 88,179,840.
const uint32_t CORNER_DB_SIZE = 88179840;

class CornerPatternDB {
public:
    CornerPatternDB();

    // Compute the database index for a cube's current corner configuration.
    // This combines the Lehmer-code permutation rank with the orientation
    // number. Returns a value in [0, CORNER_DB_SIZE).
    uint32_t getDatabaseIndex(const CubeBitboard& cube) const;

    // Look up how many moves are needed to solve the corners of this cube.
    // Returns 0..11 for a valid entry, or 15 (0xF) if the entry was never set.
    uint8_t getNumMoves(const CubeBitboard& cube) const;

    // Set the move count for a specific database index. Returns true if the
    // entry was actually updated (new value is better than old).
    bool setNumMoves(uint32_t index, uint8_t numMoves);

    // Set the move count for a cube state (computes the index internally).
    bool setNumMoves(const CubeBitboard& cube, uint8_t numMoves);

    // How many entries have been filled so far.
    size_t getNumFilled() const { return numFilled; }

    // Are all entries filled?
    bool isFull() const { return numFilled >= CORNER_DB_SIZE; }

    // Save / load the database to / from a binary file.
    void saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);

private:
    NibbleArray database;     // the actual data: 88M nibbles ≈ 44 MB
    size_t numFilled;         // how many entries have been set

    // ---- Lehmer code internals ----

    // Precomputed factorials: factorials[i] = (7-i)! for the rank formula.
    uint32_t factorials[8];

    // Precomputed popcount table: how many 1-bits in numbers 0..255.
    // Used to quickly count "how many smaller elements have we already seen".
    uint32_t onesCount[256];

    // Compute the Lehmer rank of a permutation of 8 elements.
    uint32_t lehmerRank(const uint8_t perm[8]) const;
};

#endif
