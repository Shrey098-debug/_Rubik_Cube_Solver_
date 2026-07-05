// BFSSolver.cpp
// Plain breadth-first search. We identify cube states by their 54-character
// string so we can put them in a std::unordered_map easily.

#include "BFSSolver.h"
#include <queue>
#include <unordered_map>
#include <string>
#include <algorithm>

std::vector<Move> BFSSolver::solve(const Cube3D& startCube) {
    // If already solved, return an empty move list.
    if (startCube.isSolved()) return {};

    // BFS keeps a frontier of states to explore. For each state we also want
    // to remember which move brought us there, so we can trace the solution
    // back at the end.
    struct BackPointer {
        std::string previousState;  // 54-char string of the parent state
        Move        moveUsed;       // move applied to the parent to reach here
    };

    std::queue<Cube3D> frontier;
    std::unordered_map<std::string, BackPointer> visited;

    // Seed the search with the start state.
    frontier.push(startCube);
    visited[startCube.toString()] = { "", U /*dummy*/ };

    // Marker string used for the start state's parent (empty string means "no
    // parent"). We rely on toString() never producing an empty string.
    std::string startKey    = startCube.toString();
    std::string solvedKey;   // Filled in when we find the solved state.

    // Standard BFS loop: pop one state, try every move, push the ones we
    // haven't seen.
    while (!frontier.empty()) {
        Cube3D current = frontier.front();
        frontier.pop();

        std::string currentKey = current.toString();

        // If we found the solved cube, stop.
        if (current.isSolved()) {
            solvedKey = currentKey;
            break;
        }

        // Try each of the 18 possible moves.
        for (int i = 0; i < NUM_MOVES; i++) {
            Move m = (Move)i;
            current.applyMove(m);

            std::string newKey = current.toString();
            if (visited.find(newKey) == visited.end()) {
                // Record how we got here, then queue it up.
                visited[newKey] = { currentKey, m };
                frontier.push(current);
            }

            // Undo the move so we're back to the state we popped.
            current.undoMove(m);
        }
    }

    // If BFS finished without finding the solved cube, return nothing.
    if (solvedKey.empty()) return {};

    // Walk backwards through the back-pointer chain to collect the moves.
    std::vector<Move> moves;
    std::string key = solvedKey;
    while (key != startKey) {
        BackPointer bp = visited[key];
        moves.push_back(bp.moveUsed);
        key = bp.previousState;
    }

    // We collected the moves in reverse order (last move first), so flip.
    std::reverse(moves.begin(), moves.end());
    return moves;
}
