# libsotc_loader.so: the only native code of :core-sotc that the APK carries. NativeActivity loads this library; its ANativeActivity_onCreate opens the game's
# library from the app's own folder (files/sotc/game, put there by StagedGameLibrary: the Mac builder compiled it from the player's disc) and calls the game's own
# ANativeActivity_onCreate. The game library holds code recompiled from the player's game, so it is not in the APK.
cmake_minimum_required(VERSION 3.22)
project(sotc_loader C)
add_library(sotc_loader SHARED sotc_loader.c)
target_link_libraries(sotc_loader PRIVATE android log dl)
target_link_options(sotc_loader PRIVATE -Wl,-z,max-page-size=16384)
