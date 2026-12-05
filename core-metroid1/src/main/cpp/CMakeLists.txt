# libmetroid1_main.so: MetroidNESRecomp (../../../../../metroid1-src, local branch nebulos-local; NESRecomp's cycle runtime) with the code generated from
# the user's own ROM, + SDL2 linked in statically (the renamed copy made by metroid1-src/nebulos/rename_sdl.sh). One library: SDL's JNI functions and the
# game's SDL_main live together. The library holds recompiled game code: it is built on the player's Mac by the Mac builder (prep_extra._nes_library) and never goes into the APK.
# The project's own CMakeLists drives the build: its nesrecomp_add_cycle_game() makes an executable, so add_executable is switched to a shared library for that one target.
cmake_minimum_required(VERSION 3.22)
project(metroid1_nebulos C CXX)

get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../metroid1-src" ABSOLUTE)
if(NOT DEFINED HOSTBUILD)
  get_filename_component(HOSTBUILD "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../metroid1-build" ABSOLUTE)
endif()
set(NESRECOMP "${PORT}/nesrecomp")
if(NOT DEFINED ROM)
  set(ROM "${HOSTBUILD}/metroid.nes")
endif()
set(RECOMPILER "${HOSTBUILD}/mac/nesrecomp-host/NESRecomp")
foreach(needed "${ROM}" "${RECOMPILER}")
  if(NOT EXISTS "${needed}")
    message(FATAL_ERROR "missing ${needed}: build the Mac recompiler first (metroid1-src/nebulos/build_host.sh)")
  endif()
endforeach()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${PORT}/nebulos/deps/SDL2" sdl2 EXCLUDE_FROM_ALL)
set(SDL2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/sdlstub" CACHE PATH "" FORCE)

set(NESRECOMP_ROOT "${NESRECOMP}")
set(NESRECOMP_RECOMP_UI OFF CACHE STRING "" FORCE)
set(NESRECOMP_HOST_COMPILER "${RECOMPILER}")
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(METROID_VARIANT "usa")
set(NESRECOMP_GAME_VERSION "0.2.6")
set(NESRECOMP_BUILD_REVISION "nebulos")

# the project's own source tree (game files, tools, config) is the "current source" for its helper scripts
set(PROJ "${PORT}")
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
include("${NESRECOMP}/runner/cyc/project.cmake")

function(add_executable name)
  if(name STREQUAL "MetroidNESRecomp")
    add_library(${name} SHARED ${ARGN})
  else()
    _add_executable(${name} ${ARGN})
  endif()
endfunction()

nesrecomp_add_cycle_game(MetroidNESRecomp
    ROM "${ROM}" GAME_CONFIG "${PORT}/game-cycle-usa.toml"
    RECOMPILER "${RECOMPILER}" SEED_FILE "${PORT}/cyc_seeds_usa.txt"
    GAME_ID "metroid-nes" PLAYERS 1 REGION NTSC
    PASSWORD_SAVE "metroid.srm" PASSWORD_SAVE_LABEL "Password"
    HOST_EXTRAS "${PORT}/cyc_extras.c" "${PORT}/cycle_bridge.c" "${PORT}/password_writer.c" "${PORT}/metroid_ws.c" "${PORT}/metroid_ws_render.c"
        "${PORT}/metroid_ws_actors.c" "${PORT}/game_voxel.c")
nesrecomp_add_cycle_components(MetroidNESRecomp voxel)
set_target_properties(MetroidNESRecomp PROPERTIES OUTPUT_NAME metroid1_main LINKER_LANGUAGE CXX C_EXTENSIONS ON)
target_include_directories(MetroidNESRecomp PRIVATE "${PORT}" "${PORT}/nebulos")
target_sources(MetroidNESRecomp PRIVATE "${PORT}/nebulos/nebulos_bridge.c")
target_compile_definitions(MetroidNESRecomp PRIVATE NEBULOS METROID_CYCLE)
# SDL calls the program's entry as SDL_main
set_property(SOURCE "${NESRECOMP}/runner/cyc/cyc_host.c" APPEND PROPERTY COMPILE_DEFINITIONS main=SDL_main)
target_compile_options(MetroidNESRecomp PRIVATE -O3)
target_link_libraries(MetroidNESRecomp PRIVATE -Wl,--whole-archive SDL2-static -Wl,--no-whole-archive android log m)
target_link_options(MetroidNESRecomp PRIVATE -Wl,-z,max-page-size=16384 -Wl,--allow-multiple-definition)   # SDL2 is reached twice (the engine links it normally, whole-archive here keeps its JNI functions): the same objects
add_custom_target(metroid1_main DEPENDS MetroidNESRecomp)   # the name the Mac builder builds
