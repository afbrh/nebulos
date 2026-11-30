# libminish_main.so and libtmcbuild.so: minish-src (../../../../../minish-src, local branch nebulos-local), through its Nebulos CMake project.
cmake_minimum_required(VERSION 3.22)
project(tmc_nebulos C CXX)
get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../minish-src" ABSOLUTE)
add_subdirectory("${PORT}/nebulos" port)
