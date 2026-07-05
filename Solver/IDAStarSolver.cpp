// IDAStarSolver.cpp
// A beginner-friendly IDA* implementation with a simple admissible heuristic.

#include "IDAStarSolver.h"
#include <algorithm>
#include <climits>

// -----------------------------------------------------------------------------
// Heuristic
// -----------------------------------------------------------------------------

int IDAStarSolver::heuristic(const Cube3D& cube) const {
    // "Misplaced corners" = number of corner-sticker positions whose color
    // does not match the solved cube. There are 24 such stickers (8 corners x
    // 3 stickers each). We divide by 12 (3 stickers per corner * 4 corners
    // per move) to get an admissible bound in terms of "corners not right".
    //
    // We do the same for edges (24 edge stickers, divide by 8).

    int cornerMismatch = 0;
    int edgeMismatch   = 0;

    // Positions of the 3 stickers of each of the 8 corner cubies.
    // (Reused from CubeValidator's corner slot table but redeclared here to
    // keep the solver independent.)
    static const int CORNER[8][3][3] = {
        // { {face, row, col}, ... }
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
        { {UP,2,1}, {FRONT,0,1} },
        { {UP,1,2}, {RIGHT,0,1} },
        { {UP,0,1}, {BACK, 0,1} },
        { {UP,1,0}, {LEFT, 0,1} },
        { {DOWN,0,1}, {FRONT,2,1} },
        { {DOWN,1,2}, {RIGHT,2,1} },
        { {DOWN,2,1}, {BACK, 2,1} },
        { {DOWN,1,0}, {LEFT, 2,1} },
        { {FRONT,1,2}, {RIGHT,1,0} },
        { {FRONT,1,0}, {LEFT, 1,2} },
        { {BACK, 1,0}, {RIGHT,1,2} },
        { {BACK, 1,2}, {LEFT, 1,0} }
    };

    // Solved-cube face colors:
    // UP=W, LEFT=G, FRONT=R, RIGHT=B, BACK=O, DOWN=Y
    // (This is just colorLetter((Color)face) for face = 0..5.)

    // Count corner-sticker mismatches.
    for (int c = 0; c < 8; c++) {
        for (int s = 0; s < 3; s++) {
            int face = CORNER[c][s][0];
            int row  = CORNER[c][s][1];
            int col  = CORNER[c][s][2];
            char expected = colorLetter((Color)face);
            if (cube.cube[face][row][col] != expected) cornerMismatch++;
        }
    }

    // Count edge-sticker mismatches.
    for (int e = 0; e < 12; e++) {
        for (int s = 0; s < 2; s++) {
            int face = EDGE[e][s][0];
            int row  = EDGE[e][s][1];
            int col  = EDGE[e][s][2];
            char expected = colorLetter((Color)face);
            if (cube.cube[face][row][col] != expected) edgeMismatch++;
        }
    }

    // Turn sticker mismatches into "moves needed" lower bounds.
    // A face turn changes 3 stickers on 4 corners = 12 corner stickers,
    // and 2 stickers on 4 edges = 8 edge stickers, so we divide by those.
    int cornerLB = (cornerMismatch + 11) / 12; // ceiling division
    int edgeLB   = (edgeMismatch   + 7)  / 8;
    return std::max(cornerLB, edgeLB);
}

// -----------------------------------------------------------------------------
// Bounded DFS
// -----------------------------------------------------------------------------

// Small helper: two moves that turn the same face are redundant next to each
// other (for example U followed by U'). We skip them to prune the tree.
static bool sameFace(Move a, Move b) {
    // Moves are grouped in threes in the enum: L,L',L2, R,R',R2, U,U',U2, ...
    return (int)a / 3 == (int)b / 3;
}

int IDAStarSolver::dfs(Cube3D& cube, int depth, int bound, Move lastMove,
                       std::vector<Move>& path) {
    int h = heuristic(cube);
    int f = depth + h;

    // If f exceeds the current bound, prune this branch and remember the
    // smallest f-value we saw above the bound. That will become the next
    // bound to try.
    if (f > bound) return f;

    // Reached the goal!
    if (cube.isSolved()) return -1;

    int minOverBound = INT_MAX;

    // Try each of the 18 moves, but skip any move on the same face as the
    // previous move — those are pruned as redundant.
    for (int i = 0; i < NUM_MOVES; i++) {
        Move m = (Move)i;
        if (depth > 0 && sameFace(m, lastMove)) continue;

        cube.applyMove(m);
        path.push_back(m);

        int result = dfs(cube, depth + 1, bound, m, path);
        if (result == -1) return -1; // Goal was found deeper down.

        // Roll back and update the minimum over-bound value.
        path.pop_back();
        cube.undoMove(m);
        if (result < minOverBound) minOverBound = result;
    }

    return minOverBound;
}

// -----------------------------------------------------------------------------
// Top-level driver
// -----------------------------------------------------------------------------

std::vector<Move> IDAStarSolver::solve(const Cube3D& startCube) {
    // Copy so we can freely mutate.
    Cube3D cube = startCube;

    // First bound = h(start). No solution can be shorter than the heuristic.
    int bound = heuristic(cube);
    std::vector<Move> path;

    while (true) {
        // U is just a dummy "last move" — depth==0 skips the sameFace check.
        int result = dfs(cube, 0, bound, U, path);

        if (result == -1) {
            // Found the solution. 'path' has the exact move sequence.
            return path;
        }
        if (result == INT_MAX) {
            // No progress possible; give up (should not happen for solvable
            // cubes with our admissible heuristic).
            return {};
        }
        // Otherwise, expand the bound to the smallest over-bound f-value.
        bound = result;
        path.clear();
    }
}
