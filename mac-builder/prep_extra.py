"""Games whose data the device used to make from the game file on the first launch, made on the Mac instead.

Each preparer writes into the stage folder: `stage/internal/<rel>` is copied to the app's own folder on the device, `stage/card/<rel>` to the SD card.
TARGETS says which folders a game owns (so they can be copied and deleted); `prepare()` makes them and returns a small summary."""
import json, shutil, subprocess, time
from pathlib import Path

WORK_TOOLS = "tools-src"

# core -> [("internal" | "card", folder relative to that root)]
TARGETS = {
    "smg2": [("internal", "native-dumps/SB4E01")],
    "tphd": [("card", "Nebulos-gamedata/000500001019e500_v81")],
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
