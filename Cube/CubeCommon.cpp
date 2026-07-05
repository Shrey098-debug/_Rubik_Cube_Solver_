// CubeCommon.cpp
// Implements the tiny helper functions declared in CubeCommon.h.

#include "CubeCommon.h"

// Turn a Color into a single character. Used everywhere we print the cube.
char colorLetter(Color c) {
    // A plain switch is the easiest thing to read.
    switch (c) {
        case WHITE:  return 'W';
        case GREEN:  return 'G';
        case RED:    return 'R';
        case BLUE:   return 'B';
        case ORANGE: return 'O';
        case YELLOW: return 'Y';
    }
    return '?'; // Never reached, but keeps the compiler happy.
}

// Turn a Move into a printable string.
std::string moveName(Move m) {
    switch (m) {
        case L:      return "L";
        case LPRIME: return "L'";
        case L2:     return "L2";
        case R:      return "R";
        case RPRIME: return "R'";
        case R2:     return "R2";
        case U:      return "U";
        case UPRIME: return "U'";
        case U2:     return "U2";
        case D:      return "D";
        case DPRIME: return "D'";
        case D2:     return "D2";
        case F:      return "F";
        case FPRIME: return "F'";
        case F2:     return "F2";
        case B:      return "B";
        case BPRIME: return "B'";
        case B2:     return "B2";
    }
    return "?";
}

// Return the move that undoes the given move.
// A clockwise turn is undone by a counter-clockwise turn, and vice versa.
// A 180-degree turn is undone by another 180-degree turn.
Move inverseMove(Move m) {
    switch (m) {
        case L:      return LPRIME;
        case LPRIME: return L;
        case L2:     return L2;
        case R:      return RPRIME;
        case RPRIME: return R;
        case R2:     return R2;
        case U:      return UPRIME;
        case UPRIME: return U;
        case U2:     return U2;
        case D:      return DPRIME;
        case DPRIME: return D;
        case D2:     return D2;
        case F:      return FPRIME;
        case FPRIME: return F;
        case F2:     return F2;
        case B:      return BPRIME;
        case BPRIME: return B;
        case B2:     return B2;
    }
    return m;
}
