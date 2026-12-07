# Native PC build (x86-64) of The Wind Waker.
#
# This is separate from the decomp build (configure.py + ninja), which keeps producing the matching
# GameCube binaries. PC-specific code is guarded with TARGET_PC and the original code is kept.
# The Dolphin SDK is provided by Aurora (extern/aurora). pc/include holds shims that map TWW's SDK
# header layout onto Aurora's. The layout follows Dusklight (TwilitRealm/dusklight, TP's PC port).
cmake_minimum_required(VERSION 3.25)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING
            "Build type options: Debug Release RelWithDebInfo MinSizeRel" FORCE)
endif ()

project(wwpc LANGUAGES C CXX)

# Game version: GZLP01 (PAL, VERSION 3, the original target of this port) or GZLE01 (USA, VERSION 2).
set(WW_VERSION "GZLP01" CACHE STRING "GZLP01 or GZLE01")
if (WW_VERSION STREQUAL "GZLE01")
    set(WW_VERSION_ID 2)
elseif (WW_VERSION STREQUAL "GZLP01")
    set(WW_VERSION_ID 3)
else ()
    message(FATAL_ERROR "WW_VERSION must be GZLP01 or GZLE01")
endif ()

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    add_compile_options(
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wno-multichar>
            $<$<COMPILE_LANGUAGE:CXX>:-Wno-trigraphs>
            $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-declarations>
            # The decomp code relies on narrowing conversions and other leniencies that MSVC /permissive allows.
            $<$<COMPILE_LANGUAGE:CXX>:-Wno-c++11-narrowing>
            $<$<COMPILE_LANGUAGE:CXX>:-Wno-narrowing>
            $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
            $<$<COMPILE_LANGUAGE:C,CXX>:-w>
    )
elseif (CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    add_compile_options(
            $<$<COMPILE_LANGUAGE:C,CXX>:/bigobj>
            $<$<COMPILE_LANGUAGE:C,CXX>:/MP>
            $<$<COMPILE_LANGUAGE:C,CXX>:/FS>
            $<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>
            $<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>
            $<$<COMPILE_LANGUAGE:C,CXX>:/W0>
            $<$<COMPILE_LANGUAGE:C,CXX>:/we4715>
            $<$<COMPILE_LANGUAGE:C,CXX>:/we4716>
            $<$<COMPILE_LANGUAGE:C,CXX>:/we4129>
    )
endif ()

if (ANDROID)
    # bionic's fortify turns bcopy/bzero into macros, which clash with JASCalc's declarations.
    add_compile_options(-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0)
endif ()

set(AURORA_ENABLE_DVD ON CACHE BOOL "" FORCE)
set(AURORA_ENABLE_CARD ON CACHE BOOL "" FORCE)
set(AURORA_ENABLE_THP ON CACHE BOOL "" FORCE)
set(AURORA_ENABLE_RMLUI OFF CACHE BOOL "" FORCE)

# Local fixes to the pinned Aurora commit, kept as patches in pc/patches/aurora. Each is applied
# once (skipped when it already reverse-applies).
find_package(Git REQUIRED)
file(GLOB WW_AURORA_PATCHES ${CMAKE_SOURCE_DIR}/pc/patches/aurora/*.patch)
foreach (patch IN LISTS WW_AURORA_PATCHES)
    execute_process(COMMAND ${GIT_EXECUTABLE} apply --reverse --check --ignore-whitespace ${patch}
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/extern/aurora RESULT_VARIABLE already_applied
            OUTPUT_QUIET ERROR_QUIET)
    if (NOT already_applied EQUAL 0)
        execute_process(COMMAND ${GIT_EXECUTABLE} apply --ignore-whitespace ${patch}
                WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/extern/aurora RESULT_VARIABLE apply_failed)
        if (apply_failed)
            message(FATAL_ERROR "Failed to apply ${patch} to extern/aurora")
        endif ()
        message(STATUS "Applied ${patch}")
    endif ()
endforeach ()

add_subdirectory(extern/aurora EXCLUDE_FROM_ALL)
target_compile_definitions(aurora_mtx PRIVATE MTX_USE_PS=1)

# Headers and defines shared by every game target.
add_library(ww_game_headers INTERFACE)
target_compile_definitions(ww_game_headers INTERFACE
        TARGET_PC=1 AVOID_UB=1 VERSION=${WW_VERSION_ID} MTX_USE_PS=1 NDEBUG=1)
# Order matters: the shims in pc/include and Aurora's SDK headers must win over the GameCube
# SDK headers in include/dolphin.
target_include_directories(ww_game_headers INTERFACE
        ${CMAKE_SOURCE_DIR}/pc/include
        ${CMAKE_SOURCE_DIR}/extern/aurora/include
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/assets/${WW_VERSION}
        ${CMAKE_SOURCE_DIR}/build/${WW_VERSION}/include
)
target_link_libraries(ww_game_headers INTERFACE aurora::core)
if (CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    # /permissive and /Zc:strictStrings-: the decomp code passes string literals as char* and relies
    # on other pre-C++11 leniencies.
    target_compile_options(ww_game_headers INTERFACE /FIpc_compat.h
            $<$<COMPILE_LANGUAGE:CXX>:/permissive> $<$<COMPILE_LANGUAGE:CXX>:/Zc:strictStrings->
            # Pointer truncation is a real bug on 64-bit; make it an error.
            /we4311 /we4302 /we4312)
else ()
    target_compile_options(ww_game_headers INTERFACE "SHELL:-include pc_compat.h")
endif ()

include(files.cmake)

function(ww_add_lib name)
    add_library(${name} STATIC ${ARGN})
    target_link_libraries(${name} PUBLIC ww_game_headers)
endfunction()

ww_add_lib(ww_pc
        pc/src/intrinsics.c
        pc/src/globals.cpp
        pc/src/os/OSThread.cpp
        pc/src/os/OSMutex.cpp
        pc/src/os/OSContext.cpp
        pc/src/os/os_stubs.cpp
        pc/src/os/OSAlarm.cpp
        pc/src/os/relaunch.cpp
        pc/src/sdk_stubs.cpp
        pc/src/audio/pc_audio.cpp
        pc/src/audio/pc_dsp.cpp
        pc/src/rel_init.cpp
        pc/src/input_script.cpp
        pc/src/input/controls.cpp
        pc/src/input/keyboard_mouse.cpp
        pc/src/display/display.cpp
        pc/src/os/user_files.cpp
        pc/src/hud/button_icons.cpp
        pc/src/gfx/capture_readback.cpp
        pc/src/gfx/hd_ao.cpp
        pc/src/gfx/hd_bloom.cpp
        pc/src/gfx/hd_shadows.cpp
        pc/src/gfx/hd_godrays.cpp
        pc/src/gfx/hd_post.cpp
        pc/src/gfx/hd_dof.cpp
        pc/src/gfx/hd_lighting.cpp
        pc/src/crash_handler.cpp
        pc/src/mods/opening_skip.cpp
        pc/src/gameplay/gameplay.cpp
        pc/src/gameplay/snapshots.cpp
        pc/src/ui/settings_menu.cpp
        pc/src/dev/warp.cpp)
# pc/src/gfx (aurora/gfx.hpp): the Dawn headers; the library comes with Aurora.
target_include_directories(ww_pc PRIVATE $<TARGET_PROPERTY:dawn::webgpu_dawn,INTERFACE_INCLUDE_DIRECTORIES>)
# snapshots.cpp: the thumbnails are PNG (the libpng Aurora builds).
target_link_libraries(ww_pc PRIVATE PNG::PNG)
if (WIN32)
    target_link_libraries(ww_pc PUBLIC dbghelp psapi)
endif ()
ww_add_lib(ww_helpers src/helpers/cast.cpp src/helpers/offset_ptr.cpp src/helpers/string.cpp)
target_link_libraries(ww_helpers PRIVATE fmt::fmt)

# Libraries ported so far. Each one is a static library built from the lists in files.cmake.
set(WW_PC_LIBS SSystem JSupport JKernel JUtility JGadget J2DGraph
        JMath JRenderer JFramework J3DGraphBase J3DGraphAnimator J3DGraphLoader J3DU
        JParticle JMessage JStage JStudio JStudio_JStage JStudio_JAudio JStudio_JParticle
        JStudio_JMessage JStudioToolLibrary JAudio JAZelAudio
        machine c framework dolzel DynamicLink f_pc_profile_lst)
foreach (lib IN LISTS WW_PC_LIBS)
    ww_add_lib(ww_${lib} ${LIB_${lib}_FILES})
endforeach ()

# Smoke test executable: Aurora window, disc access and (once ported) JSystem archive loading.
# m_Do_printf provides OSReport/OSPanic for the game; the smoke test has its own.
if (NOT ANDROID)
add_executable(wwpc_smoke pc/src/smoke_main.cpp pc/src/os/OSReport.cpp)
target_link_libraries(wwpc_smoke PRIVATE ww_game_headers ww_JUtility ww_J2DGraph ww_JKernel ww_JGadget ww_JSupport ww_pc aurora::mtx aurora::main aurora::gx aurora::vi aurora::dvd aurora::os)
if (COMMAND aurora_copy_runtime_dlls)
    aurora_copy_runtime_dlls(wwpc_smoke)
endif ()
endif ()

# The REL actor modules, linked statically on PC (one library for all of them).
set(WW_ACTOR_FILES)
foreach (lib IN LISTS ALL_LIBS)
    if (lib MATCHES "^d_a_")
        list(APPEND WW_ACTOR_FILES ${LIB_${lib}_FILES})
    endif ()
endforeach ()
ww_add_lib(ww_actors ${WW_ACTOR_FILES})
if (MSVC)
    # Defer each module's static constructors until it is linked, like REL loading did
    # (see pc/include/pc/rel_init_seg.h and pc/src/rel_init.cpp).
    target_compile_options(ww_actors PRIVATE /FIpc/rel_init_seg.h)
    set(_rel_modules_inc "")
    set(_rel_id 0)
    foreach (lib IN LISTS ALL_LIBS)
        if (lib MATCHES "^d_a_")
            set_source_files_properties(${LIB_${lib}_FILES} PROPERTIES
                    COMPILE_DEFINITIONS "WWREL_SECTION=\".wwrel$${lib}~1\"")
            string(APPEND _rel_modules_inc "PC_REL_MODULE(${_rel_id}, \"${lib}\", \".wwrel$${lib}~0\", \".wwrel$${lib}~2\")
")
            math(EXPR _rel_id "${_rel_id} + 1")
        endif ()
    endforeach ()
    file(WRITE ${CMAKE_BINARY_DIR}/generated/rel_modules.inc "${_rel_modules_inc}")
    target_include_directories(ww_pc PRIVATE ${CMAKE_BINARY_DIR}/generated)
endif ()

# The game. The entry point is m_Do_main.cpp (main is renamed aurora_main by aurora/main.h).
set(WW_GAME_LIBS ww_helpers ww_pc ww_actors)
foreach (lib IN LISTS WW_PC_LIBS)
    list(APPEND WW_GAME_LIBS ww_${lib})
endforeach ()
if (ANDROID)
    # Android: the game is a shared library that SDL's activity loads (SDL_main is aurora::main's entry).
    add_library(wwpc SHARED pc/src/game_main_stub.cpp)
    set_target_properties(wwpc PROPERTIES OUTPUT_NAME wwpc_main)
    target_link_libraries(wwpc PRIVATE log android EGL)
    # The Nebulos virtual gamepad (SDL joystick injected from the host activity) and SDL's JNI entry points.
    if (NEBULOS_VPAD_SOURCE)
        target_sources(wwpc PRIVATE ${NEBULOS_VPAD_SOURCE})
    endif ()
    target_link_options(wwpc PRIVATE -Wl,-u,JNI_OnLoad -Wl,-u,SDL_main -Wl,-z,max-page-size=16384)
else ()
    add_executable(wwpc pc/src/game_main_stub.cpp)
endif ()
target_link_libraries(wwpc PRIVATE ww_game_headers ${WW_GAME_LIBS}
        aurora::main aurora::gx aurora::gd aurora::si aurora::vi aurora::pad aurora::mtx
        aurora::os aurora::dvd aurora::card aurora::thp)
# JKRHeap.cpp replaces the global operator new/delete on PC. Pull it in before the CRT's
# versions get picked to resolve the first reference.
if (MSVC)
    target_link_options(wwpc PRIVATE
            "/INCLUDE:??2@YAPEAX_K@Z" "/INCLUDE:??3@YAXPEAX@Z" "/INCLUDE:??_U@YAPEAX_K@Z"
            "/INCLUDE:??_V@YAXPEAX@Z")
endif ()
if (COMMAND aurora_copy_runtime_dlls AND NOT ANDROID)
    aurora_copy_runtime_dlls(wwpc)
endif ()
# A windowed app (no console window when started from the shortcut); stdout/stderr then go to a
# log file (pc_log_file_init), or wherever the caller redirects them.
if (WIN32)
    set_target_properties(wwpc PROPERTIES WIN32_EXECUTABLE TRUE)
    if (MSVC)
        target_link_options(wwpc PRIVATE "/ENTRY:mainCRTStartup")
    endif ()
endif ()
