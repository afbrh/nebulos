#!/usr/bin/env python3
"""Stage SafeHouse's Android sources and native libraries for :core-sly (run after SafeHouse's `build-package.py --native-only`).

Reads  ../../safehouse-src  (local clone of FridiNaTor1/SafeHouse, branch/worktree with nebulos-local changes, never pushed:
                              SDL2's Java package org.libsdl.app -> org.slysdl.app in its source, rebuilt libSDL2.so)
Writes ./staged/{java,res,jniLibs/arm64-v8a}

What is changed on the way in (the Nebulos APK carries other cores' org.libsdl.app, libSDL2.so, FFmpeg and adrenotools hook libraries):
  * Java: org.libsdl.app -> org.slysdl.app, the library name "SDL2" -> "SDLy".
  * Native libraries: renamed with SAME-LENGTH names (SONAME / DT_NEEDED / dlopen strings are replaced in place, so no ELF tool is needed).
"""
import re, shutil, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SH = HERE.parent.parent / "safehouse-src"
OUT = HERE / "staged"
LIBMAP = {   # same length each
    "libSDL2.so": "libSDLy.so",
    "libavcodec.so": "libsvcodec.so",
    "libavformat.so": "libsvformat.so",
    "libavutil.so": "libsvutil.so",
    "libswscale.so": "libsyscale.so",
    "libswresample.so": "libsyresample.so",
    "libhook_impl.so": "libslyh_impl.so",
    "libmain_hook.so": "libmain_slyh.so",
    "libfile_redirect_hook.so": "libfile_redirect_slyh.so",
    "libgsl_alloc_hook.so": "libgsl_alloc_slyh.so",
}
for a, b in LIBMAP.items():
    assert len(a) == len(b), (a, b)
SKIP = {"libc++_shared.so"}          # the app's own copy (one libc++ for every core)

if OUT.exists():
    shutil.rmtree(OUT)
(OUT / "java/org/safehouse/android").mkdir(parents=True)
(OUT / "java/org/slysdl/app").mkdir(parents=True)
(OUT / "jniLibs/arm64-v8a").mkdir(parents=True)

main = SH / "android/app/src/main"
for f in (main / "java/org/safehouse/android").glob("*.java"):
    s = f.read_text().replace("org.libsdl.app", "org.slysdl.app").replace('"SDL2"', '"SDLy"')
    (OUT / "java/org/safehouse/android" / f.name).write_text(s)
for f in (main / "java/org/libsdl/app").glob("*.java"):
    s = f.read_text().replace("org.libsdl.app", "org.slysdl.app").replace('"SDL2"', '"SDLy"')
    (OUT / "java/org/slysdl/app" / f.name).write_text(s)
# Nebulos's crash guard ends any non-shell process that shows no game launch within 5 s (a sticky-service restart guard): SafeHouse's processes are started by its own
# launcher, not by the shell, so each says it is on purpose.
KEEP = "com.noryan.nebulos.api.crash.NebulosCrashGuard.keepProcess();"
def inject(name, anchor):
    f = OUT / "java/org/safehouse/android" / name
    t = f.read_text()
    assert anchor in t, (name, anchor)
    f.write_text(t.replace(anchor, anchor + " " + KEEP, 1))
inject("LauncherActivity.java", "super.onCreate(state);")
inject("GameActivity.java", "super.onCreate(state);")
inject("ExtractorService.java", "started = true;")
inject("RuntimeToolService.java", "started = true;")
shutil.copytree(main / "res", OUT / "res")

libs = SH / "build/android-package/arm64-v8a/jniLibs/arm64-v8a"
for f in sorted(libs.glob("*.so")):
    if f.name in SKIP:
        continue
    data = f.read_bytes()
    for a, b in LIBMAP.items():
        data = data.replace(a.encode() + b"\0", b.encode() + b"\0")
    (OUT / "jniLibs/arm64-v8a" / LIBMAP.get(f.name, f.name)).write_bytes(data)
    print("staged", f.name, "->", LIBMAP.get(f.name, f.name))
leftover = [f.name for f in (OUT / "jniLibs/arm64-v8a").glob("*.so") if re.search(rb"org[_/]libsdl", f.read_bytes())]
if leftover:
    sys.exit("old SDL package name still in: " + ", ".join(leftover))
