# libzelda2_main.so and libzelda2build.so: zelda2-src (../../../../../zelda2-src, local branch nebulos-local), through its Nebulos CMake project.
cmake_minimum_required(VERSION 3.22)
project(zelda2_app C CXX)
get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../zelda2-src" ABSOLUTE)
add_subdirectory("${PORT}/nebulos" port)
