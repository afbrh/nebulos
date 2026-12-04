"""Switch games: the same steps the app's XciDump classes take on the device, on the Mac (hactool).

For each game: the cartridge's program NCAs (base, and for some the update over it), `exefs/` and `romfs/`, the version check, the
marker file. Where the RomFS is kept: internal storage (next to the exefs) or the SD card with a `romfs.override` pointing at it.
hactool prints key values: its output is never shown or kept, and the only lines read from it are two NCA header fields."""
import json, shutil, subprocess, time
from pathlib import Path

# core: title id, programs ("base" = largest NCA only; "base+update" = update over it; "optional" = update if the cartridge has one),
#       build ids (first 8 bytes of main's id -> version), where the RomFS goes ("internal" | "card"), marker source text
SPECS = {
    "smo":     dict(title="0100000000010000", mode="base",        ids={"3ca12dfaaf9c82da": "1.0.0"}, romfs="internal", min_size=0),
    "dread":   dict(title="010093801237C000", mode="base+update", ids={"646761f643afebb3": "2.1.0"}, romfs="internal"),
    "wonder":  dict(title="010015100B514000", mode="base",        ids={"cd6e42aee7934f4d": "1.0.0"}, romfs="internal", min_size=0),
    "las":     dict(title="01006BB00C6F0000", mode="optional",    ids={"909e904af78ac1b8": "1.0.1", "ae16f71e002af8cb": "1.0.0"}, romfs="internal"),
    "swsh":    dict(title="01008DB008C2C000", mode="base+update", ids={"a16802625e7826bf": "1.3.2"}, romfs="card"),
    "sshd":    dict(title="01002DA013484000", mode="base+update", ids={"5441af3c89f97e1d": "1.0.1"}, romfs="card"),
    "eow":     dict(title="01008CF01BAAC000", mode="base",        ids={"a581406bc9858651": "1.0.0"}, romfs="card", min_size=0),
    "mpr":     dict(title="010012101468C000", mode="base",        ids={}, romfs="card", version="1.0.0", source="XCI base (hactool)"),
    "mp4":     dict(title="010019A01E2F2000", mode="base+update", ids={"8275fbe1ec5191c2": "1.1.0"}, romfs="card"),
    "sm3dw":   dict(title="010028600EBDA000", mode="optional",    ids={"891687f016a18f17": "1.1.0", "9f7efc2fb9653e5c": "1.1.0"}, romfs="internal"),
    "botw":    dict(title="01007EF00011E000", mode="titleid",     ids={}, romfs="internal"),
    "totk":    dict(title="0100F2C0115B6000", mode="titleid",     ids={}, romfs="internal"),
}
NACP_VERSION = 0x3060


def _quiet(run, args):
    return run(args, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def _info(hactool, keys, nca):
    """The two header fields of an NCA that tell what it is: (title id, content type). Nothing else of hactool's output is kept."""
    r = subprocess.run([str(hactool), "-k", str(keys), "--disablekeywarns", "-t", "nca", str(nca)], capture_output=True, text=True)
    title = kind = ""
    for line in r.stdout.splitlines():
        if line.startswith("Title ID:"):
            title = line.split(":", 1)[1].strip()
        elif line.startswith("Content Type:"):
            kind = line.split(":", 1)[1].strip()
    return title, kind


def _version_key(v):
    return [int(x) if x.isdigit() else 0 for x in v.split(".")]


def prepare(core, rom, keys, sources, stage, tmp_root, run, log):
    """Returns dict(dump=<folder with exefs, romfs or an empty romfs, marker>, romfs=<folder or None for internal>, files, bytes)."""
    spec = SPECS[core]
    hactool = Path(sources) / "hactool-src/hactool"
    tmp = Path(tmp_root) / core
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir(parents=True)
    dump = Path(stage) / "internal/native-dumps" / spec["title"]
    card = Path(stage) / "card/Nebulos-gamedata" / spec["title"]
    for d in (dump, card):
        shutil.rmtree(d, ignore_errors=True)
    dump.mkdir(parents=True)
    on_card = spec["romfs"] == "card"
    romfs_out = (card / "romfs.part") if on_card else (dump / "romfs")
    if on_card:
        card.mkdir(parents=True)
    t0 = time.time()
    try:
        log(f"  {core}: reading the program NCAs ...")
        _quiet(run, [hactool, "-k", keys, "--disablekeywarns", "-t", "xci", f"--securedir={tmp}", rom])
        ncas = [p for p in tmp.iterdir() if p.name.endswith(".nca") and not p.name.endswith(".cnmt.nca")]
        version = spec.get("version")
        mode = spec["mode"]
        if mode == "titleid":
            infos = [(p, *_info(hactool, keys, p)) for p in ncas]
            infos = [i for i in infos if i[1].lower() == spec["title"].lower()]
            programs = sorted((i[0] for i in infos if i[2] == "Program"), key=lambda p: -p.stat().st_size)
            if not programs:
                raise SystemExit(f"error: no {core} program in the XCI")
            base, patch = programs[0], (programs[1] if len(programs) > 1 else None)
            versions = []
            for i, c in enumerate(i[0] for i in infos if i[2] == "Control"):
                out = tmp / f"control{i}"
                _quiet(run, [hactool, "-k", keys, "--disablekeywarns", "-t", "nca", f"--romfsdir={out}", c])
                nacp = out / "control.nacp"
                if nacp.is_file():
                    raw = nacp.read_bytes()[NACP_VERSION:NACP_VERSION + 16].split(b"\0")[0].decode("utf-8", "replace").strip()
                    if raw:
                        versions.append(raw)
            if not versions:
                raise SystemExit(f"error: the version of {core} could not be read")
            version = (max if patch else min)(versions, key=_version_key)
        else:
            floor = spec.get("min_size", 20 * 2**20)
            progs = sorted((p for p in ncas if p.stat().st_size > floor), key=lambda p: -p.stat().st_size)
            if not progs:
                raise SystemExit(f"error: no game data in the XCI for {core}")
            base = progs[0]
            patch = None
            if mode == "base+update":
                if len(progs) < 2:
                    raise SystemExit(f"error: the {core} XCI has no update (the core runs the updated version)")
                patch = progs[1]
            elif mode == "optional":
                patch = progs[1] if len(progs) > 1 else None
        args = [hactool, "-k", keys, "--disablekeywarns", "-t", "nca"]
        if patch:
            args.append(f"--basenca={base}")
        args += [f"--exefsdir={dump / 'exefs'}", f"--romfsdir={romfs_out}", patch or base]
        log(f"  {core}: extracting ({'base + update' if patch else 'base'}; {time.time() - t0:.0f} s so far) ...")
        _quiet(run, args)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    main = dump / "exefs/main"
    if spec["ids"]:
        got = main.read_bytes()[0x40:0x48].hex() if main.is_file() else ""
        if got not in spec["ids"]:
            raise SystemExit(f"error: this XCI is not a {core} version the core runs (build id check failed)")
        version = spec["ids"][got]
    elif core == "mpr":
        if not main.is_file() or not (dump / "exefs/sdk").is_file():
            raise SystemExit("error: the program could not be read")
    source = spec.get("source") or ("XCI base + update (hactool)" if patch else "XCI base program (hactool)")
    marker = {"ok": True, "displayVersion": version, "version": version, "source": source}
    if mode == "titleid":
        marker["titleId"] = spec["title"]
    (dump / "nebulos-dump.json").write_text(json.dumps(marker))
    if on_card:
        final = card / "romfs"
        romfs_out.rename(final)
        (card / "romfs.complete").write_text(version)
        (dump / "romfs").mkdir(exist_ok=True)
        data_dir = final
    else:
        data_dir = dump / "romfs"
    files = [p for p in data_dir.rglob("*") if p.is_file()]
    info = dict(version=version, files=len(files), bytes=sum(p.stat().st_size for p in files), seconds=round(time.time() - t0), on_card=on_card)
    log(f"  {core}: {version}, {info['files']} files, {info['bytes'] / 1e9:.1f} GB, {info['seconds']} s")
    return info
