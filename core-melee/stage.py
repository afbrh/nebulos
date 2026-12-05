#!/usr/bin/env python3
"""Stage the Melee Unlocked Android port's native libraries and SDL's Java for :core-melee.

Reads  ../../meleeunlocked-work/build-android/{libmelee_main.so, sdl2/libSDL2melee.so}   (built from ../../meleeunlocked-src/port/android, NDK clang)
       ../../meleeunlocked-work/deps/SDL2-melee/android-project/.../org/meleesdl/app/*.java   (SDL 2.30.11, Java package renamed from org.libsdl.app)
Writes ./staged/{java,jniLibs/arm64-v8a}. The game library itself (libmelee_game.so, the decompiled game built with GCC) is NOT part of the APK: the Accreator stages it.
"""
import shutil, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
W = HERE.parent.parent / "meleeunlocked-work"
OUT = HERE / "staged"
STRIP = Path.home() / "Library/Android/sdk/ndk/29.0.14206865/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
if OUT.exists():
    shutil.rmtree(OUT)
(OUT / "jniLibs/arm64-v8a").mkdir(parents=True)
shutil.copytree(W / "deps/SDL2-melee/android-project/app/src/main/java/org", OUT / "java/org")
for src, name in ((W / "build-android/libmelee_main.so", "libmelee_main.so"), (W / "build-android/sdl2/libSDL2melee.so", "libSDL2melee.so")):
    dst = OUT / "jniLibs/arm64-v8a" / name
    shutil.copy2(src, dst)
    subprocess.run([str(STRIP), "--strip-unneeded", str(dst)], check=True)
    print("staged", name, dst.stat().st_size)
