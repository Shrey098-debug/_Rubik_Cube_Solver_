// CubeValidator.h
// Checks whether a given cube state is a state that a real Rubik's cube could
// physically be in. If someone paints stickers by hand, or types in a scramble
// by hand, they can easily produce an "impossible" cube that no sequence of
// moves can reach. Trying to solve such a cube with BFS or IDA* would loop
// forever, so we validate first.
//
// See the top of CubeValidator.cpp for a beginner-friendly explanation of
// every mathematical rule this file checks.

#ifndef CUBE_VALIDATOR_H
#define CUBE_VALIDATOR_H

#include "../Cube/Cube3D.h"
#include <string>

// The result of a validation attempt.
// If ok == true the cube is solvable. Otherwise reason explains why not.
struct ValidationResult {
    bool ok;
    std::string reason;
};

// Run every check on the cube and report the first failing check (or ok).
ValidationResult validateCube(const Cube3D& cube);

// Convenience wrapper: return true if the cube is solvable, false otherwise.
bool isSolvable(const Cube3D& cube);

#endif
