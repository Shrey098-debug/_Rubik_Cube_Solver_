// Cube1D.h
// A Rubik's Cube stored as a flat 54-element array of characters.
// This is another representation for the same cube — some people find a flat
// array easier to reason about than a 3D one because the whole state is one
// contiguous block of memory.
//
// The mapping from (face, row, col) to an index is:
//     index = face * 9 + row * 3 + col

#ifndef CUBE_1D_H
#define CUBE_1D_H

#include "CubeCommon.h"
#include <string>

class Cube1D {
public:
    // The 54 stickers in one flat array. Public for the same reason as in
    // Cube3D: the validator wants direct access.
    char cube[54];

    Cube1D();

    Color getColor(Face face, int row, int col) const;
    bool  isSolved() const;
    void  applyMove(Move m);
    void  undoMove(Move m);
    void  print() const;
    std::string toString() const;

    // Same 18 face-turn functions as Cube3D, but working on the flat array.
    void moveU();  void moveUPrime();  void moveU2();
    void moveD();  void moveDPrime();  void moveD2();
    void moveL();  void moveLPrime();  void moveL2();
    void moveR();  void moveRPrime();  void moveR2();
    void moveF();  void moveFPrime();  void moveF2();
    void moveB();  void moveBPrime();  void moveB2();

private:
    // Convert (face, row, col) into a single index in the flat array.
    static int idx(int face, int row, int col) { return face * 9 + row * 3 + col; }

    // Rotate one face 90 degrees clockwise in place.
    void rotateFaceClockwise(int faceIndex);
};

#endif
