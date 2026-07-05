// CubeBitboard.cpp
// Implementation of the bitboard cube. See CubeBitboard.h for the big picture.

#include "CubeBitboard.h"
#include <iostream>

// ============================================================================
// Static constants
// ============================================================================

// Sticker numbering on one face:
//    0  1  2
//    7 [C] 3       [C] = center = index 8
//    6  5  4
const int CubeBitboard::STICKER_INDEX[3][3] = {
    {0, 1, 2},
    {7, 8, 3},   // 8 = center (special-cased in getColor)
    {6, 5, 4}
};

const uint64_t CubeBitboard::MASK_8  = 0xFF;            // lowest 8 bits
const uint64_t CubeBitboard::MASK_24 = 0xFFFFFF;        // lowest 24 bits

// ============================================================================
// Constructor — builds a solved cube
// ============================================================================

CubeBitboard::CubeBitboard() {
    // For each face, each of the 8 non-center stickers gets a single bit set
    // in its 8-bit slot. The bit position encodes the color (see header).
    //
    //   Face 0 (UP)    → color WHITE  → bit 0 → value 0x01 in each slot
    //   Face 1 (LEFT)  → color GREEN  → bit 1 → value 0x02 in each slot
    //   Face 2 (FRONT) → color RED    → bit 2 → value 0x04 in each slot
    //   ...and so on.
    //
    // We place the same value in all 8 sticker-slots by OR-ing it shifted by
    // 0, 8, 16, 24, 32, 40, 48, 56 bits.

    for (int face = 0; face < 6; face++) {
        uint64_t colorBit = (uint64_t)1 << face;   // 0x01, 0x02, 0x04, 0x08, 0x10, 0x20
        bitboard[face] = 0;
        for (int slot = 0; slot < 8; slot++) {
            bitboard[face] |= colorBit << (8 * slot);
        }
        solvedConfig[face] = bitboard[face];
    }
}

// ============================================================================
// getColor — extract one sticker's color
// ============================================================================

Color CubeBitboard::getColor(Face face, int row, int col) const {
    int idx = STICKER_INDEX[row][col];

    // The center sticker (index 8) is not stored — it's always the face color.
    if (idx == 8) return (Color)(int)face;

    // Extract the 8-bit slot for this sticker.
    uint64_t slot = (bitboard[(int)face] >> (8 * idx)) & MASK_8;

    // Find which bit is set: bit 0 → WHITE, bit 1 → GREEN, ...
    // We just count how many right-shifts it takes to reach zero.
    int bitPos = 0;
    while (slot > 1) {       // >1 because when slot==1 the bit is at position 0
        slot >>= 1;
        bitPos++;
    }
    return (Color)bitPos;
}

// ============================================================================
// isSolved — compare 6 integers
// ============================================================================

bool CubeBitboard::isSolved() const {
    for (int i = 0; i < 6; i++) {
        if (bitboard[i] != solvedConfig[i]) return false;
    }
    return true;
}

bool CubeBitboard::operator==(const CubeBitboard& other) const {
    for (int i = 0; i < 6; i++) {
        if (bitboard[i] != other.bitboard[i]) return false;
    }
    return true;
}

size_t CubeBitboard::hash() const {
    // XOR of all 6 bitboards. Fast and gives decent distribution.
    uint64_t h = bitboard[0];
    for (int i = 1; i < 6; i++) h ^= bitboard[i];
    return (size_t)h;
}

// ============================================================================
// rotateFace — the magic one-liner
// ============================================================================
//
// The 8 stickers are stored in clockwise order: 0 1 2 3 4 5 6 7.
// A 90° clockwise rotation moves each sticker 2 positions forward:
//     0→2, 1→3, 2→4, ..., 6→0, 7→1
//
// In terms of bits: each sticker occupies 8 bits, so moving 2 sticker
// positions = 16 bits. We shift left by 16, and the bits that overflow
// past bit 63 wrap around to the low end.
//
// In C++: wrapping shift = (x << 16) | (x >> 48).
// But the original uses (x << 16) | (x >> 48):
//   - (x >> 48) keeps the top 2 stickers (originally at positions 6,7)
//   - (x << 16) moves the other 6 stickers up by 2 slots
// Then OR combines them.

void CubeBitboard::rotateFace(int faceIndex) {
    uint64_t side = bitboard[faceIndex];
    // The top 16 bits (stickers 6 and 7) wrap to the bottom.
    uint64_t overflow = side >> (8 * 6);   // shift right 48 bits
    // Everything else moves up by 16 bits (2 sticker slots).
    bitboard[faceIndex] = (side << 16) | overflow;
}

// ============================================================================
// rotateSide — copy 3 sticker-slots between faces
// ============================================================================
//
// When we do a face turn, 3 stickers from each of 4 neighboring faces cycle.
// This helper copies 3 slots from face[src] to face[dst].
//
// Parameters: dst face index, 3 destination slot indices,
//             src face index, 3 source slot indices.

void CubeBitboard::rotateSide(int dst, int s1_a, int s1_b, int s1_c,
                              int src, int s2_a, int s2_b, int s2_c) {
    // Extract the 3 color values from the source face.
    uint64_t clr_a = (bitboard[src] & (MASK_8 << (8 * s2_a))) >> (8 * s2_a);
    uint64_t clr_b = (bitboard[src] & (MASK_8 << (8 * s2_b))) >> (8 * s2_b);
    uint64_t clr_c = (bitboard[src] & (MASK_8 << (8 * s2_c))) >> (8 * s2_c);

    // Clear the destination slots and write the new values.
    bitboard[dst] = (bitboard[dst] & ~(MASK_8 << (8 * s1_a))) | (clr_a << (8 * s1_a));
    bitboard[dst] = (bitboard[dst] & ~(MASK_8 << (8 * s1_b))) | (clr_b << (8 * s1_b));
    bitboard[dst] = (bitboard[dst] & ~(MASK_8 << (8 * s1_c))) | (clr_c << (8 * s1_c));
}

// ============================================================================
// The 6 basic face turns
// ============================================================================
// Each move: (1) rotate the face, (2) cycle 4 strips of 3 stickers.
//
// The strip-cycling works like this for U:
//   The top 3 stickers of FRONT, RIGHT, BACK, LEFT form a ring.
//   We cycle: FRONT→LEFT, RIGHT→FRONT, BACK→RIGHT, LEFT→BACK.
//
// For U specifically, all 4 strips happen to be at the same slot positions
// (0, 1, 2 — the top row in the clockwise numbering), so we can do a
// simpler 24-bit swap. Other moves need the rotateSide helper because the
// sticker indices differ per face.
// ============================================================================

void CubeBitboard::moveU() {
    rotateFace(UP);

    // The top strip of FRONT, RIGHT, BACK, LEFT is stickers 0, 1, 2 on each
    // face — the lowest 24 bits (3 slots × 8 bits).
    // Cycle: FRONT←RIGHT←BACK←LEFT←FRONT
    uint64_t temp = bitboard[FRONT] & MASK_24;
    bitboard[FRONT] = (bitboard[FRONT] & ~MASK_24) | (bitboard[RIGHT] & MASK_24);
    bitboard[RIGHT] = (bitboard[RIGHT] & ~MASK_24) | (bitboard[BACK]  & MASK_24);
    bitboard[BACK]  = (bitboard[BACK]  & ~MASK_24) | (bitboard[LEFT]  & MASK_24);
    bitboard[LEFT]  = (bitboard[LEFT]  & ~MASK_24) | temp;
}
void CubeBitboard::moveUPrime() { moveU(); moveU(); moveU(); }
void CubeBitboard::moveU2()     { moveU(); moveU(); }

void CubeBitboard::moveD() {
    rotateFace(DOWN);

    // Bottom strip = stickers 4, 5, 6 on each side face.
    // Cycle: FRONT←LEFT←BACK←RIGHT←FRONT
    uint64_t clr1 = (bitboard[FRONT] & (MASK_8 << 32)) >> 32;
    uint64_t clr2 = (bitboard[FRONT] & (MASK_8 << 40)) >> 40;
    uint64_t clr3 = (bitboard[FRONT] & (MASK_8 << 48)) >> 48;

    rotateSide(FRONT, 4, 5, 6, LEFT,  4, 5, 6);
    rotateSide(LEFT,  4, 5, 6, BACK,  4, 5, 6);
    rotateSide(BACK,  4, 5, 6, RIGHT, 4, 5, 6);

    bitboard[RIGHT] = (bitboard[RIGHT] & ~(MASK_8 << 32)) | (clr1 << 32);
    bitboard[RIGHT] = (bitboard[RIGHT] & ~(MASK_8 << 40)) | (clr2 << 40);
    bitboard[RIGHT] = (bitboard[RIGHT] & ~(MASK_8 << 48)) | (clr3 << 48);
}
void CubeBitboard::moveDPrime() { moveD(); moveD(); moveD(); }
void CubeBitboard::moveD2()     { moveD(); moveD(); }

void CubeBitboard::moveL() {
    rotateFace(LEFT);
    // Stickers involved per face:
    //   FRONT: 0, 7, 6     UP: 0, 7, 6     BACK: 4, 3, 2     DOWN: 0, 7, 6
    // Cycle: FRONT←UP←BACK(reversed)←DOWN←FRONT
    uint64_t clr1 = (bitboard[FRONT] & (MASK_8 << (8*0))) >> (8*0);
    uint64_t clr2 = (bitboard[FRONT] & (MASK_8 << (8*6))) >> (8*6);
    uint64_t clr3 = (bitboard[FRONT] & (MASK_8 << (8*7))) >> (8*7);

    rotateSide(FRONT, 0, 7, 6, UP,   0, 7, 6);
    rotateSide(UP,    0, 7, 6, BACK, 4, 3, 2);
    rotateSide(BACK,  4, 3, 2, DOWN, 0, 7, 6);

    bitboard[DOWN] = (bitboard[DOWN] & ~(MASK_8 << (8*0))) | (clr1 << (8*0));
    bitboard[DOWN] = (bitboard[DOWN] & ~(MASK_8 << (8*6))) | (clr2 << (8*6));
    bitboard[DOWN] = (bitboard[DOWN] & ~(MASK_8 << (8*7))) | (clr3 << (8*7));
}
void CubeBitboard::moveLPrime() { moveL(); moveL(); moveL(); }
void CubeBitboard::moveL2()     { moveL(); moveL(); }

void CubeBitboard::moveR() {
    rotateFace(RIGHT);
    // Stickers (derived from Cube3D::moveR):
    //   UP: 4,3,2     FRONT: 4,3,2     DOWN: 4,3,2     BACK: 0,7,6
    // Cycle: UP←FRONT←DOWN←BACK(reversed)←UP
    uint64_t clr1 = (bitboard[UP] & (MASK_8 << (8*2))) >> (8*2);
    uint64_t clr2 = (bitboard[UP] & (MASK_8 << (8*3))) >> (8*3);
    uint64_t clr3 = (bitboard[UP] & (MASK_8 << (8*4))) >> (8*4);

    rotateSide(UP,   2, 3, 4, FRONT, 2, 3, 4);
    rotateSide(FRONT,2, 3, 4, DOWN,  2, 3, 4);
    rotateSide(DOWN, 2, 3, 4, BACK,  6, 7, 0);

    bitboard[BACK] = (bitboard[BACK] & ~(MASK_8 << (8*6))) | (clr1 << (8*6));
    bitboard[BACK] = (bitboard[BACK] & ~(MASK_8 << (8*7))) | (clr2 << (8*7));
    bitboard[BACK] = (bitboard[BACK] & ~(MASK_8 << (8*0))) | (clr3 << (8*0));
}
void CubeBitboard::moveRPrime() { moveR(); moveR(); moveR(); }
void CubeBitboard::moveR2()     { moveR(); moveR(); }

void CubeBitboard::moveF() {
    rotateFace(FRONT);
    // Stickers:
    //   UP: 4, 5, 6     LEFT: 2, 3, 4     DOWN: 0, 1, 2     RIGHT: 6, 7, 0
    // Cycle: UP←LEFT←DOWN←RIGHT←UP
    uint64_t clr1 = (bitboard[UP] & (MASK_8 << (8*4))) >> (8*4);
    uint64_t clr2 = (bitboard[UP] & (MASK_8 << (8*5))) >> (8*5);
    uint64_t clr3 = (bitboard[UP] & (MASK_8 << (8*6))) >> (8*6);

    rotateSide(UP,    4, 5, 6, LEFT,  2, 3, 4);
    rotateSide(LEFT,  2, 3, 4, DOWN,  0, 1, 2);
    rotateSide(DOWN,  0, 1, 2, RIGHT, 6, 7, 0);

    bitboard[RIGHT] = (bitboard[RIGHT] & ~(MASK_8 << (8*6))) | (clr1 << (8*6));
    bitboard[RIGHT] = (bitboard[RIGHT] & ~(MASK_8 << (8*7))) | (clr2 << (8*7));
    bitboard[RIGHT] = (bitboard[RIGHT] & ~(MASK_8 << (8*0))) | (clr3 << (8*0));
}
void CubeBitboard::moveFPrime() { moveF(); moveF(); moveF(); }
void CubeBitboard::moveF2()     { moveF(); moveF(); }

void CubeBitboard::moveB() {
    rotateFace(BACK);
    // Stickers:
    //   UP: 0, 1, 2     RIGHT: 2, 3, 4     DOWN: 4, 5, 6     LEFT: 6, 7, 0
    // Cycle: UP←RIGHT←DOWN←LEFT←UP
    uint64_t clr1 = (bitboard[UP] & (MASK_8 << (8*0))) >> (8*0);
    uint64_t clr2 = (bitboard[UP] & (MASK_8 << (8*1))) >> (8*1);
    uint64_t clr3 = (bitboard[UP] & (MASK_8 << (8*2))) >> (8*2);

    rotateSide(UP,    0, 1, 2, RIGHT, 2, 3, 4);
    rotateSide(RIGHT, 2, 3, 4, DOWN,  4, 5, 6);
    rotateSide(DOWN,  4, 5, 6, LEFT,  6, 7, 0);

    bitboard[LEFT] = (bitboard[LEFT] & ~(MASK_8 << (8*6))) | (clr1 << (8*6));
    bitboard[LEFT] = (bitboard[LEFT] & ~(MASK_8 << (8*7))) | (clr2 << (8*7));
    bitboard[LEFT] = (bitboard[LEFT] & ~(MASK_8 << (8*0))) | (clr3 << (8*0));
}
void CubeBitboard::moveBPrime() { moveB(); moveB(); moveB(); }
void CubeBitboard::moveB2()     { moveB(); moveB(); }

// ============================================================================
// Dispatch
// ============================================================================

void CubeBitboard::applyMove(Move m) {
    switch (m) {
        case U: moveU(); break;  case UPRIME: moveUPrime(); break;  case U2: moveU2(); break;
        case D: moveD(); break;  case DPRIME: moveDPrime(); break;  case D2: moveD2(); break;
        case L: moveL(); break;  case LPRIME: moveLPrime(); break;  case L2: moveL2(); break;
        case R: moveR(); break;  case RPRIME: moveRPrime(); break;  case R2: moveR2(); break;
        case F: moveF(); break;  case FPRIME: moveFPrime(); break;  case F2: moveF2(); break;
        case B: moveB(); break;  case BPRIME: moveBPrime(); break;  case B2: moveB2(); break;
    }
}

void CubeBitboard::undoMove(Move m) { applyMove(inverseMove(m)); }

// ============================================================================
// Print — reuses getColor() which already handles the bit extraction
// ============================================================================

void CubeBitboard::print() const {
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        std::cout << "        ";
        for (int c = 0; c < 3; c++) std::cout << colorLetter(getColor(UP, r, c)) << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) std::cout << colorLetter(getColor(LEFT, r, c)) << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << colorLetter(getColor(FRONT, r, c)) << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << colorLetter(getColor(RIGHT, r, c)) << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << colorLetter(getColor(BACK, r, c)) << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        std::cout << "        ";
        for (int c = 0; c < 3; c++) std::cout << colorLetter(getColor(DOWN, r, c)) << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
}

// ============================================================================
// Corner helpers (needed for the Pattern Database)
// ============================================================================

// Read the 3 color letters of the corner in slot i.
// The order is: U/D-face sticker, then the other two clockwise.
std::string CubeBitboard::cornerColorString(int slot) const {
    std::string s;
    // Corner slots (same as the original project):
    //   0=UFR  1=UFL  2=UBL  3=UBR  4=DFR  5=DFL  6=DBR  7=DBL
    switch (slot) {
        case 0: // UFR
            s += colorLetter(getColor(UP,    2, 2));
            s += colorLetter(getColor(FRONT, 0, 2));
            s += colorLetter(getColor(RIGHT, 0, 0));
            break;
        case 1: // UFL
            s += colorLetter(getColor(UP,    2, 0));
            s += colorLetter(getColor(FRONT, 0, 0));
            s += colorLetter(getColor(LEFT,  0, 2));
            break;
        case 2: // UBL
            s += colorLetter(getColor(UP,    0, 0));
            s += colorLetter(getColor(BACK,  0, 2));
            s += colorLetter(getColor(LEFT,  0, 0));
            break;
        case 3: // UBR
            s += colorLetter(getColor(UP,    0, 2));
            s += colorLetter(getColor(BACK,  0, 0));
            s += colorLetter(getColor(RIGHT, 0, 2));
            break;
        case 4: // DFR
            s += colorLetter(getColor(DOWN,  0, 2));
            s += colorLetter(getColor(FRONT, 2, 2));
            s += colorLetter(getColor(RIGHT, 2, 0));
            break;
        case 5: // DFL
            s += colorLetter(getColor(DOWN,  0, 0));
            s += colorLetter(getColor(FRONT, 2, 0));
            s += colorLetter(getColor(LEFT,  2, 2));
            break;
        case 6: // DBR
            s += colorLetter(getColor(DOWN,  2, 2));
            s += colorLetter(getColor(BACK,  2, 0));
            s += colorLetter(getColor(RIGHT, 2, 2));
            break;
        case 7: // DBL
            s += colorLetter(getColor(DOWN,  2, 0));
            s += colorLetter(getColor(BACK,  2, 2));
            s += colorLetter(getColor(LEFT,  2, 0));
            break;
    }
    return s;
}

// Get the corner-cubie index (0..7) from its 3-letter color string.
// Each of the 3 color-axis pairs (W/Y, R/O, G/B) contributes one bit:
//   bit 2: 0 if W present, 1 if Y present
//   bit 1: 0 if R present, 1 if O present
//   bit 0: 0 if B present, 1 if G present
uint8_t CubeBitboard::getCornerIndex(int slot) const {
    std::string corner = cornerColorString(slot);
    uint8_t idx = 0;

    for (char c : corner) { if (c == 'Y') { idx |= (1 << 2); break; } }
    for (char c : corner) { if (c == 'O') { idx |= (1 << 1); break; } }
    for (char c : corner) { if (c == 'G') { idx |= (1 << 0); break; } }

    return idx;
}

// Get the corner orientation (0, 1, or 2).
// 0 = the W or Y sticker is at position 0 of the string (the U/D face)
// 1 = the W or Y sticker is at position 1
// 2 = the W or Y sticker is at position 2
uint8_t CubeBitboard::getCornerOrientation(int slot) const {
    std::string corner = cornerColorString(slot);

    // Find which character is W or Y.
    char upDown = '?';
    for (char c : corner) {
        if (c == 'W' || c == 'Y') { upDown = c; break; }
    }

    if (corner[0] == upDown) return 0;
    if (corner[1] == upDown) return 1;
    return 2;
}
