// dbBuilder.cpp
// Standalone program that builds the corner pattern database.
// Run this ONCE to generate "corner.patterndb". Then the main solver can
// use IDA*+DB mode.
//
// Usage:   ./dbBuilder
// Output:  corner.patterndb  (~44 MB file)
// Time:    ~10 minutes on M4 Mac, ~15-20 minutes on older hardware.

#include "PatternDB/CornerDBBuilder.h"
#include <iostream>
#include <chrono>

int main() {
    std::cout << "=== Corner Pattern Database Builder ===\n\n";
    std::cout << "This will BFS over all 88,179,840 corner configurations.\n";
    std::cout << "It takes about 10-15 minutes and produces a ~44 MB file.\n\n";

    auto t0 = std::chrono::steady_clock::now();
    CornerDBBuilder::buildAndSave("corner.patterndb");
    auto t1 = std::chrono::steady_clock::now();

    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(t1 - t0).count();
    std::cout << "\nTotal build time: " << seconds << " seconds ("
              << seconds / 60 << " min " << seconds % 60 << " sec)\n";

    return 0;
}
