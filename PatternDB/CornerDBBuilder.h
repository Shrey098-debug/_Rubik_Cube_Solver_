// CornerDBBuilder.h
// ============================================================================
// THE BUILDER — BFS OVER 88 MILLION STATES
// ============================================================================
//
// This module runs the one-time BFS that populates the corner pattern database.
// Starting from a solved CubeBitboard, it applies all 18 moves level by level,
// recording the depth (number of moves from solved) for each new corner
// configuration it encounters.
//
// We use CubeBitboard (not Cube3D) for the BFS because:
//   1) It's faster to copy (6 uint64s vs. 54 chars)
//   2) It's faster to apply moves (bitwise ops vs. array swaps)
//   3) It's faster to hash (XOR vs. string construction)
//
// The BFS reaches depth 11 (all corner configs can be solved in ≤ 11 moves).
// At peak, the BFS queue holds millions of CubeBitboard states.
//
// The original project truncated the BFS at depth 8 to save time. We go all
// the way to completion but print progress so you can see how many entries are
// filled at each depth.
//
// After the BFS finishes, the database is saved to a binary file (~44 MB).
// On subsequent runs, we just load the file — building is done once.
// ============================================================================

#ifndef CORNER_DB_BUILDER_H
#define CORNER_DB_BUILDER_H

#include "CornerPatternDB.h"
#include <string>

class CornerDBBuilder {
public:
    // Build the database using BFS and save it to filePath.
    // If maxDepth > 0, stop early at that depth (useful for testing).
    // Returns true on success.
    static bool buildAndSave(const std::string& filePath, int maxDepth = 20);
};

#endif
