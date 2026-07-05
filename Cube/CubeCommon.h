// CubeCommon.h
// Shared enums and helpers used by every Cube representation and every Solver.
// Kept in one small header so any file can include it without pulling in a heavy
// class.

#ifndef CUBE_COMMON_H
#define CUBE_COMMON_H

#include <string>
#include <vector>

// The 6 faces of the cube. The integer value of each entry is used as the
// first index into the cube array, so the order matters and must stay fixed.
enum Face {
    UP    = 0,
    LEFT  = 1,
    FRONT = 2,
    RIGHT = 3,
    BACK  = 4,
    DOWN  = 5
};

// The 6 colors. Each face has one "solved" color assigned to it:
//   UP    -> WHITE
//   LEFT  -> GREEN
//   FRONT -> RED
//   RIGHT -> BLUE
//   BACK  -> ORANGE
//   DOWN  -> YELLOW
// (Same convention as the original project.)
enum Color {
    WHITE  = 0,
    GREEN  = 1,
    RED    = 2,
    BLUE   = 3,
    ORANGE = 4,
    YELLOW = 5
};

// The 18 possible face turns.
// A single letter (F) means "90 degrees clockwise looking at that face".
// A letter followed by PRIME means "90 degrees counter-clockwise".
// A letter followed by 2 means "180 degrees" (direction does not matter).
enum Move {
    L, LPRIME, L2,
    R, RPRIME, R2,
    U, UPRIME, U2,
    D, DPRIME, D2,
    F, FPRIME, F2,
    B, BPRIME, B2
};

// Number of possible moves. Handy in loops.
const int NUM_MOVES = 18;

// Return the letter used to print a color: WHITE -> 'W', etc.
char colorLetter(Color c);

// Return a printable name for a move: U -> "U", UPRIME -> "U'", U2 -> "U2".
std::string moveName(Move m);

// Return the move that undoes m. Example: inverse(U) == UPRIME, inverse(U2) == U2.
Move inverseMove(Move m);

#endif
