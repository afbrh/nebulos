# libSuperMarioBrosRecomp.so: SuperMarioBrosNESRecomp (../../../../../smb1-src, local branch nebulos-local; NESRecomp's cycle runtime) with the code generated
# from the user's own ROM, + SDL2 linked in statically (the renamed copy made by smb1-src/nebulos/rename_sdl.sh). The project's own CMakeLists is used as it
# is; its one executable is made a shared library here (SDL's JNI functions and the game's SDL_main live together). Run smb1-src/nebulos/build_host.sh first.
# The library holds recompiled game code: the Mac builder builds it from the player's ROM (mac-builder/prep_extra.py) and it never goes into the APK.
cmake_minimum_required(VERSION 3.24)
project(smb1_nebulos C CXX)

get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../smb1-src" ABSOLUTE)
if(NOT DEFINED HOSTBUILD)
  get_filename_component(HOSTBUILD "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../smb1-build" ABSOLUTE)
endif()
foreach(needed "${HOSTBUILD}/smb.nes" "${HOSTBUILD}/mac/nesrecomp-host/NESRecomp")
  if(NOT EXISTS "${needed}")
    message(FATAL_ERROR "missing ${needed}: run smb1-src/nebulos/build_host.sh")
  endif()
endforeach()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${PORT}/nebulos/deps/SDL2" sdl2 EXCLUDE_FROM_ALL)
set(SDL2_DIR "${PORT}/nebulos/cmake-sdl2" CACHE PATH "" FORCE)

set(NESRECOMP_ROM "${HOSTBUILD}/smb.nes" CACHE FILEPATH "" FORCE)
set(NESRECOMP_HOST_COMPILER "${HOSTBUILD}/mac/nesrecomp-host/NESRecomp" CACHE FILEPATH "" FORCE)
set(NESRECOMP_ROOT "${PORT}/nesrecomp" CACHE PATH "" FORCE)
set(NESRECOMP_RECOMP_UI "OFF" CACHE STRING "" FORCE)
set(SMB_ENABLE_NETPLAY OFF CACHE BOOL "" FORCE)

function(add_executable name)
  if(name STREQUAL "SuperMarioBrosRecomp")
    add_library(${name} SHARED ${ARGN})
  else()
    _add_executable(${name} ${ARGN})
  endif()
endfunction()
# (the project names some files through CMAKE_SOURCE_DIR, which stays this folder: its include folders are added below, and mods/preloaded here is empty)
add_subdirectory("${PORT}" smb1)

target_sources(SuperMarioBrosRecomp PRIVATE "${PORT}/nebulos/nebulos_bridge.c")
target_include_directories(SuperMarioBrosRecomp PRIVATE "${PORT}/nebulos" "${PORT}" "${PORT}/src")
target_compile_definitions(SuperMarioBrosRecomp PRIVATE NEBULOS)
# SDL calls the program's entry as SDL_main
set_property(SOURCE "${PORT}/nesrecomp/runner/cyc/cyc_host.c" TARGET_DIRECTORY SuperMarioBrosRecomp APPEND PROPERTY COMPILE_DEFINITIONS main=SDL_main)
# all of SDL2 (SDL2::SDL2 is its static library here): the Java side calls JNI functions nothing in the game refers to
target_link_libraries(SuperMarioBrosRecomp PRIVATE SDL2-static android log)
set_property(TARGET SuperMarioBrosRecomp PROPERTY LINK_LIBRARY_OVERRIDE "WHOLE_ARCHIVE,SDL2-static")
target_link_options(SuperMarioBrosRecomp PRIVATE -Wl,-z,max-page-size=16384)
