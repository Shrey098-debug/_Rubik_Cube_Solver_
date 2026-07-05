// Cube1D.cpp
// Flat-array cube. Move logic mirrors Cube3D but uses idx() to compute the
// flat index for each (face, row, col).

#include "Cube1D.h"
#include <iostream>

Cube1D::Cube1D() {
    // Same idea as Cube3D: each face gets filled with its own color.
    for (int face = 0; face < 6; face++)
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                cube[idx(face, r, c)] = colorLetter((Color)face);
}

Color Cube1D::getColor(Face face, int row, int col) const {
    char ch = cube[idx((int)face, row, col)];
    switch (ch) {
        case 'W': return WHITE;
        case 'G': return GREEN;
        case 'R': return RED;
        case 'B': return BLUE;
        case 'O': return ORANGE;
        case 'Y': return YELLOW;
    }
    return WHITE;
}

bool Cube1D::isSolved() const {
    for (int face = 0; face < 6; face++) {
        char expected = colorLetter((Color)face);
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                if (cube[idx(face, r, c)] != expected) return false;
    }
    return true;
}

std::string Cube1D::toString() const {
    return std::string(cube, cube + 54);
}

void Cube1D::rotateFaceClockwise(int face) {
    // Copy the face into a small buffer so we can safely overwrite in place.
    char old[9];
    for (int i = 0; i < 9; i++) old[i] = cube[face * 9 + i];

    // Same 90-degree clockwise formula as Cube3D: new[r][c] = old[2-c][r].
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            cube[idx(face, r, c)] = old[(2 - c) * 3 + r];
}

// The moves below are direct translations of the Cube3D moves, using idx()
// wherever Cube3D used cube[face][row][col].

void Cube1D::moveU() {
    rotateFaceClockwise(UP);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[idx(BACK, 0, 2 - i)];
    for (int i = 0; i < 3; i++) cube[idx(BACK, 0, 2 - i)]  = cube[idx(LEFT, 0, 2 - i)];
    for (int i = 0; i < 3; i++) cube[idx(LEFT, 0, 2 - i)]  = cube[idx(FRONT, 0, 2 - i)];
    for (int i = 0; i < 3; i++) cube[idx(FRONT, 0, 2 - i)] = cube[idx(RIGHT, 0, 2 - i)];
    for (int i = 0; i < 3; i++) cube[idx(RIGHT, 0, 2 - i)] = saved[i];
}
void Cube1D::moveUPrime() { moveU(); moveU(); moveU(); }
void Cube1D::moveU2()     { moveU(); moveU(); }

void Cube1D::moveL() {
    rotateFaceClockwise(LEFT);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[idx(UP, i, 0)];
    for (int i = 0; i < 3; i++) cube[idx(UP, i, 0)]       = cube[idx(BACK, 2 - i, 2)];
    for (int i = 0; i < 3; i++) cube[idx(BACK, 2 - i, 2)] = cube[idx(DOWN, i, 0)];
    for (int i = 0; i < 3; i++) cube[idx(DOWN, i, 0)]     = cube[idx(FRONT, i, 0)];
    for (int i = 0; i < 3; i++) cube[idx(FRONT, i, 0)]    = saved[i];
}
void Cube1D::moveLPrime() { moveL(); moveL(); moveL(); }
void Cube1D::moveL2()     { moveL(); moveL(); }

void Cube1D::moveF() {
    rotateFaceClockwise(FRONT);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[idx(UP, 2, i)];
    for (int i = 0; i < 3; i++) cube[idx(UP, 2, i)]        = cube[idx(LEFT, 2 - i, 2)];
    for (int i = 0; i < 3; i++) cube[idx(LEFT, 2 - i, 2)]  = cube[idx(DOWN, 0, 2 - i)];
    for (int i = 0; i < 3; i++) cube[idx(DOWN, 0, 2 - i)]  = cube[idx(RIGHT, i, 0)];
    for (int i = 0; i < 3; i++) cube[idx(RIGHT, i, 0)]     = saved[i];
}
void Cube1D::moveFPrime() { moveF(); moveF(); moveF(); }
void Cube1D::moveF2()     { moveF(); moveF(); }

void Cube1D::moveR() {
    rotateFaceClockwise(RIGHT);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[idx(UP, 2 - i, 2)];
    for (int i = 0; i < 3; i++) cube[idx(UP, 2 - i, 2)]    = cube[idx(FRONT, 2 - i, 2)];
    for (int i = 0; i < 3; i++) cube[idx(FRONT, 2 - i, 2)] = cube[idx(DOWN, 2 - i, 2)];
    for (int i = 0; i < 3; i++) cube[idx(DOWN, 2 - i, 2)]  = cube[idx(BACK, i, 0)];
    for (int i = 0; i < 3; i++) cube[idx(BACK, i, 0)]      = saved[i];
}
void Cube1D::moveRPrime() { moveR(); moveR(); moveR(); }
void Cube1D::moveR2()     { moveR(); moveR(); }

void Cube1D::moveB() {
    rotateFaceClockwise(BACK);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[idx(UP, 0, 2 - i)];
    for (int i = 0; i < 3; i++) cube[idx(UP, 0, 2 - i)]     = cube[idx(RIGHT, 2 - i, 2)];
    for (int i = 0; i < 3; i++) cube[idx(RIGHT, 2 - i, 2)]  = cube[idx(DOWN, 2, i)];
    for (int i = 0; i < 3; i++) cube[idx(DOWN, 2, i)]       = cube[idx(LEFT, i, 0)];
    for (int i = 0; i < 3; i++) cube[idx(LEFT, i, 0)]       = saved[i];
}
void Cube1D::moveBPrime() { moveB(); moveB(); moveB(); }
void Cube1D::moveB2()     { moveB(); moveB(); }

void Cube1D::moveD() {
    rotateFaceClockwise(DOWN);
    char saved[3];
    for (int i = 0; i < 3; i++) saved[i] = cube[idx(FRONT, 2, i)];
    for (int i = 0; i < 3; i++) cube[idx(FRONT, 2, i)] = cube[idx(LEFT, 2, i)];
    for (int i = 0; i < 3; i++) cube[idx(LEFT, 2, i)]  = cube[idx(BACK, 2, i)];
    for (int i = 0; i < 3; i++) cube[idx(BACK, 2, i)]  = cube[idx(RIGHT, 2, i)];
    for (int i = 0; i < 3; i++) cube[idx(RIGHT, 2, i)] = saved[i];
}
void Cube1D::moveDPrime() { moveD(); moveD(); moveD(); }
void Cube1D::moveD2()     { moveD(); moveD(); }

void Cube1D::applyMove(Move m) {
    switch (m) {
        case U:      moveU();      break;  case UPRIME: moveUPrime(); break;  case U2: moveU2(); break;
        case D:      moveD();      break;  case DPRIME: moveDPrime(); break;  case D2: moveD2(); break;
        case L:      moveL();      break;  case LPRIME: moveLPrime(); break;  case L2: moveL2(); break;
        case R:      moveR();      break;  case RPRIME: moveRPrime(); break;  case R2: moveR2(); break;
        case F:      moveF();      break;  case FPRIME: moveFPrime(); break;  case F2: moveF2(); break;
        case B:      moveB();      break;  case BPRIME: moveBPrime(); break;  case B2: moveB2(); break;
    }
}

void Cube1D::undoMove(Move m) { applyMove(inverseMove(m)); }

void Cube1D::print() const {
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        std::cout << "        ";
        for (int c = 0; c < 3; c++) std::cout << cube[idx(UP, r, c)] << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) std::cout << cube[idx(LEFT, r, c)]  << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[idx(FRONT, r, c)] << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[idx(RIGHT, r, c)] << " ";
        std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[idx(BACK, r, c)]  << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        std::cout << "        ";
        for (int c = 0; c < 3; c++) std::cout << cube[idx(DOWN, r, c)] << " ";
        std::cout << "\n";
    }
    std::cout << "\n";
}
