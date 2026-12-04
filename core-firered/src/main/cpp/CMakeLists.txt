# libfirered_main.so: firered-src (../../../../../firered-src, local branch nebulos-local), through its Nebulos CMake project.
cmake_minimum_required(VERSION 3.22)
project(firered_nebulos C CXX)
get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../firered-src" ABSOLUTE)
add_subdirectory("${PORT}/nebulos" port)
