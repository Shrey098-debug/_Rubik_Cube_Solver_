// BFSSolver.h
// Solves the cube using plain breadth-first search.
//
// BFS is the textbook "shortest path in an unweighted graph" algorithm. It is
// GUARANTEED to find the optimal (fewest-moves) solution, but the number of
// cube states it must explore grows extremely fast — roughly 18^d for a
// solution of length d. That is fine for cubes that are 5–6 moves away from
// solved. Anything deeper and BFS will run out of RAM or time. For deeper
// scrambles use IDA*.

#ifndef BFS_SOLVER_H
#define BFS_SOLVER_H

#include "../Cube/Cube3D.h"
#include "../Cube/CubeCommon.h"
#include <vector>

class BFSSolver {
public:
    // Try to solve 'startCube'. Returns the list of moves that solve it.
    // If nothing is found (should not happen for a valid solvable state) the
    // returned vector is empty.
    std::vector<Move> solve(const Cube3D& startCube);
};

#endif
