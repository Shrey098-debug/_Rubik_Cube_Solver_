// main.cpp
// Driver program demonstrating all components:
//   1) Cube3D and CubeBitboard representations
//   2) Validation
//   3) BFS solver
//   4) IDA* solver (simple heuristic)
//   5) IDA* solver (pattern database heuristic — if the DB file exists)
//   6) CubeBitboard correctness cross-check

#include "Cube/Cube3D.h"
#include "Cube/Cube1D.h"
#include "Cube/CubeBitboard.h"
#include "Validator/CubeValidator.h"
#include "Solver/BFSSolver.h"
#include "Solver/IDAStarSolver.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>

static void printMoves(const std::vector<Move>& moves) {
    for (size_t i = 0; i < moves.size(); i++) {
        std::cout << moveName(moves[i]);
        if (i + 1 < moves.size()) std::cout << " ";
    }
    std::cout << "\n";
}

// Check if the database file exists.
static bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

int main() {
    std::cout << "======================================================\n";
    std::cout << "  Rubik's Cube Solver (educational simplified version)\n";
    std::cout << "======================================================\n";

    // -------------------------------------------------------------------------
    // 1. Solved cube
    // -------------------------------------------------------------------------
    Cube3D cube;
    std::cout << "\n[1] Solved cube:\n";
    cube.print();

    // -------------------------------------------------------------------------
    // 2. Validate solved cube
    // -------------------------------------------------------------------------
    {
        ValidationResult r = validateCube(cube);
        std::cout << "[2] Validation of solved cube -> "
                  << (r.ok ? "OK\n" : ("FAIL: " + r.reason + "\n"));
    }

    // -------------------------------------------------------------------------
    // 3. Scramble
    // -------------------------------------------------------------------------
    std::cout << "\n[3] Scrambling 5 random moves...\n";
    std::vector<Move> scramble = cube.shuffle(7);
    std::cout << "Scramble applied: ";
    printMoves(scramble);
    cube.print();

    // -------------------------------------------------------------------------
    // 4. Validate scrambled cube
    // -------------------------------------------------------------------------
    {
        ValidationResult r = validateCube(cube);
        std::cout << "[4] Validation of scrambled cube -> "
                  << (r.ok ? "OK\n" : ("FAIL: " + r.reason + "\n"));
        if (!r.ok) return 1;
    }

    // -------------------------------------------------------------------------
    // 5. BFS solve
    // -------------------------------------------------------------------------
    {
        Cube3D forBFS = cube;
        BFSSolver bfs;
        std::cout << "\n[5] Solving with BFS...\n";
        auto t0 = std::chrono::steady_clock::now();
        std::vector<Move> solution = bfs.solve(forBFS);
        auto t1 = std::chrono::steady_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1-t0).count();
        std::cout << "BFS solution (" << solution.size() << " moves, " << ms << "ms): ";
        printMoves(solution);
        for (Move m : solution) forBFS.applyMove(m);
        std::cout << "Solved? " << (forBFS.isSolved() ? "YES" : "NO") << "\n";
    }

    // -------------------------------------------------------------------------
    // 6. IDA* solve (simple heuristic)
    // -------------------------------------------------------------------------
    {
        Cube3D forIDA = cube;
        IDAStarSolver ida;
        std::cout << "\n[6] Solving with IDA* (simple heuristic)...\n";
        auto t0 = std::chrono::steady_clock::now();
        std::vector<Move> solution = ida.solve(forIDA);
        auto t1 = std::chrono::steady_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1-t0).count();
        std::cout << "IDA* solution (" << solution.size() << " moves, " << ms << "ms): ";
        printMoves(solution);
        for (Move m : solution) forIDA.applyMove(m);
        std::cout << "Solved? " << (forIDA.isSolved() ? "YES" : "NO") << "\n";
    }

    // -------------------------------------------------------------------------
    // 7. IDA* solve WITH pattern database (if the file exists)
    // -------------------------------------------------------------------------
    {
        std::string dbPath = "corner.patterndb";
        if (fileExists(dbPath)) {
            Cube3D forIDA_DB = cube;
            IDAStarSolver ida;
            std::cout << "\n[7] Solving with IDA* (corner pattern database)...\n";
            auto t0 = std::chrono::steady_clock::now();
            std::vector<Move> solution = ida.solveWithDB(forIDA_DB, dbPath);
            auto t1 = std::chrono::steady_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1-t0).count();
            std::cout << "IDA*+DB solution (" << solution.size() << " moves, " << ms << "ms): ";
            printMoves(solution);
            for (Move m : solution) forIDA_DB.applyMove(m);
            std::cout << "Solved? " << (forIDA_DB.isSolved() ? "YES" : "NO") << "\n";
        } else {
            std::cout << "\n[7] Skipping IDA*+DB (file '" << dbPath << "' not found).\n";
            std::cout << "    Run ./dbBuilder to generate it first.\n";
        }
    }

    // -------------------------------------------------------------------------
    // 8. Validator error demo
    // -------------------------------------------------------------------------
    std::cout << "\n[8] Corrupting one sticker to show validator error.\n";
    {
        Cube3D bad;
        bad.cube[UP][0][0] = 'Y';
        ValidationResult r = validateCube(bad);
        std::cout << "Validation -> " << (r.ok ? "OK" : "FAIL")
                  << "\nReason: " << r.reason << "\n";
    }

    // -------------------------------------------------------------------------
    // 9. CubeBitboard cross-check
    // -------------------------------------------------------------------------
    std::cout << "\n[9] CubeBitboard cross-check:\n";
    {
        // Apply the same scramble to both representations and verify they
        // produce the same visual output.
        Cube3D   c3d;
        CubeBitboard cbb;
        for (Move m : scramble) {
            c3d.applyMove(m);
            cbb.applyMove(m);
        }
        // Compare sticker-by-sticker.
        bool match = true;
        for (int f = 0; f < 6; f++)
            for (int r = 0; r < 3; r++)
                for (int c = 0; c < 3; c++)
                    if (c3d.getColor((Face)f, r, c) != cbb.getColor((Face)f, r, c))
                        match = false;
        std::cout << "Cube3D vs CubeBitboard after same scramble: "
                  << (match ? "MATCH" : "MISMATCH") << "\n";
        if (!match) {
            std::cout << "Cube3D:\n"; c3d.print();
            std::cout << "CubeBitboard:\n"; cbb.print();
        }
    }

    std::cout << "\nDone.\n";
    return 0;
}
