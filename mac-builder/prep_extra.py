"""Games whose data the device used to make from the game file on the first launch, made on the Mac instead.

Each preparer writes into the stage folder: `stage/internal/<rel>` is copied to the app's own folder on the device, `stage/card/<rel>` to the SD card.
TARGETS says which folders a game owns (so they can be copied and deleted); `prepare()` makes them and returns a small summary."""
import hashlib, json, os, shutil, subprocess, time
from pathlib import Path

WORK_TOOLS = "tools-src"

# core -> [("internal" | "card", folder relative to that root)]
TARGETS = {
    "smg2": [("internal", "native-dumps/SB4E01")],
    "sm64": [("internal", "native-dumps/sm64")],
    "shipwright": [("internal", "native-dumps/shipwright")],
    "galaxy": [("internal", "native-dumps/galaxy")],
    "zelda3": [("internal", "native-dumps/zelda3")],
    "smw": [("internal", "native-dumps/smw")],
    "twoship": [("internal", "native-dumps/twoship")],
    "tphd": [("card", "Nebulos-gamedata/000500001019e500_v81")],
    # the unpacked disc (the card), and the game library built from it (the app takes it in from the staged folder)
    "otherm": [("card", "Nebulos-gamedata/R3OE01"), ("internal", "staged/otherm")],
}
# free space the Mac needs while preparing (GB); 30 when not listed
NEEDS_GB = {"galaxy": 12, "zelda3": 1, "smw": 1, "sm64": 1, "shipwright": 1, "twoship": 1}
# Where a card target goes on a device with no card (or when the user keeps game data on internal storage): the folder each core looks in when the game's
# volume is not a card (core-tphd TphdFiles.gameDir, core-otherm OthermFiles.gameDir). Relative to the app's own folder.
INTERNAL_ALT = {
    "Nebulos-gamedata/000500001019e500_v81": "tphd-gamedata/000500001019e500_v81",
    "Nebulos-gamedata/R3OE01": "otherm/Disc",
}
TPHD_ID = "000500001019e500_v81"


def _count(folder):
    files = [p for p in Path(folder).rglob("*") if p.is_file()]
    return len(files), sum(p.stat().st_size for p in files)


def prepare(core, rom, ctx, log):
    """ctx: dict(work=<work folder>, stage=<stage folder>, tmp=<tmp folder>, run=<function>)."""
    t0 = time.time()
    for kind, rel in TARGETS[core]:
        shutil.rmtree(Path(ctx["stage"]) / kind / rel, ignore_errors=True)
    info = globals()[f"_prepare_{core}"](rom, ctx, log)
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
    return dict(files=files, bytes=size)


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
    return dict(files=files, bytes=size)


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
    return dict(files=files, bytes=size)
