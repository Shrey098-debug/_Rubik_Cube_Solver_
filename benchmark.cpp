// benchmark.cpp
// ============================================================================
// PERFORMANCE BENCHMARK
// ============================================================================
// Measures:
//   1) Raw speed: Cube3D vs CubeBitboard for move application + hashing
//   2) BFS solver: what depth can it handle? Timing per depth.
//   3) IDA* (simple heuristic): what depth can it handle? Timing per depth.
//   4) IDA* (pattern database): what depth can it handle? Timing per depth.
// ============================================================================

#include "Cube/Cube3D.h"
#include "Cube/CubeBitboard.h"
#include "Cube/CubeCommon.h"
#include "Solver/BFSSolver.h"
#include "Solver/IDAStarSolver.h"

#include <iostream>
#include <vector>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <unordered_set>

using Clock = std::chrono::steady_clock;
using ms    = std::chrono::milliseconds;
using us    = std::chrono::microseconds;

// ============================================================================
// Part 1: Raw move-speed comparison
// ============================================================================
// We apply 10 million random moves and measure how long each representation
// takes. This isolates the cost of applyMove + undoMove, which is the inner
// loop of every solver.

static void benchmarkRawSpeed() {
    std::cout << "==========================================================\n";
    std::cout << " PART 1: Raw move speed (10 million apply + undo cycles)\n";
    std::cout << "==========================================================\n\n";

    const int N = 10'000'000;

    // Pre-generate random moves so the loop only measures move logic.
    std::vector<Move> moves(N);
    srand(12345);
    for (int i = 0; i < N; i++) moves[i] = (Move)(rand() % 18);

    // --- Cube3D ---
    {
        Cube3D cube;
        auto t0 = Clock::now();
        for (int i = 0; i < N; i++) {
            cube.applyMove(moves[i]);
        }
        auto t1 = Clock::now();
        for (int i = N - 1; i >= 0; i--) {
            cube.undoMove(moves[i]);
        }
        auto t2 = Clock::now();

        long long applyMs = std::chrono::duration_cast<us>(t1 - t0).count();
        long long undoMs  = std::chrono::duration_cast<us>(t2 - t1).count();
        std::cout << "  Cube3D:\n";
        std::cout << "    Apply " << N << " moves:  " << applyMs / 1000.0 << " ms  ("
                  << (double)applyMs / N * 1000 << " ns/move)\n";
        std::cout << "    Undo  " << N << " moves:  " << undoMs / 1000.0 << " ms  ("
                  << (double)undoMs / N * 1000 << " ns/move)\n";
        std::cout << "    Solved after undo? " << (cube.isSolved() ? "YES" : "NO") << "\n\n";
    }

    // --- CubeBitboard ---
    {
        CubeBitboard cube;
        auto t0 = Clock::now();
        for (int i = 0; i < N; i++) {
            cube.applyMove(moves[i]);
        }
        auto t1 = Clock::now();
        for (int i = N - 1; i >= 0; i--) {
            cube.undoMove(moves[i]);
        }
        auto t2 = Clock::now();

        long long applyMs = std::chrono::duration_cast<us>(t1 - t0).count();
        long long undoMs  = std::chrono::duration_cast<us>(t2 - t1).count();
        std::cout << "  CubeBitboard:\n";
        std::cout << "    Apply " << N << " moves:  " << applyMs / 1000.0 << " ms  ("
                  << (double)applyMs / N * 1000 << " ns/move)\n";
        std::cout << "    Undo  " << N << " moves:  " << undoMs / 1000.0 << " ms  ("
                  << (double)undoMs / N * 1000 << " ns/move)\n";
        std::cout << "    Solved after undo? " << (cube.isSolved() ? "YES" : "NO") << "\n\n";
    }

    // --- Hashing comparison ---
    {
        const int HASH_N = 5'000'000;
        Cube3D c3d;
        CubeBitboard cbb;
        // Scramble both the same way.
        for (int i = 0; i < 20; i++) {
            Move m = moves[i];
            c3d.applyMove(m);
            cbb.applyMove(m);
        }

        // Hash Cube3D (toString + std::hash<string>)
        volatile size_t sink = 0;
        auto t0 = Clock::now();
        for (int i = 0; i < HASH_N; i++) {
            sink += std::hash<std::string>()(c3d.toString());
        }
        auto t1 = Clock::now();
        long long c3dHashUs = std::chrono::duration_cast<us>(t1 - t0).count();

        // Hash CubeBitboard (XOR of 6 uint64s)
        auto t2 = Clock::now();
        for (int i = 0; i < HASH_N; i++) {
            sink += cbb.hash();
        }
        auto t3 = Clock::now();
        long long cbbHashUs = std::chrono::duration_cast<us>(t3 - t2).count();

        std::cout << "  Hashing (" << HASH_N << " calls):\n";
        std::cout << "    Cube3D (toString + std::hash):  " << c3dHashUs / 1000.0 << " ms  ("
                  << (double)c3dHashUs / HASH_N * 1000 << " ns/hash)\n";
        std::cout << "    CubeBitboard (XOR):             " << cbbHashUs / 1000.0 << " ms  ("
                  << (double)cbbHashUs / HASH_N * 1000 << " ns/hash)\n";
        std::cout << "    Speedup: " << std::fixed << std::setprecision(1)
                  << (double)c3dHashUs / cbbHashUs << "x\n\n";
        (void)sink;
    }
}

// ============================================================================
// Helper: generate a scramble of exactly 'depth' moves, avoiding back-to-back
// same-face moves (so the optimal solution is very likely 'depth' moves).
// ============================================================================

static std::vector<Move> generateScramble(int depth) {
    std::vector<Move> scramble;
    int lastFace = -1;
    for (int i = 0; i < depth; i++) {
        int face, variant;
        do {
            face = rand() % 6;
        } while (face == lastFace);
        variant = rand() % 3;   // CW, CCW, or 180
        scramble.push_back((Move)(face * 3 + variant));
        lastFace = face;
    }
    return scramble;
}

// ============================================================================
// Part 2: BFS depth limits
// ============================================================================

static void benchmarkBFS() {
    std::cout << "==========================================================\n";
    std::cout << " PART 2: BFS solver — depth vs time\n";
    std::cout << "==========================================================\n";
    std::cout << " (BFS explores ALL states at each depth level.\n";
    std::cout << "  Memory grows exponentially: ~15^d states in queue.)\n\n";

    std::cout << std::setw(7) << "Depth" << std::setw(12) << "Time"
              << std::setw(10) << "Moves" << "  Status\n";
    std::cout << std::string(45, '-') << "\n";

    srand(999);

    for (int depth = 1; depth <= 7; depth++) {
        // Generate a scramble.
        std::vector<Move> scramble = generateScramble(depth);
        Cube3D cube;
        for (Move m : scramble) cube.applyMove(m);

        BFSSolver bfs;
        auto t0 = Clock::now();
        std::vector<Move> sol = bfs.solve(cube);
        auto t1 = Clock::now();
        long long elapsed = std::chrono::duration_cast<ms>(t1 - t0).count();

        // Verify
        Cube3D check = cube;
        for (Move m : sol) check.applyMove(m);

        std::cout << std::setw(7) << depth
                  << std::setw(8) << elapsed << " ms"
                  << std::setw(8) << sol.size() << "    "
                  << (check.isSolved() ? "OK" : "WRONG") << "\n";

        // If it took more than 30 seconds, stop.
        if (elapsed > 15000) {
            std::cout << "  (stopping — BFS too slow beyond depth " << depth << ")\n";
            break;
        }
    }
    std::cout << "\n";
}

// ============================================================================
// Part 3: IDA* (simple heuristic) depth limits
// ============================================================================

static void benchmarkIDASimple() {
    std::cout << "==========================================================\n";
    std::cout << " PART 3: IDA* (simple heuristic) — depth vs time\n";
    std::cout << "==========================================================\n";
    std::cout << " (Simple heuristic = max(cornerMismatch/12, edgeMismatch/8).\n";
    std::cout << "  Weak lower bound → lots of unnecessary exploration at depth > 7.)\n\n";

    std::cout << std::setw(7) << "Depth" << std::setw(12) << "Time"
              << std::setw(10) << "Moves" << "  Status\n";
    std::cout << std::string(45, '-') << "\n";

    srand(777);

    for (int depth = 1; depth <= 9; depth++) {
        std::vector<Move> scramble = generateScramble(depth);
        Cube3D cube;
        for (Move m : scramble) cube.applyMove(m);

        IDAStarSolver ida;
        auto t0 = Clock::now();
        std::vector<Move> sol = ida.solve(cube);
        auto t1 = Clock::now();
        long long elapsed = std::chrono::duration_cast<ms>(t1 - t0).count();

        Cube3D check = cube;
        for (Move m : sol) check.applyMove(m);

        std::cout << std::setw(7) << depth
                  << std::setw(8) << elapsed << " ms"
                  << std::setw(8) << sol.size() << "    "
                  << (check.isSolved() ? "OK" : "WRONG") << "\n";

        if (elapsed > 30000) {
            std::cout << "  (stopping — IDA* simple too slow beyond depth " << depth << ")\n";
            break;
        }
    }
    std::cout << "\n";
}

// ============================================================================
// Part 4: IDA* (pattern database) depth limits — if corner.patterndb exists
// ============================================================================

static void benchmarkIDAWithDB() {
    std::string dbPath = "corner.patterndb";
    std::ifstream f(dbPath);
    if (!f.good()) {
        std::cout << "==========================================================\n";
        std::cout << " PART 4: IDA* (pattern database) — SKIPPED\n";
        std::cout << "==========================================================\n";
        std::cout << " (File '" << dbPath << "' not found. Run ./dbBuilder first.)\n\n";
        return;
    }
    f.close();

    std::cout << "==========================================================\n";
    std::cout << " PART 4: IDA* (corner pattern database) — depth vs time\n";
    std::cout << "==========================================================\n";
    std::cout << " (Perfect corner heuristic = exact min moves to solve corners.\n";
    std::cout << "  Much tighter bound → can handle deep scrambles.)\n\n";

    std::cout << std::setw(7) << "Depth" << std::setw(12) << "Time"
              << std::setw(10) << "Moves" << "  Status\n";
    std::cout << std::string(45, '-') << "\n";

    srand(555);

    for (int depth = 1; depth <= 20; depth++) {
        std::vector<Move> scramble = generateScramble(depth);
        Cube3D cube;
        for (Move m : scramble) cube.applyMove(m);

        IDAStarSolver ida;
        auto t0 = Clock::now();
        std::vector<Move> sol = ida.solveWithDB(cube, dbPath);
        auto t1 = Clock::now();
        long long elapsed = std::chrono::duration_cast<ms>(t1 - t0).count();

        Cube3D check = cube;
        for (Move m : sol) check.applyMove(m);

        std::cout << std::setw(7) << depth
                  << std::setw(8) << elapsed << " ms"
                  << std::setw(8) << sol.size() << "    "
                  << (check.isSolved() ? "OK" : "WRONG") << "\n";

        if (elapsed > 120000) {
            std::cout << "  (stopping — IDA*+DB too slow beyond depth " << depth << ")\n";
            break;
        }
    }
    std::cout << "\n";
}

// ============================================================================
// Part 5: Memory comparison
// ============================================================================

static void showSizes() {
    std::cout << "==========================================================\n";
    std::cout << " PART 5: Memory footprint\n";
    std::cout << "==========================================================\n\n";
    std::cout << "  sizeof(Cube3D):        " << sizeof(Cube3D) << " bytes  (54 chars + padding)\n";
    std::cout << "  sizeof(CubeBitboard):  " << sizeof(CubeBitboard) << " bytes  (6 x uint64_t + solved config)\n";
    std::cout << "\n  In a BFS queue with 1 million states:\n";
    std::cout << "    Cube3D:       ~" << sizeof(Cube3D) * 1000000 / 1024 / 1024 << " MB\n";
    std::cout << "    CubeBitboard: ~" << sizeof(CubeBitboard) * 1000000 / 1024 / 1024 << " MB\n\n";
}

int main() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║     RUBIK'S CUBE SOLVER — PERFORMANCE BENCHMARK        ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n\n";

    showSizes();
    benchmarkRawSpeed();
    benchmarkBFS();
    benchmarkIDASimple();
    //benchmarkIDAWithDB();

    return 0;
}
