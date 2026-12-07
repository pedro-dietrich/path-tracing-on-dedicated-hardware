# Minimum CMake version
cmake_minimum_required(VERSION 3.31)

# Top-level project
project("Path Tracing on Dedicated Hardware")

# Library location for the application linking
set(meltdown_DIR "${CMAKE_CURRENT_BINARY_DIR}/Engine")

# Library and application directories
add_subdirectory("Engine")
add_subdirectory("Application")
add_subdirectory("ImageCompare")
