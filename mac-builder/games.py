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
    "Pokemon Shield.xci": ("SWITCH", "swsh", "data"),
    "The Legend of Zelda - Echoes of Wisdom.xci": ("SWITCH", "eow", "data"),
    "Metroid Prime.xci": ("SWITCH", "mpr", "data"),
    "Metroid Prime 4 - Beyond.xci": ("SWITCH", "mp4", "data"),
    "The Legend of Zelda - Breath of the Wild.xci": ("SWITCH", "botw", "data"),
    "The Legend of Zelda - Tears of the Kingdom.xci": ("SWITCH", "totk", "data"),
    "The Legend of Zelda - Ocarina of Time.nup": ("SWITCH2", "longshot", "data"),
    "The Legend of Zelda - Twilight Princess.wua": ("WIIU", "tphd", "data"),
    "The Legend of Zelda - The Wind Waker.wua": ("WIIU", "wwhd", "data"),
    "Jak and Daxter The Precursor Legacy.iso": ("PS2", "jak", "data"),
    "Jak II.iso": ("PS2", "jak", "data"),
    "Jak 3.iso": ("PS2", "jak", "data"),
    "Super Mario 64.z64": ("N64", "sm64", "data"),
    "The Legend of Zelda - Majora's Mask.z64": ("N64", "twoship", "data"),
    "The Legend of Zelda - A Link to the Past.sfc": ("SNES", "zelda3", "data"),
    "Super Mario World.sfc": ("SNES", "smw", "data"),
    "Metroid - Super Metroid.sfc": ("SNES", "supermetroid", "rom"),
    "The Legend of Zelda.nes": ("NES", "zelda1", "rom"),
    "Metroid.nes": ("NES", "metroid1", "rom"),
    "Super Mario Bros.nes": ("NES", "smb1", "rom"),
    "Metroid - Zero Mission.gba": ("GBA", "mzm", "rom"),
    "Metroid - Fusion.gba": ("GBA", "mfusion", "rom"),
    "The Legend of Zelda - The Minish Cap.gba": ("GBA", "tmc", "rom"),
    "Pokemon - Emerald Version.gba": ("GBA", "emerald", "rom"),
    "Pokemon - Ruby Version.gba": ("GBA", "ruby", "rom"),
    "Pokemon - FireRed Version.gba": ("GBA", "firered", "rom"),
    "Super Mario Bros 3.nes": ("NES", "smb3", "rom"),
    # Game Boy games: gb-recompiled translates each ROM to C (one library per game, prep_extra.GB_GAMES)
    "Pokemon - Red Version.gb": ("GB", "gb", "rom"),
    "Pokemon - Blue Version.gb": ("GB", "gb", "rom"),
    "Pokemon - Yellow Version - Special Pikachu Edition.gb": ("GB", "gb", "rom"),
    "Pokemon - Gold Version.gbc": ("GBC", "gb", "rom"),
    "Pokemon - Silver Version.gbc": ("GBC", "gb", "rom"),
    "Pokemon - Crystal Version.gbc": ("GBC", "gb", "rom"),
    "Super Mario Land.gb": ("GB", "gb", "rom"),
    "Super Mario Land 2 - 6 Golden Coins.gb": ("GB", "gb", "rom"),
    "The Legend of Zelda - Link's Awakening DX.gbc": ("GBC", "gb", "rom"),
    "Metroid - II Return of Samus.gb": ("GB", "gb", "rom"),
    "Metroid Prime 2 - Echoes.ciso": ("GAMECUBE", "echoes", "rom"),
    "Metroid Prime 3 - Corruption.rvz": ("WII", "corruption", "rom"),
    "Metroid - Samus Returns.cci": ("N3DS", "msr", "rom"),
    "The Legend of Zelda - A Link Between Worlds.cci": ("N3DS", "albw", "rom"),
    "The Legend of Zelda - Ocarina of Time 3D.cci": ("N3DS", "azahar", "rom"),
    "The Legend of Zelda - Majora's Mask 3D.cci": ("N3DS", "azahar", "rom"),
    "The Legend of Zelda - Triforce Heroes.cci": ("N3DS", "azahar", "rom"),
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
    "The Legend of Zelda - Twilight Princess (GameCube).ciso": ("GAMECUBE", "dusklight", "rom"),
    "The Legend of Zelda - Four Swords Adventures.ciso": ("GAMECUBE", "dolphin", "rom"),
    "The Legend of Zelda - Ocarina of Time.z64": ("N64", "shipwright", "data"),
    "The Legend of Zelda - Oracle of Ages.gbc": ("GBC", "oracles", "rom"),
    "The Legend of Zelda - Oracle of Seasons.gbc": ("GBC", "oracles", "rom"),
    "The Legend of Zelda - Four Swords.gba": ("GBA", "fsw", "rom"),   # the GBA cartridge "A Link to the Past & Four Swords" (USA), run by Pedestal
    "The Legend of Zelda - Phantom Hourglass.nds": ("NDS", "ph", "rom"),
    "The Legend of Zelda - Spirit Tracks.nds": ("NDS", "st", "rom"),
    "The Legend of Zelda II - The Adventure of Link.nes": ("NES", "zelda2", "rom"),
    "New Super Mario Bros. U Deluxe.xci": ("SWITCH", "nsmbu", "rom"),
    "Dark Cloud.iso": ("PS2", "darkcloud", "rom"),
    "Dark Chronicle.iso": ("PS2", "darkchronicle", "rom"),
    "Sly Cooper and the Thievius Raccoonus.iso": ("PS2", "sly", "rom"),
    "Sly 2 - Band of Thieves.iso": ("PS2", "sly", "rom"),
    "Sly 3 - Honor Among Thieves.iso": ("PS2", "sly", "rom"),
    "ICO.iso": ("PS2", "ico", "rom"),
    "God of War.iso": ("PS2", "gow", "data"),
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
                if ext == ".iso" and head[:12] == b"\x00" + b"\xff" * 10 + b"\x00":      # raw 2352-byte sectors (user data after a 24-byte header)
                    return ps2_serial(f, raw=True)
                i = head[base:base + 6]
                if len(i) == 6 and all(0x20 <= c <= 0x7E for c in i) and (
                        struct.unpack(">I", head[base + 0x1C:base + 0x20])[0] == 0xC2339F3D
                        or struct.unpack(">I", head[base + 0x18:base + 0x1C])[0] == 0x5D1C9EA3):
                    return i.decode("ascii")
    except OSError:
        pass
    return None


def ps2_serial(f, sector=2048, raw=False):
    """SYSTEM.CNF's BOOT2 line of a plain 2048-byte-sector ISO: 'cdrom0:\\SCUS_971.24;1' -> 'SCUS-97124'."""
    import re
    def read(lba, n):
        if raw:
            out = b""
            while len(out) < n:
                f.seek(lba * 2352 + 24)
                out += f.read(2048)
                lba += 1
            return out[:n]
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


# What each supported game is, by its contents (see identify.py) -> the name this registry knows it by. A file is a supported game when its ID is here,
# whatever it is called. Only versions the cores were made for are listed; another dump of the same game is shown greyed out.
IDS = {
    "nsw:0100000000010000": "Super Mario Odyssey.xci",
    "nsw:010093801237c000": "Metroid - Dread.xci",
    "nsw:010015100b514000": "Super Mario Bros Wonder.xci",
    "nsw:01006bb00c6f0000": "The Legend of Zelda - Link's Awakening.xci",
    "nsw:01002da013484000": "The Legend of Zelda - Skyward Sword.xci",
    "nsw:01008db008c2c000": "Pokemon Shield.xci",
    "nsw:01008cf01baac000": "The Legend of Zelda - Echoes of Wisdom.xci",
    "nsw:010012101468c000": "Metroid Prime.xci",
    "nsw:010019a01e2f2000": "Metroid Prime 4 - Beyond.xci",
    "nsw:01007ef00011e000": "The Legend of Zelda - Breath of the Wild.xci",
    "nsw:0100f2c0115b6000": "The Legend of Zelda - Tears of the Kingdom.xci",
    "nsw:010028600ebda000": "Super Mario 3D World + Bowser's Fury.xci",
    "nsw:0100ea80032ea000": "New Super Mario Bros. U Deluxe.xci",
    "nup:002a776f5351bfe9eafcba8ea00090bb8140f239": "The Legend of Zelda - Ocarina of Time.nup",
    "wiiu:000500001019e500": "The Legend of Zelda - Twilight Princess.wua",
    "wiiu:0005000010143500": "The Legend of Zelda - The Wind Waker.wua",
    "ps2:SCUS-97124": "Jak and Daxter The Precursor Legacy.iso",
    "ps2:SCUS-97265": "Jak II.iso",
    "ps2:SCUS-97330": "Jak 3.iso",
    "ps2:SCUS-97111": "Dark Cloud.iso",
    "ps2:SCUS-97129": "Dark Chronicle.iso",
    "ps2:SCES-51190": "Dark Chronicle.iso",
    "ps2:SCUS-97198": "Sly Cooper and the Thievius Raccoonus.iso",
    "ps2:SCUS-97316": "Sly 2 - Band of Thieves.iso",
    "ps2:SCES-52529": "Sly 2 - Band of Thieves.iso",
    "ps2:SCUS-97464": "Sly 3 - Honor Among Thieves.iso",
    "ps2:SCUS-97113": "ICO.iso",
    "ps2:SCUS-97399": "God of War.iso",
    "ps2:SCUS-97472": "Shadow of the Colossus.iso",
    "sha1:9bef1128717f958171a4afac3ed78ee2bb4e86ce": "Super Mario 64.z64",
    "sha1:d6133ace5afaa0882cf214cf88daba39e266c078": "The Legend of Zelda - Majora's Mask.z64",
    "sha1:41b3bdc48d98c48529219919015a1af22f5057c2": "The Legend of Zelda - Ocarina of Time.z64",
    "sha1:6d4f10a8b10e10dbe624cb23cf03b88bb8252973": "The Legend of Zelda - A Link to the Past.sfc",
    "sha1:6b47bb75d16514b6a476aa0c73a683a2a4c18765": "Super Mario World.sfc",
    "sha1:da957f0d63d14cb441d215462904c4fa8519c613": "Metroid - Super Metroid.sfc",
    "sha1:be2f5dc8c5ba8ec1a344a71f9fb204750af24fe7": "The Legend of Zelda.nes",
    "sha1:fdbfc7871962f72a1ef57e5a7e456164fb93430b": "Metroid.nes",
    "sha1:11333adb723a5975e0ecca3aee8f4747aa8d2d26": "The Legend of Zelda II - The Adventure of Link.nes",
    "sha1:facee9c577a5262dbe33ac4930bb0b58c8c037f7": "Super Mario Bros.nes",
    "sha1:880374fb978b18af4aa529e2e32f7ffb4d7dd2f4": "The Legend of Zelda - Oracle of Ages.gbc",
    "sha1:ba1268290fb2b1b70505d2d7b5825fc8a4816a4b": "The Legend of Zelda - Oracle of Seasons.gbc",
    "gba:BMXE": "Metroid - Zero Mission.gba",
    "gba:AMTE": "Metroid - Fusion.gba",
    "gba:BZME": "The Legend of Zelda - The Minish Cap.gba",
    "gba:AZLE": "The Legend of Zelda - Four Swords.gba",
    "gba:BPEE": "Pokemon - Emerald Version.gba",
    "gba:AXVE": "Pokemon - Ruby Version.gba",
    "gba:BPRE": "Pokemon - FireRed Version.gba",
    "sha1:bb894d104c796f69ba16587eb66c0275f5c2fc02": "Super Mario Bros 3.nes",
    "sha1:ea9bcae617fdf159b045185467ae58b2e4a48b9a": "Pokemon - Red Version.gb",
    "sha1:d7037c83e1ae5b39bde3c30787637ba1d4c48ce2": "Pokemon - Blue Version.gb",
    "sha1:cc7d03262ebfaf2f06772c1a480c7d9d5f4a38e1": "Pokemon - Yellow Version - Special Pikachu Edition.gb",
    "sha1:d8b8a3600a465308c9953dfa04f0081c05bdcb94": "Pokemon - Gold Version.gbc",
    "sha1:49b163f7e57702bc939d642a18f591de55d92dae": "Pokemon - Silver Version.gbc",
    "sha1:f2f52230b536214ef7c9924f483392993e226cfb": "Pokemon - Crystal Version.gbc",
    "sha1:418203621b887caa090215d97e3f509b79affd3e": "Super Mario Land.gb",
    "sha1:d11d94fa3c36b9f72e925070b66bb4f16d31001e": "Super Mario Land 2 - 6 Golden Coins.gb",
    "sha1:1c091225688d966928cc74336dbef2e07d12a47c": "The Legend of Zelda - Link's Awakening DX.gbc",
    "sha1:87fc682490e26f580e3498cd5de0bdb44367e5b1": "Metroid - II Return of Samus.gb",
    "nds:AZEE": "The Legend of Zelda - Phantom Hourglass.nds",
    "nds:BKIE": "The Legend of Zelda - Spirit Tracks.nds",
    "3ds:CTR-P-A9AE": "Metroid - Samus Returns.cci",
    "3ds:CTR-P-BZLE": "The Legend of Zelda - A Link Between Worlds.cci",
    "3ds:CTR-P-AQEE": "The Legend of Zelda - Ocarina of Time 3D.cci",
    "3ds:CTR-P-AJRE": "The Legend of Zelda - Majora's Mask 3D.cci",
    "3ds:CTR-P-EA3E": "The Legend of Zelda - Triforce Heroes.cci",
    "3ds:CTR-P-EA3P": "The Legend of Zelda - Triforce Heroes.cci",
    "disc:G2ME01": "Metroid Prime 2 - Echoes.ciso",
    "disc:RM3E01": "Metroid Prime 3 - Corruption.rvz",
    "disc:R3OE01": "Metroid - Other M.rvz",
    "disc:RMGE01": "Super Mario Galaxy.rvz",
    "disc:SB4E01": "Super Mario Galaxy 2.rvz",
    "disc:GMSE01": "Super Mario Sunshine.ciso",
    "disc:GZ2E01": "The Legend of Zelda - Twilight Princess (GameCube).ciso",
    "disc:GZ2P01": "The Legend of Zelda - Twilight Princess (GameCube).ciso",
    "disc:GZ2J01": "The Legend of Zelda - Twilight Princess (GameCube).ciso",
    "disc:G4SE01": "The Legend of Zelda - Four Swords Adventures.ciso",
    "disc:G4SP01": "The Legend of Zelda - Four Swords Adventures.ciso",
    "disc:G4SJ01": "The Legend of Zelda - Four Swords Adventures.ciso",
}
