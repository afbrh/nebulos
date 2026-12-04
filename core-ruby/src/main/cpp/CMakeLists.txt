# libruby_main.so: ruby-src (../../../../../ruby-src, local branch nebulos-local), through its Nebulos CMake project.
cmake_minimum_required(VERSION 3.22)
project(ruby_nebulos C CXX)
get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../ruby-src" ABSOLUTE)
add_subdirectory("${PORT}/nebulos" port)
