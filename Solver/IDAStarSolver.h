// IDAStarSolver.h
// Solves the cube using Iterative-Deepening A* search.
//
// IDA* is a memory-friendly cousin of A*. It repeatedly runs a bounded
// depth-first search: on iteration k it explores every path whose estimated
// total cost is <= k. If it fails, it increases the bound and tries again.
// The "estimated total cost" of a node is:
//     cost so far (depth in the tree)  +  heuristic estimate to the goal
//
// The heuristic must NEVER over-estimate the true remaining cost, otherwise
// IDA* may miss the optimal answer. Our heuristic is:
//
//     h(cube) = max( ceil(misplaced_corners / 4), ceil(misplaced_edges / 4) )
//
// Reasoning: every face turn moves exactly 4 corners and exactly 4 edges. So
// even in the best case we need ceil(misplaced_corners / 4) moves to fix all
// corners, and similarly for edges. Taking the max gives a safe lower bound.
//
// Compared to the original project (which loads a pre-computed 42MB corner
// pattern database), this heuristic is much weaker but needs no data files.
// It is more than good enough for scrambles up to ~7 moves deep.

#ifndef IDA_STAR_SOLVER_H
#define IDA_STAR_SOLVER_H

#include "../Cube/Cube3D.h"
#include "../Cube/CubeCommon.h"
#include <vector>

class IDAStarSolver {
public:
    std::vector<Move> solve(const Cube3D& startCube);

private:
    // The heuristic function. Never over-estimates the true number of moves.
    int heuristic(const Cube3D& cube) const;

    // Recursive bounded DFS. Returns the smallest "f = g + h" value it saw
    // above the current bound, or -1 if the goal was found.
    int dfs(Cube3D& cube, int depth, int bound, Move lastMove,
            std::vector<Move>& path);
};

#endif
