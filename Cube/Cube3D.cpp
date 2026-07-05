// Cube3D.cpp
// Implementation of the 3D-array cube representation.
// The move code is copied (with new names) from the original project so the
// rotation semantics are unchanged; only the surrounding structure is simpler.

#include "Cube3D.h"
#include <cstdlib>
#include <ctime>
#include <iostream>

// -----------------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------------

Cube3D::Cube3D() {
    // Fill every face with its own solved color.
    // Face 0 (UP) gets W, face 1 (LEFT) gets G, and so on.
    for (int face = 0; face < 6; face++) {
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                cube[face][row][col] = colorLetter((Color)face);
            }
        }
    }
}

// -----------------------------------------------------------------------------
// Simple accessors
// -----------------------------------------------------------------------------

Color Cube3D::getColor(Face face, int row, int col) const {
    // Convert the letter stored in the array back into a Color enum.
    char ch = cube[face][row][col];
    switch (ch) {
        case 'W': return WHITE;
        case 'G': return GREEN;
        case 'R': return RED;
        case 'B': return BLUE;
        case 'O': return ORANGE;
        case 'Y': return YELLOW;
    }
    return WHITE; // unreachable
}

bool Cube3D::isSolved() const {
    // A face is solved when every sticker on it equals the face's own color.
    // The color assigned to face i is Color(i), so we compare with that.
    for (int face = 0; face < 6; face++) {
        char expected = colorLetter((Color)face);
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                if (cube[face][row][col] != expected) return false;
            }
        }
    }
    return true;
}

bool Cube3D::operator==(const Cube3D& other) const {
    // Two cubes match only if every one of the 54 stickers matches.
    for (int f = 0; f < 6; f++)
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                if (cube[f][r][c] != other.cube[f][r][c]) return false;
    return true;
}

std::string Cube3D::toString() const {
    // Walk through the cube in a fixed order and append each sticker.
    // The resulting 54-character string uniquely identifies the state.
    std::string s;
    s.reserve(54);
    for (int f = 0; f < 6; f++)
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                s.push_back(cube[f][r][c]);
    return s;
}

// -----------------------------------------------------------------------------
// Rotating a single face 90 degrees clockwise
// -----------------------------------------------------------------------------

void Cube3D::rotateFaceClockwise(int faceIndex) {
    // Step 1: copy the current face into a temporary 3x3 grid so we can
    // read the old values while we overwrite the real ones.
    char old[3][3];
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            old[r][c] = cube[faceIndex][r][c];

    // Step 2: write each sticker in its rotated position.
    // For a 90-degree clockwise turn: new[r][c] = old[2-c][r].
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            cube[faceIndex][r][c] = old[2 - c][r];
}

// -----------------------------------------------------------------------------
// The 6 basic face turns (U, D, L, R, F, B)
// Each one:
//   1) rotates its own face clockwise
//   2) cycles the four strips of stickers on the neighboring faces
//
// The exact index math below is copied from the original project so we know it
// is correct. We just renamed the source variable "cube" and split it into
// clearly-labeled steps.
// -----------------------------------------------------------------------------

void Cube3D::moveU() {
    rotateFaceClockwise(UP);
    // Save the top row of the BACK face, then shift the rings:
    //   BACK top row  <- LEFT top row
    //   LEFT top row  <- FRONT top row
    //   FRONT top row <- RIGHT top row
    //   RIGHT top row <- (old) BACK top row
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[BACK][0][2 - i];
    for (int i = 0; i < 3; i++) cube[BACK][0][2 - i]  = cube[LEFT][0][2 - i];
    for (int i = 0; i < 3; i++) cube[LEFT][0][2 - i]  = cube[FRONT][0][2 - i];
    for (int i = 0; i < 3; i++) cube[FRONT][0][2 - i] = cube[RIGHT][0][2 - i];
    for (int i = 0; i < 3; i++) cube[RIGHT][0][2 - i] = saved[i];
}

void Cube3D::moveUPrime() { moveU(); moveU(); moveU(); } // 3 clockwise = 1 counter-clockwise
void Cube3D::moveU2()     { moveU(); moveU(); }         // 2 clockwise = 180 degrees

void Cube3D::moveL() {
    rotateFaceClockwise(LEFT);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[UP][i][0];
    for (int i = 0; i < 3; i++) cube[UP][i][0]        = cube[BACK][2 - i][2];
    for (int i = 0; i < 3; i++) cube[BACK][2 - i][2]  = cube[DOWN][i][0];
    for (int i = 0; i < 3; i++) cube[DOWN][i][0]      = cube[FRONT][i][0];
    for (int i = 0; i < 3; i++) cube[FRONT][i][0]     = saved[i];
}
void Cube3D::moveLPrime() { moveL(); moveL(); moveL(); }
void Cube3D::moveL2()     { moveL(); moveL(); }

void Cube3D::moveF() {
    rotateFaceClockwise(FRONT);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[UP][2][i];
    for (int i = 0; i < 3; i++) cube[UP][2][i]        = cube[LEFT][2 - i][2];
    for (int i = 0; i < 3; i++) cube[LEFT][2 - i][2]  = cube[DOWN][0][2 - i];
    for (int i = 0; i < 3; i++) cube[DOWN][0][2 - i]  = cube[RIGHT][i][0];
    for (int i = 0; i < 3; i++) cube[RIGHT][i][0]     = saved[i];
}
void Cube3D::moveFPrime() { moveF(); moveF(); moveF(); }
void Cube3D::moveF2()     { moveF(); moveF(); }

void Cube3D::moveR() {
    rotateFaceClockwise(RIGHT);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[UP][2 - i][2];
    for (int i = 0; i < 3; i++) cube[UP][2 - i][2]    = cube[FRONT][2 - i][2];
    for (int i = 0; i < 3; i++) cube[FRONT][2 - i][2] = cube[DOWN][2 - i][2];
    for (int i = 0; i < 3; i++) cube[DOWN][2 - i][2]  = cube[BACK][i][0];
    for (int i = 0; i < 3; i++) cube[BACK][i][0]      = saved[i];
}
void Cube3D::moveRPrime() { moveR(); moveR(); moveR(); }
void Cube3D::moveR2()     { moveR(); moveR(); }

void Cube3D::moveB() {
    rotateFaceClockwise(BACK);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[UP][0][2 - i];
    for (int i = 0; i < 3; i++) cube[UP][0][2 - i]     = cube[RIGHT][2 - i][2];
    for (int i = 0; i < 3; i++) cube[RIGHT][2 - i][2]  = cube[DOWN][2][i];
    for (int i = 0; i < 3; i++) cube[DOWN][2][i]       = cube[LEFT][i][0];
    for (int i = 0; i < 3; i++) cube[LEFT][i][0]       = saved[i];
}
void Cube3D::moveBPrime() { moveB(); moveB(); moveB(); }
void Cube3D::moveB2()     { moveB(); moveB(); }

void Cube3D::moveD() {
    rotateFaceClockwise(DOWN);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[FRONT][2][i];
    for (int i = 0; i < 3; i++) cube[FRONT][2][i] = cube[LEFT][2][i];
    for (int i = 0; i < 3; i++) cube[LEFT][2][i]  = cube[BACK][2][i];
    for (int i = 0; i < 3; i++) cube[BACK][2][i]  = cube[RIGHT][2][i];
    for (int i = 0; i < 3; i++) cube[RIGHT][2][i] = saved[i];
}
void Cube3D::moveDPrime() { moveD(); moveD(); moveD(); }
void Cube3D::moveD2()     { moveD(); moveD(); }

// -----------------------------------------------------------------------------
// Dispatch and undo
// -----------------------------------------------------------------------------

void Cube3D::applyMove(Move m) {
    // A big switch to call the correct face-turn function.
    // Using a switch keeps everything explicit and easy to trace in a debugger.
    switch (m) {
        case U:      moveU();      break;
        case UPRIME: moveUPrime(); break;
        case U2:     moveU2();     break;
        case D:      moveD();      break;
        case DPRIME: moveDPrime(); break;
        case D2:     moveD2();     break;
        case L:      moveL();      break;
        case LPRIME: moveLPrime();break;
        case L2:     moveL2();     break;
        case R:      moveR();      break;
        case RPRIME: moveRPrime();break;
        case R2:     moveR2();     break;
        case F:      moveF();      break;
        case FPRIME: moveFPrime();break;
        case F2:     moveF2();     break;
        case B:      moveB();      break;
        case BPRIME: moveBPrime();break;
        case B2:     moveB2();     break;
    }
}

void Cube3D::undoMove(Move m) {
    // Applying the inverse move undoes it.
    applyMove(inverseMove(m));
}

// -----------------------------------------------------------------------------
// Utilities
// -----------------------------------------------------------------------------

void Cube3D::print() const {
    // Layout:
    //         U U U
    //         U U U
    //         U U U
    //
    // L L L   F F F   R R R   B B B
    // L L L   F F F   R R R   B B B
    // L L L   F F F   R R R   B B B
    //
    //         D D D
    //         D D D
    //         D D D

    std::cout << "\n";
    // Top: UP face indented
    for (int r = 0; r < 3; r++) {
        std::cout << "        ";
        for (int c = 0; c < 3; c++) std::cout << cube[UP][r][c] << " ";
        std::cout << "\n";
    }
    std::cout << "\n";

    // Middle strip: LEFT | FRONT | RIGHT | BACK, row by row
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) std::cout << cube[LEFT][r][c]  << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[FRONT][r][c] << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[RIGHT][r][c] << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[BACK][r][c]  << " ";
        std::cout << "\n";
    }
    std::cout << "\n";

    // Bottom: DOWN face indented
    for (int r = 0; r < 3; r++) {
        std::cout << "        ";
        for (int c = 0; c < 3; c++) std::cout << cube[DOWN][r][c] << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
}

std::vector<Move> Cube3D::shuffle(int numMoves) {
    // Seed the random generator on first call so different runs give different
    // scrambles. Using a static bool keeps it simple.
    static bool seeded = false;
    if (!seeded) { std::srand((unsigned)std::time(nullptr)); seeded = true; }

    std::vector<Move> performed;
    for (int i = 0; i < numMoves; i++) {
        Move m = (Move)(std::rand() % NUM_MOVES);
        applyMove(m);
        performed.push_back(m);
    }
    return performed;
}
