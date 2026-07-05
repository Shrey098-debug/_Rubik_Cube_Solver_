// main.cpp
// Small driver program. Demonstrates:
//   1) Building a solved cube.
//   2) Validating it.
//   3) Scrambling it a few moves.
//   4) Solving with BFS.
//   5) Solving with IDA*.
//   6) A demonstration of the validator catching a corrupted cube.

#include "Cube/Cube3D.h"
#include "Cube/Cube1D.h"
#include "Validator/CubeValidator.h"
#include "Solver/BFSSolver.h"
#include "Solver/IDAStarSolver.h"

#include <iostream>
#include <vector>

// Utility: print a vector of moves as a single line, e.g. "U R' F2 D".
static void printMoves(const std::vector<Move>& moves) {
    for (size_t i = 0; i < moves.size(); i++) {
        std::cout << moveName(moves[i]);
        if (i + 1 < moves.size()) std::cout << " ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "======================================================\n";
    std::cout << "  Rubik's Cube Solver (educational simplified version)\n";
    std::cout << "======================================================\n";

    // -------------------------------------------------------------------------
    // 1. Solved cube.
    // -------------------------------------------------------------------------
    Cube3D cube;
    std::cout << "\n[1] Solved cube:\n";
    cube.print();

    // -------------------------------------------------------------------------
    // 2. Validate the solved cube — must pass.
    // -------------------------------------------------------------------------
    {
        ValidationResult r = validateCube(cube);
        std::cout << "[2] Validation of solved cube -> "
                  << (r.ok ? "OK\n" : ("FAIL: " + r.reason + "\n"));
    }

    // -------------------------------------------------------------------------
    // 3. Scramble a few moves and print.
    // -------------------------------------------------------------------------
    std::cout << "\n[3] Scrambling 5 random moves...\n";
    std::vector<Move> scramble = cube.shuffle(5);
    std::cout << "Scramble applied: ";
    printMoves(scramble);
    cube.print();

    // -------------------------------------------------------------------------
    // 4. Validate the scrambled cube — must still pass (any legal move
    //    sequence starting from solved is reachable).
    // -------------------------------------------------------------------------
    {
        ValidationResult r = validateCube(cube);
        std::cout << "[4] Validation of scrambled cube -> "
                  << (r.ok ? "OK\n" : ("FAIL: " + r.reason + "\n"));
        if (!r.ok) return 1;
    }

    // -------------------------------------------------------------------------
    // 5. Solve with BFS.
    // -------------------------------------------------------------------------
    {
        Cube3D forBFS = cube;
        BFSSolver bfs;
        std::cout << "\n[5] Solving with BFS...\n";
        std::vector<Move> solution = bfs.solve(forBFS);
        std::cout << "BFS solution (" << solution.size() << " moves): ";
        printMoves(solution);

        // Apply the solution to verify it really solves the cube.
        for (Move m : solution) forBFS.applyMove(m);
        std::cout << "After BFS solution, cube solved? "
                  << (forBFS.isSolved() ? "YES" : "NO") << "\n";
    }

    // -------------------------------------------------------------------------
    // 6. Solve with IDA*.
    // -------------------------------------------------------------------------
    {
        Cube3D forIDA = cube;
        IDAStarSolver ida;
        std::cout << "\n[6] Solving with IDA*...\n";
        std::vector<Move> solution = ida.solve(forIDA);
        std::cout << "IDA* solution (" << solution.size() << " moves): ";
        printMoves(solution);

        for (Move m : solution) forIDA.applyMove(m);
        std::cout << "After IDA* solution, cube solved? "
                  << (forIDA.isSolved() ? "YES" : "NO") << "\n";
    }

    // -------------------------------------------------------------------------
    // 7. Corrupt the cube on purpose and show the validator explaining WHY.
    // -------------------------------------------------------------------------
    std::cout << "\n[7] Corrupting one sticker to show validator error message.\n";
    {
        Cube3D bad; // fresh solved cube
        // Flip one sticker to an impossible color count (change UP center — but
        // centers can never change on a real cube, so this is invalid).
        bad.cube[UP][0][0] = 'Y';   // was 'W'
        ValidationResult r = validateCube(bad);
        std::cout << "Validation -> " << (r.ok ? "OK" : "FAIL")
                  << "\nReason: " << r.reason << "\n";
    }

    std::cout << "\n[8] Cube1D demo (same cube, alternate representation).\n";
    {
        Cube1D flat;                  // solved cube in flat form
        flat.applyMove(R);
        flat.applyMove(U);
        flat.print();
    }

    std::cout << "\nDone.\n";
    return 0;
}
