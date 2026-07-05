cmake_minimum_required(VERSION 3.15)
project(RubiksCubeSolver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT MSVC)
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

# Shared source files (everything except the two main() files).
set(COMMON_SOURCES
    Cube/CubeCommon.cpp
    Cube/Cube3D.cpp
    Cube/Cube1D.cpp
    Cube/CubeBitboard.cpp
    Validator/CubeValidator.cpp
    Solver/BFSSolver.cpp
    Solver/IDAStarSolver.cpp
    PatternDB/NibbleArray.cpp
    PatternDB/CornerPatternDB.cpp
    PatternDB/CornerDBBuilder.cpp
)

# Executable 1: the main solver + demo.
add_executable(RubiksCubeSolver main.cpp ${COMMON_SOURCES})
target_include_directories(RubiksCubeSolver PRIVATE ${CMAKE_SOURCE_DIR})

# Executable 2: the one-time database builder.
add_executable(dbBuilder dbBuilder.cpp ${COMMON_SOURCES})
target_include_directories(dbBuilder PRIVATE ${CMAKE_SOURCE_DIR})

# Executable 3: performance benchmark.
add_executable(benchmark benchmark.cpp ${COMMON_SOURCES})
target_include_directories(benchmark PRIVATE ${CMAKE_SOURCE_DIR})
