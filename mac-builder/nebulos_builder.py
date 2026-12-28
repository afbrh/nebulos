#!/usr/bin/env python3
"""Nebulos Mac builder (trial): prepares games on the Mac from the user's own files, adds the pieces made from them to a
prebuilt app, signs it with this Mac's key and copies everything to the device. Nothing it makes may be shared.

    nebulos_builder.py prepare --roms DIR --keys PROD_KEYS [GAME ...]   games: odyssey tphd minish (default: all)
    nebulos_builder.py apk --base APK                                   add the per-user libraries, align, sign
    nebulos_builder.py install                                          install the signed app and start it once
    nebulos_builder.py push [GAME ...]                                  copy prepared data and the game list
    nebulos_builder.py compare REFERENCE_PACKAGE                        check prepared data against what a device made itself
    nebulos_builder.py library --roms DIR [--existing-data CORE,...]    write and copy the game list (any game found in DIR)
    nebulos_builder.py romcopy --roms DIR [CORE ...]                    copy the games a core reads on every launch
    nebulos_builder.py switch-prepare --roms DIR --keys KEYS CORE ...   Switch games (smo dread wonder las sshd eow mpr mp4 botw totk)
    nebulos_builder.py switch-compare CORE ...                          check the prepared files against what the device made itself (before a reinstall)
    nebulos_builder.py switch-push [--internal-only] CORE ...           copy them (RomFS of the big ones to the SD card)
    nebulos_builder.py switch-clean CORE ...                            delete the Mac's prepared copy of a game
    nebulos_builder.py jak-prepare --roms DIR --apk APK GAME ...        Jak and Daxter (jak1 jak2 jak3): the game data from the disc
    nebulos_builder.py jak-compare GAME ... / jak-push GAME ... / jak-clean GAME ...
    nebulos_builder.py gamecode-push                                    the two 3DS games: copy the libraries built on the Mac from your game (albw, msr)
    nebulos_builder.py mp4-prepare --roms DIR --keys PROD_KEYS          Metroid Prime 4 1.1.0: base + update merged (needs ~56 GB free)
    nebulos_builder.py mp4-push                                         copy Prime 4 (its RomFS goes to the card)

    --package ID picks the app (default: the trial app com.noryan.nebulos.trial).
"""
import argparse, hashlib, json, os, secrets, shlex, shutil, subprocess, sys, time, zipfile
from pathlib import Path

import games as registry
import prep_switch
import prep_jak
import prep_extra

HERE = Path(__file__).resolve().parent
SOURCES = Path(os.environ.get("NEBULOS_SOURCES", HERE.parent.parent))
WORK = Path(os.environ.get("NEBULOS_BUILDER_WORK", SOURCES / "nebulos-mac-builder-work"))
STAGE, TOOLS, TMP = Path(os.environ.get("NEBULOS_STAGE") or WORK / "stage"), WORK / "tools", WORK / "tmp"   # (a package keeps its own stage)
SDK = Path(os.environ.get("ANDROID_HOME", Path.home() / "Library/Android/sdk"))
ADB = os.environ.get("NEBULOS_ADB") or str(SDK / "platform-tools/adb")
PACKAGE = "com.noryan.nebulos.trial"

SMO_ID, SMO_BUILD_ID = "0100000000010000", bytes.fromhex("3ca12dfaaf9c82da")
TPHD_ID = "000500001019e500_v81"
TMC_SHA1 = "b4bd50e4131b027c334547b4524e2dbbd4227130"

# id -> (file name in the ROMs folder, console, which device storage holds its data)
GAMES = {
    "odyssey": ("Super Mario Odyssey.xci", "SWITCH", "internal"),
    "tphd": ("The Legend of Zelda - Twilight Princess.wua", "WIIU", "card"),
    "minish": ("The Legend of Zelda - The Minish Cap.gba", "GBA", "internal"),
}
# libraries made from the user's own game: left out of the downloaded app, added here
USER_LIBS = {"tphd": [SOURCES / "tphd-research/jniLibs/arm64-v8a/libtphd_main.so"]}


def log(msg):
    print(msg, flush=True)


def die(msg):
    sys.exit("error: " + msg)


def run(args, **kw):
    r = subprocess.run([str(a) for a in args], **kw)
    if r.returncode:
        die(f"{Path(str(args[0])).name} failed (exit {r.returncode})")
    return r


def digest(path, algo="md5"):
    h = hashlib.new(algo)
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def rom_path(roms, game):
    p = Path(roms) / GAMES[game][0]
    if not p.is_file():
        die(f"{p} is not there")
    return p


# ---- preparers -------------------------------------------------------------------------------------------------------

def prepare_odyssey(rom, keys):
    """The same steps as SmoXciDump.kt: the cartridge's base program NCA, as loose exefs/ and romfs/, version 1.0.0."""
    if not keys or not Path(keys).is_file():
        die("Odyssey needs --keys (your own prod.keys)")
    hactool = SOURCES / "hactool-src/hactool"
    tmp = TMP / "odyssey"
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir(parents=True)
    out = STAGE / "internal/native-dumps" / SMO_ID
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    # hactool prints key values: its output is never shown or kept
    quiet = dict(stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        run([hactool, "-k", keys, "--disablekeywarns", "-t", "xci", f"--securedir={tmp}", rom], **quiet)
        ncas = [p for p in tmp.iterdir() if p.name.endswith(".nca") and not p.name.endswith(".cnmt.nca")]
        if not ncas:
            die("no game data in the XCI")
        base = max(ncas, key=lambda p: p.stat().st_size)
        run([hactool, "-k", keys, "--disablekeywarns", "-t", "nca", f"--exefsdir={out / 'exefs'}", f"--romfsdir={out / 'romfs'}", base], **quiet)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    main = out / "exefs/main"
    if not main.is_file() or main.read_bytes()[0x40:0x48] != SMO_BUILD_ID:
        die("this is not Super Mario Odyssey 1.0.0 (the only version the core runs)")
    (out / "nebulos-dump.json").write_text(json.dumps(
        {"ok": True, "displayVersion": "1.0.0", "version": "1.0.0", "source": "XCI base program (hactool)"}))


def prepare_tphd(rom, keys):
    """The same program the device runs (libtphd_extract.so), built for the Mac."""
    tool = TOOLS / "wwhd-extract"
    if not tool.is_file():
        die("run build_extractors.sh first")
    parent = STAGE / "card/tphd-gamedata" / TPHD_ID
    shutil.rmtree(parent, ignore_errors=True)
    parent.mkdir(parents=True)
    part = parent / "game.part"
    run([tool, "--title", TPHD_ID, "extract", rom, part], stdout=subprocess.DEVNULL)
    if not (part / "code/Zelda.rpx").is_file():
        die("the archive holds no Twilight Princess HD program")
    part.rename(parent / "game")
    (parent / "game.complete").write_text(TPHD_ID)


def prepare_minish(rom, keys):
    """The core builds the game on the device from the ROM: a private copy for it."""
    if digest(rom, "sha1") != TMC_SHA1:
        die("this is not the supported Minish Cap dump (USA)")
    out = STAGE / "internal/gamefiles"
    out.mkdir(parents=True, exist_ok=True)
    shutil.copy2(rom, out / rom.name)


PREPARERS = {"odyssey": prepare_odyssey, "tphd": prepare_tphd, "minish": prepare_minish}


def cmd_prepare(a):
    for g in a.games or list(GAMES):
        t = time.time()
        log(f"preparing {g} ...")
        PREPARERS[g](rom_path(a.roms, g), a.keys)
        info = json.loads((WORK / "prepared.json").read_text()) if (WORK / "prepared.json").is_file() else {}
        info[g] = {"romSize": rom_path(a.roms, g).stat().st_size, "seconds": round(time.time() - t, 1)}
        (WORK / "prepared.json").write_text(json.dumps(info, indent=1))
        log(f"  done in {info[g]['seconds']} s")


# ---- the app ---------------------------------------------------------------------------------------------------------

def newest(folder):
    found = sorted((p for p in folder.iterdir() if p.is_dir()), key=lambda p: [int(x) for x in p.name.split(".") if x.isdigit()])
    if not found:
        die(f"nothing in {folder}")
    return found[-1]


def java_env():
    env = dict(os.environ)
    if "JAVA_HOME" not in env:
        jdk = next(iter(sorted((Path.home() / "android-dev").glob("jdk-17*"))), None)
        if jdk:
            env["JAVA_HOME"] = str(jdk / "Contents/Home" if (jdk / "Contents/Home").is_dir() else jdk)
    if "JAVA_HOME" in env:
        env["PATH"] = env["JAVA_HOME"] + "/bin:" + env["PATH"]
    return env


def signing_key(env):
    """This Mac's own key, made once. Updates must be signed with the same one, or the device refuses them."""
    keys = WORK / "keys"
    store, secret = keys / "this-mac.keystore", keys / "this-mac.password"
    if not store.is_file():
        keys.mkdir(parents=True, exist_ok=True)
        os.chmod(keys, 0o700)
        fd = os.open(secret, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
        os.write(fd, secrets.token_urlsafe(24).encode())
        os.close(fd)
        run(["keytool", "-genkeypair", "-keystore", store, "-storepass:file", secret, "-keypass:file", secret, "-alias", "nebulos",
             "-keyalg", "RSA", "-keysize", "3072", "-validity", "10000", "-dname", "CN=Nebulos built on this Mac"], env=env,
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.chmod(store, 0o600)
    return store, secret


def cmd_apk(a):
    base, env = Path(a.base), java_env()
    tools = newest(SDK / "build-tools")
    strip = next(iter((newest(SDK / "ndk") / "toolchains/llvm/prebuilt").glob("*/bin/llvm-strip")))
    libs = [p for group in USER_LIBS.values() for p in group]
    out = WORK / "app"
    out.mkdir(parents=True, exist_ok=True)
    unaligned, aligned, final = out / "unaligned.apk", out / "aligned.apk", out / "nebulos.apk"
    add = {}
    for lib in libs:
        stripped = out / lib.name
        run([strip, "--strip-unneeded", "-o", stripped, lib])
        add[f"lib/arm64-v8a/{lib.name}"] = stripped
    with zipfile.ZipFile(base) as src, zipfile.ZipFile(unaligned, "w") as dst:
        for item in src.infolist():
            if item.filename in add:
                die(f"the base app already holds {item.filename}: it is not a clean base")
            with src.open(item) as r, dst.open(item, "w") as w:
                shutil.copyfileobj(r, w, 1 << 20)
        for name, path in add.items():
            dst.write(path, name, compress_type=zipfile.ZIP_DEFLATED)
    run([tools / "zipalign", "-f", "-p", "4", unaligned, aligned])
    store, secret = signing_key(env)
    run([tools / "apksigner", "sign", "--ks", store, "--ks-pass", f"file:{secret}", "--ks-key-alias", "nebulos", "--out", final, aligned], env=env)
    run([tools / "apksigner", "verify", final], env=env)
    for p in (unaligned, aligned):
        p.unlink()
    log(f"signed app: {final} ({final.stat().st_size / 1e6:.0f} MB, added: {', '.join(Path(n).name for n in add)})")


# ---- the device ------------------------------------------------------------------------------------------------------

def adb(serial, *args, capture=False, check=True):
    cmd = [ADB] + (["-s", serial] if serial else []) + [str(x) for x in args]
    r = subprocess.run(cmd, capture_output=capture, text=True)
    if check and r.returncode:
        die(f"adb {args[0]} failed: {(r.stderr or r.stdout or '').strip()[:300]}")
    return (r.stdout or "").strip() if capture else ""


def push_progress(serial, local, remote, label):
    """adb push with a progress line every two seconds for the Mac app: `@@copy <bytes done> <bytes total> <label>` (the size at the far end is read back)."""
    label = os.environ.get("NEBULOS_LABEL") or label
    local = Path(str(local).removesuffix("/."))
    total = local.stat().st_size if local.is_file() else sum(p.stat().st_size for p in local.rglob("*") if p.is_file())
    src = str(local) + ("/." if local.is_dir() else "")
    cmd = [ADB] + (["-s", serial] if serial else []) + ["push", src, remote]
    p = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    print(f"@@copy 0 {total} {label}", flush=True)
    while True:
        try:
            p.wait(timeout=2)
            break
        except subprocess.TimeoutExpired:
            out = shell(serial, f"du -sk '{remote}' 2>/dev/null | cut -f1", check=False)
            if out.strip().isdigit():
                print(f"@@copy {min(int(out) * 1024, total)} {total} {label}", flush=True)
    err = p.stderr.read()
    if p.returncode:
        die(f"adb push failed: {err.strip()[:300]}")
    print(f"@@copy {total} {total} {label}", flush=True)


def shell(serial, command, check=True):
    return adb(serial, "shell", command, capture=True, check=check)


def no_game_running(serial):
    busy = shell(serial, "ps -A -o NAME | grep -E '^com\\.noryan\\.nebulos(\\.trial)?:'", check=False)
    if busy:
        die(f"a game is running on the device ({busy.split()[0]}); close it first")


STORAGE = os.environ.get("NEBULOS_STORAGE", "auto")      # where the big game data goes: auto (the card when there is one) | card | internal


def folders(serial):
    """(the app's folder on internal storage, its folder on the SD card or None). With NEBULOS_STORAGE=internal the card is not used even when it is there."""
    card = [line.split()[-1] for line in shell(serial, "sm list-volumes public").splitlines() if " mounted " in line]
    if STORAGE == "internal":
        card = []
    elif STORAGE == "card" and not card:
        die("the game data was to go on the SD card, and the device has none")
    internal = f"/storage/emulated/0/Android/data/{PACKAGE}/files"
    return internal, (f"/storage/{card[0]}/Android/data/{PACKAGE}/files" if card else None)


def card_remote(rel, internal, vol):
    """Where a 'card' target goes: on the card, else the folder the core uses on internal storage."""
    return f"{vol}/{rel}" if vol else f"{internal}/{prep_extra.INTERNAL_ALT[rel]}"


def free_bytes(serial, path):
    return int(shell(serial, f"df -k '{path}' | tail -1").split()[3]) * 1024


def cmd_install(a):
    apk = WORK / "app/nebulos.apk"
    if not apk.is_file():
        die("run the apk step first")
    tools = newest(SDK / "build-tools")
    badging = subprocess.run([str(tools / "aapt2"), "dump", "packagename", str(apk)], capture_output=True, text=True).stdout.strip()
    if badging != PACKAGE:
        die(f"refusing to install {badging!r}: the trial only installs {PACKAGE}")
    no_game_running(a.serial)
    adb(a.serial, "install", "--no-incremental", "-r", apk)       # a whole install: nothing is fetched from the Mac later
    # the first start creates the app's folders, on both storages
    shell(a.serial, f"am start -n {PACKAGE}/com.noryan.nebulos.MainActivity")
    time.sleep(6)


def library(serial, games):
    internal, card = folders(serial)
    prepared = json.loads((WORK / "prepared.json").read_text())
    entries = []
    for g in games:
        name, system, where = GAMES[g]
        e = {"title": Path(name).stem, "file": name, "system": system, "size": prepared[g]["romSize"]}
        if g == "minish":
            e["path"] = f"{internal}/gamefiles/{name}"          # a real file: the core reads it
        else:
            e["path"] = f"{internal}/library/{name}"            # a name only: the game runs from its prepared data
            e["prepared"] = True
        if g == "tphd":
            e["dataDir"] = f"{card}/tphd-gamedata/{TPHD_ID}/game"
        entries.append(e)
    return {"version": 1, "saves": f"{internal}/_Nebulos", "games": entries}


def push_tar(serial, local, remote, label):
    """A folder of very many small files, sent as one tar stream; progress is the size read back from the device every two seconds."""
    total = sum(p.stat().st_size for p in local.rglob("*") if p.is_file())
    print(f"@@copy 0 {total} {label}", flush=True)
    env = dict(os.environ, COPYFILE_DISABLE="1")
    tar = subprocess.Popen(["/usr/bin/tar", "-cf", "-", "--format=gnutar", "--no-xattrs", "--no-mac-metadata", "-C", str(local), "."], stdout=subprocess.PIPE, env=env)
    cmd = [ADB] + (["-s", serial] if serial else []) + ["exec-in", f"tar -x -o -m -f - -C '{remote}'"]
    rx = subprocess.Popen(cmd, stdin=tar.stdout, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    tar.stdout.close()
    while True:
        try:
            rx.wait(timeout=2)
            break
        except subprocess.TimeoutExpired:
            done = shell(serial, f"du -sk '{remote}' 2>/dev/null | cut -f1", check=False)
            if done.isdigit():
                print(f"@@copy {min(int(done) * 1024, total)} {total} {label}", flush=True)
    tar.wait()
    if rx.returncode or tar.returncode:
        die(f"copying to {remote} failed: {(rx.stderr.read() or '')[:300]}")
    print(f"@@copy {total} {total} {label}", flush=True)


def make_folders(serial, root, relative):
    """In an app's external folder the device's `adb push` may not create folders itself ("secure_mkdirs failed"): make them first."""
    paths = "".join(f"{root}/{r}\0" if r else f"{root}\0" for r in relative)
    r = subprocess.run([ADB] + (["-s", serial] if serial else []) + ["shell", "xargs -0 mkdir -p"], input=paths, text=True, capture_output=True)
    if r.returncode:
        die(f"could not make folders under {root}: {r.stderr.strip()[:300]}")


def cmd_push(a):
    games = a.games or list(GAMES)
    no_game_running(a.serial)
    internal, card = folders(a.serial)
    roots = {"internal": internal, "card": card}
    for g in games:
        where = GAMES[g][2]
        if roots[where] is None:
            die("this game goes on the SD card and none is mounted")
        sub = {"odyssey": f"native-dumps/{SMO_ID}", "tphd": f"tphd-gamedata/{TPHD_ID}", "minish": "gamefiles"}[g]
        local, remote = STAGE / where / sub, f"{roots[where]}/{sub}"
        size = sum(p.stat().st_size for p in local.rglob("*") if p.is_file())
        log(f"copying {g}: {size / 1e9:.2f} GB to {where} storage ...")
        t = time.time()
        make_folders(a.serial, remote, [""] + sorted(str(p.relative_to(local)) for p in local.rglob("*") if p.is_dir()))
        push_progress(a.serial, local, remote, f"{local.parent.name if local.name in ('internal','card') else local.name}")
        log(f"  done in {time.time() - t:.0f} s")
    listing = WORK / "nebulos-library.json"
    listing.write_text(json.dumps(library(a.serial, [g for g in GAMES if g in json.loads((WORK / 'prepared.json').read_text())]), indent=1))
    adb(a.serial, "push", listing, f"{internal}/nebulos-library.json", capture=True)
    log("game list written")
    # the app reads the list when it starts; never close a game someone started while the copy ran
    if shell(a.serial, f"ps -A -o NAME | grep -F '{PACKAGE}:'", check=False):
        log("a game is open in the trial app: close it, then reopen the app to see the new list")
    else:
        shell(a.serial, f"am force-stop {PACKAGE}")


def hidden_dir(internal, card):
    """Where the private copies of games go: the card's app folder when there is one (they can be several GB)."""
    return f"{card or internal}/gamefiles"


def hidden_copies(roms, cores=None):
    """The games whose core reads the game file on every launch: [(file, core)] that exist in [roms]."""
    return [(n, c) for n, (_, c, kind) in registry.GAMES.items() if kind == "rom" and (Path(roms) / n).is_file() and (not cores or c in cores)]


def cmd_romcopy(a):
    internal, card = folders(a.serial)
    no_game_running(a.serial)
    todo = hidden_copies(a.roms, a.cores)
    if a.file:
        todo = [(n, c) for n, c in todo if n == a.file]       # one game only (the sync copies them one at a time)
    make_folders(a.serial, hidden_dir(internal, card), [""])
    for name, core in todo:
        src = Path(a.roms) / name
        log(f"copying {name} ({src.stat().st_size / 1e6:.0f} MB) for {core} ...")
        push_progress(a.serial, src, f"{hidden_dir(internal, card)}/{name}", name)


def cmd_library(a):
    """Every game found in the ROMs folder, with how its core is to get it. [--existing-data]: cores whose prepared data is
    already on the device (their games get no file at all)."""
    internal, card = folders(a.serial)
    has_data = set(a.existing_data.split(",")) if a.existing_data else set()
    listed = set(json.loads(Path(a.files_from).read_text())) if a.files_from else None      # only these games (the ones the user chose)
    real = PACKAGE == "com.noryan.nebulos"
    root = card.split("/Android/")[0] if card else "/storage/emulated/0"          # saves and the game list's paths live under the chosen storage
    saves = "/storage/emulated/0/_nebulos" if real else f"{internal}/_Nebulos"       # the save folder is at the top of the internal storage
    names = WORK / "display-names.json"         # written by sync.py: games whose file the user renamed are listed under that name
    shown = json.loads(names.read_text()) if names.is_file() else {}
    entries = []
    for name, (system, core, kind) in registry.GAMES.items():
        rom = Path(a.roms) / name
        if not rom.is_file() or (listed is not None and name not in listed):
            continue
        e = {"title": shown.get(name, registry.title_of(name)), "file": name, "system": system, "size": rom.stat().st_size, "core": core}
        gid = registry.disc_id(rom) if system in ("GAMECUBE", "WII", "PS2") else None
        if gid:
            e["gameId"] = gid
        if kind == "rom":
            e["path"] = f"{hidden_dir(internal, card)}/{name}"
        elif core in has_data:
            base = f"{root}/_ROMS" if real else f"{internal}/library"
            e["path"] = f"{base}/{name}"
            e["prepared"] = True
        else:
            continue
        entries.append(e)
    listing = WORK / "nebulos-library.json"
    listing.write_text(json.dumps({"version": 1, "saves": saves, "games": entries}, indent=1))
    adb(a.serial, "push", listing, f"{internal}/nebulos-library.json", capture=True)
    if not a.quiet:
        log(f"game list written: {len(entries)} games ({sum(1 for e in entries if e.get('prepared'))} from prepared data, {sum(1 for e in entries if not e.get('prepared'))} with a private copy)")
        for e in entries:
            log(f"  {e['core']:12} {e['title']}")


MP4_ID, MP4_FILE = "010019A01E2F2000", "Metroid Prime 4 - Beyond.xci"
MP4_BUILD_ID = bytes.fromhex("8275fbe1ec5191c2")


def cmd_mp4_prepare(a):
    """The same steps as Mp4XciDump.kt: the cartridge's two program NCAs (base + 1.1.0 update), the update applied over the base."""
    if not a.keys or not Path(a.keys).is_file():
        die("Prime 4 needs --keys (your own prod.keys)")
    rom = Path(a.roms) / MP4_FILE
    if not rom.is_file():
        die(f"{rom} is not there")
    free = shutil.disk_usage(WORK).free
    if free < 56 * 2**30:
        die(f"about 56 GB must be free while preparing; {free / 2**30:.0f} GB are")
    hactool = SOURCES / "hactool-src/hactool"
    tmp = TMP / "mp4"
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir(parents=True)
    dump = STAGE / "internal/native-dumps" / MP4_ID
    romfs = STAGE / "card/Nebulos-gamedata" / MP4_ID / "romfs"
    for d in (dump, romfs.parent):
        shutil.rmtree(d, ignore_errors=True)
    dump.mkdir(parents=True)
    romfs.parent.mkdir(parents=True)
    part = romfs.parent / "romfs.part"
    quiet = dict(stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)    # hactool prints key values: never shown or kept
    t0 = time.time()
    try:
        log("reading the program NCAs from the XCI ...")
        run([hactool, "-k", a.keys, "--disablekeywarns", "-t", "xci", f"--securedir={tmp}", rom], **quiet)
        progs = sorted((p for p in tmp.iterdir() if p.name.endswith(".nca") and not p.name.endswith(".cnmt.nca") and p.stat().st_size > 20 * 2**20),
                       key=lambda p: -p.stat().st_size)
        if len(progs) < 2:
            die("this XCI has no update: the core runs 1.1.0, which needs it")
        base, patch = progs[0], progs[1]
        log(f"  base {base.stat().st_size / 1e9:.1f} GB, update {patch.stat().st_size / 1e9:.2f} GB; merging ({time.time() - t0:.0f} s so far) ...")
        run([hactool, "-k", a.keys, "--disablekeywarns", "-t", "nca", f"--basenca={base}", f"--exefsdir={dump / 'exefs'}", f"--romfsdir={part}", patch], **quiet)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    main = dump / "exefs/main"
    if not main.is_file() or main.read_bytes()[0x40:0x48] != MP4_BUILD_ID:
        shutil.rmtree(dump, ignore_errors=True)
        die("this XCI's update is not Metroid Prime 4: Beyond 1.1.0 (the only version the core runs)")
    part.rename(romfs)
    (romfs.parent / "romfs.complete").write_text("1.1.0")
    (dump / "romfs").mkdir()
    (dump / "nebulos-dump.json").write_text(json.dumps({"ok": True, "displayVersion": "1.1.0", "version": "1.1.0", "source": "XCI base + update (hactool)"}))
    files = sum(1 for p in romfs.rglob("*") if p.is_file())
    size = sum(p.stat().st_size for p in romfs.rglob("*") if p.is_file())
    log(f"done in {time.time() - t0:.0f} s: {files} RomFS files, {size / 1e9:.1f} GB")


def rom_for(core, roms):
    if core in prep_extra.GB_KEYS:
        return Path(roms) / prep_extra.GB_KEYS[core]
    if core in prep_extra.ORACLES_KEYS:
        return Path(roms) / prep_extra.ORACLES_KEYS[core]
    for name, (_, c, _kind) in registry.GAMES.items():
        if c == core and (Path(roms) / name).is_file():
            return Path(roms) / name
    die(f"no game file for {core} in {roms}")


def cmd_switch_prepare(a):
    if not a.keys or not Path(a.keys).is_file():
        die("Switch games need --keys (your own prod.keys)")
    done = json.loads((WORK / "switch-prepared.json").read_text()) if (WORK / "switch-prepared.json").is_file() else {}
    for core in a.cores:
        if core not in prep_switch.SPECS:
            die(f"{core} is not a Switch game the builder knows")
        free = shutil.disk_usage(WORK).free
        if free < 40 * 2**30:
            die(f"at least 40 GB must be free on the Mac to prepare {core}; {free / 2**30:.0f} GB are")
        log(f"preparing {core} ...")
        done[core] = prep_switch.prepare(core, rom_for(core, a.roms), a.keys, SOURCES, STAGE, TMP, run, log)
        (WORK / "switch-prepared.json").write_text(json.dumps(done, indent=1))


def switch_paths(core, serial):
    spec = prep_switch.SPECS[core]
    internal, card = folders(serial)
    vol = card.split("/Android/")[0] if card else None
    return spec, internal, vol


def cmd_switch_compare(a):
    """Every file the device made itself (an earlier on-device preparation) against the Mac's: names and sizes, and a checksum for the small files."""
    bad = False
    for core in a.cores:
        spec, internal, vol = switch_paths(core, a.serial)
        tid = spec["title"]
        for local, remote in ((STAGE / "internal/native-dumps" / tid, f"{internal}/native-dumps/{tid}"),
                              (STAGE / "card/Nebulos-gamedata" / tid, f"{vol}/Nebulos-gamedata/{tid}")):
            if not local.is_dir():
                continue
            log(f"comparing {core}: {local.parent.parent.name}/{local.name} ...")
            out = shell(a.serial, f"cd '{remote}' 2>/dev/null && find . -type f -exec stat -c '%s %n' {{}} +", check=False)
            device = {l.split(" ", 1)[1].removeprefix("./"): int(l.split(" ", 1)[0]) for l in out.splitlines() if " " in l}
            mine = {str(p.relative_to(local)): p.stat().st_size for p in local.rglob("*") if p.is_file()}
            ignore = {"romfs.override", "romfs.complete"}
            only_dev = sorted(n for n in set(device) - set(mine) if n not in ignore)
            only_mac = sorted(n for n in set(mine) - set(device) if n not in ignore)
            diff = sorted(n for n in set(mine) & set(device) if mine[n] != device[n])
            log(f"  {len(mine)} files on the Mac, {len(device)} on the device: {len(diff)} sizes differ, {len(only_dev)} only on the device, {len(only_mac)} only on the Mac")
            for kind, names in (("size differs", diff), ("device only", only_dev), ("Mac only", only_mac)):
                for n in names[:6]:
                    log(f"    {kind}: {n}")
            bad |= bool(diff or only_dev or only_mac)
    sys.exit(1 if bad else 0)


def cmd_switch_push(a):
    no_game_running(a.serial)
    for core in a.cores:
        spec, internal, vol = switch_paths(core, a.serial)
        tid = spec["title"]
        dump_local, card_local = STAGE / "internal/native-dumps" / tid, STAGE / "card/Nebulos-gamedata" / tid
        if not dump_local.is_dir():
            die(f"{core} is not prepared")
        if card_local.is_dir():
            if not (card_local / "romfs.complete").is_file():
                die(f"{core}: the RomFS is not complete")
            if vol:
                (dump_local / "romfs.override").write_text(f"{vol}/Nebulos-gamedata/{tid}/romfs")
            else:
                (dump_local / "romfs.override").unlink(missing_ok=True)          # internal storage: the RomFS sits next to the ExeFS, no pointer
        dump_remote = f"{internal}/native-dumps/{tid}"
        card_remote_path = f"{vol}/Nebulos-gamedata/{tid}" if vol else dump_remote
        for local, remote in ((dump_local, dump_remote), (card_local, card_remote_path)):
            if not local.is_dir() or (a.internal_only and local == card_local):
                continue
            size = sum(p.stat().st_size for p in local.rglob("*") if p.is_file())
            free = free_bytes(a.serial, vol if (vol and local == card_local) else "/storage/emulated/0")
            if free < size + 2 * 2**30:
                die(f"{core}: {size / 2**30:.0f} GB to copy, {free / 2**30:.0f} GB free")
            t = time.time()
            make_folders(a.serial, remote, [""] + sorted(str(p.relative_to(local)) for p in local.rglob("*") if p.is_dir()))
            push_progress(a.serial, local, remote, f"{local.parent.name if local.name in ('internal','card') else local.name}")
            log(f"copied {core} ({'card' if (vol and local == card_local) else 'internal'}): {size / 1e9:.2f} GB in {time.time() - t:.0f} s")


def cmd_switch_clean(a):
    for core in a.cores:
        tid = prep_switch.SPECS[core]["title"]
        for d in (STAGE / "internal/native-dumps" / tid, STAGE / "card/Nebulos-gamedata" / tid):
            shutil.rmtree(d, ignore_errors=True)
        log(f"{core}: the Mac's copy is deleted")


def cmd_extra_prepare(a):
    """Games prepared by prep_extra (the data the device used to make from the game file itself)."""
    for core in a.cores:
        if core not in prep_extra.TARGETS:
            die(f"{core} is not a game the builder prepares this way")
        free = shutil.disk_usage(WORK).free
        need = prep_extra.NEEDS_GB.get(core, 30)
        if free < need * 2**30:
            die(f"at least {need} GB must be free on the Mac to prepare {core}; {free / 2**30:.0f} GB are")
        log(f"preparing {core} ...")
        prep_extra.prepare(core, rom_for(core, a.roms), dict(work=WORK, stage=STAGE, tmp=TMP), log)


def cmd_extra_push(a):
    no_game_running(a.serial)
    internal, card = folders(a.serial)
    vol = card.split("/Android/")[0] if card else None
    for core in a.cores:
        if core == "wwhd":          # the private copy of the .wua that the on-device build needed: the unpacked game replaces it
            for name, (_, c, _kind) in registry.GAMES.items():
                if c == core:
                    shell(a.serial, f"rm -f '{hidden_dir(internal, card)}/{name}'", check=False)
        for kind, rel in prep_extra.TARGETS[core]:
            if getattr(a, "libs", False) and not rel.startswith("staged/"):
                continue                      # --libs: only the game library, not the data
            local = STAGE / kind / rel
            if not local.is_dir():
                die(f"{core} is not prepared")
            remote = f"{internal}/{rel}" if kind == "internal" else card_remote(rel, internal, vol)
            size = sum(p.stat().st_size for p in local.rglob("*") if p.is_file())
            free = free_bytes(a.serial, vol if (kind == "card" and vol) else "/storage/emulated/0")
            if free < size + (2 * 2**30 if size > 2**27 else 2**28):      # 2 GB of room for big copies, 256 MB for a library
                die(f"{core}: {size / 2**30:.1f} GB to copy, {free / 2**30:.1f} GB free")
            t = time.time()
            shell(a.serial, f"rm -rf {shlex.quote(str(remote))}", check=False)
            make_folders(a.serial, remote, [""] + sorted(str(p.relative_to(local)) for p in local.rglob("*") if p.is_dir()))
            if rel == "longshot-small":              # ~143,000 small files: one tar stream (adb push would take hours)
                push_tar(a.serial, local, remote, os.environ.get("NEBULOS_LABEL") or "Ocarina of Time")
            else:
                push_progress(a.serial, local, remote, f"{local.parent.name if local.name in ('internal','card') else local.name}")
            log(f"copied {core} ({'card' if (kind == 'card' and vol) else 'internal'}): {size / 1e9:.2f} GB in {time.time() - t:.0f} s")


def cmd_extra_clean(a):
    for core in a.cores:
        for kind, rel in prep_extra.TARGETS[core]:
            prep_extra.rmtree_all(STAGE / kind / rel)
        log(f"{core}: the Mac's copy is deleted")


def cmd_remove(a):
    """Takes a game's data off the device (its saves stay: they live in _Nebulos, which is not touched). Data the app made in its private folder stays too (it is
    used again when the game comes back, and the Mac cannot reach it)."""
    no_game_running(a.serial)
    internal, card = folders(a.serial)
    vol = card.split("/Android/")[0] if card else None
    paths = []
    if a.how == "switch":
        tid = prep_switch.SPECS[a.core]["title"]
        paths = [f"{internal}/native-dumps/{tid}"] + ([f"{vol}/Nebulos-gamedata/{tid}"] if vol else [])
    elif a.how == "mp4":
        paths = [f"{internal}/native-dumps/{MP4_ID}"] + ([f"{vol}/Nebulos-gamedata/{MP4_ID}"] if vol else [])
    elif a.how == "extra":
        paths = []
        for kind, rel in prep_extra.TARGETS[a.core]:
            if kind == "internal":
                paths.append(f"{internal}/{rel}")
            else:                                  # wherever it may have gone: the card, and the folder used without one
                paths.append(f"{internal}/{prep_extra.INTERNAL_ALT[rel]}")
                if vol:
                    paths.append(f"{vol}/{rel}")
    elif a.how == "jak":
        paths = [f"{internal}/jak/out/{a.core}"]
    elif a.how == "rom":
        paths = [f"{hidden_dir(internal, card)}/{a.file}"]
        lk = prep_extra.lib_key(a.core, a.file)
        if lk in prep_extra.LIBRARIES:             # the game library staged for the app (the copy it took in lives in its private folder)
            paths += [f"{internal}/{rel}" for kind, rel in prep_extra.TARGETS[lk] if kind == "internal"]
    else:
        log(f"{a.core}: nothing to remove (its data is not kept by this tool)")
        return
    for pth in paths:
        shell(a.serial, f"rm -rf {shlex.quote(str(pth))}", check=False)
    log(f"removed {a.core} from the device ({len(paths)} folder(s)); saves untouched")


def cmd_jak_prepare(a):
    for g in a.games:
        free = shutil.disk_usage(WORK).free
        if free < 25 * 2**30:
            die(f"at least 25 GB must be free on the Mac for {g}; {free / 2**30:.0f} GB are")
        iso = Path(a.roms) / prep_jak.GAMES[g]
        if not iso.is_file():
            die(f"{iso} is not there")
        log(f"preparing {g} ...")
        prep_jak.prepare(g, iso, a.apk, SOURCES, WORK, STAGE, log)


def cmd_jak_compare(a):
    internal, _ = folders(a.serial)
    bad = False
    for g in a.games:
        local = STAGE / "internal/jak/out" / g
        out = shell(a.serial, f"cd '{internal}/jak/out/{g}' 2>/dev/null && find . -type f -exec stat -c '%s %n' {{}} +", check=False)
        device = {l.split(" ", 1)[1].removeprefix("./"): int(l.split(" ", 1)[0]) for l in out.splitlines() if " " in l}
        mine = {str(p.relative_to(local)): p.stat().st_size for p in local.rglob("*") if p.is_file()}
        only_dev, only_mac = sorted(set(device) - set(mine)), sorted(set(mine) - set(device))
        diff = sorted(n for n in set(mine) & set(device) if mine[n] != device[n])
        log(f"{g}: {len(mine)} files on the Mac, {len(device)} on the device: {len(diff)} sizes differ, {len(only_dev)} only on the device, {len(only_mac)} only on the Mac")
        for kind, names in (("size differs", diff), ("device only", only_dev), ("Mac only", only_mac)):
            for n in names[:6]:
                log(f"    {kind}: {n}")
        bad |= bool(diff or only_dev or only_mac)
    sys.exit(1 if bad else 0)


def cmd_jak_push(a):
    internal, _ = folders(a.serial)
    no_game_running(a.serial)
    for g in a.games:
        local = STAGE / "internal/jak/out" / g
        remote = f"{internal}/jak/out/{g}"
        size = sum(p.stat().st_size for p in local.rglob("*") if p.is_file())
        t = time.time()
        make_folders(a.serial, remote, [""] + sorted(str(p.relative_to(local)) for p in local.rglob("*") if p.is_dir()))
        push_progress(a.serial, local, remote, f"{local.parent.name if local.name in ('internal','card') else local.name}")
        log(f"copied {g}: {size / 1e9:.2f} GB in {time.time() - t:.0f} s")


def cmd_jak_clean(a):
    for g in a.games:
        shutil.rmtree(STAGE / "internal/jak/out" / g, ignore_errors=True)
        log(f"{g}: the Mac's copy is deleted")


def cmd_gamecode_push(a):
    """A Link Between Worlds and Samus Returns run libraries built on the Mac from the user's own game (their own build scripts)."""
    no_game_running(a.serial)
    for name, script in (("albw", SOURCES / "albw-src/nebulos/push.sh"), ("msr", SOURCES / "msr-src/nebulos/push.sh")):
        if a.cores and name not in a.cores:
            continue
        if not script.is_file():
            die(f"{script} is not there: build the {name} library first")
        run(["sh", script, a.serial or ""], stdout=subprocess.DEVNULL)
        log(f"{name}: library copied")


def cmd_mp4_push(a):
    internal, card = folders(a.serial)
    no_game_running(a.serial)
    vol = card.split("/Android/")[0] if card else None
    dump_local, romfs_local = STAGE / "internal/native-dumps" / MP4_ID, STAGE / "card/Nebulos-gamedata" / MP4_ID
    if not (romfs_local / "romfs.complete").is_file():
        die("run mp4-prepare first")
    free = free_bytes(a.serial, vol or "/storage/emulated/0")
    need = sum(p.stat().st_size for p in romfs_local.rglob("*") if p.is_file())
    if free < need + 2 * 2**30:
        die(f"the {'card' if vol else 'internal storage'} has {free / 2**30:.0f} GB free; {need / 2**30:.0f} GB are needed")
    remote_dump = f"{internal}/native-dumps/{MP4_ID}"
    remote_romfs = f"{vol}/Nebulos-gamedata/{MP4_ID}" if vol else remote_dump
    if vol:
        (dump_local / "romfs.override").write_text(f"{remote_romfs}/romfs")       # the runtime reads the RomFS where it is
    else:
        (dump_local / "romfs.override").unlink(missing_ok=True)
    for local, remote in ((dump_local, remote_dump), (romfs_local, remote_romfs)):
        t = time.time()
        make_folders(a.serial, remote, [""] + sorted(str(p.relative_to(local)) for p in local.rglob("*") if p.is_dir()))
        push_progress(a.serial, local, remote, f"{local.parent.name if local.name in ('internal','card') else local.name}")
        log(f"copied {local.name}: {sum(p.stat().st_size for p in local.rglob('*') if p.is_file()) / 1e9:.2f} GB in {time.time() - t:.0f} s")


def cmd_compare(a):
    """Odyssey and Twilight Princess HD: every file the reference install made on the device against the Mac's."""
    card = [line.split()[-1] for line in shell(a.serial, "sm list-volumes public").splitlines() if " mounted " in line]
    pairs = {
        "odyssey": (STAGE / "internal/native-dumps" / SMO_ID, f"/storage/emulated/0/Android/data/{a.reference}/files/native-dumps/{SMO_ID}"),
        "tphd": (STAGE / "card/tphd-gamedata" / TPHD_ID / "game", f"/storage/{card[0]}/Nebulos-gamedata/{TPHD_ID}/game" if card else None),
    }
    failed = False
    for g, (local, remote) in pairs.items():
        if not local.is_dir() or remote is None:
            continue
        log(f"comparing {g} (this reads every file on the device) ...")
        device = {}
        for line in shell(a.serial, f"cd '{remote}' && find . -type f -exec md5sum {{}} +").splitlines():
            md5, name = line.split(maxsplit=1)
            device[name.removeprefix("./")] = md5
        mine = {str(p.relative_to(local)): digest(p) for p in local.rglob("*") if p.is_file()}
        missing, extra = sorted(set(device) - set(mine)), sorted(set(mine) - set(device))
        differ = sorted(n for n in set(mine) & set(device) if mine[n] != device[n])
        log(f"  {len(mine)} files on the Mac, {len(device)} on the device: {len(differ)} differ, {len(missing)} only on the device, {len(extra)} only on the Mac")
        for kind, names in (("differs", differ), ("device only", missing), ("Mac only", extra)):
            for n in names[:8]:
                log(f"    {kind}: {n}")
        failed |= bool(differ or missing or extra)
    sys.exit(1 if failed else 0)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--serial", help="adb serial of the device")
    sub = p.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("prepare"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.add_argument("games", nargs="*", choices=[[], *GAMES]); s.set_defaults(f=cmd_prepare)
    s = sub.add_parser("apk"); s.add_argument("--base", required=True); s.set_defaults(f=cmd_apk)
    s = sub.add_parser("install"); s.set_defaults(f=cmd_install)
    s = sub.add_parser("push"); s.add_argument("games", nargs="*", choices=[[], *GAMES]); s.set_defaults(f=cmd_push)
    s = sub.add_parser("compare"); s.add_argument("reference"); s.set_defaults(f=cmd_compare)
    s = sub.add_parser("library"); s.add_argument("--roms", required=True); s.add_argument("--existing-data", help="cores whose prepared data is already on the device"); s.add_argument("--files-from", help="JSON list of game file names: list only these"); s.add_argument("--quiet", action="store_true"); s.set_defaults(f=cmd_library)
    s = sub.add_parser("romcopy"); s.add_argument("--roms", required=True); s.add_argument("--file", help="copy only this game file"); s.add_argument("cores", nargs="*"); s.set_defaults(f=cmd_romcopy)
    s = sub.add_parser("switch-prepare"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.add_argument("cores", nargs="+"); s.set_defaults(f=cmd_switch_prepare)
    s = sub.add_parser("switch-compare"); s.add_argument("cores", nargs="+"); s.set_defaults(f=cmd_switch_compare)
    s = sub.add_parser("switch-push"); s.add_argument("--internal-only", action="store_true", help="the SD card part is already there and identical"); s.add_argument("cores", nargs="+"); s.set_defaults(f=cmd_switch_push)
    s = sub.add_parser("switch-clean"); s.add_argument("cores", nargs="+"); s.set_defaults(f=cmd_switch_clean)
    s = sub.add_parser("remove"); s.add_argument("--how", required=True); s.add_argument("--core", required=True); s.add_argument("--file"); s.set_defaults(f=cmd_remove)
    s = sub.add_parser("jak-prepare"); s.add_argument("--roms", required=True); s.add_argument("--apk", required=True); s.add_argument("games", nargs="+", choices=list(prep_jak.GAMES)); s.set_defaults(f=cmd_jak_prepare)
    for n, f in (("jak-compare", cmd_jak_compare), ("jak-push", cmd_jak_push), ("jak-clean", cmd_jak_clean)):
        s = sub.add_parser(n); s.add_argument("games", nargs="+", choices=list(prep_jak.GAMES)); s.set_defaults(f=f)
    s = sub.add_parser("extra-prepare"); s.add_argument("--roms", required=True); s.add_argument("cores", nargs="+"); s.set_defaults(f=cmd_extra_prepare)
    for n, f in (("extra-push", cmd_extra_push), ("extra-clean", cmd_extra_clean)):
        s = sub.add_parser(n); s.add_argument("cores", nargs="+"); s.add_argument("--libs", action="store_true", help="only the game library (staged/...), not the data"); s.set_defaults(f=f)
    s = sub.add_parser("gamecode-push"); s.add_argument("cores", nargs="*"); s.set_defaults(f=cmd_gamecode_push)
    s = sub.add_parser("mp4-prepare"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.set_defaults(f=cmd_mp4_prepare)
    s = sub.add_parser("mp4-push"); s.set_defaults(f=cmd_mp4_push)
    p.add_argument("--package", default="com.noryan.nebulos.trial")
    a = p.parse_args()
    global PACKAGE
    PACKAGE = a.package
    WORK.mkdir(parents=True, exist_ok=True)
    a.f(a)


if __name__ == "__main__":
    main()
