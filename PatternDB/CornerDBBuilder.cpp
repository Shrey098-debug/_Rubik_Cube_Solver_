// CornerDBBuilder.cpp
// The BFS that populates the corner pattern database.

#include "CornerDBBuilder.h"
#include "../Cube/CubeBitboard.h"
#include <queue>
#include <iostream>

bool CornerDBBuilder::buildAndSave(const std::string& filePath, int maxDepth) {
    CornerPatternDB db;

    // Start from the solved cube.
    CubeBitboard solvedCube;

    // The solved cube's corner index is 0 (identity permutation, zero
    // orientations). Set its depth to 0.
    db.setNumMoves(solvedCube, 0);

    // BFS queue.
    std::queue<CubeBitboard> frontier;
    frontier.push(solvedCube);

    int currentDepth = 0;

    std::cout << "Building corner pattern database...\n";
    std::cout << "Depth 0: 1 state\n";

    // Level-by-level BFS. We process one full "depth ring" at a time so we
    // can print progress and know when to stop.
    while (!frontier.empty() && currentDepth < maxDepth) {
        // How many states are in the queue at the current depth?
        int levelSize = (int)frontier.size();
        currentDepth++;

        int newStatesAtThisDepth = 0;

        // Process every state in this level.
        for (int count = 0; count < levelSize; count++) {
            CubeBitboard node = frontier.front();
            frontier.pop();

            // Try each of the 18 moves.
            for (int i = 0; i < NUM_MOVES; i++) {
                Move m = (Move)i;

                // Apply the move.
                node.applyMove(m);

                // Check if this corner configuration is new or found at a
                // shorter depth.
                uint8_t oldDepth = db.getNumMoves(node);
                if (currentDepth < (int)oldDepth) {
                    // This is a new or improved entry.
                    db.setNumMoves(node, (uint8_t)currentDepth);
                    frontier.push(node);
                    newStatesAtThisDepth++;
                }

                // Undo the move to get back to the original state.
                node.undoMove(m);
            }
        }

        std::cout << "Depth " << currentDepth << ": "
                  << newStatesAtThisDepth << " new states  (total filled: "
                  << db.getNumFilled() << " / " << CORNER_DB_SIZE << ")\n";

        // If the database is completely full, we're done.
        if (db.isFull()) {
            std::cout << "Database complete!\n";
            break;
        }
    }

    // Save to disk.
    std::cout << "Saving to " << filePath << " ...\n";
    db.saveToFile(filePath);
    std::cout << "Done! File size: ~" << (db.getNumFilled() / 2 / 1024 / 1024) << " MB\n";

    return true;
}
