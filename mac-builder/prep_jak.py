"""Jak and Daxter 1-3: OpenGOAL's game data from the user's disc image, made on the Mac with the same extractor the device runs
(JakData.kt): `-e` extract the disc, `-d` decompile, `-c` compile the game code for ARM64. The support files it needs are the
ones the app carries in its assets (`assets/jak`), so the data and the app always agree."""
import shutil, subprocess, time, zipfile
from pathlib import Path

DATA_VERSION = "2"          # JakData.DATA_VERSION: the marker the app checks
GAMES = {"jak1": "Jak and Daxter The Precursor Legacy.iso", "jak2": "Jak II.iso", "jak3": "Jak 3.iso"}


def project(work, apk):
    """The folder the extractor works in: the app's own copy of the support files."""
    proj = Path(work) / "jak-proj"
    stamp = proj / ".from-apk"
    want = f"{Path(apk).name} {Path(apk).stat().st_size}"
    if stamp.is_file() and stamp.read_text() == want and (proj / "game").is_dir():
        return proj
    shutil.rmtree(proj, ignore_errors=True)
    proj.mkdir(parents=True)
    got = 0
    with zipfile.ZipFile(apk) as z:
        for info in z.infolist():
            if info.filename.startswith("assets/jak/") and not info.is_dir():
                dest = proj / info.filename[len("assets/jak/"):]
                dest.parent.mkdir(parents=True, exist_ok=True)
                with z.open(info) as src, open(dest, "wb") as out:
                    shutil.copyfileobj(src, out, 1 << 20)
                got += 1
    if not got:        # the app no longer carries them: the same files are staged in core-jak/gamelib/jak (core-jak/native/build.sh --assets-only)
        gl = Path(__file__).resolve().parent.parent / "core-jak/gamelib/jak"
        if not (gl / "decompiler").is_dir():
            raise SystemExit(f"error: the Jak support files are not in the app and not in {gl}: run core-jak/native/build.sh --assets-only")
        shutil.copytree(gl, proj, dirs_exist_ok=True)
    stamp.write_text(want)
    return proj


def prepare(game, iso, apk, sources, work, stage, log):
    extractor = Path(sources) / "jak-android-src/build/Release/bin/decompiler/extractor"
    if not extractor.is_file():
        raise SystemExit("error: the Jak extractor is not built (jak-android-src/build/Release/bin/decompiler/extractor)")
    proj = project(work, apk)
    out = proj / "out" / game
    shutil.rmtree(out, ignore_errors=True)
    for d in ("iso_data", "decompiler_out"):
        shutil.rmtree(proj / d, ignore_errors=True)
    t0 = time.time()
    logfile = Path(work) / "logs" / f"jak-extract-{game}.log"
    logfile.parent.mkdir(parents=True, exist_ok=True)
    log(f"  {game}: extracting, decompiling and compiling (a few minutes) ...")
    with open(logfile, "w") as lf:
        r = subprocess.run([str(extractor), "-g", game, "-e", "-d", "-c", "--instruction-set", "arm64", "--disable-ansi",
                            "--proj-path", str(proj), str(iso)], stdout=lf, stderr=subprocess.STDOUT, cwd=proj)
    if r.returncode or not (out / "fr3").is_dir() or not (out / "obj").is_dir():
        raise SystemExit(f"error: the Jak extractor failed for {game} (exit {r.returncode}); log: {logfile}")
    (out / ".nebulos_extracted_version").write_text(DATA_VERSION)
    for d in ("iso_data", "decompiler_out"):
        shutil.rmtree(proj / d, ignore_errors=True)
    dest = Path(stage) / "internal/jak/out" / game
    shutil.rmtree(dest, ignore_errors=True)
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.move(str(out), str(dest))
    files = [p for p in dest.rglob("*") if p.is_file()]
    info = dict(files=len(files), bytes=sum(p.stat().st_size for p in files), seconds=round(time.time() - t0))
    log(f"  {game}: {info['files']} files, {info['bytes'] / 1e9:.1f} GB, {info['seconds']} s")
    return info
