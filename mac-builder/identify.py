"""Which game is a file? Read from the file's own contents (header, hash, title id), never from its name.

identify(path, keys) -> (id, system) or (None, system-guess). ids look like:
    disc:RMGE01        GameCube / Wii disc (6-character game ID)
    ps2:SCUS-97124     PS2 disc (SYSTEM.CNF serial)
    nsw:0100...        Switch title (cartridge or dump; the base game's title ID from its CNMT)
    sha1:<40 hex>      a cartridge ROM with no ID of its own (N64, SNES, NES), by SHA-1 of its normalised bytes
    gba:AXVE / nds:YZ9E / 3ds:CTR-P-AXXE   cartridge game codes
Results are remembered in `identify-cache.json` (by path, size and date), so only new or changed files are read again."""
import hashlib, json, os, re, struct, subprocess, tempfile
from pathlib import Path

import games as registry

ROM_EXTENSIONS = {".xci", ".nsp", ".rvz", ".wia", ".ciso", ".iso", ".gcm", ".wbfs", ".gcz", ".z64", ".n64", ".v64", ".sfc", ".smc", ".nes", ".gba", ".gb", ".gbc",
                  ".nds", ".cci", ".3ds", ".cia", ".wua", ".wux", ".nup", ".bin", ".cue", ".chd"}
SYSTEM_OF = {".xci": "SWITCH", ".nsp": "SWITCH", ".rvz": "WII", ".wia": "WII", ".ciso": "GAMECUBE", ".iso": "GAMECUBE", ".gcm": "GAMECUBE", ".wbfs": "WII", ".gcz": "GAMECUBE",
             ".z64": "N64", ".n64": "N64", ".v64": "N64", ".sfc": "SNES", ".smc": "SNES", ".nes": "NES", ".gba": "GBA", ".gb": "GB", ".gbc": "GBC", ".nds": "DS",
             ".cci": "3DS", ".3ds": "3DS", ".cia": "3DS", ".wua": "WIIU", ".wux": "WIIU", ".nup": "SWITCH2"}


def _sha1(path, skip=0, limit=None):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        f.seek(skip)
        left = limit
        while True:
            b = f.read(1 << 20 if left is None else min(1 << 20, left))
            if not b:
                break
            h.update(b)
            if left is not None:
                left -= len(b)
                if left <= 0:
                    break
    return h.hexdigest()


def _n64_norm(path):
    """N64 ROMs come big-endian (.z64), byte-swapped (.v64) or little-endian (.n64): hash them as big-endian."""
    data = Path(path).read_bytes()
    if data[:4] == bytes.fromhex("37804012"):
        data = b"".join(data[i + 1:i + 2] + data[i:i + 1] for i in range(0, len(data) - 1, 2))
    elif data[:4] == bytes.fromhex("40123780"):
        data = b"".join(data[i + 3:i + 4] + data[i + 2:i + 3] + data[i + 1:i + 2] + data[i:i + 1] for i in range(0, len(data) - 3, 4))
    return hashlib.sha1(data).hexdigest()


def _xci_title(path, keys, hactool):
    """The base game's title ID from the CNMT inside the cartridge image (needs prod.keys; only the small CNMT NCAs are read)."""
    if not keys or not Path(keys).is_file() or not Path(hactool).is_file():
        return None
    with open(path, "rb") as f:
        head = f.read(0x200)
        if head[0x100:0x104] != b"HEAD":
            return None
        root = struct.unpack("<Q", head[0x130:0x138])[0]

        def hfs0(off):
            f.seek(off)
            h = f.read(16)
            if h[:4] != b"HFS0":
                return []
            n, strsize = struct.unpack("<II", h[4:12])
            ents = [struct.unpack("<QQI", f.read(24)[:20]) for _ in range(n)]
            # entries are 0x40 bytes: offset(8) size(8) name_off(4) hashed_size(4) pad(8) hash(32)
            return n, strsize
        f.seek(root)
        h = f.read(16)
        n, strsize = struct.unpack("<II", h[4:12])
        raw = f.read(n * 0x40)
        strs = f.read(strsize)
        base = root + 16 + n * 0x40 + strsize
        parts = []
        for i in range(n):
            off, size, noff = struct.unpack("<QQI", raw[i * 0x40:i * 0x40 + 20])
            name = strs[noff:strs.index(b"\0", noff)].decode()
            parts.append((name, base + off, size))
        secure = next((p for p in parts if p[0] == "secure"), None)
        if not secure:
            return None
        f.seek(secure[1])
        h = f.read(16)
        n, strsize = struct.unpack("<II", h[4:12])
        raw = f.read(n * 0x40)
        strs = f.read(strsize)
        sbase = secure[1] + 16 + n * 0x40 + strsize
        ids = []
        for i in range(n):
            off, size, noff = struct.unpack("<QQI", raw[i * 0x40:i * 0x40 + 20])
            name = strs[noff:strs.index(b"\0", noff)].decode()
            if not name.endswith(".cnmt.nca") or size > 1 << 20:
                continue
            f.seek(sbase + off)
            data = f.read(size)
            with tempfile.TemporaryDirectory() as td:
                nca = Path(td) / "m.nca"
                nca.write_bytes(data)
                subprocess.run([str(hactool), "-k", str(keys), "--disablekeywarns", "-t", "nca", f"--section0dir={td}/s0", str(nca)],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                for c in (Path(td) / "s0").glob("*.cnmt"):
                    m = re.match(r"(Application|Patch|AddOnContent)_([0-9a-f]{16})\.cnmt", c.name)
                    if m and m.group(1) == "Application":
                        ids.append(m.group(2))
        return ids[0].lower() if ids else None


WWHD_EXTRACT = None      # set by the caller: the Mac extractor that can read a .wua's title


def identify(path, keys=None, hactool=None):
    """(id or None, system). `None` means the file is not recognised from its contents."""
    p = Path(path)
    ext = p.suffix.lower()
    system = SYSTEM_OF.get(ext, "?")
    try:
        if ext in (".rvz", ".wia", ".ciso", ".iso", ".gcm", ".wbfs", ".gcz"):
            d = registry.disc_id(p)
            if d:
                return (("ps2:" if "-" in d else "disc:") + d, "PS2" if "-" in d else ("WII" if ext in (".rvz", ".wia", ".wbfs") else "GAMECUBE"))
            return None, system
        if ext in (".xci", ".nsp"):
            t = _xci_title(p, keys, hactool) if ext == ".xci" else None
            return (f"nsw:{t}" if t else None), "SWITCH"
        if ext in (".z64", ".n64", ".v64"):
            return "sha1:" + _n64_norm(p), "N64"
        if ext in (".sfc", ".smc"):
            size = p.stat().st_size
            return "sha1:" + _sha1(p, skip=size % 1024), "SNES"          # a 512-byte copier header is skipped
        if ext == ".nes":
            return "sha1:" + _sha1(p, skip=16), "NES"                     # the iNES header is skipped
        if ext in (".gba", ".gb", ".gbc", ".nds"):
            with open(p, "rb") as f:
                head = f.read(0x200)
            if ext == ".gba":
                return "gba:" + head[0xAC:0xB0].decode("latin-1"), "GBA"
            if ext == ".nds":
                return "nds:" + head[0x0C:0x10].decode("latin-1"), "DS"
            return "sha1:" + _sha1(p), ("GBC" if ext == ".gbc" else "GB")
        if ext in (".wua", ".wux"):
            r = subprocess.run([str(WWHD_EXTRACT), "info", str(p)], capture_output=True, text=True) if WWHD_EXTRACT and Path(WWHD_EXTRACT).is_file() else None
            m = re.search(r"^title (0005000[0-9a-f][0-9a-f]{8})", r.stdout, re.M) if r else None
            return (f"wiiu:{m.group(1)}" if m else None), "WIIU"
        if ext == ".nup":
            with open(p, "rb") as f:
                head = f.read(4 << 20)
            return ("nup:" + hashlib.sha1(head).hexdigest() if head[:3] == b"NUP" else None), "SWITCH2"
        if ext in (".cci", ".3ds"):
            with open(p, "rb") as f:
                f.seek(0x1150)
                code = f.read(0x10).split(b"\0")[0].decode("latin-1")
            return ("3ds:" + code if code.startswith("CTR-") else None), "3DS"
    except (OSError, ValueError, struct.error):
        pass
    return None, system


def scan(folder, keys=None, hactool=None, cache_file=None):
    """Every game-like file under `folder`: [{path, name, system, id, canonical, core, kind}], canonical/core None when no core runs it."""
    cache = {}
    try:
        cache = json.loads(Path(cache_file).read_text()) if cache_file else {}
    except (OSError, ValueError):
        cache = {}
    out = []
    for root, dirs, files in os.walk(folder):
        dirs[:] = sorted(d for d in dirs if not d.startswith((".", "_")))
        for name in sorted(files):
            p = Path(root) / name
            ext = p.suffix.lower()
            if name.startswith(".") or ext not in ROM_EXTENSIONS or ext in (".bin", ".cue", ".chd"):
                continue
            st = p.stat()
            key = f"{p}|{st.st_size}|{int(st.st_mtime)}"
            hit = cache.get(key)
            if hit is None or (hit[0] is None and keys):        # not read yet, or unreadable before (a Switch file with no keys)
                hit = list(identify(p, keys, hactool))
                cache[key] = hit
            gid, system = hit
            canonical = registry.IDS.get(gid) if gid else None
            info = registry.GAMES.get(canonical) if canonical else None
            out.append(dict(path=str(p), name=name, system=system, id=gid, canonical=canonical, core=info[1] if info else None,
                            kind=info[2] if info else None, size=st.st_size, mtime=int(st.st_mtime)))
    if cache_file:
        Path(cache_file).write_text(json.dumps(cache))
    return out


def make_view(entries, view):
    """A folder of links named as the builder knows each supported game, pointing at the user's real files: the builder's steps then find them by name."""
    view = Path(view)
    view.mkdir(parents=True, exist_ok=True)
    for old in view.iterdir():
        if old.is_symlink():
            old.unlink()
    for e in entries:
        if e["canonical"]:
            link = view / e["canonical"]
            if not link.exists() and not link.is_symlink():
                link.symlink_to(e["path"])
    return view
