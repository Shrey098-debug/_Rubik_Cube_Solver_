// CubeBitboard.h
// ============================================================================
// THE BITBOARD REPRESENTATION — WHY IT EXISTS
// ============================================================================
//
// In Cube3D we stored each sticker as a full 'char' (8 bits). A char can hold
// 256 values, but we only have 6 colors — we are wasting ~5 bits per sticker.
//
// The bitboard representation takes this waste seriously:
//
//   Each face is one uint64_t  (a 64-bit unsigned integer).
//   Each face has 8 non-center stickers (the center never changes).
//   Each sticker gets 8 bits inside that uint64_t.
//   We only use 1 bit out of those 8 to mark which color it is.
//
// Layout inside one uint64_t (64 bits = 8 slots of 8 bits each):
//
//    Bit positions:  63..56  55..48  47..40  39..32  31..24  23..16  15..8  7..0
//    Sticker index:    7       6       5       4       3       2       1     0
//
// Sticker numbering on one face (looking straight at that face):
//
//       0   1   2
//       7  [C]  3       [C] = center (not stored, always face's own color)
//       6   5   4
//
// So sticker 0 = top-left, going clockwise.
//
// Each sticker's 8-bit slot contains a SINGLE set bit that encodes the color:
//
//     bit 0 set  (0x01)  →  WHITE   (Color 0)
//     bit 1 set  (0x02)  →  GREEN   (Color 1)
//     bit 2 set  (0x04)  →  RED     (Color 2)
//     bit 3 set  (0x08)  →  BLUE    (Color 3)
//     bit 4 set  (0x10)  →  ORANGE  (Color 4)
//     bit 5 set  (0x20)  →  YELLOW  (Color 5)
//
// WHY IS THIS FASTER?
//
// 1) Rotating a face clockwise means shifting the stickers by 2 positions in
//    the circular numbering 0→1→2→3→4→5→6→7→0. Since each sticker takes 8
//    bits, that's a shift of 16 bits. A single uint64 shift + OR replaces the
//    entire 3x3 copy-and-rotate loop from Cube3D. One CPU instruction instead
//    of 9 reads + 9 writes.
//
// 2) Comparing two cubes means comparing 6 uint64s (6 integer comparisons)
//    instead of 54 character comparisons.
//
// 3) Hashing a cube is XOR of 6 uint64s — trivially fast, no string
//    construction.
//
// 4) Checking isSolved() is also 6 integer comparisons.
//
// The tradeoff: the move code is harder to read because it's all bitmasks.
// That's why we have Cube3D for learning and CubeBitboard for speed.
// ============================================================================

#ifndef CUBE_BITBOARD_H
#define CUBE_BITBOARD_H

#include "CubeCommon.h"
#include <cstdint>
#include <string>

class CubeBitboard {
public:
    // 6 faces, each stored as one 64-bit integer.
    uint64_t bitboard[6];

    // Build a solved cube.
    CubeBitboard();

    Color getColor(Face face, int row, int col) const;
    bool  isSolved() const;
    void  applyMove(Move m);
    void  undoMove(Move m);
    void  print() const;

    bool operator==(const CubeBitboard& other) const;

    // Hash for use in unordered containers. XOR of the 6 bitboards.
    size_t hash() const;

    // --- Corner extraction (needed by the Pattern Database) ---

    // Get the "corner index" of corner slot i (0..7).
    // This is a number 0..7 identifying WHICH corner cubie sits in slot i.
    // Encoding: bit2 = W/Y choice, bit1 = R/O choice, bit0 = B/G choice.
    uint8_t getCornerIndex(int slot) const;

    // Get the orientation (0, 1, or 2) of the corner in slot i.
    uint8_t getCornerOrientation(int slot) const;

    // 18 face-turn methods
    void moveU();  void moveUPrime();  void moveU2();
    void moveD();  void moveDPrime();  void moveD2();
    void moveL();  void moveLPrime();  void moveL2();
    void moveR();  void moveRPrime();  void moveR2();
    void moveF();  void moveFPrime();  void moveF2();
    void moveB();  void moveBPrime();  void moveB2();

private:
    // What each face's bitboard looks like in the solved state.
    // Set once in the constructor, used for isSolved().
    uint64_t solvedConfig[6];

    // Rotate the stickers of face[faceIndex] clockwise by 90 degrees.
    // This is just a 16-bit circular shift of the 64-bit integer.
    void rotateFace(int faceIndex);

    // Copy 3 sticker-slots from one face to another.
    // "Copy stickers at positions s2_a, s2_b, s2_c of face[src]
    //  into positions s1_a, s1_b, s1_c of face[dst]."
    void rotateSide(int dst, int s1_a, int s1_b, int s1_c,
                    int src, int s2_a, int s2_b, int s2_c);

    // The mapping from (row, col) to sticker index 0..7 (center=8).
    // Matches the original project's clockwise numbering.
    static const int STICKER_INDEX[3][3];

    // Bitmask helpers.
    static const uint64_t MASK_8;    // lowest 8 bits set
    static const uint64_t MASK_24;   // lowest 24 bits set

    // Helper: read the 3-letter color string of a corner slot.
    std::string cornerColorString(int slot) const;
};

// Hash functor for use in std::unordered_map<CubeBitboard, ..., BitboardHash>.
struct BitboardHash {
    size_t operator()(const CubeBitboard& c) const { return c.hash(); }
};

#endif
