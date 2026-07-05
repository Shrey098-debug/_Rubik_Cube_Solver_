// CubeValidator.cpp
// =============================================================================
// WHY WE VALIDATE
// =============================================================================
// A real, physical Rubik's cube has 43,252,003,274,489,856,000 reachable states
// (that is 4.3 * 10^19). This is a *tiny* fraction of the states you could
// produce by painting the stickers however you like. If someone hands us a
// scramble that no sequence of legal moves can reach, our solvers will never
// terminate. So before we solve, we prove the state is reachable.
//
// A state is reachable iff ALL of these are true:
//   1. Exactly 9 stickers of each of the 6 colors.
//   2. Every sticker is a valid color.
//   3. Exactly one center of each color (the 6 face centers never move).
//   4. Every one of the 12 edge slots holds a valid edge cubie.
//   5. Every one of the 8 corner slots holds a valid corner cubie.
//   6. No edge cubie appears twice.
//   7. No corner cubie appears twice.
//   8. The sum of edge orientations is 0 mod 2   (edge flip parity).
//   9. The sum of corner orientations is 0 mod 3 (corner twist parity).
//  10. The parity of the corner permutation equals the parity of the edge
//      permutation (single-cubie-swap parity).
//
// The three "parity" rules (8, 9, 10) are the interesting ones. They are
// consequences of a simple fact: every single face turn cycles four edges,
// cycles four corners, and (in some cases) twists / flips them. From that one
// fact, three quantities can be shown to be *invariant* — they never change,
// no matter how many moves you do. So on the solved cube they equal 0, and on
// every reachable state they still equal 0. Any state where they aren't 0 is
// unreachable.
//
// Beginner intuition for each parity rule:
//
// Rule 8: "Edge flip parity is even"
//   You can flip a single edge with your fingers, but you cannot do it with
//   legal moves. Every move that touches an edge flips it in pairs (or fours),
//   so the total count of flipped edges is always even.
//
// Rule 9: "Corner twist sum is 0 mod 3"
//   A corner has three possible orientations (0, 1, 2 = un-twisted, twisted
//   clockwise, twisted counter-clockwise). Every move twists corners in a way
//   that keeps the total sum a multiple of 3. So if you unscrew one corner and
//   put it back rotated by 120 degrees, no legal moves will ever solve the
//   cube.
//
// Rule 10: "Corner-permutation parity equals edge-permutation parity"
//   Every face turn is a 4-cycle on corners and a 4-cycle on edges. A 4-cycle
//   is an *odd* permutation, so each face turn flips both corner-parity and
//   edge-parity together. Starting from the solved cube where both are "even",
//   they always end up equal. If you physically swap two corners without
//   swapping any edges, no legal move sequence will ever solve the cube.
// =============================================================================

#include "CubeValidator.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

// -----------------------------------------------------------------------------
// Helpers: small local structures to describe each edge and corner slot.
// -----------------------------------------------------------------------------

// One sticker location = which face + which (row, col).
struct Sticker {
    Face face;
    int  row;
    int  col;
};

// Read the color letter at a sticker location.
static char read(const Cube3D& cube, Sticker s) {
    return cube.cube[s.face][s.row][s.col];
}

// -----------------------------------------------------------------------------
// Edge and corner slot tables
// -----------------------------------------------------------------------------
// We list all 12 edge slots. For each slot the first sticker is the "primary"
// one: for top/bottom edges it is the U/D-face sticker; for middle edges it is
// the F/B-face sticker. Edge orientation will be defined relative to this
// primary sticker.
static const Sticker EDGE_SLOTS[12][2] = {
    // Top layer edges (primary is on UP)
    { {UP,    2, 1}, {FRONT, 0, 1} },   // 0 = UF
    { {UP,    1, 2}, {RIGHT, 0, 1} },   // 1 = UR
    { {UP,    0, 1}, {BACK,  0, 1} },   // 2 = UB
    { {UP,    1, 0}, {LEFT,  0, 1} },   // 3 = UL
    // Bottom layer edges (primary is on DOWN)
    { {DOWN,  0, 1}, {FRONT, 2, 1} },   // 4 = DF
    { {DOWN,  1, 2}, {RIGHT, 2, 1} },   // 5 = DR
    { {DOWN,  2, 1}, {BACK,  2, 1} },   // 6 = DB
    { {DOWN,  1, 0}, {LEFT,  2, 1} },   // 7 = DL
    // Middle layer edges (primary is on FRONT or BACK)
    { {FRONT, 1, 2}, {RIGHT, 1, 0} },   // 8  = FR
    { {FRONT, 1, 0}, {LEFT,  1, 2} },   // 9  = FL
    { {BACK,  1, 0}, {RIGHT, 1, 2} },   // 10 = BR
    { {BACK,  1, 2}, {LEFT,  1, 0} }    // 11 = BL
};

// All 8 corner slots. The order of the three stickers below matters a lot:
// each corner's three positions are listed in "clockwise as seen from outside
// the cube, starting from the U or D face". This ordering is the one for which
// the "sum of orientations is 0 mod 3" invariant actually holds after any
// legal move. If you list the stickers in some other order (for example the
// geographic order U/F/R) the invariant will fail even for a valid cube.
//
// Convention for U corners:  (U-sticker, side1, side2) where (side1, side2)
// walks clockwise around the corner as viewed from outside the top of the
// cube. That produces the cyclic list of side-pairs (R,F) (F,L) (L,B) (B,R).
//
// Convention for D corners:  (D-sticker, side1, side2) where (side1, side2)
// walks clockwise around the corner as viewed from outside the bottom of the
// cube. That produces the cyclic list of side-pairs (F,R) (L,F) (B,L) (R,B) —
// the reverse rotational direction from U, because we are looking at the cube
// from the OTHER side.
static const Sticker CORNER_SLOTS[8][3] = {
    // 0 = UFR : (U, R, F)
    { {UP, 2, 2}, {RIGHT, 0, 0}, {FRONT, 0, 2} },
    // 1 = UFL : (U, F, L)
    { {UP, 2, 0}, {FRONT, 0, 0}, {LEFT,  0, 2} },
    // 2 = UBL : (U, L, B)
    { {UP, 0, 0}, {LEFT,  0, 0}, {BACK,  0, 2} },
    // 3 = UBR : (U, B, R)
    { {UP, 0, 2}, {BACK,  0, 0}, {RIGHT, 0, 2} },
    // 4 = DFR : (D, F, R)
    { {DOWN, 0, 2}, {FRONT, 2, 2}, {RIGHT, 2, 0} },
    // 5 = DFL : (D, L, F)
    { {DOWN, 0, 0}, {LEFT,  2, 2}, {FRONT, 2, 0} },
    // 6 = DBR : (D, R, B)
    { {DOWN, 2, 2}, {RIGHT, 2, 2}, {BACK,  2, 0} },
    // 7 = DBL : (D, B, L)
    { {DOWN, 2, 0}, {BACK,  2, 2}, {LEFT,  2, 0} }
};

// The colors that belong to each "cubie type" on a solved cube. The
// cubies are labelled by the color set of their stickers. When we look at any
// slot in the scrambled cube we read the color set there and try to match it
// against these lists.
//
// Face-to-color assignment (fixed by the centers):
//   UP=W, LEFT=G, FRONT=R, RIGHT=B, BACK=O, DOWN=Y

// For edges we simply store a sorted 2-letter string as the "signature".
static const char* EDGE_SIGNATURES[12] = {
    "RW",  // UF has colors {W, R}
    "BW",  // UR         {W, B}
    "OW",  // UB         {W, O}
    "GW",  // UL         {W, G}
    "RY",  // DF         {Y, R}
    "BY",  // DR         {Y, B}
    "OY",  // DB         {Y, O}
    "GY",  // DL         {Y, G}
    "BR",  // FR         {R, B}
    "GR",  // FL         {R, G}
    "BO",  // BR         {O, B}
    "GO"   // BL         {O, G}
};

// For corners we store a sorted 3-letter string as the signature.
static const char* CORNER_SIGNATURES[8] = {
    "BRW",  // UFR  {W, R, B}
    "GRW",  // UFL  {W, R, G}
    "GOW",  // UBL  {W, O, G}
    "BOW",  // UBR  {W, O, B}
    "BRY",  // DFR  {Y, R, B}
    "GRY",  // DFL  {Y, R, G}
    "BOY",  // DBR  {Y, O, B}
    "GOY"   // DBL  {Y, O, G}
};

// Given a small string of color letters, sort them alphabetically. This makes
// it easy to compare an unknown edge or corner against the signature tables.
static std::string sortedString(const std::string& s) {
    std::string t = s;
    std::sort(t.begin(), t.end());
    return t;
}

// -----------------------------------------------------------------------------
// Check 1 + 2: sticker counts and valid colors
// -----------------------------------------------------------------------------
static bool countStickers(const Cube3D& cube, std::string& reason) {
    // Count how many stickers of each color there are. Also detect any
    // unknown color character while we walk the cube.
    int counts[6] = {0, 0, 0, 0, 0, 0}; // W, G, R, B, O, Y

    for (int f = 0; f < 6; f++) {
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                char ch = cube.cube[f][r][c];
                switch (ch) {
                    case 'W': counts[0]++; break;
                    case 'G': counts[1]++; break;
                    case 'R': counts[2]++; break;
                    case 'B': counts[3]++; break;
                    case 'O': counts[4]++; break;
                    case 'Y': counts[5]++; break;
                    default:
                        reason = std::string("Invalid sticker color '") + ch + "' found on cube.";
                        return false;
                }
            }
        }
    }

    // Every color must appear exactly 9 times (one per face on a solved cube).
    const char* names = "WGRBOY";
    for (int i = 0; i < 6; i++) {
        if (counts[i] != 9) {
            reason = std::string("Color '") + names[i] + "' appears " +
                     std::to_string(counts[i]) + " times (expected 9).";
            return false;
        }
    }
    return true;
}

// -----------------------------------------------------------------------------
// Check 3: exactly one center of each color
// -----------------------------------------------------------------------------
static bool checkCenters(const Cube3D& cube, std::string& reason) {
    // The center of each face is the (1, 1) sticker. Centers can never move
    // — they are physically attached to the mechanism. So they must be exactly
    // one W, one G, one R, one B, one O, one Y.
    //
    // We also require the center of face i to be the color that face i has on
    // a solved cube (UP=W, LEFT=G, ...). This locks the color scheme in place.
    char expected[6] = {'W', 'G', 'R', 'B', 'O', 'Y'};
    const char* faceNames[6] = {"UP", "LEFT", "FRONT", "RIGHT", "BACK", "DOWN"};

    for (int f = 0; f < 6; f++) {
        char ch = cube.cube[f][1][1];
        if (ch != expected[f]) {
            reason = std::string("Center of ") + faceNames[f] +
                     " face is '" + ch + "' (expected '" + expected[f] + "').";
            return false;
        }
    }
    return true;
}

// -----------------------------------------------------------------------------
// Check 4 + 5 + 6 + 7: valid edges and corners, no duplicates
// -----------------------------------------------------------------------------
//
// For each slot we read the sticker colors and turn them into a "signature"
// (sorted color letters). We then match the signature against the tables above.
// The index of the match tells us WHICH cubie is sitting in that slot.
//
// We store the resulting cubie index in permutation arrays: edgeAt[slot] and
// cornerAt[slot]. These are used by the parity checks later.

// Look up the cubie index in a signature table. Returns -1 if not found.
static int findSignature(const std::string& sig, const char* const* table, int n) {
    for (int i = 0; i < n; i++) {
        if (sig == table[i]) return i;
    }
    return -1;
}

// Read the two stickers of an edge slot, return them as an unsorted string.
static std::string edgeColorsAt(const Cube3D& cube, int slot) {
    std::string s;
    s += read(cube, EDGE_SLOTS[slot][0]);
    s += read(cube, EDGE_SLOTS[slot][1]);
    return s;
}

// Read the three stickers of a corner slot, in the fixed slot order.
static std::string cornerColorsAt(const Cube3D& cube, int slot) {
    std::string s;
    s += read(cube, CORNER_SLOTS[slot][0]);
    s += read(cube, CORNER_SLOTS[slot][1]);
    s += read(cube, CORNER_SLOTS[slot][2]);
    return s;
}

static bool identifyEdges(const Cube3D& cube, int edgeAt[12], std::string& reason) {
    bool seen[12] = {false, false, false, false, false, false,
                     false, false, false, false, false, false};
    for (int slot = 0; slot < 12; slot++) {
        std::string colors = edgeColorsAt(cube, slot);
        std::string sig    = sortedString(colors);

        int cubieIndex = findSignature(sig, EDGE_SIGNATURES, 12);
        if (cubieIndex < 0) {
            // The two sticker colors do not match any real edge (for example,
            // W and Y on the same edge — those come from opposite faces and
            // can never share an edge).
            reason = "Invalid edge cubie at slot " + std::to_string(slot) +
                     " with colors '" + colors + "'.";
            return false;
        }
        if (seen[cubieIndex]) {
            // Two different slots hold the same edge cubie — impossible.
            reason = "Duplicate edge cubie found (colors '" + colors + "').";
            return false;
        }
        seen[cubieIndex] = true;
        edgeAt[slot]     = cubieIndex;
    }
    return true;
}

static bool identifyCorners(const Cube3D& cube, int cornerAt[8], std::string& reason) {
    bool seen[8] = {false, false, false, false, false, false, false, false};
    for (int slot = 0; slot < 8; slot++) {
        std::string colors = cornerColorsAt(cube, slot);
        std::string sig    = sortedString(colors);

        int cubieIndex = findSignature(sig, CORNER_SIGNATURES, 8);
        if (cubieIndex < 0) {
            reason = "Invalid corner cubie at slot " + std::to_string(slot) +
                     " with colors '" + colors + "'.";
            return false;
        }
        if (seen[cubieIndex]) {
            reason = "Duplicate corner cubie found (colors '" + colors + "').";
            return false;
        }
        seen[cubieIndex] = true;
        cornerAt[slot]   = cubieIndex;
    }
    return true;
}

// -----------------------------------------------------------------------------
// Check 8: edge orientation parity (sum mod 2 == 0)
// -----------------------------------------------------------------------------
//
// An edge has two stickers. We say the edge is "correctly oriented" (0) or
// "flipped" (1) based on where its primary sticker sits.
//
//   * Top / bottom edges (positions UF, UR, UB, UL, DF, DR, DB, DL) have a
//     W or Y sticker. If the W/Y sticker sits on the UP or DOWN face, the
//     edge is oriented (0). Otherwise it is flipped (1).
//
//   * Middle-layer edges (FR, FL, BR, BL) have an R or O sticker plus a G or
//     B sticker. If the R/O sticker sits on the FRONT or BACK face, the edge
//     is oriented (0). Otherwise it is flipped (1).
//
// It is a mathematical fact about the moves that after any legal scramble
// the number of flipped edges is even. If we count an odd number, the state
// is unreachable.

// Return 0 or 1 for the orientation of the edge currently at 'slot'.
//
// Each edge cubie has a "reference sticker":
//   - If the cubie contains W or Y → the W/Y sticker is the reference.
//   - If the cubie contains no W or Y (middle-layer cubie) → the R or O
//     sticker is the reference.
//
// The edge is oriented (0) if the reference sticker sits on the "right type"
// of face for the slot it's currently in:
//   - In a UD slot (slots 0..7): reference sticker on a U or D face → 0.
//   - In an E-layer slot (slots 8..11): reference sticker on a F or B face → 0.
//
// Otherwise the edge is flipped (1).
//
// Why this invariant works:
//   - U, D moves cycle edges within UD slots. The reference sticker stays on
//     U/D, so orientation is preserved.
//   - R, L moves cycle some edges between UD slots and E-layer slots. Due to
//     the geometry, the reference sticker ends up on the correct face type in
//     the new slot. (Specifically, the BACK face reversal in L/R moves swaps
//     the U/D sticker with the F/B sticker in exactly the right way.)
//   - F, B moves also cycle between layers, but they place the reference
//     sticker on the WRONG face type → all 4 edges flip.
static int edgeOrientation(const Cube3D& cube, int slot) {
    char c1 = read(cube, EDGE_SLOTS[slot][0]);
    char c2 = read(cube, EDGE_SLOTS[slot][1]);
    Face f1 = EDGE_SLOTS[slot][0].face;
    Face f2 = EDGE_SLOTS[slot][1].face;

    // Find the reference sticker's current face.
    Face refFace;
    if (c1 == 'W' || c1 == 'Y') {
        refFace = f1;
    } else if (c2 == 'W' || c2 == 'Y') {
        refFace = f2;
    } else if (c1 == 'R' || c1 == 'O') {
        refFace = f1;
    } else {
        refFace = f2;   // c2 must be R or O
    }

    if (slot < 8) {
        // UD slot: reference should be on U or D face.
        return (refFace == UP || refFace == DOWN) ? 0 : 1;
    } else {
        // E-layer slot: reference should be on F or B face.
        return (refFace == FRONT || refFace == BACK) ? 0 : 1;
    }
}

static bool checkEdgeOrientationParity(const Cube3D& cube, std::string& reason) {
    int sum = 0;
    for (int slot = 0; slot < 12; slot++) sum += edgeOrientation(cube, slot);
    if (sum % 2 != 0) {
        reason = "Edge orientation parity violated (sum of flips = " +
                 std::to_string(sum) + ", should be even).";
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// Check 9: corner orientation parity (sum mod 3 == 0)
// -----------------------------------------------------------------------------
//
// A corner has three stickers. Exactly one of them is W or Y (top color or
// bottom color). We label the corner's orientation as the index (0, 1, or 2)
// at which the W/Y sticker sits inside the fixed slot ordering:
//     0 = W/Y is on the U/D face slot position (un-twisted)
//     1 = W/Y is at position 1 of the slot table (twisted one way)
//     2 = W/Y is at position 2 of the slot table (twisted the other way)
//
// The move set only twists corners in ways that keep the SUM of these numbers
// a multiple of 3. So a valid cube must satisfy sum % 3 == 0.

static int cornerOrientation(const Cube3D& cube, int slot) {
    // Read the three sticker letters at this slot in the slot's fixed order.
    char s0 = read(cube, CORNER_SLOTS[slot][0]);
    char s1 = read(cube, CORNER_SLOTS[slot][1]);
    char s2 = read(cube, CORNER_SLOTS[slot][2]);

    // Find whichever of the three positions holds the W or Y sticker.
    if (s0 == 'W' || s0 == 'Y') return 0;
    if (s1 == 'W' || s1 == 'Y') return 1;
    if (s2 == 'W' || s2 == 'Y') return 2;

    // A valid corner always has exactly one W/Y. Bad corners were caught by
    // identifyCorners already, but be safe:
    return 0;
}

static bool checkCornerOrientationParity(const Cube3D& cube, std::string& reason) {
    int sum = 0;
    for (int slot = 0; slot < 8; slot++) sum += cornerOrientation(cube, slot);
    if (sum % 3 != 0) {
        reason = "Corner orientation parity violated (sum of twists = " +
                 std::to_string(sum) + ", should be a multiple of 3).";
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// Check 10: permutation parity (corner parity == edge parity)
// -----------------------------------------------------------------------------
//
// A permutation is just "a rearrangement". Any rearrangement can be written as
// a sequence of swaps. If it takes an even number of swaps we say the parity
// is 0 (even). If it takes an odd number, the parity is 1 (odd).
//
// One legal face turn moves 4 corners in a cycle *and* 4 edges in a cycle. A
// 4-cycle equals 3 swaps, which is odd. So every face turn flips BOTH the
// corner parity and the edge parity. If both start at 0 (solved), they always
// stay equal. Any state where they differ is unreachable.
//
// The trick to computing parity: count cycles in the permutation. If the perm
// has n elements and c cycles, the parity is (n - c) mod 2.

// Compute (n - number_of_cycles) mod 2 for a permutation stored as an array.
static int permutationParity(const int* perm, int n) {
    std::vector<bool> visited(n, false);
    int cycles = 0;
    for (int i = 0; i < n; i++) {
        if (visited[i]) continue;
        // Walk along the cycle starting at i.
        int j = i;
        while (!visited[j]) {
            visited[j] = true;
            j = perm[j];
        }
        cycles++;
    }
    return (n - cycles) % 2;
}

static bool checkPermutationParity(const int cornerAt[8],
                                   const int edgeAt[12],
                                   std::string& reason) {
    int cp = permutationParity(cornerAt, 8);
    int ep = permutationParity(edgeAt,  12);
    if (cp != ep) {
        reason = "Permutation parity mismatch (corner parity = " +
                 std::to_string(cp) + ", edge parity = " +
                 std::to_string(ep) + ").";
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// Top-level: run every check in order.
// -----------------------------------------------------------------------------

ValidationResult validateCube(const Cube3D& cube) {
    ValidationResult res;
    res.ok = false;
    res.reason = "";

    // Check 1 + 2: sticker counts and valid colors.
    if (!countStickers(cube, res.reason)) return res;

    // Check 3: centers.
    if (!checkCenters(cube, res.reason)) return res;

    // Check 4 + 6: edges valid and unique.
    int edgeAt[12];
    if (!identifyEdges(cube, edgeAt, res.reason)) return res;

    // Check 5 + 7: corners valid and unique.
    int cornerAt[8];
    if (!identifyCorners(cube, cornerAt, res.reason)) return res;

    // Check 8: edge orientation parity.
    if (!checkEdgeOrientationParity(cube, res.reason)) return res;

    // Check 9: corner orientation parity.
    if (!checkCornerOrientationParity(cube, res.reason)) return res;

    // Check 10: permutation parity.
    if (!checkPermutationParity(cornerAt, edgeAt, res.reason)) return res;

    // Every check passed.
    res.ok = true;
    return res;
}

bool isSolvable(const Cube3D& cube) {
    return validateCube(cube).ok;
}
