# libzelda1_main.so: LegendOfZeldaNESRecomp (../../../../../zelda1-src, local branch nebulos-local; NESRecomp's cycle runtime) with the code generated from
# the user's own ROM, + SDL2 linked in statically (the renamed copy made by zelda1-src/nebulos/rename_sdl.sh). One library: SDL's JNI functions and the
# game's SDL_main live together. Run zelda1-src/nebulos/build_host.sh first. The library holds recompiled game code: it is built on the player's Mac by zelda1-src/nebulos/build_android.sh (the Mac builder runs it) and never goes into the APK.
cmake_minimum_required(VERSION 3.22)
project(zelda1_nebulos C CXX)

get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../zelda1-src" ABSOLUTE)
if(NOT DEFINED HOSTBUILD)
  get_filename_component(HOSTBUILD "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../zelda1-build" ABSOLUTE)
endif()
set(NESRECOMP "${PORT}/nesrecomp")
if(NOT DEFINED ROM)
  set(ROM "${HOSTBUILD}/zelda.nes")
endif()
set(RECOMPILER "${HOSTBUILD}/mac/nesrecomp-host/NESRecomp")
foreach(needed "${ROM}" "${RECOMPILER}" "${HOSTBUILD}/mac/zelda_accepted_images.c")
  if(NOT EXISTS "${needed}")
    message(FATAL_ERROR "missing ${needed}: run zelda1-src/nebulos/build_host.sh")
  endif()
endforeach()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${PORT}/nebulos/deps/SDL2" sdl2 EXCLUDE_FROM_ALL)

# the same choices the project's own CMakeLists makes
set(NESRECOMP_ENABLE_MODS ON CACHE BOOL "" FORCE)
set(NESRECOMP_PPU_IMPL "HLE" CACHE STRING "" FORCE)
set(NESRECOMP_APU_OPERATION ON CACHE BOOL "" FORCE)
set(NESRECOMP_NATIVE_WAIT_LOOPS ON CACHE BOOL "" FORCE)
set(CMAKE_CXX_STANDARD 17)

# code generation from the ROM (what runner/cyc/project.cmake does for a desktop executable)
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
set(GEN "${CMAKE_CURRENT_BINARY_DIR}/cycle")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${NESRECOMP}/tools/cyc/prepare_project.py" --rom "${ROM}" --recompiler "${RECOMPILER}" --out "${GEN}"
    --game "${PORT}/config/cycle/game-cycle-usa11.toml" --seeds "${PORT}/config/cycle/cyc_seeds_usa11.txt" --captures "${PORT}/config/cycle/cyc_captures_usa11.txt"
  WORKING_DIRECTORY "${PORT}" RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "code generation failed:\n${output}\n${error}")
endif()
include("${GEN}/sources.cmake")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CYC_PROJECT_DEPENDS})

set(cyc "${NESRECOMP}/runner/cyc")
include("${cyc}/cyc.cmake")
include("${cyc}/hdpack.cmake")

add_library(zelda1_main SHARED
  ${NESRECOMP_CYC_SOURCES} ${CYC_PROJECT_SOURCES}
  "${PORT}/src/cyc_extras.c" "${PORT}/src/zelda_voxel.c" "${PORT}/src/zelda_world.c" "${PORT}/src/zelda_world_canvas.c" "${PORT}/src/zelda_world_rooms.c"
  "${PORT}/src/zelda_voxel_plugin.c" "${PORT}/src/zelda_quick_items.c" "${PORT}/src/zelda_remastered_artwork.c" "${PORT}/src/zelda_remastered_audio.c"
  "${cyc}/cyc_presentation.c" "${NESRECOMP}/runner/src/voxel_renderer.c" "${NESRECOMP}/runner/src/voxel_screen_profile.c" "${NESRECOMP}/runner/src/keybinds.c"
  "${NESRECOMP}/runner/src/mod_runtime.cpp" "${NESRECOMP}/runner/src/crc32.c"
  "${cyc}/cyc_sdl.c" "${cyc}/cyc_input.c" "${cyc}/cyc_settings.c" "${cyc}/cyc_tcp.c" "${cyc}/cyc_chat.c" "${cyc}/cyc_affinity.c" "${cyc}/cyc_shader.c"
  "${HOSTBUILD}/mac/zelda_accepted_images.c"
  "${PORT}/nebulos/nebulos_bridge.c")
nesrecomp_cyc_enable_hdpack(zelda1_main MODS)
set_target_properties(zelda1_main PROPERTIES LINKER_LANGUAGE CXX C_STANDARD 11 C_EXTENSIONS ON)
target_include_directories(zelda1_main PRIVATE ${NESRECOMP_CYC_INCLUDE_DIRS} "${NESRECOMP}/runner/include" "${PORT}/src" "${PORT}/nebulos")
target_compile_definitions(zelda1_main PRIVATE NEBULOS CYC_WITH_SDL CYC_WITH_GLSL CYC_MULTI_IMAGE=1 CYC_GAME_PLAYERS=1 NESRECOMP_GAME_PLAYERS=1 CYC_GAME_REGION=0
  "CYC_MOD_GAME_ID=\"legend-of-zelda-us\"" "CYC_MOD_ROM_CRC32=\"${CYC_PROJECT_MOD_CRC32}\"" "CYC_BUILD_VERSION=\"1.12.4\"" "CYC_BUILD_REVISION=\"nebulos\""
  NESRECOMP_ENABLE_MODS=1 NESRECOMP_NATIVE_INTERVALS=${CYC_PROJECT_NATIVE_INTERVALS} ZELDA_CYCLE ZELDA_USA11 NESRECOMP_CYCLE_PRESENTATION
  NESRECOMP_HDPACK_LAYER_PLANS=1 NESRECOMP_NATIVE_PRG_GUARDS=1 NESRECOMP_ISOLATED_NATIVE=1 NESRECOMP_VOXEL_RETAINED_TERRAIN=1)
# SDL calls the program's entry as SDL_main
set_property(SOURCE "${cyc}/cyc_host.c" APPEND PROPERTY COMPILE_DEFINITIONS main=SDL_main)
target_compile_options(zelda1_main PRIVATE -O3)
target_link_libraries(zelda1_main PRIVATE -Wl,--whole-archive SDL2-static -Wl,--no-whole-archive android log m)
target_link_options(zelda1_main PRIVATE -Wl,-z,max-page-size=16384)
