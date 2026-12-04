# libemerald_main.so and libemeraldbuild.so: emerald-src (../../../../../emerald-src, local branch nebulos-local), through its Nebulos CMake project.
cmake_minimum_required(VERSION 3.22)
project(emerald_nebulos C CXX)
get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../emerald-src" ABSOLUTE)
add_subdirectory("${PORT}/nebulos" port)
