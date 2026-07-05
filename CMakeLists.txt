cmake_minimum_required(VERSION 3.15)
project(RubiksCubeSolver CXX)

# Use C++17 as requested.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optional: turn on warnings so beginner mistakes get caught by the compiler.
if(NOT MSVC)
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Every .cpp file in the project. Listed explicitly so newcomers can see
# exactly what makes up the executable.
add_executable(RubiksCubeSolver
    main.cpp

    Cube/CubeCommon.cpp
    Cube/Cube3D.cpp
    Cube/Cube1D.cpp

    Validator/CubeValidator.cpp

    Solver/BFSSolver.cpp
    Solver/IDAStarSolver.cpp
)

# So that "#include \"Cube/Cube3D.h\"" style includes work from anywhere.
target_include_directories(RubiksCubeSolver PRIVATE ${CMAKE_SOURCE_DIR})
