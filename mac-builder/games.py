"""What the builder knows about each game: which core runs it, how the core gets its game, and how to read its ID."""
import struct
from pathlib import Path

# kind: how the core gets its game on the device
#   data     prepared game files are copied; the ROM is not needed once they are there
#   import   as data, but the core keeps its data in app-private storage (the app would import it from a drop folder: not built; no game uses it now)
#   rom      the core reads the game file (every launch, or once to build its own data on the device): a private copy goes in the app's own folder
GAMES = {
    # file name: (system, core, kind)
    "Super Mario Odyssey.xci": ("SWITCH", "smo", "data"),
    "Metroid - Dread.xci": ("SWITCH", "dread", "data"),
    "Super Mario Bros Wonder.xci": ("SWITCH", "wonder", "data"),
    "The Legend of Zelda - Link's Awakening.xci": ("SWITCH", "las", "data"),
    "The Legend of Zelda - Skyward Sword.xci": ("SWITCH", "sshd", "data"),
    "The Legend of Zelda - Echoes of Wisdom.xci": ("SWITCH", "eow", "data"),
    "Metroid Prime.xci": ("SWITCH", "mpr", "data"),
    "Metroid Prime 4 - Beyond.xci": ("SWITCH", "mp4", "data"),
    "The Legend of Zelda - Breath of the Wild.xci": ("SWITCH", "botw", "data"),
    "The Legend of Zelda - Tears of the Kingdom.xci": ("SWITCH", "totk", "data"),
    "The Legend of Zelda - Ocarina of Time.nup": ("SWITCH2", "longshot", "data"),
    "The Legend of Zelda - Twilight Princess.wua": ("WIIU", "tphd", "data"),
    "The Legend of Zelda - The Wind Waker.wua": ("WIIU", "wwhd", "rom"),
    "Jak and Daxter The Precursor Legacy.iso": ("PS2", "jak", "data"),
    "Jak II.iso": ("PS2", "jak", "data"),
    "Jak 3.iso": ("PS2", "jak", "data"),
    "Super Mario 64.z64": ("N64", "sm64", "data"),
    "The Legend of Zelda - Majora's Mask.z64": ("N64", "twoship", "data"),
    "The Legend of Zelda - A Link to the Past.sfc": ("SNES", "zelda3", "data"),
    "Super Mario World.sfc": ("SNES", "smw", "data"),
    "Metroid - Super Metroid.sfc": ("SNES", "supermetroid", "rom"),
    "The Legend of Zelda.nes": ("NES", "zelda1", "rom"),
    "Super Mario Bros.nes": ("NES", "smb1", "rom"),
    "Metroid - Zero Mission.gba": ("GBA", "mzm", "rom"),
    "Metroid - Fusion.gba": ("GBA", "mfusion", "rom"),
    "The Legend of Zelda - The Minish Cap.gba": ("GBA", "tmc", "rom"),
    "Metroid Prime 2 - Echoes.ciso": ("GAMECUBE", "echoes", "rom"),
    "Metroid Prime 3 - Corruption.rvz": ("WII", "corruption", "rom"),
    "Metroid - Samus Returns.cci": ("N3DS", "msr", "rom"),
    "The Legend of Zelda - A Link Between Worlds.cci": ("N3DS", "albw", "rom"),
}

# More games, each run by its own core. Their cores were cut for a while on 2026-12-01 and are back (git tag pre-scope-cut-2026-12-01 is
# the last commit before the cut). All of them are copied to the device as they are ("rom"): the core builds or imports its own data from the
# game file on the first launch. No Mac-side preparer exists for them yet.
MORE_GAMES = {
    "Super Mario 3D World + Bowser's Fury.xci": ("SWITCH", "sm3dw", "data"),
    "Super Mario Galaxy 2.rvz": ("WII", "smg2", "data"),
    "Super Mario Galaxy.rvz": ("WII", "galaxy", "data"),
    "Metroid - Other M.rvz": ("WII", "otherm", "data"),
    "Super Mario Sunshine.ciso": ("GAMECUBE", "sunshine", "rom"),
    "The Legend of Zelda - Ocarina of Time.z64": ("N64", "shipwright", "data"),
    "The Legend of Zelda - Oracle of Ages.gbc": ("GBC", "oracles", "rom"),
    "The Legend of Zelda - Oracle of Seasons.gbc": ("GBC", "oracles", "rom"),
    "The Legend of Zelda - Phantom Hourglass.nds": ("NDS", "ph", "rom"),
    "The Legend of Zelda - Spirit Tracks.nds": ("NDS", "st", "rom"),
    "The Legend of Zelda II - The Adventure of Link.nes": ("NES", "zelda2", "rom"),
    "New Super Mario Bros. U Deluxe.xci": ("SWITCH", "nsmbu", "rom"),
    "Dark Cloud.iso": ("PS2", "darkcloud", "rom"),
    "Metroid Prime Trilogy.rvz": ("WII", "primehack", "rom"),
    "Dark Chronicle.iso": ("PS2", "darkchronicle", "rom"),
    "ICO.iso": ("PS2", "ico", "rom"),
    "Shadow of the Colossus.iso": ("PS2", "sotc", "rom"),
}
GAMES.update(MORE_GAMES)


def title_of(file_name):
    """The title the app shows (RomScanner.cleanTitle)."""
    import re
    base = file_name.rpartition(".")[0] or file_name
    t = re.sub(r"\([^)]*\)", "", base)
    t = re.sub(r"\[[^]]*]", "", t).replace("_", " ")
    return re.sub(r"\s+", " ", t).strip() or base


def disc_id(path):
    """GameCube / Wii: the 6-character game ID (DiscId.kt); PS2: the serial from SYSTEM.CNF (Ps2DiscId.kt). None when unreadable."""
    path = Path(path)
    ext = path.suffix.lower()
    try:
        with open(path, "rb") as f:
            head = f.read(0x8100)
            if ext in (".rvz", ".wia", ".ciso", ".iso", ".gcm", ".wbfs"):
                base = 0x58 if head[:3] in (b"RVZ", b"WIA") else 0x8000 if head[:4] == b"CISO" else 0x200 if head[:4] == b"WBFS" else 0
                if ext == ".iso" and head[0x8001:0x8006] == b"CD001":
                    return ps2_serial(f)
                i = head[base:base + 6]
                if len(i) == 6 and all(0x20 <= c <= 0x7E for c in i) and (
                        struct.unpack(">I", head[base + 0x1C:base + 0x20])[0] == 0xC2339F3D
                        or struct.unpack(">I", head[base + 0x18:base + 0x1C])[0] == 0x5D1C9EA3):
                    return i.decode("ascii")
    except OSError:
        pass
    return None


def ps2_serial(f, sector=2048):
    """SYSTEM.CNF's BOOT2 line of a plain 2048-byte-sector ISO: 'cdrom0:\\SCUS_971.24;1' -> 'SCUS-97124'."""
    import re
    def read(lba, n):
        f.seek(lba * sector)
        return f.read(n)
    pvd = read(16, sector)
    if pvd[1:6] != b"CD001":
        return None
    root_lba, root_len = struct.unpack("<I", pvd[158:162])[0], struct.unpack("<I", pvd[166:170])[0]
    d, p = read(root_lba, root_len), 0
    while p < len(d):
        n = d[p]
        if n == 0:
            p = (p // sector + 1) * sector
            continue
        name = d[p + 33:p + 33 + d[p + 32]].decode("latin-1")
        if name.upper().startswith("SYSTEM.CNF"):
            lba, size = struct.unpack("<I", d[p + 2:p + 6])[0], struct.unpack("<I", d[p + 10:p + 14])[0]
            m = re.search(rb"BOOT2\s*=\s*cdrom0:\\?([A-Z]{4})[_-](\d{3})\.(\d{2})", read(lba, size))
            return f"{m.group(1).decode()}-{m.group(2).decode()}{m.group(3).decode()}" if m else None
        p += n
    return None
