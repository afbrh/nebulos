# libgow_loader.so: the only native code of :core-gow that the APK carries. NativeActivity loads this library; its ANativeActivity_onCreate opens the game's
# library from the app's own folder (files/gow/game, put there by StagedGameLibrary: the Mac builder compiled it from the player's disc) and calls the game's own
# ANativeActivity_onCreate. The game library holds code recompiled from the player's game, so it is not in the APK.
cmake_minimum_required(VERSION 3.22)
project(gow_loader C)
add_library(gow_loader SHARED gow_loader.c)
target_link_libraries(gow_loader PRIVATE android log dl)
target_link_options(gow_loader PRIVATE -Wl,-z,max-page-size=16384)
