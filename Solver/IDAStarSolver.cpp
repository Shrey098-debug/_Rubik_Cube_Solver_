// IDAStarSolver.cpp
// IDA* with two heuristic modes: simple (no files) and pattern-database.

#include "IDAStarSolver.h"
#include <algorithm>
#include <climits>
#include <iostream>

// ============================================================================
// Move pruning — shared by both modes
// ============================================================================

// Two moves on the same face are redundant next to each other.
static bool sameFace(Move a, Move b) {
    return (int)a / 3 == (int)b / 3;
}

// ============================================================================
// MODE 1: Simple heuristic (no pattern database)
// ============================================================================

int IDAStarSolver::simpleHeuristic(const Cube3D& cube) const {
    static const int CORNER[8][3][3] = {
        { {UP,2,2}, {FRONT,0,2}, {RIGHT,0,0} },
        { {UP,2,0}, {FRONT,0,0}, {LEFT, 0,2} },
        { {UP,0,0}, {BACK, 0,2}, {LEFT, 0,0} },
        { {UP,0,2}, {BACK, 0,0}, {RIGHT,0,2} },
        { {DOWN,0,2}, {FRONT,2,2}, {RIGHT,2,0} },
        { {DOWN,0,0}, {FRONT,2,0}, {LEFT, 2,2} },
        { {DOWN,2,2}, {BACK, 2,0}, {RIGHT,2,2} },
        { {DOWN,2,0}, {BACK, 2,2}, {LEFT, 2,0} }
    };
    static const int EDGE[12][2][3] = {
        { {UP,2,1}, {FRONT,0,1} },   { {UP,1,2}, {RIGHT,0,1} },
        { {UP,0,1}, {BACK, 0,1} },   { {UP,1,0}, {LEFT, 0,1} },
        { {DOWN,0,1}, {FRONT,2,1} }, { {DOWN,1,2}, {RIGHT,2,1} },
        { {DOWN,2,1}, {BACK, 2,1} }, { {DOWN,1,0}, {LEFT, 2,1} },
        { {FRONT,1,2}, {RIGHT,1,0} },{ {FRONT,1,0}, {LEFT, 1,2} },
        { {BACK, 1,0}, {RIGHT,1,2} },{ {BACK, 1,2}, {LEFT, 1,0} }
    };

    int cornerMismatch = 0, edgeMismatch = 0;
    for (int c = 0; c < 8; c++)
        for (int s = 0; s < 3; s++) {
            int f=CORNER[c][s][0], r=CORNER[c][s][1], cc=CORNER[c][s][2];
            if (cube.cube[f][r][cc] != colorLetter((Color)f)) cornerMismatch++;
        }
    for (int e = 0; e < 12; e++)
        for (int s = 0; s < 2; s++) {
            int f=EDGE[e][s][0], r=EDGE[e][s][1], cc=EDGE[e][s][2];
            if (cube.cube[f][r][cc] != colorLetter((Color)f)) edgeMismatch++;
        }

    int cornerLB = (cornerMismatch + 11) / 12;
    int edgeLB   = (edgeMismatch   + 7)  / 8;
    return std::max(cornerLB, edgeLB);
}

int IDAStarSolver::dfsSimple(Cube3D& cube, int depth, int bound, Move lastMove,
                             std::vector<Move>& path) {
    int h = simpleHeuristic(cube);
    int f = depth + h;
    if (f > bound) return f;
    if (cube.isSolved()) return -1;

    int minOver = INT_MAX;
    for (int i = 0; i < NUM_MOVES; i++) {
        Move m = (Move)i;
        if (depth > 0 && sameFace(m, lastMove)) continue;
        cube.applyMove(m);
        path.push_back(m);
        int result = dfsSimple(cube, depth + 1, bound, m, path);
        if (result == -1) return -1;
        path.pop_back();
        cube.undoMove(m);
        if (result < minOver) minOver = result;
    }
    return minOver;
}

std::vector<Move> IDAStarSolver::solve(const Cube3D& startCube) {
    Cube3D cube = startCube;
    int bound = simpleHeuristic(cube);
    std::vector<Move> path;
    while (true) {
        int result = dfsSimple(cube, 0, bound, U, path);
        if (result == -1) return path;
        if (result == INT_MAX) return {};
        bound = result;
        path.clear();
    }
}

// ============================================================================
// MODE 2: Pattern-database heuristic (operates on CubeBitboard)
// ============================================================================

int IDAStarSolver::dfsWithDB(CubeBitboard& cube, int depth, int bound,
                             Move lastMove, std::vector<Move>& path,
                             const CornerPatternDB& db) {
    int h = (int)db.getNumMoves(cube);
    int f = depth + h;
    if (f > bound) return f;
    if (cube.isSolved()) return -1;

    int minOver = INT_MAX;
    for (int i = 0; i < NUM_MOVES; i++) {
        Move m = (Move)i;
        if (depth > 0 && sameFace(m, lastMove)) continue;
        cube.applyMove(m);
        path.push_back(m);
        int result = dfsWithDB(cube, depth + 1, bound, m, path, db);
        if (result == -1) return -1;
        path.pop_back();
        cube.undoMove(m);
        if (result < minOver) minOver = result;
    }
    return minOver;
}

std::vector<Move> IDAStarSolver::solveWithDB(const Cube3D& startCube,
                                             const std::string& dbPath) {
    // Load the corner pattern database from disk.
    CornerPatternDB db;
    if (!db.loadFromFile(dbPath)) {
        std::cerr << "ERROR: Could not load corner database from '"
                  << dbPath << "'.\n"
                  << "Run the dbBuilder executable first to generate it.\n";
        return {};
    }

    // Convert the Cube3D state to a CubeBitboard by applying the same moves.
    // The simplest way: build a fresh solved bitboard, then replay all 54
    // stickers. But that's complex. Instead we can just copy sticker-by-sticker
    // by reading from Cube3D and writing to a temporary Cube3D (which we
    // already have). For the DB-mode solver we just need the bitboard, so we
    // build one from scratch by matching the Cube3D state.
    //
    // We do this by starting with a solved CubeBitboard and then finding
    // the scramble that transforms it to match the input. But since we don't
    // know the scramble, the easiest approach is to build the bitboard
    // sticker-by-sticker from the Cube3D's data.
    CubeBitboard bb;
    // Write each of the 6 faces.
    for (int face = 0; face < 6; face++) {
        uint64_t val = 0;
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                int idx = -1;
                // Convert (r, c) to the CubeBitboard's clockwise sticker index.
                static const int stickerMap[3][3] = {
                    {0, 1, 2},
                    {7, 8, 3},
                    {6, 5, 4}
                };
                idx = stickerMap[r][c];
                if (idx == 8) continue;   // center — not stored in bitboard

                // Get the color from Cube3D.
                Color clr = startCube.getColor((Face)face, r, c);
                uint64_t colorBit = (uint64_t)1 << (int)clr;

                // Place it in the right 8-bit slot.
                val |= colorBit << (8 * idx);
            }
        }
        bb.bitboard[face] = val;
    }

    // IDA* on the bitboard.
    int bound = (int)db.getNumMoves(bb);
    std::vector<Move> path;
    while (true) {
        int result = dfsWithDB(bb, 0, bound, U, path, db);
        if (result == -1) return path;
        if (result == INT_MAX) return {};
        bound = result;
        path.clear();
    }
}
