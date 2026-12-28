"""Collection packages: the games of a series, built once on the Mac, kept there, and put on the device together.

The store is `<work>/packages/<game>/`: `stage/` holds what the builder's steps made (the same layout as the old one-off stage
folder), and `built.json`, written only after a build finished, says which game file (and engine) it was made from."""
import json, re, shutil
from pathlib import Path

import prep_extra

# id, the name on the card
COLLECTIONS = [
    ("zelda", "Zelda"),
    ("oot-switch2", "Ocarina of Time (Switch 2)"),
    ("metroid", "Metroid"),
    ("metroid-prime", "Metroid Prime"),
    ("jak", "Jak and Daxter"),
]

# games that are in no package, removed 2026-12-26: the 3DS versions of Ocarina of Time and Majora's Mask, and the Game Boy Color Link's Awakening
LEFT_OUT = ("the legend of zelda - ocarina of time 3d.", "the legend of zelda - majora's mask 3d.", "the legend of zelda - link's awakening dx.gbc")


def collection_of(r):
    """The one package a game belongs to (by its core and the builder's own file name), or None."""
    name = r["file"].lower()
    if name.startswith(LEFT_OUT):
        return None
    if r["core"] == "longshot":          # the Switch 2 Ocarina of Time is a package of its own (it is as big as the rest of a series)
        return "oot-switch2"
    if name.startswith(("metroid prime", "metroid - other m")):
        return "metroid-prime"
    for cid, prefix in (("zelda", "the legend of zelda"), ("metroid", "metroid"), ("jak", "jak")):
        if name.startswith(prefix):
            return cid
    return None

JAK_APK = Path(__file__).resolve().parent.parent / "app/build/outputs/apk/release/app-release.apk"

# Games whose library is still made by the device itself on the first launch: no Mac builder has been written for them yet.
ON_DEVICE = set()

# The two 3DS games: their libraries are made by their own projects' scripts; these are the files their push scripts send.
PREBUILT = {
    "albw": ["albw-src/nebulos/out/device/libalbw.so", "albw-src/nebulos/out/device/libalbw.ssmap"],
    "msr": ["msr-src/run/user/msr/recomp-android/libmsr_aot.so", "msr-src/run/user/msr/recomp-android/module.json"],
}


def members(collection, rows):
    return [r for r in rows if collection_of(r) == collection]


def slot(work, key):
    return Path(work) / "packages" / re.sub(r"[^A-Za-z0-9]+", "-", key).strip("-").lower()


def stage(work, r):
    return slot(work, r["key"]) / "stage"


def build_steps(r, roms, keys):
    """The builder commands that make this game's part of a package (none: it is just the game file)."""
    k = ["--keys", keys] if keys else []
    if r["how"] == "switch":
        return [["switch-prepare", "--roms", roms, *k, r["core"]]]
    if r["how"] == "mp4":
        return [["mp4-prepare", "--roms", roms, *k]]
    if r["how"] == "extra":
        return [["extra-prepare", "--roms", roms, r["core"]]]
    if r["how"] == "jak":          # the game's data from the disc (extract, decompile, compile for ARM64); the support files come from the app build
        return [["jak-prepare", "--roms", roms, "--apk", str(JAK_APK), r["key"]]]
    lk = prep_extra.lib_key(r["core"], r["file"])
    if r["how"] == "rom" and lk in prep_extra.LIBRARIES:
        return [["extra-prepare", "--roms", roms, lk]]
    return []


def _engine(r):
    lk = prep_extra.lib_key(r["core"], r["file"])
    return prep_extra.engine_id(lk) if lk in prep_extra.LIB_CORES else ""


def built(work, r):
    """The record of a finished build that still matches the game file and the app's engine, else None."""
    try:
        rec = json.loads((slot(work, r["key"]) / "built.json").read_text())
    except (OSError, ValueError):
        return None
    if rec.get("size") != r["size"] or rec.get("mtime") != r["mtime"] or rec.get("engine", "") != _engine(r):
        return None
    return rec if stage(work, r).is_dir() else None


def forget(work, r):
    shutil.rmtree(slot(work, r["key"]), ignore_errors=True)


def record(work, r):
    folder = stage(work, r)
    folder.mkdir(parents=True, exist_ok=True)
    total = sum(p.stat().st_size for p in folder.rglob("*") if p.is_file() and not p.is_symlink())
    (slot(work, r["key"]) / "built.json").write_text(json.dumps(dict(size=r["size"], mtime=r["mtime"], engine=_engine(r), bytes=total)))


def blocked(r, roms):
    """Why this game cannot be played from this copy, or None."""
    if r["core"] == "st":
        try:
            with open(Path(roms) / r["file"], "rb") as f:
                head = f.read(0x20)
        except OSError:
            return None
        if head[0x0C:0x10] == b"BKIE" and head[0x1E] != 0:
            return "needs a USA 1.0 or European copy"
    return None


def state(work, sources, r, roms):
    """(state, note). ready: the package holds it. build: still to be built. device: built by the device on first launch. blocked: left out."""
    why = blocked(r, roms)
    if why:
        return "blocked", why
    if r["core"] in ON_DEVICE:
        return "device", "builds on the device when first opened"
    if r["core"] in PREBUILT:
        missing = [p for p in PREBUILT[r["core"]] if not (Path(sources) / p).is_file()]
        return ("blocked", "its library has not been built") if missing else ("ready", "")
    if not build_steps(r, "", None):
        return "ready", ""
    return ("ready", "") if built(work, r) else ("build", "not built yet")


def size_on_device(work, r):
    """About what the game takes on the device: what was built for it, plus the game file when the core reads that."""
    rec = built(work, r)
    extra = rec["bytes"] if rec else 0
    if r["how"] in ("switch", "mp4", "extra"):
        return extra or r["size"]          # not built yet: the game file's size is the closest guess
    return r["size"] + extra
