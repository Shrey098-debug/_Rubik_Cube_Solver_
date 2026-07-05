// Cube3D.h
// A Rubik's Cube stored as a 3D array of characters:
//     cube[face][row][col]
// This is the easiest representation to picture in your head.
// Each cell holds the letter of a color: 'W', 'G', 'R', 'B', 'O', 'Y'.

#ifndef CUBE_3D_H
#define CUBE_3D_H

#include "CubeCommon.h"
#include <string>
#include <vector>

class Cube3D {
public:
    // The actual cube data. Public so the validator (a separate module)
    // can read stickers directly without going through many wrapper calls.
    // 6 faces, each face is a 3x3 grid.
    char cube[6][3][3];

    // Build a solved cube. Each face is filled with its own color.
    Cube3D();

    // Return the color at (face, row, col).
    Color getColor(Face face, int row, int col) const;

    // Return true if every face is a single color (i.e. the cube is solved).
    bool isSolved() const;

    // Perform a single move on the cube.
    void applyMove(Move m);

    // Perform the reverse of a move.
    void undoMove(Move m);

    // Print the cube in the classic unfolded layout.
    void print() const;

    // Turn the whole cube into one 54-character string. Two cubes with the
    // same string are the same state, so the string is perfect for hashing
    // in the BFS and IDA* solvers.
    std::string toString() const;

    // Randomly shuffle the cube with the given number of moves and return the
    // list of moves that were applied. Useful for testing.
    std::vector<Move> shuffle(int numMoves);

    // Equality: two cubes are equal if every sticker matches.
    bool operator==(const Cube3D& other) const;

    // The individual face-turn functions. They are the "atoms" that applyMove
    // dispatches to. They live in the .cpp file because there are 18 of them.
    void moveU();  void moveUPrime();  void moveU2();
    void moveD();  void moveDPrime();  void moveD2();
    void moveL();  void moveLPrime();  void moveL2();
    void moveR();  void moveRPrime();  void moveR2();
    void moveF();  void moveFPrime();  void moveF2();
    void moveB();  void moveBPrime();  void moveB2();

private:
    // Rotate one face 90 degrees clockwise. Every face-turn starts with this
    // step, then the four surrounding strips are cycled.
    void rotateFaceClockwise(int faceIndex);
};

#endif
