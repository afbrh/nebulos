"""Games whose data the device used to make from the game file on the first launch, made on the Mac instead.

Each preparer writes into the stage folder: `stage/internal/<rel>` is copied to the app's own folder on the device, `stage/card/<rel>` to the SD card.
TARGETS says which folders a game owns (so they can be copied and deleted); `prepare()` makes them and returns a small summary."""
import hashlib, json, os, shutil, subprocess, sys, time
from pathlib import Path

WORK_TOOLS = "tools-src"

# core -> [("internal" | "card", folder relative to that root)]
TARGETS = {
    "smg2": [("internal", "native-dumps/SB4E01"), ("internal", "staged/smg2")],
    "sm64": [("internal", "native-dumps/sm64"), ("internal", "staged/sm64")],
    "shipwright": [("internal", "native-dumps/shipwright"), ("internal", "staged/shipwright")],
    "galaxy": [("internal", "native-dumps/galaxy"), ("internal", "staged/galaxy")],
    "zelda3": [("internal", "native-dumps/zelda3"), ("internal", "staged/zelda3")],
    "smw": [("internal", "native-dumps/smw"), ("internal", "staged/smw")],
    "twoship": [("internal", "native-dumps/twoship"), ("internal", "staged/twoship")],
    # the unpacked game (the card) and the library recompiled from its program (the app takes it in from the staged folder)
    "tphd": [("card", "Nebulos-gamedata/000500001019e500_v81"), ("internal", "staged/tphd")],
    # the unpacked disc (the card), and the game library built from it (the app takes it in from the staged folder)
    "otherm": [("card", "Nebulos-gamedata/R3OE01"), ("internal", "staged/otherm")],
    # Ocarina of Time (Switch 2): the big game files, image and shader files (the card), and the ~143,000 small files, which the core reads as a mod overlay
    "longshot": [("card", "Nebulos-gamedata/oot-switch2"), ("internal", "longshot-small"), ("internal", "staged/longshot")],
    # cores whose native library holds code made from the player's game (translated or recompiled): the APK does not carry it. It is built here from the
    # player's ROM and copied to <app files>/staged/<core>, where the core takes it in (nebulos-api StagedGameLibrary)
    "zelda1": [("internal", "staged/zelda1")],
    "metroid1": [("internal", "staged/metroid1")],
    "smb1": [("internal", "staged/smb1")],
    "mzm": [("internal", "staged/mzm")],
    "tmc": [("internal", "staged/tmc")],
    "zelda2": [("internal", "staged/zelda2")],
    "ph": [("internal", "staged/ph")],
    "st": [("internal", "staged/st")],
    "wwhd": [("internal", "wwhd/game"), ("internal", "staged/wwhd")],
    "oracles-ages": [("internal", "staged/oracles-ages")],
    "oracles-seasons": [("internal", "staged/oracles-seasons")],
    "fsw": [("internal", "staged/fsw")],
    "mfusion": [("internal", "staged/mfusion")],
    "echoes": [("internal", "staged/echoes")],
    "corruption": [("internal", "staged/corruption")],
    "sotc": [("internal", "staged/sotc")],
    # God of War (PS2): the extracted disc (every file at its disc sector) and the library recompiled from its program
    "gow": [("internal", "gow/disc"), ("internal", "staged/gow")],
    # decompilation ports (the game's code rebuilt from public source): the library is compiled here too and the APK does not carry it
    "darkcloud": [("internal", "staged/darkcloud")],
    "ico": [("internal", "staged/ico")],
    "darkchronicle": [("internal", "staged/darkchronicle")],
    "supermetroid": [("internal", "staged/supermetroid")],
    "sunshine": [("internal", "staged/sunshine")],
    "jak": [("internal", "staged/jak")],
    # gbarecomp GBA ports: the game translated to C on the Mac and compiled with the NDK (too big for the device's own compiler)
    "emerald": [("internal", "staged/emerald")],
    "ruby": [("internal", "staged/ruby")],
    "firered": [("internal", "staged/firered")],
    "smb3": [("internal", "staged/smb3")],
}
# Game Boy games (gb-recompiled): one library per game, staged as gb-<slug> (the core's GbCore.GAMES uses the same slugs)
GB_GAMES = {
    "Pokemon - Red Version.gb": "pkred", "Pokemon - Blue Version.gb": "pkblue", "Pokemon - Yellow Version - Special Pikachu Edition.gb": "pkyellow",
    "Pokemon - Gold Version.gbc": "pkgold", "Pokemon - Silver Version.gbc": "pksilver", "Pokemon - Crystal Version.gbc": "pkcrystal",
    "Super Mario Land.gb": "sml", "Super Mario Land 2 - 6 Golden Coins.gb": "sml2", "The Legend of Zelda - Link's Awakening DX.gbc": "ladx",
    "Metroid - II Return of Samus.gb": "mr2",
}
GB_KEYS = {f"gb-{s}": f for f, s in GB_GAMES.items()}
for _k in GB_KEYS:
    TARGETS[_k] = [("internal", f"staged/{_k}")]


ORACLES_KEYS = {"oracles-ages": "The Legend of Zelda - Oracle of Ages.gbc", "oracles-seasons": "The Legend of Zelda - Oracle of Seasons.gbc"}


def lib_key(core, file_name):
    """The key a game's library is prepared under: the core's own id, or gb-<slug> for the one-library-per-game Game Boy core."""
    if core == "oracles":
        return next((k for k, v in ORACLES_KEYS.items() if v == file_name), core)
    return f"gb-{GB_GAMES[file_name]}" if core == "gb" and file_name in GB_GAMES else core
# cores whose decompiled-code library is built by Gradle inside the app build (nebulos/app excludes it from the APK; see app/build.gradle.kts)
GRADLE_LIBS = {"zelda3": "libzelda3_main.so", "smw": "libsmw_main.so", "supermetroid": "libsupermetroid_main.so", "sunshine": "libsms.so",
               "shipwright": "libsoh.so", "twoship": "lib2ship.so"}
# the game-library cores: their game file still goes to the device as a private copy (romcopy); the library is built and copied in addition
LIBRARIES = set(GB_KEYS) | {"smb3", "zelda1", "metroid1", "smb1", "mzm", "mfusion", "fsw", "emerald", "ruby", "firered", "echoes", "corruption", "sotc", "darkcloud", "ico", "darkchronicle", "supermetroid", "sunshine", "tmc", "zelda2", "oracles-ages", "oracles-seasons", "ph", "st"}      # (cores with a library AND a game file the builder copies as a private copy; tphd/otherm/longshot have their own data kind)
# every core with a staged library (its engine id is tracked per device: a new app build means building the library again)
LIB_CORES = LIBRARIES | set(GRADLE_LIBS) | {"wwhd", "sm64", "jak", "tphd", "smg2", "longshot", "galaxy", "gow"}
# free space the Mac needs while preparing (GB); 30 when not listed
NEEDS_GB = {"gow": 24, "smb3": 2, "emerald": 8, "ruby": 8, "firered": 8, "sotc": 5, "corruption": 20, "echoes": 3, "darkcloud": 3, "ico": 3, "darkchronicle": 3, "zelda1": 2, "metroid1": 2, "smb1": 2, "mzm": 2, "mfusion": 2, "tmc": 3, "zelda2": 2, "oracles-ages": 2, "oracles-seasons": 2, "ph": 3, "st": 3, "wwhd": 6, "fsw": 4, "galaxy": 12, "zelda3": 1, "smw": 1, "sm64": 1, "shipwright": 1, "twoship": 1, "longshot": 1}
for _k in GB_KEYS:
    NEEDS_GB.setdefault(_k, 2)
# Where a card target goes on a device with no card (or when the user keeps game data on internal storage): the folder each core looks in when the game's
# volume is not a card (core-tphd TphdFiles.gameDir, core-otherm OthermFiles.gameDir). Relative to the app's own folder.
INTERNAL_ALT = {
    "Nebulos-gamedata/000500001019e500_v81": "tphd-gamedata/000500001019e500_v81",
    "Nebulos-gamedata/R3OE01": "otherm/Disc",
    "Nebulos-gamedata/oot-switch2": "longshot-gamedata/oot-switch2",     # core-longshot LongshotActivity.gameDir
}
TPHD_ID = "000500001019e500_v81"


def engine_id(core):
    """The engine id the core's app code carries (`ENGINE_ID = "..."` in core-<core>): a library is only taken in when its stamp matches it."""
    import re
    if core in GB_KEYS:
        core = "gb"
    elif core.startswith("oracles-"):
        core = "oracles"
    for kt in sorted((Path(__file__).resolve().parent.parent / f"core-{core}/src").rglob("*.kt")):
        m = re.search(r'(?:ENGINE_ID|engineId)\s*=\s*"([^"]+)"', kt.read_text())
        if m:
            return m.group(1)
    raise SystemExit(f"error: core-{core} has no ENGINE_ID")


def stage_library(core, lib, stage):
    """Puts a built game library where extra-push copies it from, with the stamp the app checks (written last)."""
    out = Path(stage) / "internal" / f"staged/{core}"
    out.mkdir(parents=True, exist_ok=True)
    dest = out / lib.name
    shutil.copy2(lib, dest)
    (out / "build.txt").write_text(f"{engine_id(core)}\n{dest.stat().st_size}\n")
    return dict(files=2, bytes=dest.stat().st_size)


def _count(folder):
    files = [p for p in Path(folder).rglob("*") if p.is_file()]
    return len(files), sum(p.stat().st_size for p in files)


def rmtree_all(path):
    """shutil.rmtree, repeated: on a folder with 100,000+ files APFS sometimes answers "Directory not empty" on the first pass."""
    for _ in range(6):
        if not Path(path).exists():
            return
        shutil.rmtree(path, ignore_errors=True)
    if Path(path).exists():
        raise SystemExit(f"could not delete {path}")


def prepare(core, rom, ctx, log):
    """ctx: dict(work=<work folder>, stage=<stage folder>, tmp=<tmp folder>, run=<function>)."""
    t0 = time.time()
    for kind, rel in TARGETS[core]:
        rmtree_all(Path(ctx["stage"]) / kind / rel)
    if core in GB_KEYS:
        fn = lambda r, c, l: _gb_library(core, r, c, l)
    elif core in ORACLES_KEYS:
        fn = lambda r, c, l: _prepare_oracles(core, r, c, l)
    else:
        fn = globals().get(f"_prepare_{core}")
    info = fn(rom, ctx, log) if fn else dict(files=0, bytes=0)
    if core in GRADLE_LIBS:
        lib = _stage_gradle_lib(core, GRADLE_LIBS[core], ctx, log)
        info = dict(files=info.get("files", 0) + lib["files"], bytes=info.get("bytes", 0) + lib["bytes"])
    elif core == "sm64":
        lib = _sm64_library(ctx, log)
        info = dict(files=info.get("files", 0) + lib["files"], bytes=info.get("bytes", 0) + lib["bytes"])
    info["seconds"] = round(time.time() - t0)
    log(f"  {core}: {info.get('files', 0)} files, {info.get('bytes', 0) / 1e9:.1f} GB, {info['seconds']} s")
    return info


def _prepare_smg2(rom, ctx, log):
    """Super Mario Galaxy 2: the disc's DATA partition as files/ + sys/ (the same importer the device runs, built for the Mac)."""
    tool = Path(ctx["work"]) / WORK_TOOLS / "disc-import-build/petari_disc_import"
    if not tool.is_file():
        raise SystemExit("error: the disc importer is not built (see mac-builder/build_extractors.sh)")
    out = Path(ctx["stage"]) / "internal/native-dumps/SB4E01"
    out.parent.mkdir(parents=True, exist_ok=True)
    log("  smg2: reading the disc ...")
    r = subprocess.run([str(tool), "import", str(rom), str(out)], capture_output=True, text=True)
    if r.returncode or not (out / "sys/main.dol").is_file():
        shutil.rmtree(out, ignore_errors=True)
        raise SystemExit("error: reading the disc failed: " + (r.stderr or r.stdout).strip()[-300:])
    (out / "nebulos-dump.json").write_text(json.dumps({"ok": True, "gameId": "SB4E01", "source": "disc image (nod, on the Mac)"}))
    files, size = _count(out)
    lib = _smg2_library(ctx, log)
    return dict(files=files + 2, bytes=size + lib["bytes"])


def _smg2_library(ctx, log):
    """The library Astral Italian's source (a decompilation) compiles to for the device: libnebula_smg2.so, built from astral-src by smg2-research/build_lib.sh
    (incremental when the build tree is there)."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    script = sources / "smg2-research/build_lib.sh"
    if not script.is_file():
        raise SystemExit(f"error: {script} is not there")
    log("  smg2: compiling the game for the device ...")
    work = Path(ctx["tmp"])
    work.mkdir(parents=True, exist_ok=True)
    _sh(["sh", script], work / "smg2-build.log", "compiling the game")
    lib = sources / "astral-src/nebulos-gamelib/libnebula_smg2.so"
    if not lib.is_file():
        raise SystemExit("error: the library was not made")
    return stage_library("smg2", lib, ctx["stage"])


def _prepare_tphd(rom, ctx, log):
    """Twilight Princess HD: the unpacked game (the same program the device runs, libtphd_extract.so, built for the Mac)."""
    tool = Path(ctx["work"]) / "tools/wwhd-extract"
    if not tool.is_file():
        raise SystemExit("error: run build_extractors.sh first")
    parent = Path(ctx["stage"]) / "card/Nebulos-gamedata" / TPHD_ID
    parent.mkdir(parents=True, exist_ok=True)
    part = parent / "game.part"
    log("  tphd: unpacking the archive ...")
    r = subprocess.run([str(tool), "--title", TPHD_ID, "extract", str(rom), str(part)], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if r.returncode or not (part / "code/Zelda.rpx").is_file():
        shutil.rmtree(parent, ignore_errors=True)
        raise SystemExit("error: the archive holds no Twilight Princess HD program " + r.stderr.strip()[-200:])
    part.rename(parent / "game")
    (parent / "game.complete").write_text(TPHD_ID)
    files, size = _count(parent)
    lib = _tphd_library(parent / "game/code/Zelda.rpx", ctx, log)
    return dict(files=files + 2, bytes=size + lib["bytes"])


def _tphd_library(rpx, ctx, log):
    """The library the project's recompiler makes from the game's program (Zelda.rpx), compiled for the device. Holds the game's translated code."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src, research = sources / "tphd-src", sources / "tphd-research"
    zstd = sources / "astral-src/build/android-arm64/_deps/zstd-src"
    for need in (src / "tools/recomp/recomp.py", research / "deps.cmake", zstd):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools("29")
    work = Path(ctx["work"]) / "cache/tphd-android"          # kept between runs: the build tree makes the next build quick
    gen = work / "gen"
    rmtree_all(gen)
    work.mkdir(parents=True, exist_ok=True)
    log("  tphd: recompiling the game's program ...")
    _sh([sys.executable, "tools/recomp/recomp.py", rpx, gen], work / "recomp.log", "the recompiler", cwd=src)
    log("  tphd: compiling for the device (several minutes the first time) ...")
    _sh([cm, "-S", src, "-B", work / "build", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-33",
         "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", "-DWWHD_RENDERER=VULKAN", f"-DGEN_DIR={gen}",
         f"-DCMAKE_PROJECT_wwhd_recomp_INCLUDE={research / 'deps.cmake'}", "-DWWHD_BUNDLED_ZSTD=ON", f"-DFETCHCONTENT_SOURCE_DIR_ZSTD={zstd}",
         "-DFETCHCONTENT_FULLY_DISCONNECTED=ON", "-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local", "-DPKG_CONFIG_EXECUTABLE=/usr/bin/false"],
        work / "configure.log", "configuring the device build")
    _sh([cm, "--build", work / "build", "--target", "wwhd", "--parallel", str(min(8, os.cpu_count() or 4))], work / "build.log", "compiling the game")
    found = sorted((work / "build").rglob("libtphd_main.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    lib = work / "libtphd_main.so"
    shutil.copy2(found[0], lib)
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(lib)], check=False)
    info = stage_library("tphd", lib, ctx["stage"])
    lib.unlink()
    rmtree_all(gen)
    return info


OTHERM_DOL_SHA256 = "8aa8be89f491ddc70ba52efb42171140184c0ad25fe056b0e08e8eaa67841a22"


def _ndk():
    sdk = Path(os.environ.get("ANDROID_HOME", Path.home() / "Library/Android/sdk"))
    found = sorted((sdk / "ndk").glob("*/toolchains/llvm/prebuilt/darwin-*"))
    if not found:
        raise SystemExit("error: no Android NDK found (needed to build the Other M library)")
    return found[-1]


def _prepare_otherm(rom, ctx, log):
    """Metroid: Other M: the disc unpacked (13 s here, 24 min on the device) and the game library translated, compiled and linked
    from it (about three minutes here, twelve on the device) with the same kit the app carries (otherm-src/nebulos/ondevice)."""
    work, stage, tmp = Path(ctx["work"]), Path(ctx["stage"]), Path(ctx["tmp"])
    src = Path(os.environ.get("OTHERM_SRC", work.parent / "otherm-src"))
    extract = work / "tools/otherm_extract"
    kit = src / "nebulos/ondevice/assets"
    dotnet = src / "toolchain/dotnet/dotnet"
    translator = src / "translator/src/Translator.Cli/bin/Release/net8.0/Translator.Cli.dll"
    for need, what in ((extract, "the disc unpacker (build_extractors.sh)"), (kit / "otherm_kit.zip", "the app's build kit"),
                       (dotnet, "otherm-src's .NET"), (translator, "otherm-src's translator")):
        if not need.exists():
            raise SystemExit(f"error: {what} is not there ({need})")
    tc = _ndk()
    # 1. the disc
    parent = stage / "card/Nebulos-gamedata/R3OE01"
    data = parent / "DATA"
    data.parent.mkdir(parents=True, exist_ok=True)
    log("  otherm: unpacking the disc ...")
    r = subprocess.run([str(extract), str(rom), str(data)], capture_output=True, text=True)
    if r.returncode:
        shutil.rmtree(parent, ignore_errors=True)
        raise SystemExit("error: " + (r.stderr or r.stdout).strip()[-300:])
    dol = data / "sys/main.dol"
    if not dol.is_file() or hashlib.sha256(dol.read_bytes()).hexdigest() != OTHERM_DOL_SHA256:
        shutil.rmtree(parent, ignore_errors=True)
        raise SystemExit("error: this disc is not the version the port was made from (Metroid: Other M, USA R3OE01, revision 1)")
    files, size = _count(data)
    (parent / "otherm-dump.json").write_text(json.dumps({"files": files}))
    # 2. the game library
    build = tmp / "otherm-build"
    shutil.rmtree(build, ignore_errors=True)
    build.mkdir(parents=True)
    import zipfile
    with zipfile.ZipFile(kit / "otherm_kit.zip") as z:
        z.extractall(build)
    for name in ("shard", "product"):          # the kit's compiler arguments, pointed at the NDK's own clang headers
        clang = sorted((tc / "lib/clang").iterdir())[-1]
        text = (build / "args" / f"{name}.rsp").read_text().replace("-resource-dir=resource", f"-resource-dir={clang}")
        (build / "args" / f"{name}-mac.rsp").write_text(text)
    env = dict(os.environ, DOTNET_ROOT=str(dotnet.parent), DOTNET_CLI_TELEMETRY_OPTOUT="1", DOTNET_NOLOGO="1")

    def step(cmd, name, **kw):
        r = subprocess.run([str(c) for c in cmd], cwd=build, env=env, capture_output=True, text=True, **kw)
        if r.returncode:
            raise SystemExit(f"error: {name} failed:\n" + (r.stdout + r.stderr).strip()[-600:])
        return r

    def tr(*args):
        return step([dotnet, translator, *args], "the translator")

    project = ["--project", "project/recomp.yml"]
    log("  otherm: translating the game's program ...")
    (build / "game").mkdir()
    shutil.copy2(dol, build / "game/main.dol")
    tr("prelink-rel", data / "files/rel/Release/game.rel", "game/otherm_linked.rel")
    tr("translate-recursive", "0x80006310", *project, "--outdir", "generated/functions", "--output-metadata", "generated/base_translation_output.json",
       "--production-source-bundle", "generated/base_translation_sources.bin", "--no-function-files", "--prune-stale")
    tr("generate-data-init", *project)
    tr("emit-build-shards", *project, "--base-metadata", "generated/base_translation_output.json", "--base-functions-dir", "generated/functions",
       "--native-source-dir", "runtime/src", "--resumable-functions", "project/resumable_functions.inc", "--out", "generated/build_shards")
    log("  otherm: compiling ...")
    clangxx, clang, lld = tc / "bin/clang++", tc / "bin/clang", tc / "bin/ld.lld"
    (build / "obj").mkdir()
    for kind in ("shard", "product"):
        step([clangxx, f"@args/{kind}-mac.rsp", "-x", "c++-header", "runtime/include/otherm_pch.h", "-o", f"obj/{kind}.pch"], "the headers")

    def cpps(d):
        return sorted((build / "generated/build_shards" / d).glob("*.cpp"))

    units = [(c, "shard") for c in cpps("base_common")] + [(c, "product") for c in cpps("base_registration") + cpps("base_dispatch") +
             [build / "generated/data_sections_init.cpp", build / "generated/guest_symbol_table.cpp"]]
    units.sort(key=lambda u: -u[0].stat().st_size)         # the biggest first
    from concurrent.futures import ThreadPoolExecutor
    jobs = max(2, min(8, (os.cpu_count() or 4)))

    def compile_one(u):
        c, kind = u
        step([clangxx, f"@args/{kind}-mac.rsp", "-Xclang", "-include-pch", "-Xclang", f"obj/{kind}.pch", "-c", c.relative_to(build), "-o", f"obj/{c.stem}.o"], c.name)

    with ThreadPoolExecutor(jobs) as pool:
        list(pool.map(compile_one, units))
    step([clang, "--target=aarch64-none-linux-android30", "-fPIC", "-c", "generated/data_sections_init_blobs.S", "-o", "obj/data_sections_init_blobs.o"], "the data blobs")
    log("  otherm: linking ...")
    objs = sorted((f"obj/{p.name}" for p in (build / "obj").glob("*.o")), key=lambda n: (n.startswith("obj/shard_"), n))
    step([lld, "@args/link-head.rsp", *objs, "@args/link-tail.rsp", "-o", "libotherm_main.so"], "the link")
    staged = stage / "internal/staged/otherm"
    staged.mkdir(parents=True, exist_ok=True)
    lib = staged / "libotherm_main.so"
    shutil.move(build / "libotherm_main.so", lib)
    kit_id = (kit / "otherm_kit.txt").read_text().strip()
    (staged / "kit.txt").write_text(f"{kit_id}\n{lib.stat().st_size}\n")      # last: the app takes the library in only when this is there
    shutil.rmtree(build, ignore_errors=True)
    return dict(files=files, bytes=size + lib.stat().st_size)


SM64_ROMS = {"9bef1128717f958171a4afac3ed78ee2bb4e86ce", "8a20a5c83d6ceb0f0506cfc9fa20d8f438cafe51"}      # US, JP (big-endian .z64)


def _prepare_sm64(rom, ctx, log):
    """Super Mario 64: the game archive sm64.o2r, made by Torch from the ROM (about a second here, the device ran the same program)."""
    work = Path(ctx["work"])
    src = Path(os.environ.get("SM64_SRC", work.parent / "sm64-src"))
    torch = src / "Torch/cmake-build-release/torch"
    if not torch.is_file() or not (src / "config.yml").is_file():
        raise SystemExit(f"error: Torch and the recipes are not there ({src})")
    sha = hashlib.sha1(Path(rom).read_bytes()).hexdigest()
    if sha not in SM64_ROMS:
        raise SystemExit("error: this is not a supported Super Mario 64 ROM (US or JP, big-endian .z64)")
    build = Path(ctx["tmp"]) / "sm64-build"
    shutil.rmtree(build, ignore_errors=True)
    build.mkdir(parents=True)
    shutil.copy2(src / "config.yml", build)
    shutil.copytree(src / "assets", build / "assets")
    r = subprocess.run([str(torch), "o2r", str(rom), "-u", "3.0.0"], cwd=build, capture_output=True, text=True)
    archive = build / "sm64.o2r"
    if r.returncode or not archive.is_file() or archive.stat().st_size == 0:
        raise SystemExit("error: Torch failed: " + (r.stdout + r.stderr).strip()[-300:])
    out = Path(ctx["stage"]) / "internal/native-dumps/sm64"
    out.mkdir(parents=True, exist_ok=True)
    shutil.copy2(archive, out / "sm64.o2r")
    (out / ".sm64-extracted").write_text("1")      # last: the app uses the archive only when this is there
    shutil.rmtree(build, ignore_errors=True)
    files, size = _count(out)
    return dict(files=files, bytes=size)


def _port_version(src, build_c):
    text = (Path(src) / build_c).read_text()
    import re
    parts = [re.search(rf"gBuildVersion{k}\s*=\s*(\d+)", text).group(1) for k in ("Major", "Minor", "Patch")]
    return ".".join(parts)


def _zapd_o2r(zapd, assets, xml_dir, xml_ver, rom, otr_name, port_ver, build):
    """The port's own conversion (Extract.cpp CallZapd) run with the host ZAPD: the ROM in, one .o2r archive out."""
    shutil.rmtree(build, ignore_errors=True)
    (build / "assets").parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(assets, build / "assets")
    r = subprocess.run([str(zapd), "ed", "-i", f"{xml_dir}/{xml_ver}", "-b", str(rom), "-fl", "assets/extractor/filelists", "-gsf", "0",
                        "-rconf", f"assets/extractor/Config_{xml_ver}.xml", "-se", "OTR", "--otrfile", otr_name, "--portVer", port_ver,
                        "-o", "placeholder", "-osf", "placeholder"], cwd=build, capture_output=True, text=True)
    out = build / otr_name
    if r.returncode or not out.is_file() or out.stat().st_size == 0:
        raise SystemExit("error: the conversion failed: " + (r.stdout + r.stderr).strip()[-300:])
    return out


def _stage_archive(ctx, id_, archive, name):
    out = Path(ctx["stage"]) / "internal/native-dumps" / id_
    out.mkdir(parents=True, exist_ok=True)
    shutil.copy2(archive, out / name)
    (out / ".ready").write_text("1")           # last: the app uses the folder only when this is there
    return _count(out)


def _prepare_shipwright(rom, ctx, log):
    """Ocarina of Time (Ship of Harkinian): oot.o2r (oot-mq.o2r for a Master Quest disc), made by the port's own ZAPD."""
    src = Path(os.environ.get("SHIPWRIGHT_SRC", Path(ctx["work"]).parent / "shipwright-src"))
    zapd = src / "build-host/ZAPD/ZAPD.out"
    if not zapd.is_file():
        raise SystemExit(f"error: the host ZAPD is not built ({zapd})")
    import sys
    sys.path.insert(0, str(src / "OTRExporter"))
    try:
        from rom_info import Z64Rom
        r = Z64Rom(str(rom))
    except Exception as e:
        raise SystemExit(f"error: not a ROM the port can convert: {e}")
    finally:
        sys.path.pop(0)
    if r.version.is_mm:
        raise SystemExit("error: this is Majora's Mask, not Ocarina of Time")
    name = "oot-mq.o2r" if "_MQ_" in r.version.xml_ver else "oot.o2r"
    build = Path(ctx["tmp"]) / "shipwright-build"
    out = _zapd_o2r(zapd, src / "Android/app/src/main/assets/assets",
                    "assets/extractor/xmls", r.version.xml_ver, rom, name, _port_version(src, "soh/src/boot/build.c"), build)
    files, size = _stage_archive(ctx, "shipwright", out, name)
    shutil.rmtree(build, ignore_errors=True)
    return dict(files=files, bytes=size)


def _prepare_twoship(rom, ctx, log):
    """Majora's Mask (2 Ship 2 Harkinian): mm.o2r, made by the port's own ZAPD."""
    src = Path(os.environ.get("TWOSHIP_SRC", Path(ctx["work"]).parent / "twoship-src"))
    zapd = src / "build-host/ZAPD/ZAPD.out"
    if not zapd.is_file():
        raise SystemExit(f"error: the host ZAPD is not built ({zapd})")
    head = Path(rom).read_bytes()[:0x20]
    crc = int.from_bytes(head[0x10:0x14], "big") if head[:4] == bytes.fromhex("80371240") else 0
    versions = {0x5354631C: "N64_US", 0xB443EB08: "GC_US"}
    if crc not in versions:
        raise SystemExit("error: not a Majora's Mask ROM the port can convert (US 1.0, big-endian .z64)")
    build = Path(ctx["tmp"]) / "twoship-build"
    out = _zapd_o2r(zapd, src / "Android/app/src/main/assets/twoship/assets", "assets/xml", versions[crc], rom, "mm.o2r",
                    _port_version(src, "mm/src/boot/build.c"), build)
    files, size = _stage_archive(ctx, "twoship", out, "mm.o2r")
    shutil.rmtree(build, ignore_errors=True)
    return dict(files=files, bytes=size)


def _prepare_snes(core, dat, rom, ctx):
    tool = Path(ctx["work"]) / "tools/snes_assets/snes_assets"
    if not tool.is_file():
        raise SystemExit("error: run build_extractors.sh first (snes_assets)")
    out = Path(ctx["stage"]) / "internal/native-dumps" / core
    out.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(tool), core, str(rom), str(out / dat)], capture_output=True, text=True)
    if r.returncode or not (out / dat).is_file():
        shutil.rmtree(out, ignore_errors=True)
        raise SystemExit("error: " + (r.stderr or r.stdout).strip()[-300:])
    (out / ".assets-version").write_text("1")      # the builder version the app compares with (Zelda3Files / SmwFiles BUILDER_VERSION)
    (out / ".ready").write_text("1")
    files, size = _count(out)
    return dict(files=files, bytes=size)


def _prepare_zelda3(rom, ctx, log):
    """A Link to the Past (snesrev/zelda3): zelda3_assets.dat, made by the app's own Kotlin builder run on a Mac JVM (0.2 s)."""
    return _prepare_snes("zelda3", "zelda3_assets.dat", rom, ctx)


def _prepare_smw(rom, ctx, log):
    """Super Mario World: smw_assets.dat, the same way."""
    return _prepare_snes("smw", "smw_assets.dat", rom, ctx)


def _prepare_galaxy(rom, ctx, log):
    """Super Mario Galaxy: game.pak (4 GB), packed from the disc by the same importer the app carries (nebula-import, built for the Mac, 12 s)."""
    src = Path(os.environ.get("SMG_SRC", Path(ctx["work"]).parent / "smg-nebula"))
    tool = src / "target/release/nebula-import"
    version_file = src / "runtime/include/galaxy/store_version.inc"
    if not tool.is_file() or not version_file.is_file():
        raise SystemExit(f"error: nebula-import is not built ({tool}); run: cargo build --release -p nebula-import --offline")
    out = Path(ctx["stage"]) / "internal/native-dumps/galaxy"
    shutil.rmtree(out, ignore_errors=True)
    out.parent.mkdir(parents=True, exist_ok=True)
    work = Path(ctx["tmp"]) / "galaxy-build"
    shutil.rmtree(work, ignore_errors=True)
    work.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(tool), "import", str(rom), "--output", str(work)], capture_output=True, text=True)
    if r.returncode or not (work / "game.pak").is_file():
        shutil.rmtree(work, ignore_errors=True)
        raise SystemExit("error: " + (r.stderr or r.stdout).strip()[-300:])
    out.mkdir()
    shutil.move(str(work / "game.pak"), out / "game.pak")
    shutil.rmtree(work, ignore_errors=True)
    (out / ".store-version").write_text(version_file.read_text().strip())
    (out / ".ready").write_text("1")           # last
    files, size = _count(out)
    lib = _galaxy_library(ctx, log)
    return dict(files=files + lib["files"], bytes=size + lib["bytes"])


def _galaxy_library(ctx, log):
    """Galaxy 1's game code (the Petari decompilation, compiled for the device): libsmg_game.so + libsmg_game_plain.so, built with the NDK from smg-nebula/native.
    Cached in WORK/cache/galaxy by engine id; the existing build in platform/android/gamelib seeds it."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src = Path(os.environ.get("SMG_SRC", sources / "smg-nebula"))
    eng = engine_id("galaxy")
    cache = Path(ctx["work"]) / "cache/galaxy" / eng
    libs = ("libsmg_game.so", "libsmg_game_plain.so")
    if not all((cache / n).is_file() for n in libs):
        cm, ninja, ndk = _cmake_tools("28.2")
        build = Path(ctx["tmp"]) / "galaxy-module"
        build.mkdir(parents=True, exist_ok=True)
        log("  galaxy: compiling the game for the device ...")
        _sh([cm, "-G", "Ninja", "-S", src / "native", "-B", build, f"-DCMAKE_MAKE_PROGRAM={ninja}",
             f"-DCMAKE_TOOLCHAIN_FILE={ndk}/build/cmake/android.toolchain.cmake", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-31",
             "-DCMAKE_BUILD_TYPE=Release", f"-DNEBULA_PETARI_DIR={src}/native/petari", "-DNEBULA_LTO=OFF"], Path(ctx["tmp"]) / "galaxy-configure.log", "configuring the game")
        _sh([cm, "--build", build, "--target", "smg_game", "smg_game_plain"], Path(ctx["tmp"]) / "galaxy-build.log", "compiling the game")
        cache.mkdir(parents=True, exist_ok=True)
        for n in libs:
            found = next(build.rglob(n), None)
            if not found:
                raise SystemExit(f"error: {n} was not made")
            shutil.copy2(found, cache / n)
    out = Path(ctx["stage"]) / "internal/staged/galaxy"
    out.mkdir(parents=True, exist_ok=True)
    for n in libs:
        shutil.copy2(cache / n, out / n)
    size = (out / libs[0]).stat().st_size
    (out / "build.txt").write_text(f"{eng}\n{size}\n")
    return dict(files=3, bytes=size + (out / libs[1]).stat().st_size)


def _prepare_longshot(rom, ctx, log):
    """Longshot's game files are built from the user's own game by the Longshot tools (not by this builder): they are taken as they are from the archive
    folder, hard-linked into the stage (no second copy on the Mac; nothing here ever goes into the repo or the app). Set NEBULOS_LONGSHOT_DATA to
    another `game` folder."""
    root = Path(os.environ.get("NEBULOS_LONGSHOT_DATA", Path(__file__).resolve().parents[2] / "longshot-mac-archive/nebulos-app-data-longshot/game"))
    image = Path(os.environ.get("NEBULOS_LONGSHOT_IMAGE", Path(__file__).resolve().parents[2] / "longshot-android/work/sa/image/image.bin"))
    for need in (root / "romfs", image, root / "longshot_shaders.bin"):
        if not need.exists():
            raise SystemExit(f"Longshot's prepared files are not there: {need}")
    card = Path(ctx["stage"]) / "card/Nebulos-gamedata/oot-switch2"
    small = Path(ctx["stage"]) / "internal/longshot-small/mods/small"
    files = nbytes = 0

    def put(src, dst):
        nonlocal files, nbytes
        for attempt in range(4):
            try:
                dst.parent.mkdir(parents=True, exist_ok=True)
                if dst.exists():
                    dst.unlink()
                try:
                    os.link(src, dst)
                except OSError:
                    shutil.copy2(src, dst)
                break
            except FileNotFoundError:           # APFS has dropped the new folder from under a very large tree: make it again
                if attempt == 3:
                    raise
                time.sleep(0.2)
        files += 1
        nbytes += os.path.getsize(src)

    for r, _dirs, names in os.walk(root / "romfs"):
        rel = Path(r).relative_to(root)
        for n in names:
            src = Path(r) / n
            put(src, (card if src.stat().st_size > 131072 else small) / rel / n)
    # folders the small files need but no file of theirs created, so empty ones exist on both sides
    for r, dirs, _n in os.walk(root / "romfs"):
        for d in dirs:
            for base in (card, small):
                (base / Path(r).relative_to(root) / d).mkdir(parents=True, exist_ok=True)
    for n in ("longshot_shaders.bin", "longshot_pipeline_states_shipped.bin", "language.txt"):
        if (root / n).is_file():
            put(root / n, card / n)
    for r, _d, names in os.walk(root / "texts"):
        for n in names:
            put(Path(r) / n, card / Path(r).relative_to(root) / n)
    put(image, card / "image.bin")
    log(f"  longshot: {files} files linked from {root}")
    lib = _longshot_library(ctx, log)
    return dict(files=files + 2, bytes=nbytes + lib["bytes"])


def _longshot_library(ctx, log):
    """libls_main.so: the game's code translated from the exefs the player's game holds (longshot-android/lift.sh) and compiled (build.sh). A long build the
    first time; the result is kept in the work folder's cache for this exefs and engine id."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    ls = sources / "longshot-android"
    main = ls / "exefs/main"
    if not main.is_file():
        raise SystemExit(f"error: {main} is not there (the game's program, kept from the player's copy)")
    key = hashlib.sha1(main.read_bytes()).hexdigest()[:16] + "-" + engine_id("longshot")
    cache = Path(ctx["work"]) / "cache/longshot" / key
    if (cache / "libls_main.so").is_file():
        log("  longshot: using the library built from this game before")
    else:
        work = Path(ctx["tmp"])
        work.mkdir(parents=True, exist_ok=True)
        log("  longshot: translating the game's code ...")
        _sh(["bash", ls / "lift.sh"], work / "longshot-build.log", "translating the game's code")
        log("  longshot: compiling for the device (a long time the first time) ...")
        _sh(["bash", ls / "build.sh"], work / "longshot-build.log", "compiling the game")
        built = ls / "work/sa/build/libls_main.so"
        if not built.is_file():
            raise SystemExit("error: the library was not made")
        _, _, ndk = _cmake_tools("29")
        strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
        rmtree_all(cache)
        cache.mkdir(parents=True)
        subprocess.run([str(strip), "--strip-unneeded", "-o", str(cache / "libls_main.so"), str(built)], check=True)
    return stage_library("longshot", cache / "libls_main.so", ctx["stage"])


# ---- decompilation ports built by Gradle with the app ------------------------------------------------------------------------------------------

_FULL_APK = {}


def _full_apk_libs(ctx, log):
    """Builds the app once with -Pnebulos.keepgamelibs=true (the libraries the APK leaves out are kept in), keeps that APK in the work folder and builds the
    normal APK again so the app's own output is the clean one."""
    if "apk" in _FULL_APK:
        return _FULL_APK["apk"]
    root = Path(__file__).resolve().parent.parent
    apk = root / "app/build/outputs/apk/release/app-release.apk"
    keep = Path(ctx["tmp"]) / "full-apk/app-full.apk"
    keep.parent.mkdir(parents=True, exist_ok=True)
    log("  building the app with the game libraries in (a long time) ...")
    _sh(["bash", "-c", "source tools-build-env.sh && ./gradlew :app:assembleRelease -Pnebulos.keepgamelibs=true -q"], Path(ctx["tmp"]) / "full-apk.log", "building the app", cwd=root)
    shutil.copy2(apk, keep)
    _sh(["bash", "-c", "source tools-build-env.sh && ./gradlew :app:assembleRelease -q"], Path(ctx["tmp"]) / "clean-apk.log", "building the app", cwd=root)
    _FULL_APK["apk"] = keep
    return keep


def _stage_gradle_lib(core, lib_name, ctx, log):
    """The core's game library: from the cache for this engine id, else out of the full app build (see _full_apk_libs)."""
    import zipfile
    cache = _decomp_cache(core, ctx)
    if (cache / lib_name).is_file():
        log(f"  {core}: using the library built before")
    else:
        apk = _full_apk_libs(ctx, log)
        with zipfile.ZipFile(apk) as z:
            name = f"lib/arm64-v8a/{lib_name}"
            if name not in z.namelist():
                raise SystemExit(f"error: {lib_name} is not in the full app build")
            cache.mkdir(parents=True, exist_ok=True)
            (cache / lib_name).write_bytes(z.read(name))
    return stage_library(core, cache / lib_name, ctx["stage"])


def _sm64_library(ctx, log):
    """Super Mario 64: libsm64_main.so (the decompiled game inside Ghostship), built by sm64-src/nebulos/build_native.sh."""
    sources = _sources()
    def build():
        script = sources / "sm64-src/nebulos/build_native.sh"
        if not script.is_file():
            raise SystemExit(f"error: {script} is not there")
        log("  sm64: compiling the game for the device ...")
        Path(ctx["tmp"]).mkdir(parents=True, exist_ok=True)
        _sh(["bash", script], Path(ctx["tmp"]) / "sm64-build.log", "compiling the game", cwd=script.parent)
        return sources / "sm64-src/nebulos/gamelib/libsm64_main.so"
    return stage_library("sm64", _decomp_lib("sm64", "libsm64_main.so", ctx, log, build), ctx["stage"])


def _prepare_jak(rom, ctx, log):
    """OpenGOAL (Jak 1-3): the support files the engine reads (the GOAL sources of the games, decompiler configs, shaders), zipped for the app. Made by
    core-jak/native/build.sh --assets-only into core-jak/gamelib/jak."""
    import zipfile
    root = Path(__file__).resolve().parent.parent
    folder = root / "core-jak/gamelib/jak"
    if not (folder / "goal_src").is_dir():
        log("  jak: collecting the support files ...")
        _sh(["bash", root / "core-jak/native/build.sh", "--assets-only"], Path(ctx["tmp"]) / "jak-assets.log", "collecting the support files", cwd=root / "core-jak")
    cache = _decomp_cache("jak", ctx)
    zipped = cache / "libjak_assets.so"
    if not zipped.is_file():
        cache.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(zipped, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
            for f in sorted(folder.rglob("*")):
                if f.is_file():
                    z.write(f, f.relative_to(folder))
    return stage_library("jak", zipped, ctx["stage"])


# ---- decompilation ports: library built from the port's public source (cached by engine id; the source is the same for every player) ----------------

def _decomp_cache(core, ctx):
    return Path(ctx["work"]) / "cache" / core / engine_id(core)


def _decomp_lib(core, lib_name, ctx, log, build):
    """The cached library for this engine id, else build() makes it (returns the path of the built, stripped file)."""
    cache = _decomp_cache(core, ctx)
    if (cache / lib_name).is_file():
        log(f"  {core}: using the library built before")
        return cache / lib_name
    built = Path(build())
    _, _, ndk = _cmake_tools("28")
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    cache.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(strip), "--strip-unneeded", "-o", str(cache / lib_name), str(built)], check=True)
    return cache / lib_name


def _sources():
    return Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))


def _prepare_darkcloud(rom, ctx, log):
    """Dark Cloud: Chronicle (the decompilation as a native SDL3 + Vulkan program), compiled with the NDK its Android build pins. The disc is read at run time."""
    def build():
        sources = _sources()
        src = sources / "Chronicle"
        root = Path(__file__).resolve().parent.parent
        cm, ninja, ndk = _cmake_tools("27.0")
        out = Path(ctx["tmp"]) / "darkcloud-build"
        rmtree_all(out)
        log("  darkcloud: compiling the game (a long time the first time) ...")
        _sh([cm, "-G", "Ninja", "-S", src, "-B", out, f"-DCMAKE_MAKE_PROGRAM={ninja}",
             f"-DCMAKE_TOOLCHAIN_FILE={ndk}/build/cmake/android.toolchain.cmake", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
             "-DCMAKE_BUILD_TYPE=Release", "-DPLATFORM=ANDROID", "-DANDROID_STL=c++_static", "-DDC_BUILD_TESTS=OFF", "-DCMAKE_CXX_FLAGS=-std=c++26",
             f"-DDC_NEBULOS_SDL3_STATIC={sources}/botwrecomp-src/android/deps/out-static", f"-DDC_NEBULOS_VPAD_SOURCE={root}/recomp-common/src/main/cpp/recomp_vpad.c",
             f"-DGLSLANG_VALIDATOR={Path.home()}/android-dev/bin/glslangValidator"], Path(ctx["tmp"]) / "darkcloud-configure.log", "configuring the game")
        _sh([cm, "--build", out, "--target", "chronicle_main"], Path(ctx["tmp"]) / "darkcloud-build.log", "compiling the game")
        return next(out.rglob("libchronicle_main.so"))
    return stage_library("darkcloud", _decomp_lib("darkcloud", "libchronicle_main.so", ctx, log, build), ctx["stage"])


def _prepare_ico(rom, ctx, log):
    """ICO: ico-pc (the decompilation as a native SDL3 + Vulkan program), compiled with the NDK; its hook libraries stay in the app."""
    def build():
        sources = _sources()
        src = sources / "ico-pc"
        root = Path(__file__).resolve().parent.parent
        cm, ninja, ndk = _cmake_tools("28.2")
        out = Path(ctx["tmp"]) / "ico-build"
        rmtree_all(out)
        log("  ico: compiling the game (a long time the first time) ...")
        _sh([cm, "-G", "Ninja", "-S", src, "-B", out, f"-DCMAKE_MAKE_PROGRAM={ninja}",
             f"-DCMAKE_TOOLCHAIN_FILE={src}/cmake/toolchains/android-arm64.cmake", "-DANDROID_STL=c++_static", "-DICO_HEADLESS=OFF", "-DICO_LINK_EXE=ON",
             "-DICO_VERSION_LABEL=v0.11.12", "-DICO_RC_TOOLS=OFF", "-DICO_RHI_D3D12=OFF", "-DICO_RHI_D3D11=OFF", "-DICO_RHI_OPENGL=OFF",
             "-DICO_SHADERS_DXIL=OFF", "-DICO_SHADERS_GLSL=OFF", "-DCMAKE_BUILD_TYPE=RelWithDebInfo",
             f"-DICO_ADRENOTOOLS_SRC={src}/tools/toolchain/deps/adrenotools/8fae8ce254dfc1344527e05301e43f37dea2df80",
             f"-DICO_NEBULOS_SDL3_STATIC={sources}/botwrecomp-src/android/deps/out-static", f"-DICO_NEBULOS_VPAD_SOURCE={root}/recomp-common/src/main/cpp/recomp_vpad.c"],
            Path(ctx["tmp"]) / "ico-configure.log", "configuring the game")
        _sh([cm, "--build", out, "--target", "ico_pc"], Path(ctx["tmp"]) / "ico-build.log", "compiling the game")
        return next(out.rglob("libico_main.so"))
    return stage_library("ico", _decomp_lib("ico", "libico_main.so", ctx, log, build), ctx["stage"])


def _prepare_darkchronicle(rom, ctx, log):
    """Dark Chronicle (PAL): ChronicleTwo, built by its build_native.sh (CMake + Cargo, hours the first time); its Luau scripts (the game's logic) and the
    gameplay seed archive are staged beside the library as zip files."""
    import zipfile
    sources = _sources()
    src = sources / "ChronicleTwo"
    def build():
        script = Path(__file__).resolve().parent.parent / "core-darkchronicle/build_native.sh"
        if not script.is_file():
            raise SystemExit(f"error: {script} is not there")
        log("  darkchronicle: compiling the game (hours the first time) ...")
        Path(ctx["tmp"]).mkdir(parents=True, exist_ok=True)
        _sh(["bash", script], Path(ctx["tmp"]) / "darkchronicle-build.log", "compiling the game", cwd=script.parent)
        return src / "nebulos-gamelib/libdarkchronicle_main.so"
    lib = _decomp_lib("darkchronicle", "libdarkchronicle_main.so", ctx, log, build)
    info = stage_library("darkchronicle", lib, ctx["stage"])
    out = Path(ctx["stage"]) / "internal/staged/darkchronicle"
    scripts = src / "port/src/luau"
    seed = src / "port/build/android/assets/data.zip"
    if not scripts.is_dir() or not seed.is_file():
        raise SystemExit(f"error: {scripts} or {seed} is not there")
    with zipfile.ZipFile(out / "scripts.zip", "w", zipfile.ZIP_DEFLATED) as z:
        for f in sorted(scripts.rglob("*")):
            if f.is_file():
                z.write(f, Path("scripts") / f.relative_to(scripts))
    shutil.copy2(seed, out / "data.zip")
    (out / "build.txt").write_text(f"{engine_id('darkchronicle')}\n{(out / lib.name).stat().st_size}\n")     # again, last
    return dict(files=4, bytes=sum(p.stat().st_size for p in out.iterdir()))


# ---- game libraries (built from the player's ROM, outside the APK) ------------------------------------------------------------------------

def _cmake_tools(ndk_version="28"):
    sdk = Path(os.environ.get("ANDROID_HOME", Path.home() / "Library/Android/sdk"))
    cm = sorted((sdk / "cmake").glob("*/bin/cmake"))
    ndk = os.environ.get("ANDROID_NDK_HOME")
    ndk = Path(ndk) if ndk else (sorted((sdk / "ndk").glob(f"{ndk_version}.*")) or sorted((sdk / "ndk").glob("*")))[-1]
    if not cm or not ndk.is_dir():
        raise SystemExit("error: the Android SDK's CMake and NDK are needed to build this game's library")
    return cm[-1], cm[-1].parent / "ninja", ndk


def _sh(cmd, log_file, what, cwd=None):
    with open(log_file, "w") as f:
        r = subprocess.run([str(c) for c in cmd], stdout=f, stderr=subprocess.STDOUT, cwd=cwd)
    if r.returncode:
        tail = Path(log_file).read_text()[-700:]
        raise SystemExit(f"error: {what} failed:\n{tail}")


def _nes_library(core, rom, ctx, log, src_name, rom_name, host_target, lib_name, host_args):
    """NESRecomp cores: the recompiler is built for the Mac, run on the player's ROM to write the game's C code, which is compiled for the device with the NDK."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src = sources / src_name
    cpp = Path(__file__).resolve().parent.parent / f"core-{core}/src/main/cpp"
    if not (src / "nebulos/deps/SDL2").is_dir() or not cpp.is_dir():
        raise SystemExit(f"error: {src} is not set up (run its nebulos/rename_sdl.sh)")
    cm, ninja, ndk = _cmake_tools()
    work = Path(ctx["tmp"]) / f"{core}-build"
    rmtree_all(work)
    host = work / "host"
    host.mkdir(parents=True)
    shutil.copy2(rom, host / rom_name)
    # Metroid's retail dump carries an NES 2.0 header; the recompiler's profile check wants plain iNES (the cartridge data is the same)
    img = bytearray((host / rom_name).read_bytes())
    if core == "metroid1" and img[:4] == b"NES\x1a" and img[7] & 0x0C == 0x08:
        img[7] &= 0xF3
        img[8:16] = bytes(8)
        (host / rom_name).write_bytes(img)
    log(f"  {core}: building the recompiler ...")
    _sh([cm, "-S", src, "-B", host / "mac", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release",
         f"-DNESRECOMP_ROM={host / rom_name}", "-DNESRECOMP_RECOMP_UI=OFF", *host_args], work / "host-configure.log", "configuring the recompiler")
    _sh([cm, "--build", host / "mac", "--target", host_target], work / "host-build.log", "building the recompiler")
    log(f"  {core}: recompiling the game and compiling it for the device ...")
    _sh([cm, "-S", cpp, "-B", work / "android", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
         "-DCMAKE_BUILD_TYPE=Release", f"-DHOSTBUILD={host}", f"-DROM={host / rom_name}"], work / "android-configure.log", "configuring the device build")
    _sh([cm, "--build", work / "android", "--target", lib_name], work / "android-build.log", "compiling the game")
    found = sorted((work / "android").rglob(f"lib{lib_name}.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    lib = found[0]
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(lib)], check=False)
    info = stage_library(core, lib, ctx["stage"])
    rmtree_all(work)
    return info



def _gb_library(key, rom, ctx, log):
    """Game Boy games: gbrecomp (built for the Mac, kept between runs) translates the ROM to C, the NDK compiles it with the runtime and SDL2 into libgbgame.so."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src = sources / "gbrecomp-src"
    cpp = src / "nebulos/android"
    if not (src / "nebulos/deps/SDL2").is_dir():
        raise SystemExit(f"error: {src} is not set up (run its nebulos/rename_sdl.sh)")
    cm, ninja, ndk = _cmake_tools()
    host = Path(ctx["work"]) / "cache" / "gbrecomp"
    tool = host / "b/bin/gbrecomp"
    stamp = host / "stamp"
    mark = str(max(int(p.stat().st_mtime) for p in (src / "recompiler").rglob("*") if p.is_file()))
    if not tool.is_file() or not stamp.is_file() or stamp.read_text() != mark:
        rmtree_all(host)
        host.mkdir(parents=True)
        log("  gb: building the recompiler ...")
        _sh([cm, "-S", src, "-B", host / "b", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release"], host / "configure.log", "configuring the recompiler")
        _sh([cm, "--build", host / "b", "--target", "gbrecomp"], host / "build.log", "building the recompiler")
        stamp.write_text(mark)
    work = Path(ctx["tmp"]) / f"{key}-build"
    rmtree_all(work)
    gen = work / "gen"
    work.mkdir(parents=True)
    log(f"  {key}: translating the game to C ...")
    if key == "gb-mr2":
        # this Metroid II dump is a map hack of 21 banks (336 KB) under an unchanged 256 KB header: the recompiler keeps only the banks the header names,
        # so a private copy gets the header of a 512 KB cartridge (size byte, header checksum, padding) before it is translated
        img = bytearray(Path(rom).read_bytes())
        if len(img) > 0x40000 and img[0x148] == 3:
            img[0x148] = 4
            img += b"\xff" * max(0, 0x80000 - len(img))
            c = 0
            for i in range(0x134, 0x14D):
                c = (c - img[i] - 1) & 0xFF
            img[0x14D] = c
            g = (sum(img[:0x14E]) + sum(img[0x150:])) & 0xFFFF
            img[0x14E], img[0x14F] = g >> 8, g & 0xFF
            patched = work / "mr2-patched.gb"
            patched.write_bytes(img)
            rom = patched
    _sh([tool, rom, "--output", gen], work / "recompile.log", "translating the game")
    log(f"  {key}: compiling it for the device ...")
    _sh([cm, "-S", cpp, "-B", work / "android", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
         "-DCMAKE_BUILD_TYPE=Release", f"-DGEN={gen}"], work / "android-configure.log", "configuring the device build")
    _sh([cm, "--build", work / "android", "--target", "gbgame"], work / "android-build.log", "compiling the game")
    found = sorted((work / "android").rglob("libgbgame.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(found[0])], check=False)
    info = stage_library(key, found[0], ctx["stage"])
    rmtree_all(work)
    return info


def _gba3_library(core, rom, ctx, log, src_name, variant, config_files, lib_name="game"):
    """gbarecomp GBA ports (EmeraldRecomp and its siblings): the recompiler is built for the Mac, run on the player's ROM to write the game as plain C (a
    gigabyte of it), which the NDK compiles into one library that the engine in the app loads. The library is too big for a branch to reach across, so it
    is linked with lld, which adds the jumps it needs. `config_files` are relative to the variant's folder."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src = sources / src_name
    engine = src / "gbarecomp"
    var = src / "variants" / variant
    toml = src / "nebulos/deps/tomlplusplus"
    for need in (engine / "CMakeLists.txt", var / "game.toml", toml / "toml.hpp"):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools()
    llvm = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin"
    # the recompiler for the Mac, kept between runs (it only changes with the engine)
    host = Path(ctx["work"]) / "cache" / f"{core}-recompiler"
    tool = host / "gba_recompile"
    stamp = host / "engine-stamp"
    mark = str(int((engine / "tools/gba_recompile/main.cpp").stat().st_mtime))
    if not tool.is_file() or not stamp.is_file() or stamp.read_text() != mark:
        rmtree_all(host)
        host.mkdir(parents=True)
        log(f"  {core}: building the recompiler ...")
        _sh([cm, "-S", engine, "-B", host / "b", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release", "-DGBARECOMP_BUILD_PROFILE=release",
             "-DGBARECOMP_EXECUTION_PROFILE=hle", "-DGBARECOMP_BUILD_ORACLE=OFF", f"-DGBARECOMP_TOMLPP_INCLUDE_DIR={toml}"], host / "configure.log", "configuring the recompiler")
        _sh([cm, "--build", host / "b", "--target", "gba_recompile"], host / "build.log", "building the recompiler")
        shutil.copy2(host / "b/gba_recompile", tool)
        stamp.write_text(mark)
    work = Path(ctx["tmp"]) / f"{core}-build"
    rmtree_all(work)
    gen = work / "gen"
    gen.mkdir(parents=True)
    log(f"  {core}: translating the game to C ...")
    args = [tool, "--rom", rom, "--config", var / "game.toml"]
    for c in config_files:
        args += ["--config", var / c]
    args += ["--symbols", var / "symbols/imported_symbols.tsv", "--data-symbols", var / "symbols/imported_data_symbols.tsv", "--plain-c", "--out", gen,
             "--max-functions", "65536"]
    _sh(args, work / "translate.log", "translating the game")
    cfiles = sorted(gen.glob("*.c"))
    if len(cfiles) < 2:
        raise SystemExit("error: nothing was made from the ROM")
    cc = str(llvm / "aarch64-linux-android30-clang")
    flags = ["-O1", "-fPIC", "-w", "-DGBARECOMP_PLAIN_TAIL_ARGS=1", f"-I{src / 'src/ondevice/include'}",      # (first: its native_program.h is the C one)
             f"-I{engine / 'src/armv4t'}", f"-I{engine / 'external/arm-recomp-core/profiles/armv4t_gba'}", f"-I{gen}"]
    log(f"  {core}: compiling {len(cfiles)} files for the device (a few minutes) ...")
    from concurrent.futures import ThreadPoolExecutor
    def compile_one(c):
        o = c.with_suffix(".o")
        r = subprocess.run([cc, *flags, "-c", str(c), "-o", str(o)], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit(f"error: compiling {c.name} failed:\n{r.stderr[-700:]}")
        c.unlink()
        return o
    with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) - 1)) as pool:
        objs = list(pool.map(compile_one, cfiles))
    # the engine's own library names its symbols for the game: a stand-in with its name makes the game depend on it
    stub = work / "stub"
    stub.mkdir()
    (stub / "s.c").write_text("int emerald_stub;\n")
    _sh([cc, "-shared", "-fPIC", f"-Wl,-soname,lib{core}_main.so", "-o", stub / f"lib{core}_main.so", stub / "s.c"], work / "stub.log", "making the stand-in")
    out = work / f"lib{lib_name}.so"
    log(f"  {core}: linking ...")
    _sh([cc, "-shared", "-fuse-ld=lld", "-Wl,-z,max-page-size=16384", "-Wl,--no-as-needed", "-o", out, *objs, stub / f"lib{core}_main.so", "-llog", "-ldl"],
        work / "link.log", "linking the game")
    strip = llvm / "llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(out)], check=False)
    info = stage_library(core, out, ctx["stage"])
    rmtree_all(work)
    return info


def _prepare_tmc(rom, ctx, log):
    """The Minish Cap: what the device does on the first launch (core-tmc: gba_recompile --plain-c, then TinyCC), done here with the NDK. The library
    holds code made from the player's ROM. core-tmc takes it from staged/tmc and builds on the device only when there is none."""
    src = _sources() / "minish-src"
    engine = src / "gbarecomp"
    toml = src / "nebulos/deps/tomlplusplus"
    for need in (engine / "CMakeLists.txt", src / "symbols/minishcap.toml", toml / "toml.hpp"):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools()
    llvm = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin"
    tool = _host_recompiler("tmc", engine, toml, ctx, log)
    work = Path(ctx["tmp"]) / "tmc-build"
    rmtree_all(work)
    gen = work / "gen"
    gen.mkdir(parents=True)
    log("  tmc: translating the game to C ...")
    _sh([tool, "--rom", rom, "--config", src / "symbols/minishcap.toml", "--config", src / "symbols/minishcap_reviewed.toml", "--plain-c", "--out", gen],
        work / "translate.log", "translating the game")
    return _plain_c_library("tmc", gen, work, llvm, "libminish_main.so",
                            [src / "src/ondevice/include", engine / "src/armv4t", engine / "external/arm-recomp-core/profiles/armv4t_gba"],
                            ["-DGBARECOMP_PLAIN_TAIL_ARGS=1"], ctx, log)


WWHD_TITLE = "0005000010143500"


def _prepare_wwhd(rom, ctx, log):
    """The Wind Waker HD: the unpacked game, and the project's own "recompiled on a computer" library (WWHD_DEVICE_RECOMP off) with the game's code
    translated here. The source (../wwhd-mac-src, MPL-2.0, with the Nebulos changes) is from the private backup of the tree the app's library was built
    from. Kept apart from ../wwhd-src so that the app build goes on using its ready-made device library."""
    src = _sources() / "wwhd-mac-src"
    deps = _sources() / "smg-nebula-deps"
    paths = dict(GLSLANG=deps / "glslang-src", VMA=deps / "VulkanMemoryAllocator-v3.4.0", VOLK=deps / "volk-vulkan-sdk-1.4.350.1",
                 ADRENOTOOLS=deps / "libadrenotools-8fae8ce")
    tool = Path(ctx["work"]) / "tools/wwhd-extract"
    for need in (src / "tools/recomp/recomp.py", tool, *paths.values()):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    game = Path(ctx["stage"]) / "internal/wwhd/game"
    game.parent.mkdir(parents=True, exist_ok=True)
    part = game.parent / "game.part"
    log("  wwhd: unpacking the archive ...")
    r = subprocess.run([str(tool), "--title", WWHD_TITLE, "extract", str(rom), str(part)], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if r.returncode or not (part / "code/cking.rpx").is_file():
        shutil.rmtree(game.parent, ignore_errors=True)
        raise SystemExit("error: the archive holds no Wind Waker HD program (USA) " + r.stderr.strip()[-200:])
    part.rename(game)
    files, size = _count(game)
    cm, ninja, ndk = _cmake_tools("27")
    work = Path(ctx["work"]) / "cache/wwhd-android"          # kept between runs: the build tree makes the next build quick
    gen = work / "gen"
    rmtree_all(gen)
    work.mkdir(parents=True, exist_ok=True)
    log("  wwhd: translating the game's code ...")
    _sh([sys.executable, "tools/recomp/recomp.py", game / "code/cking.rpx", gen], work / "recomp.log", "the recompiler", cwd=src)
    log("  wwhd: compiling for the device (several minutes the first time) ...")
    _sh([cm, "-S", src, "-B", work / "build", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
         "-DANDROID_STL=c++_static", "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON", "-DCMAKE_BUILD_TYPE=Release", "-DWWHD_DEVICE_RECOMP=OFF", f"-DGEN_DIR={gen}",
         f"-DWWHD_LLVM_DIR={work / 'no-llvm'}", *[f"-DFETCHCONTENT_SOURCE_DIR_{k}={v}" for k, v in paths.items()], "-DFETCHCONTENT_FULLY_DISCONNECTED=ON",
         "-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local", "-DPKG_CONFIG_EXECUTABLE=/usr/bin/false"], work / "configure.log", "configuring the device build")
    _sh([cm, "--build", work / "build", "--target", "wwhd", "--parallel", str(min(8, os.cpu_count() or 4))], work / "build.log", "compiling the game")
    found = sorted((work / "build").rglob("libwwhd.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    lib = work / "libwwhd.so"
    shutil.copy2(found[0], lib)
    subprocess.run([str(ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"), "--strip-unneeded", str(lib)], check=False)
    info = stage_library("wwhd", lib, ctx["stage"])
    lib.unlink()
    rmtree_all(gen)
    return dict(files=files + 2, bytes=size + info["bytes"])


def _prepare_ph(rom, ctx, log):
    known = {"4c8f52dd719918bbcd46e73a8bae8628139c1b85": "azee", "7e0d26d143992f1eee182b24f1abb9e7f038eacf": "azee",
             "8915d99da2dd99bd2c05bc7a79fd2660a5e8ce5e": "azee", "02be55db55cf254bd064d2b3eb368b92a5b4156d": "azep",
             "8e3bbda6056c47f06fecf1a06d9f144a19283d88": "azep"}
    return _ds_library("ph", "ph-src", "ph_game", known, rom, ctx, log)


def _prepare_st(rom, ctx, log):
    known = {"1f0921b5e99db9d92d24710f1b004e4f3c997b73": "bkie", "6a63d88702c34da626e273dfca4931d52ac4551b": "bkie",
             "6896c1db2b3a725cb991f711a875fc2228b7620e": "bkie", "9e99cc803a14ce038eb908db585431f8254f09ee": "bkip",
             "dcb221a89acb894503a461c2c7d4cfdad9a06b68": "bkip1", "b9096f46e9163750a9e3f6c2fc0758e6094b6135": "bkip1",
             "b0288a880498c12508e53f4373085eb88955e14b": "bkip1", "4efbff9a263fe622f3f7e7cfb7bea8046b86e57d": "bkip1",
             "52d7f22255d5d86fc40d3a43c7de969e0365ff7d": "bkip1"}
    return _ds_library("st", "st-src", "st_game", known, rom, ctx, log)


def _ds_library(core, src_name, lib_name, known, rom, ctx, log):
    """Phantom Hourglass and Spirit Tracks: what their cores do on the device (ntr-recomp writes the ARM9 code as C, TinyCC compiles it), done here
    with the NDK. [known] is the core's own list of dumps (PhRom / StRom), SHA-1 -> the recompiler's config for that release."""
    src = _sources() / src_name
    for need in (src / "recompiler/CMakeLists.txt", src / "frontend/config", src / "runtime/include"):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools()
    llvm = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin"
    work = Path(ctx["tmp"]) / f"{core}-build"
    rmtree_all(work)
    gen = work / "gen"
    gen.mkdir(parents=True)
    # the same ROM the device recompiles: a dump with data in the unused header area is cleared in a copy
    data = bytearray(Path(rom).read_bytes())
    config = known.get(hashlib.sha1(data).hexdigest())
    if not config:
        data[0x200:0x4000] = bytes(0x3E00)
        config = known.get(hashlib.sha1(data).hexdigest())
    if not config:
        raise SystemExit("error: this is not a dump the port supports")
    (work / "game.nds").write_bytes(data)
    log(f"  {core}: building the recompiler ...")
    _sh([cm, "-S", src, "-B", work / "host", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release", "-DFFCC_BUILD_GAME=OFF",
         "-DFFCC_BUILD_TESTS=OFF"], work / "host-configure.log", "configuring the recompiler")
    _sh([cm, "--build", work / "host", "--target", "ntr-recomp"], work / "host-build.log", "building the recompiler")
    tool = next((p for p in (work / "host").rglob("ntr-recomp") if p.is_file()), None)
    if not tool:
        raise SystemExit("error: the recompiler was not made")
    log(f"  {core}: translating the game to C ...")
    _sh([tool, "--rom", work / "game.nds", "--config", src / f"frontend/config/{config}", "--out", gen], work / "translate.log", "translating the game")
    return _plain_c_library(core, gen, work, llvm, None, [src / "runtime/include"], ["-DNTR_GAME_MODULE=1"], ctx, log, lib_name=lib_name)


def _prepare_zelda2(rom, ctx, log):
    """Zelda II: what core-zelda2 does on the device (NESRecomp writes the ROM's 6502 code as C, TinyCC compiles it), done here with the NDK."""
    src = _sources() / "zelda2-src"
    rc = src / "nesrecomp/recompiler"
    for need in (rc / "CMakeLists.txt", src / "config/game.toml", src / "config/cyc_seeds.txt", src / "nebulos/program_table.c"):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools()
    llvm = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin"
    work = Path(ctx["tmp"]) / "zelda2-build"
    rmtree_all(work)
    work.mkdir(parents=True)
    log("  zelda2: building the recompiler ...")
    _sh([cm, "-S", rc, "-B", work / "host", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release"], work / "host-configure.log", "configuring the recompiler")
    _sh([cm, "--build", work / "host"], work / "host-build.log", "building the recompiler")
    tool = next((p for p in (work / "host").rglob("NESRecomp") if p.is_file()), None)
    if not tool:
        raise SystemExit("error: the recompiler was not made")
    gen = work / "generated"          # the recompiler writes generated/ under the folder it runs in
    log("  zelda2: translating the game to C ...")
    _sh([tool, rom, "--game", src / "config/game.toml", "--cycle-accurate", "--output-prefix", "game", "--cycle-seed-file", src / "config/cyc_seeds.txt"],
        work / "translate.log", "translating the game", cwd=work)
    shutil.copy2(src / "nebulos/program_table.c", gen / "program_table.c")
    on = ["NESRECOMP_NATIVE_INTERVALS", "NESRECOMP_NATIVE_WAIT_LOOPS", "NESRECOMP_PPU_HLE", "NESRECOMP_NATIVE_PRG_GUARDS", "NESRECOMP_ISOLATED_NATIVE"]
    return _plain_c_library("zelda2", gen, work, llvm, "libzelda2_main.so", [src / "nesrecomp/runner/cyc"],
                            [*[f"-D{d}=1" for d in on], "-DNESRECOMP_HEADROOM_COUNTERS=0"], ctx, log)


def _prepare_oracles(key, rom, ctx, log):
    """Oracle of Ages / Seasons: what core-oracles does on the device (its translator writes one C file, TinyCC compiles it), done here with the NDK."""
    src = _sources() / "oracles-src/src"
    game = key.split("-", 1)[1]                      # oracles-ages -> ages
    plan = src / f"ondevice/plan/{game}.plan"
    main_cpp = src.parent / "tools/ondevice_check/translate_main.cpp"
    for need in (plan, main_cpp, src / "ondevice/translate.cpp", src / "assets/codemap.c"):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    _, _, ndk = _cmake_tools()
    llvm = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin"
    work = Path(ctx["tmp"]) / f"{key}-build"
    rmtree_all(work)
    gen = work / "gen"
    gen.mkdir(parents=True)
    log(f"  {key}: building the translator ...")
    _sh(["clang", "-O2", "-w", f"-I{src}", "-c", src / "assets/codemap.c", "-o", work / "codemap.o"], work / "codemap.log", "building the translator")
    _sh(["clang++", "-std=c++17", "-O2", f"-I{src}", main_cpp, src / "ondevice/translate.cpp", work / "codemap.o", "-o", work / "translate"],
        work / "translator.log", "building the translator")
    _sh([work / "translate", rom, plan, gen / "game.c"], work / "translate.log", "translating the game")
    return _plain_c_library(key, gen, work, llvm, "liboracles_main.so", [src], [], ctx, log)


def _host_recompiler(core, engine, toml, ctx, log):
    """gba_recompile built for the Mac, kept between runs (it only changes with the engine)."""
    cm, ninja, _ = _cmake_tools()
    host = Path(ctx["work"]) / "cache" / f"{core}-recompiler"
    tool, stamp = host / "gba_recompile", host / "engine-stamp"
    mark = str(int((engine / "tools/gba_recompile/main.cpp").stat().st_mtime))
    if not tool.is_file() or not stamp.is_file() or stamp.read_text() != mark:
        rmtree_all(host)
        host.mkdir(parents=True)
        log(f"  {core}: building the recompiler ...")
        _sh([cm, "-S", engine, "-B", host / "b", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release", "-DGBARECOMP_BUILD_PROFILE=release",
             "-DGBARECOMP_EXECUTION_PROFILE=hle", "-DGBARECOMP_BUILD_ORACLE=OFF", f"-DGBARECOMP_TOMLPP_INCLUDE_DIR={toml}"], host / "configure.log", "configuring the recompiler")
        _sh([cm, "--build", host / "b", "--target", "gba_recompile"], host / "build.log", "building the recompiler")
        shutil.copy2(host / "b/gba_recompile", tool)
        stamp.write_text(mark)
    return tool


def _plain_c_library(core, gen, work, llvm, engine_soname, includes, defines, ctx, log, lib_name="game"):
    """The C files an on-device translator writes, compiled and linked for the device with the NDK against a stand-in named like the engine's library."""
    from concurrent.futures import ThreadPoolExecutor
    cfiles = sorted(gen.glob("*.c"))
    if not cfiles:
        raise SystemExit("error: nothing was made from the ROM")
    cc = str(llvm / "aarch64-linux-android30-clang")
    flags = ["-O1", "-fPIC", "-w", *defines, *[f"-I{i}" for i in includes], f"-I{gen}"]
    log(f"  {core}: compiling {len(cfiles)} files for the device (a few minutes) ...")

    def compile_one(c):
        o = c.with_suffix(".o")
        r = subprocess.run([cc, *flags, "-c", str(c), "-o", str(o)], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit(f"error: compiling {c.name} failed:\n{r.stderr[-700:]}")
        return o

    with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) - 1)) as pool:
        objs = list(pool.map(compile_one, cfiles))
    needs = []
    if engine_soname:
        stub = work / "stub"
        stub.mkdir()
        (stub / "s.c").write_text("int nebulos_stub;\n")
        _sh([cc, "-shared", "-fPIC", f"-Wl,-soname,{engine_soname}", "-o", stub / engine_soname, stub / "s.c"], work / "stub.log", "making the stand-in")
        needs.append(stub / engine_soname)
    out = work / f"lib{lib_name}.so"
    log(f"  {core}: linking ...")
    _sh([cc, "-shared", "-fuse-ld=lld", "-Wl,-z,max-page-size=16384", "-Wl,--no-as-needed", "-o", out, *objs, *needs, "-llog", "-ldl", "-lm"],
        work / "link.log", "linking the game")
    subprocess.run([str(llvm / "llvm-strip"), "--strip-unneeded", str(out)], check=False)
    info = stage_library(core, out, ctx["stage"])
    rmtree_all(work)
    return info


def _prepare_emerald(rom, ctx, log):
    """Pokemon Emerald (USA)."""
    return _gba3_library("emerald", rom, ctx, log, "emerald-src", "emerald", ["symbols/BPEE_symbols.toml", "symbols/BPEE_reviewed_seeds.toml"])


def _prepare_ruby(rom, ctx, log):
    """Pokemon Ruby (USA, rev 1)."""
    return _gba3_library("ruby", rom, ctx, log, "ruby-src", "ruby", ["symbols/AXVE_symbols.toml"])


def _prepare_firered(rom, ctx, log):
    """Pokemon FireRed (USA, rev 0)."""
    return _gba3_library("firered", rom, ctx, log, "firered-src", "firered", ["symbols/BPRE_symbols.toml"])

def _prepare_zelda1(rom, ctx, log):
    """The Legend of Zelda (NES, USA V1.1): the library LegendOfZeldaNESRecomp makes from the player's ROM."""
    return _nes_library("zelda1", rom, ctx, log, "zelda1-src", "zelda.nes", "LegendOfZeldaNESRecomp", "zelda1_main", ["-DZELDA_ROM_VARIANT=usa11"])


def _prepare_metroid1(rom, ctx, log):
    """Metroid (NES, USA): the library MetroidNESRecomp makes from the player's ROM."""
    return _nes_library("metroid1", rom, ctx, log, "metroid1-src", "metroid.nes", "MetroidNESRecomp", "metroid1_main", [])


def _prepare_smb3(rom, ctx, log):
    """Super Mario Bros. 3 (NES): NESRecomp's cycle runtime generates the code from the player's ROM (smb3-src/nebulos/android); the NES recompiler is the one built for Super Mario Bros."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src = sources / "smb3-src"
    recompiler = sources / "smb1-build/mac/nesrecomp-host/NESRecomp"
    if not (src / "nebulos/deps/SDL2").is_dir() or not recompiler.is_file():
        raise SystemExit(f"error: {src} is not set up (run its nebulos/rename_sdl.sh) or the NES recompiler is not built (smb1-src/nebulos/build_host.sh)")
    cm, ninja, ndk = _cmake_tools()
    work = Path(ctx["tmp"]) / "smb3-build"
    rmtree_all(work)
    work.mkdir(parents=True)
    shutil.copy2(rom, work / "smb3.nes")
    log("  smb3: recompiling the game and compiling it for the device ...")
    _sh([cm, "-S", src / "nebulos/android", "-B", work / "android", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
         "-DCMAKE_BUILD_TYPE=Release", f"-DROM={work / 'smb3.nes'}", f"-DRECOMPILER={recompiler}"], work / "configure.log", "configuring the device build")
    _sh([cm, "--build", work / "android", "--target", "nes_game"], work / "build.log", "compiling the game")
    found = sorted((work / "android").rglob("libsmb3.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(found[0])], check=False)
    info = stage_library("smb3", found[0], ctx["stage"])
    rmtree_all(work)
    return info


def _prepare_smb1(rom, ctx, log):
    """Super Mario Bros. (NES, World): the library SuperMarioBrosNESRecomp makes from the player's ROM."""
    return _nes_library("smb1", rom, ctx, log, "smb1-src", "smb.nes", "SuperMarioBrosRecomp", "SuperMarioBrosRecomp", [])


def _gba_library(core, log, ctx, src_name, flag):
    """The GBA decompilation ports (kalasyan's metroid-zm-recomp / metroid-fs-recomp): the open decompilation compiled for the device. Nothing of the game
    is in it (the ROM is read at run time), but it is the game's code, so the app does not carry it either."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    root = Path(__file__).resolve().parent.parent
    src = sources / src_name
    sdl = sources / "botwrecomp-src/android/deps/out-static"
    vpad = root / "recomp-common/src/main/cpp/recomp_vpad.c"
    imgui = src / "nebulos/deps/imgui"
    for need in (src / "CMakeLists.txt", sdl, vpad, imgui):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools("27")
    work = Path(ctx["tmp"]) / f"{core}-build"
    rmtree_all(work)
    work.mkdir(parents=True)
    log(f"  {core}: compiling for the device ...")
    _sh([cm, "-S", src, "-B", work / "android", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
         f"-D{flag}_HOST=sdl", f"-D{flag}_REGION=us", "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", f"-DNEBULOS_CORE={core}",
         f"-DNEBULOS_SDL3_STATIC={sdl}", f"-DNEBULOS_VPAD_SOURCE={vpad}", f"-DFETCHCONTENT_SOURCE_DIR_IMGUI={imgui}"],
        work / "configure.log", "configuring")
    _sh([cm, "--build", work / "android", "--target", "main"], work / "build.log", "compiling the game")
    found = sorted((work / "android").rglob(f"lib{core}_main.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(found[0])], check=False)
    info = stage_library(core, found[0], ctx["stage"])
    rmtree_all(work)
    return info


def _prepare_mzm(rom, ctx, log):
    """Metroid: Zero Mission (US)."""
    return _gba_library("mzm", log, ctx, "mzm-src", "MZM")


def _apply_patches(repo, patches, tmp):
    """Puts a patch series on a tree once. A later patch may rewrite lines of an earlier one, so "is it in?" is asked of the whole series: the files a
    scratch index gets from HEAD plus every patch are compared with the files on disk."""
    tmp.mkdir(parents=True, exist_ok=True)
    index = tmp / "patch-check.index"
    index.unlink(missing_ok=True)
    env = dict(os.environ, GIT_INDEX_FILE=str(index))
    git = lambda *args, **kw: subprocess.run(["git", "-C", str(repo), *map(str, args)], capture_output=True, text=True, **kw)
    git("read-tree", "HEAD", env=env)
    whole = all(git("apply", "--cached", patch, env=env).returncode == 0 for patch in patches)
    files = [l.split()[-1] for patch in patches for l in git("apply", "--numstat", patch).stdout.splitlines() if l.strip()]
    same = whole and git("diff", "--quiet", "--", *sorted(set(files)), env=env).returncode == 0
    index.unlink(missing_ok=True)
    if same:
        return
    for patch in patches:
        if git("apply", "--reverse", "--check", patch).returncode == 0:
            continue
        r = git("apply", patch)
        if r.returncode:
            raise SystemExit(f"error: engine patch {patch.name} does not apply:\n{r.stderr[-500:]}")


def _prepare_fsw(rom, ctx, log):
    """Four Swords (GBA, US): Pedestal (../pedestal-src) recompiles the player's own ROM into C++ (gba_recompile), which is built for the device with the
    Nebulos host (pedestal-src/nebulos). The library holds code made from the ROM, so it is only ever built here and copied to the device."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    root = Path(__file__).resolve().parent.parent
    src = sources / "pedestal-src"
    sdl = sources / "botwrecomp-src/android/deps/out-static"
    vpad = root / "recomp-common/src/main/cpp/recomp_vpad.c"
    for need in (src / "nebulos/CMakeLists.txt", src / "gbarecomp/CMakeLists.txt", sdl, vpad):
        if not need.exists():
            raise SystemExit(f"error: {need} is not there")
    cm, ninja, ndk = _cmake_tools("27")
    work = Path(ctx["tmp"]) / "fsw-build"
    rmtree_all(work)
    work.mkdir(parents=True)
    tool = src / "gbarecomp/build/gba_recompile"
    if not tool.is_file():
        log("  fsw: building the recompiler ...")
        _sh([cm, "-S", src / "gbarecomp", "-B", src / "gbarecomp/build", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DCMAKE_BUILD_TYPE=Release"], work / "tool-configure.log", "configuring the recompiler")
        _sh([cm, "--build", src / "gbarecomp/build", "--target", "gba_recompile"], work / "tool-build.log", "building the recompiler")
    # the engine's local patches (pedestal-src/patches/gbarecomp): applied once, skipped when already in
    _apply_patches(src / "gbarecomp", sorted((src / "patches/gbarecomp").glob("*.patch")), Path(ctx["tmp"]))
    # the game's code and the replacement BIOS's code, made from the ROM on this Mac (never committed; see pedestal-src/CLAUDE.md)
    shim = work / "bin"
    shim.mkdir()
    (shim / "sha1sum").write_text('#!/bin/sh\nexec shasum "$@"\n')
    (shim / "sha1sum").chmod(0o755)
    env = dict(os.environ, PATH=f"{shim}:{os.environ['PATH']}")
    (src / "roms").mkdir(exist_ok=True)
    shutil.copy2(rom, src / "roms/zelda_lttp_four_swords_usa.gba")
    log("  fsw: recompiling the ROM ...")
    for script in ("tools/regen.sh", "tools/regen_bios.sh"):
        with open(work / f"{Path(script).stem}.log", "w") as f:
            r = subprocess.run(["bash", str(src / script)], cwd=src, env=env, stdout=f, stderr=subprocess.STDOUT)
        if r.returncode:
            raise SystemExit(f"error: {script} failed:\n" + (work / f"{Path(script).stem}.log").read_text()[-700:])
    log("  fsw: compiling for the device ...")
    _sh([cm, "-S", src / "nebulos", "-B", work / "android", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
         f"-DCMAKE_TOOLCHAIN_FILE={ndk / 'build/cmake/android.toolchain.cmake'}", "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-30",
         "-DCMAKE_BUILD_TYPE=Release", "-DNEBULOS_CORE=fsw", f"-DNEBULOS_SDL3_STATIC={sdl}", f"-DNEBULOS_VPAD_SOURCE={vpad}"],
        work / "configure.log", "configuring")
    _sh([cm, "--build", work / "android", "--target", "fsw_main"], work / "build.log", "compiling the game")
    found = sorted((work / "android").rglob("libfsw_main.so"))
    if not found:
        raise SystemExit("error: the library was not made")
    strip = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    if strip.is_file():
        subprocess.run([str(strip), "--strip-unneeded", str(found[0])], check=False)
    info = stage_library("fsw", found[0], ctx["stage"])
    rmtree_all(work)
    return info


def _prepare_mfusion(rom, ctx, log):
    """Metroid Fusion (US)."""
    return _gba_library("mfusion", log, ctx, "mf-src", "MF")


def _prepare_echoes(rom, ctx, log):
    """Metroid Prime 2: Echoes: the port's library, built from the port's source tree (prime-research/echoes-core-src, see build_native.sh; about 5 minutes
    when the build tree is there, much longer from scratch). The disc is read at run time."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    port = sources / "prime-research/echoes-core-src"
    script = port / "build_native.sh"
    if not script.is_file():
        raise SystemExit(f"error: {script} is not there")
    log("  echoes: compiling the port for the device ...")
    work = Path(ctx["tmp"])
    work.mkdir(parents=True, exist_ok=True)
    _sh(["sh", script], work / "echoes-build.log", "compiling the port", cwd=port)
    lib = port / "nebulos-gamelib/libmetroid_prime2_port.so"
    if not lib.is_file():
        raise SystemExit("error: the library was not made")
    return stage_library("echoes", lib, ctx["stage"])


def _disc_fingerprint(path):
    """Size plus a hash of the first and last megabyte: names one disc image without reading all of it."""
    path = Path(path)
    size = path.stat().st_size
    h = hashlib.sha1(str(size).encode())
    with open(path, "rb") as f:
        h.update(f.read(2**20))
        f.seek(max(0, size - 2**20))
        h.update(f.read(2**20))
    return h.hexdigest()[:16]


def _prepare_corruption(rom, ctx, log):
    """Metroid Prime 3: Corruption: the library the project's translator makes from the player's disc (extract the build inputs, translate the program,
    the RSO modules and hooks, compile about 14,000 files). The first build takes a long time; the result is kept in the work folder's cache for this
    disc and engine id, so the next sync only copies it."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    src, research = sources / "mp3-src", sources / "mp3-research"
    eid = engine_id("corruption")
    cache = Path(ctx["work"]) / "cache/corruption" / f"{_disc_fingerprint(rom)}-{eid}"
    if (cache / "libmp3_main.so").is_file() and (cache / "RFL_DB.dat").is_file():
        log("  corruption: using the library built from this disc before")
    else:
        dotnet = sources / "otherm-src/toolchain/dotnet/dotnet"
        extract = src / "host-bin/nod_extract_build_inputs"
        for need in (dotnet, extract, research / "prepare.sh", research / "build_android.sh", research / "package.sh"):
            if not need.exists():
                raise SystemExit(f"error: {need} is not there")
        env = dict(os.environ, DOTNET_ROOT=str(dotnet.parent), DOTNET_CLI_TELEMETRY_OPTOUT="1", DOTNET_NOLOGO="1", MKW_TARGET_OS="android")
        work = Path(ctx["tmp"])
        work.mkdir(parents=True, exist_ok=True)

        def step(cmd, name, cwd):
            with open(work / "corruption-build.log", "a") as f:
                f.write(f"\n== {name}\n")
                f.flush()
                r = subprocess.run([str(c) for c in cmd], cwd=cwd, env=env, stdout=f, stderr=subprocess.STDOUT)
            if r.returncode:
                raise SystemExit(f"error: {name} failed:\n" + (work / "corruption-build.log").read_text()[-700:])

        (work / "corruption-build.log").write_text("")
        log("  corruption: reading the disc ...")
        inputs = src / "recomp/.tools/disc-extraction-rm3e01"
        rmtree_all(inputs)
        step([extract, rom, inputs, "RSO/Rev2 Production/"], "reading the disc", src)
        log("  corruption: translating the game's program ...")
        cli = "third_party/WiiCompiled/translator/src/Translator.Cli"
        step([dotnet, "build", f"{cli}/Translator.Cli.csproj", "-c", "Release", "-v", "quiet"], "building the translator", src / "recomp")
        step([dotnet, f"{cli}/bin/Release/net8.0/Translator.Cli.dll", "translate-recursive", "0x80006320", "--project",
              "config/RM3E01_00/project_full_conservative.yml", "--output-metadata", "generated/RM3E01_00_conservative/base_translation_output.json",
              "--threads", "8"], "translating the program", src / "recomp")
        log("  corruption: preparing the game's modules ...")
        step(["bash", research / "prepare.sh"], "preparing the modules", src)
        log("  corruption: compiling for the device (a long time the first time) ...")
        step(["bash", research / "build_android.sh"], "compiling the game", src)
        step(["bash", research / "package.sh"], "packaging", src)
        gl = src / "nebulos-gamelib"
        cache.parent.mkdir(parents=True, exist_ok=True)
        rmtree_all(cache)
        cache.mkdir()
        shutil.copy2(gl / "libmp3_main.so", cache)
        shutil.copy2(gl / "RFL_DB.dat", cache)
    info = stage_library("corruption", cache / "libmp3_main.so", ctx["stage"])
    shutil.copy2(cache / "RFL_DB.dat", Path(ctx["stage"]) / "internal/staged/corruption/RFL_DB.dat")
    info["bytes"] += (cache / "RFL_DB.dat").stat().st_size
    return info


def _prepare_sotc(rom, ctx, log):
    """Shadow of the Colossus (PS2, USA): Celosia recompiles the game's code from the player's disc (`celosia setup --iso`), which is compiled with the NDK
    into libps2EntryRunner.so (core-sotc/native/build.sh). Kept in the work folder's cache for this disc and engine id."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    root = Path(__file__).resolve().parent.parent
    src = sources / "celosia-src"
    cache = Path(ctx["work"]) / "cache/sotc" / f"{_disc_fingerprint(rom)}-{engine_id('sotc')}"
    if (cache / "libps2EntryRunner.so").is_file():
        log("  sotc: using the library built from this disc before")
    else:
        for need in (src / "celosia", root / "core-sotc/native/build.sh", src / "build-android/build.ninja"):
            if not need.exists():
                raise SystemExit(f"error: {need} is not there")
        work = Path(ctx["tmp"])
        work.mkdir(parents=True, exist_ok=True)
        log("  sotc: recompiling the game's code from the disc ...")
        _sh([src / "celosia", "setup", "--iso", rom], work / "sotc-build.log", "recompiling the game", cwd=src)
        log("  sotc: compiling for the device (a long time the first time) ...")
        _sh(["bash", root / "core-sotc/native/build.sh"], work / "sotc-build.log", "compiling the game")
        built = root / "core-sotc/native/gamelib/libps2EntryRunner.so"
        if not built.is_file():
            raise SystemExit("error: the library was not made")
        rmtree_all(cache)
        cache.mkdir(parents=True)
        shutil.copy2(built, cache)
    return stage_library("sotc", cache / "libps2EntryRunner.so", ctx["stage"])


def _prepare_gow(rom, ctx, log):
    """God of War (PS2, USA SCUS-97399): the disc is extracted into stage/internal/gow/disc (every file at its original sector, as the runtime reads it), and the
    game's program (SCUS_973.99) is recompiled to C++ by PS2Recomp and compiled with the NDK into libps2EntryRunner.so (core-gow/native/build.sh). The library
    (it holds code made from the player's disc) is kept in the work folder's cache for this disc and engine id."""
    sources = Path(os.environ.get("NEBULOS_SOURCES", Path(__file__).resolve().parent.parent.parent))
    root = Path(__file__).resolve().parent.parent
    port = sources / "gow-recomp-src"            # the port's repository: config, overrides, tools/iso_extract.py
    work_tree = sources / "gowport-work"         # PS2Recomp with the port's patches + the Android/GLES/Nebulos changes (core-gow/README-gow.md)
    ps2recomp = work_tree / "PS2Recomp"
    recomp = ps2recomp / "build/ps2xRecomp/ps2_recomp"
    for need in (port / "tools/iso_extract.py", port / "config/recomp.template.toml", recomp, root / "core-gow/native/build.sh", work_tree / "build-android/build.ninja"):
        if not Path(need).exists():
            raise SystemExit(f"error: {need} is not there (see core-gow/README-gow.md)")
    tmp = Path(ctx["tmp"])
    tmp.mkdir(parents=True, exist_ok=True)
    disc = Path(ctx["stage"]) / "internal/gow/disc"
    disc.parent.mkdir(parents=True, exist_ok=True)
    log("  gow: extracting the disc ...")
    _sh([sys.executable, "-I", port / "tools/iso_extract.py", rom, disc, "--layout"], tmp / "gow-extract.log", "extracting the disc")
    elf = disc / "SCUS_973.99"
    if not elf.is_file():
        shutil.rmtree(disc, ignore_errors=True)
        raise SystemExit("error: this disc has no SCUS_973.99: it is not the USA release of God of War")
    (disc / "IOP_MOD").mkdir(exist_ok=True)           # the game loads its IOP modules as IOP_MOD/xxx.irx
    for irx in disc.glob("*.IRX"):
        shutil.copy2(irx, disc / "IOP_MOD" / irx.name)
    (disc / ".nebulos_disc_version").write_text("1")
    cache = Path(ctx["work"]) / "cache/gow" / f"{_disc_fingerprint(rom)}-{engine_id('gow')}"
    if (cache / "libps2EntryRunner.so").is_file():
        log("  gow: using the library built from this disc before")
    else:
        gen = tmp / "gow-generated"
        rmtree_all(gen)
        gen.mkdir(parents=True)
        shutil.copy2(elf, tmp / "SCUS_973.99")
        shutil.copy2(port / "config/funcmap.csv", tmp / "funcmap.csv")
        cfg = (port / "config/recomp.template.toml").read_text().replace("@ELF@", str(tmp / "SCUS_973.99")).replace("@MAP@", str(tmp / "funcmap.csv")).replace("@OUT@", str(gen) + "/")
        (tmp / "gow-config.toml").write_text(cfg)
        log("  gow: recompiling the game's code ...")
        _sh([recomp, tmp / "gow-config.toml"], tmp / "gow-recompile.log", "recompiling the game")
        runner = ps2recomp / "ps2xRuntime/src/runner"
        for f in runner.glob("*"):
            if f.is_file():
                f.unlink()
        for f in gen.iterdir():
            shutil.copy2(f, runner / f.name)
        shutil.copy2(port / "src/gow_overrides.cpp", runner / "gow_overrides.cpp")
        for h in (port / "src").glob("*.h"):
            shutil.copy2(h, runner / h.name)
        log("  gow: compiling for the device (several minutes) ...")
        _sh(["bash", root / "core-gow/native/build.sh"], tmp / "gow-build.log", "compiling the game")
        built = root / "core-gow/native/gamelib/libps2EntryRunner.so"
        if not built.is_file():
            raise SystemExit("error: the library was not made")
        rmtree_all(cache)
        cache.mkdir(parents=True)
        shutil.copy2(built, cache)
        for f in runner.glob("*"):                      # the generated code is the player's: do not leave it lying in the source tree
            if f.is_file() and f.name != "register_functions.cpp":
                f.unlink()
    files, size = _count(disc)
    lib = stage_library("gow", cache / "libps2EntryRunner.so", ctx["stage"])
    return dict(files=files + lib["files"], bytes=size + lib["bytes"])
