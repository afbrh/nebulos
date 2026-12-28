#!/usr/bin/env python3
"""The steps the Mac app runs, as one command each. Output is plain text for a log; lines starting with `@@` are for the app:

    @@job <key> <start|done|skipped|failed> [text]      one game (or one group of games)
    @@progress <done> <total>

    sync.py devices                                     JSON: the connected devices and what the app has on them
    sync.py scan --roms DIR                             JSON: every game the builder knows, found in DIR or not
    sync.py install --apk APK [--serial S]              install the app over the old one (never uninstalls)
    sync.py sync --roms DIR --keys KEYS --apk APK [--serial S] [--force] [--only KEY,...]
                                                        prepare and copy every game found in DIR, then write the game list

A game already copied (same file size and date, same device) is skipped; `--force` copies it again. The note of what was copied
is `sync-state.json` in the work folder, and is forgotten when the app is installed with `install --fresh`."""
import argparse, atexit, hashlib, json, os, re, shutil, signal, subprocess, sys, threading, time
from pathlib import Path

import games as registry
import prep_jak
import prep_switch
import prep_extra
import identify
import packages

HERE = Path(__file__).resolve().parent
BUILDER = HERE / "nebulos_builder.py"
SOURCES = Path(os.environ.get("NEBULOS_SOURCES", HERE.parent.parent))
WORK = Path(os.environ.get("NEBULOS_BUILDER_WORK", SOURCES / "nebulos-mac-builder-work"))
SDK = Path(os.environ.get("ANDROID_HOME", Path.home() / "Library/Android/sdk"))
ADB = os.environ.get("NEBULOS_ADB") or str(SDK / "platform-tools/adb")
PACKAGE = "com.noryan.nebulos"
STATE = WORK / "sync-state.json"
VIEW = WORK / "roms-view"          # links named as the builder knows the games, pointing at the user's real files
HACTOOL = SOURCES / "hactool-src/hactool"
WWHD = WORK / "tools/wwhd-extract"
# data that the builder does not prepare yet: the game's data stays as it is on the device (its own scripts put it there)
NOT_AUTOMATED = {}
GAMECODE = {"albw", "msr"}      # the two 3DS games: libraries built on the Mac from the user's own game


def out(*a):
    print(*a, flush=True)


def adb(serial, *args):
    r = subprocess.run([ADB] + (["-s", serial] if serial else []) + [str(x) for x in args], capture_output=True, text=True)
    return r.returncode, (r.stdout or "").strip(), (r.stderr or "").strip()


def classify(name, core, canonical):
    """(how, key) for a supported game."""
    if core in prep_switch.SPECS and core != "mp4":
        return "switch", core
    if core == "mp4":
        return "mp4", core
    if core == "jak":
        return "jak", next(k for k, v in prep_jak.GAMES.items() if v == canonical)
    if core in prep_extra.LIBRARIES:
        return "rom", canonical          # the game file as a private copy; its game library (built on the Mac from it) is copied in addition
    if core in prep_extra.TARGETS:
        return "extra", core
    if core in NOT_AUTOMATED:
        return "manual", core
    return "rom", canonical          # a private copy of the game (and, for the two 3DS games, the library made from it)


def known_rows():
    """Every game the builder knows, found or not (to take a game off the device whose file is no longer in the folder)."""
    rows = []
    for name, (system, core, kind) in registry.GAMES.items():
        how, key = classify(name, core, name)
        rows.append(dict(key=key, title=registry.title_of(name), core=core, how=how, file=name, found=False, supported=True, size=0, mtime=0))
    return rows


# games the app places by their name (the Timeline's Four Swords spot): listed under the builder's name whatever the file is called
FIXED_NAMES = {"The Legend of Zelda - Four Swords.gba"}


def plan(roms, keys=None):
    """One row per game-like file in the folder, found by what is inside it (identify.py). A file a core runs is `supported`; any other is listed
    greyed out (`how` is "none"). Also links every supported game into the view folder under the name the builder's steps use."""
    identify.WWHD_EXTRACT = str(WWHD)
    entries = identify.scan(roms, keys, str(HACTOOL), str(WORK / "identify-cache.json")) if roms else []
    WORK.mkdir(parents=True, exist_ok=True)
    seen = set()
    rows = []
    display = {}
    for e in entries:
        canonical = e["canonical"]
        if canonical and canonical not in seen:
            seen.add(canonical)
            how, key = classify(e["name"], e["core"], canonical)
            shown = Path(e["name"]).stem if e["name"] != canonical else None      # a file the user renamed: the games are listed under the user's name
            if shown and shown != registry.title_of(canonical) and canonical not in FIXED_NAMES:
                display[canonical] = shown
            rows.append(dict(key=key, title=display.get(canonical, registry.title_of(canonical)), core=e["core"], how=how, file=canonical, name=e["name"], found=True, supported=True,
                             size=e["size"], mtime=e["mtime"], system=e["system"]))
            e["use"] = True
        else:
            note = "another copy of a game already listed" if canonical else "no core for this game yet"
            rows.append(dict(key="x:" + e["path"], title=registry.title_of(e["name"]), core=None, how="none", file=e["name"], name=e["name"], found=True,
                             supported=False, size=e["size"], mtime=e["mtime"], system=e["system"], note=note))
    (WORK / "display-names.json").write_text(json.dumps(display, indent=1))      # canonical name -> the name the user gave the file (the library listing uses it)
    use = [dict(e, canonical=e["canonical"]) for e in entries if e.get("use")]
    identify.make_view(use, VIEW)
    return rows


def cmd_connection(a):
    """Why no device shows, for the app's walk-through: is adb there, and what state does adb report for anything plugged in (unauthorized = the device waits for its Allow tap)."""
    if not Path(ADB).is_file():
        print(json.dumps(dict(adb=False, states=[])))
        return
    adb(None, "start-server")
    _, text, _ = adb(None, "devices")
    states = []
    for line in text.splitlines()[1:]:
        parts = line.split()
        if len(parts) >= 2:
            states.append(dict(serial=parts[0], state=parts[1]))
    print(json.dumps(dict(adb=True, states=states)))


WIRELESS_PORT = 5555


def wifi_ip(serial):
    """The device's Wi-Fi address (empty when it is not on a network)."""
    _, text, _ = adb(serial, "shell", "ip -4 -o addr show wlan0")
    m = re.search(r"inet (\d+\.\d+\.\d+\.\d+)/", text)
    return m.group(1) if m else ""


def reconnect_wireless():
    """Try the addresses of devices that were switched to wireless before (silently; a device that is off or elsewhere just does not show)."""
    for ip in state().get("wireless", []):
        try:
            subprocess.run([ADB, "connect", f"{ip}:{WIRELESS_PORT}"], capture_output=True, text=True, timeout=3)
        except subprocess.TimeoutExpired:
            pass


def cmd_wireless(a):
    """With the device on the cable: switch it to Wi-Fi debugging and connect to it by its address. After that the cable can go."""
    serial = a.serial
    if not serial or ":" in serial:
        print(json.dumps(dict(ok=False, message="Plug the device in with the cable first: it is switched to wireless from there."))); return
    ip = wifi_ip(serial)
    ssid = a.ssid
    if not ip and ssid:
        # join the network from the cable first (the password comes in the environment, not on this command line)
        pw = os.environ.get("NEBULOS_WIFI_PASSWORD", "")
        adb(serial, "shell", "svc", "wifi", "enable")
        # Android's shell refuses "cmd wifi connect-network" on this device, so the Nebulos app (the device owner) does the join
        code, o, e = adb(serial, "shell", "am", "broadcast", "-n", f"{PACKAGE}/com.noryan.nebulos.system.JoinWifiReceiver", "--es", "ssid", ssid, "--es", "pw", pw)
        if "result=1" not in o:
            why = re.search(r'data="([^"]*)"', o)
            print(json.dumps(dict(ok=False, needsWifi=True, message=f"The device could not join \"{ssid}\": {why.group(1) if why else (e or o)[:120]}"))); return
        for _ in range(20):
            time.sleep(1)
            ip = wifi_ip(serial)
            if ip:
                break
        if not ip:
            adb(serial, "shell", "am", "broadcast", "-n", f"{PACKAGE}/com.noryan.nebulos.system.JoinWifiReceiver", "--es", "ssid", ssid, "--ez", "forget", "true")   # (do not keep a network that did not work)
            print(json.dumps(dict(ok=False, needsWifi=True, message=f"The device could not join \"{ssid}\". Check the name and the password, and that the network is 2.4 GHz or 5 GHz and open to new devices. ({(o or e)[:120]})"))); return
    if not ip:
        print(json.dumps(dict(ok=False, needsWifi=True, message="The device is not on a Wi-Fi network. On it open Nebulos > Settings > Wi-Fi and join the same network as this Mac, then try again."))); return
    adb(serial, "tcpip", WIRELESS_PORT)
    time.sleep(2)
    code, o, e = adb(None, "connect", f"{ip}:{WIRELESS_PORT}")
    ok = "connected" in o.lower() and "cannot" not in o.lower() and "failed" not in o.lower()
    if not ok:
        print(json.dumps(dict(ok=False, message=f"Could not reach {ip}. Is this Mac on the same Wi-Fi network as the device? ({o or e})"))); return
    st = state(); ips = st.get("wireless", [])
    if ip not in ips:
        ips.append(ip)
    st["wireless"] = ips; save_state(st)
    print(json.dumps(dict(ok=True, ip=ip, message=f"Connected over Wi-Fi at {ip}. The cable can be unplugged.")))


def cmd_update(a):
    """Copy the Nebulos app file to the device's update folder; Nebulos > Settings > Software update installs it (no cable needed afterwards)."""
    apk = Path(a.apk)
    if not apk.is_file():
        print(json.dumps(dict(ok=False, message="The Nebulos app file is not there: " + str(apk)))); return
    adb(a.serial, "shell", "mkdir", "-p", "/storage/emulated/0/_nebulos/update")
    code, o, e = adb(a.serial, "push", str(apk), "/storage/emulated/0/_nebulos/update/nebulos.apk")
    if code != 0:
        print(json.dumps(dict(ok=False, message=f"Could not copy the update: {e or o}"))); return
    print(json.dumps(dict(ok=True, message="The update is on the device. On it open Nebulos > Settings > Software update and choose Install.")))


def cmd_devices(a):
    reconnect_wireless()
    code, text, _ = adb(None, "devices")
    devs = []
    usb_ids = set()
    for line in text.splitlines()[1:]:
        parts = line.split()
        if len(parts) >= 2 and parts[1] == "device" and ":" not in parts[0]:
            _, sn, _ = adb(parts[0], "shell", "getprop", "ro.serialno")
            usb_ids.add(sn)
    for line in text.splitlines()[1:]:
        parts = line.split()
        if len(parts) >= 2 and parts[1] == "device":
            s = parts[0]
            if ":" in s:                      # a wireless entry for a device the cable already shows: list it once
                _, sn, _ = adb(s, "shell", "getprop", "ro.serialno")
                if sn in usb_ids:
                    continue
            _, model, _ = adb(s, "shell", "getprop", "ro.product.model")
            _, installed, _ = adb(s, "shell", "pm", "list", "packages", PACKAGE)
            _, files, _ = adb(s, "shell", "appops", "get", PACKAGE, "MANAGE_EXTERNAL_STORAGE")
            _, df, _ = adb(s, "shell", "df -k /storage/emulated/0 | tail -1")
            free = int(df.split()[3]) * 1024 if len(df.split()) > 3 and df.split()[3].isdigit() else 0
            _, vols, _ = adb(s, "shell", "sm list-volumes public")
            card = [l.split()[-1] for l in vols.splitlines() if " mounted " in l]
            cardfree = 0
            if card:
                _, cdf, _ = adb(s, "shell", f"df -k /storage/{card[0]} | tail -1")
                cardfree = int(cdf.split()[3]) * 1024 if len(cdf.split()) > 3 and cdf.split()[3].isdigit() else 0
            devs.append(dict(serial=s, model=model, installed=f"package:{PACKAGE}" in installed.split(),
                             allFiles="allow" in files.lower(), freeBytes=free, card=bool(card), cardFreeBytes=cardfree))
    print(json.dumps(devs))


def held(serial, rows):
    """What the device holds now (nothing is saved here). Without the app on it (wiped, or never set up) it holds nothing, whatever the notes say."""
    if not serial:
        return {}
    code, installed, _ = adb(serial, "shell", "pm", "list", "packages", PACKAGE)
    if code == 0 and f"package:{PACKAGE}" not in installed.split():
        return {}
    mine = dict(state().get(serial, {}))
    adopt(serial, rows, mine)
    return mine


def cmd_scan(a):
    rows = plan(a.roms, a.keys)
    serial = a.serial or ""
    mine = held(serial, rows)
    for r in rows:
        r["onDevice"] = r["key"] in mine
    print(json.dumps(rows))


STORAGE_MODE = "auto"          # --storage: auto | card | internal (where the big game data goes)


def builder(serial, *args, env_extra=None):
    """Runs one builder command; its output goes straight to the log. Returns the exit code."""
    cmd = [sys.executable, "-u", str(BUILDER)] + (["--serial", serial] if serial else []) + ["--package", PACKAGE] + [str(x) for x in args]
    env = dict(os.environ, NEBULOS_STORAGE=STORAGE_MODE, **(env_extra or {}))
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
    for line in p.stdout:
        out(line.rstrip() if line.startswith("@@") else "  " + line.rstrip())
    return p.wait()


def build_game(serial, r, a, roms):
    """Makes this game's part of its package, unless it is already there. True on success."""
    if r["core"] in packages.ON_DEVICE or r["core"] in packages.PREBUILT or packages.built(WORK, r):
        return True
    steps = packages.build_steps(r, roms, a.keys)
    if not steps:
        return True
    packages.forget(WORK, r)
    env = {"NEBULOS_LABEL": r["title"], "NEBULOS_STAGE": str(packages.stage(WORK, r))}
    for step in steps:
        if builder(serial, *step, env_extra=env):
            packages.forget(WORK, r)          # never leave a half-made copy of a big game on the Mac
            return False
    packages.record(WORK, r)
    return True


def package_rows(allrows, roms):
    """The found, supported games of every collection, each once."""
    rows = [r for r in allrows if r["found"] and r["supported"]]
    out_rows = []
    for cid, _ in packages.COLLECTIONS:
        out_rows += [r for r in packages.members(cid, rows) if r not in out_rows]
    return out_rows


def cmd_packages(a):
    """JSON for the app: each collection with its games, what is built, what is on the device."""
    allrows = plan(a.roms, a.keys)
    serial = a.serial or ""
    mine = held(serial, allrows)
    result = []
    for cid, name in packages.COLLECTIONS:
        games = []
        for r in packages.members(cid, [r for r in allrows if r["found"] and r["supported"]]):
            st, note = packages.state(WORK, SOURCES, r, str(VIEW))
            games.append(dict(key=r["key"], title=r["title"], file=r["file"], state=st, note=note,
                              bytes=packages.size_on_device(WORK, r), onDevice=r["key"] in mine))
        result.append(dict(id=cid, name=name, games=games))
    keys_in = {g["key"] for c in result for g in c["games"]}
    others = [r["title"] for r in known_rows() if r["key"] in mine and r["key"] not in keys_in]
    print(json.dumps(dict(packages=result, others=sorted(others))))


def cmd_build(a):
    """Builds every game of every collection that is not built yet, biggest first (the Mac has the most room then)."""
    allrows = plan(a.roms, a.keys)
    roms = str(VIEW)
    todo = [r for r in package_rows(allrows, roms) if packages.state(WORK, SOURCES, r, roms)[0] == "build"]
    todo.sort(key=lambda r: -r["size"])
    failed = []
    for n, r in enumerate(todo):
        out(f"@@progress {n} {len(todo)}")
        out(f"@@job {r['key']} start")
        out(f"== building {r['title']} ==")
        if build_game("", r, a, roms):
            out(f"@@job {r['key']} done")
        else:
            failed.append(r["title"])
            out(f"@@job {r['key']} failed")
    out(f"@@progress {len(todo)} {len(todo)}")
    if failed:
        out("not built: " + ", ".join(failed))
        sys.exit(1)
    out("every package is built")


def state():
    try:
        return json.loads(STATE.read_text())
    except (OSError, ValueError):
        return {}


def save_state(s):
    WORK.mkdir(parents=True, exist_ok=True)
    STATE.write_text(json.dumps(s, indent=1))


def cmd_install(a):
    apk = Path(a.apk)
    if not apk.is_file():
        sys.exit("error: the app file is not there")
    code, text, _ = adb(a.serial, "shell", "ps -A -o NAME | grep -E '^com\\.noryan\\.nebulos:'")
    if text:
        sys.exit(f"error: a game is running on the device ({text.split()[0]}); close it first")
    out("installing the app over the old one (saves and game data stay) ...")
    code, o, e = adb(a.serial, "install", "-r", apk)
    out(o or e)
    if code or "Success" not in o:
        sys.exit("error: the install failed" + (" (the app was signed with another key: it has to be removed first, which deletes its data; do that on the device yourself)" if "INCONSISTENT" in (o + e) else ""))
    if a.fresh:
        s = state()
        s.pop(a.serial or "", None)
        save_state(s)
    setup_kiosk(a.serial)
    adb(a.serial, "shell", "am", "start", "-n", f"{PACKAGE}/com.noryan.nebulos.MainActivity")
    out("installed")


def adopt(serial, rows, mine):
    """A game the builder has no note about, but the device's own game list holds, counts as copied."""
    code, text, _ = adb(serial, "shell", f"cat /storage/emulated/0/Android/data/{PACKAGE}/files/nebulos-library.json")
    try:
        listed = {g["file"] for g in json.loads(text)["games"]}
    except (ValueError, KeyError):
        return
    added = 0
    for r in rows:
        if r["found"] and r.get("supported", True) and r["file"] in listed and r["key"] not in mine:
            added += 1
            mine[r["key"]] = dict(size=r["size"], mtime=r["mtime"])
    if added:
        print(f"the device's game list already holds {added} of these games: they count as copied", file=sys.stderr, flush=True)   # (stderr: scan prints its JSON on stdout)


def setup_kiosk(serial):
    """Kiosk mode: Nebulos as the device owner (it then locks the screen to itself and manages Wi-Fi and Bluetooth). Only possible on a device with no accounts and
    one user, so it is tried once at install and a refusal is only reported. Skipped for the trial app."""
    if PACKAGE != "com.noryan.nebulos":
        return
    adb(serial, "shell", "appops", "set", PACKAGE, "WRITE_SETTINGS", "allow")      # (the in-game menu's Brightness row)
    adb(serial, "shell", "pm", "grant", PACKAGE, "android.permission.WRITE_SECURE_SETTINGS")   # (the kiosk Refresh rate row: 60 / 120 Hz)
    _, owners, _ = adb(serial, "shell", "dpm", "list-owners")
    if PACKAGE in owners:
        return
    code, o, e = adb(serial, "shell", "dpm", "set-device-owner", f"{PACKAGE}/.system.NebulosAdminReceiver")
    text = (o + " " + e).strip()
    if "Success" in text:
        out("  kiosk mode is on: Nebulos is the only screen (Settings > SYSTEM > KIOSK MODE turns it off)")
    else:
        why = "the device has an account on it (remove it, or set it up on a freshly reset device)" if "account" in text.lower() else text.splitlines()[0] if text else "refused"
        out(f"  kiosk mode was not set up: {why}")


def apk_stamp(apk):
    st = Path(apk).stat()
    return f"{st.st_size}:{int(st.st_mtime)}"


def newest_apk(apk):
    """The app file to send: the one handed in (Accreator carries a copy), or this Mac's own release build when that one is newer."""
    built = HERE.parent / "app" / "build" / "outputs" / "apk" / "release" / "app-release.apk"
    have = [p for p in (Path(apk), built) if p.is_file()]
    return str(max(have, key=lambda p: p.stat().st_mtime)) if have else apk


def sha1_of(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 22), b""):
            h.update(block)
    return h.hexdigest()


def on_device_sha1(serial):
    """The fingerprint of the app file the device has installed ("" when it cannot be read)."""
    _, text, _ = adb(serial, "shell", "pm", "path", PACKAGE)
    paths = [l[len("package:"):] for l in text.split() if l.startswith("package:") and l.endswith("/base.apk")]
    if not paths:
        return ""
    code, text, _ = adb(serial, "shell", "sha1sum", f"'{paths[0]}'")
    return text.split()[0] if code == 0 and text.split() else ""


def ensure_app(serial, apk):
    """The app on the device is the latest one: what is installed there is compared with the newest app file here, and replaced when they differ
    (over the old one: saves and data stay)."""
    apk = newest_apk(apk)
    _, installed, _ = adb(serial, "shell", "pm", "list", "packages", PACKAGE)
    is_there = f"package:{PACKAGE}" in installed.split()
    st = state()
    mine = st.setdefault(serial, {})
    if is_there and Path(apk).is_file() and on_device_sha1(serial) == sha1_of(apk):
        out("== Nebulos on the device is up to date ==")
        return
    if not Path(apk).is_file():
        sys.exit("error: the Nebulos app file is not there: " + str(apk))
    if not is_there:
        mine.clear()                   # a fresh install holds nothing from before
    code, text, _ = adb(serial, "shell", "ps -A -o NAME | grep -E '^com\\.noryan\\.nebulos:'")
    if text:
        sys.exit(f"error: a game is running on the device ({text.split()[0]}); close it first")
    out("== installing Nebulos on the device ==")
    code, o, e = adb(serial, "install", "-r", apk)
    out(o or e)
    if code or "Success" not in o:
        sys.exit("error: the install failed" + (" (the app was signed with another key: it has to be removed first, which deletes its data; do that on the device yourself)" if "INCONSISTENT" in (o + e) else ""))
    if not is_there:
        adb(serial, "shell", "appops", "set", PACKAGE, "MANAGE_EXTERNAL_STORAGE", "allow")
        out("  switched on All files access for Nebulos")
    mine["_apk"] = apk_stamp(apk)
    save_state(st)
    setup_kiosk(serial)
    adb(serial, "shell", "am", "start", "-n", f"{PACKAGE}/com.noryan.nebulos.MainActivity")


def push_boxart(serial, src):
    """The small box art (Accreator's boxart folder) goes onto the device, into the app's files: Nebulos's Box Art view reads it from there.
    The plain covers and each variant folder (square, square_clean) are sent one by one and counted afterwards, so a copy cut short (a full device) is reported, not silent."""
    if not src or not Path(src).is_dir():
        return
    src = Path(src)
    dest = f"/storage/emulated/0/Android/data/{PACKAGE}/files/boxart"
    out("== box art ==")
    adb(serial, "shell", "mkdir", "-p", dest)
    problems = []
    parts = [(src, dest)] + [(d, f"{dest}/{d.name}") for d in sorted(src.iterdir()) if d.is_dir()]
    for local, remote in parts:
        adb(serial, "shell", "mkdir", "-p", remote)
        want = sum(1 for f in local.iterdir() if f.is_file())
        for attempt in (1, 2):
            code, text, err = adb(serial, "push", f"{local}/.", remote)
            _, have, _ = adb(serial, "shell", f"ls -p '{remote}' | grep -v / | wc -l")
            if have.strip().isdigit() and int(have) >= want:
                break
        else:
            problems.append(f"{local.name if local != src else 'covers'}: {have.strip() or '?'} of {want} on the device" + (f" ({(err or text).splitlines()[0]})" if (err or text) else ""))
    out("  " + ("copied" if not problems else "NOT ALL COPIED: " + "; ".join(problems)))


class SyncMarker:
    """While a sync runs, a small file on the device says so (Nebulos shows a "don't touch" splash while it is fresh). A heartbeat keeps its
    time current; if the Mac dies the file goes stale and the splash goes away by itself."""
    def __init__(self, serial):
        self.serial = serial
        self.path = f"/storage/emulated/0/Android/data/{PACKAGE}/files/syncing.json"
        self.state = {"game": "", "n": 0, "total": 0}
        self.on = False
        self.lock = threading.Lock()

    def write(self):
        with self.lock:
            if not self.on:
                return
            text = json.dumps(self.state)
            adb(self.serial, "shell", f"mkdir -p \"$(dirname {self.path})\" && echo '{text}' > {self.path}")

    def start(self, total):
        self.state["total"] = total
        self.on = True
        self.write()
        def beat():
            while self.on:
                time.sleep(15)
                self.write()
        threading.Thread(target=beat, daemon=True).start()
        atexit.register(self.stop)
        signal.signal(signal.SIGTERM, lambda *_: (self.stop(), os._exit(143)))

    def update(self, game, n):
        self.state["game"] = game.replace("'", "").replace('"', "")
        self.state["n"] = n
        self.write()

    def stop(self):
        if not self.on:
            return
        self.on = False
        with self.lock:
            adb(self.serial, "shell", "rm", "-f", self.path)


def cmd_app(a):
    """Only bring the app on the device up to date (Sync with nothing to copy)."""
    ensure_app(a.serial or "", a.apk)


def cmd_sync(a):
    ensure_app(a.serial or "", a.apk)
    allrows = plan(a.roms, a.keys)
    roms = str(VIEW)           # the games' own names, linked to the user's files
    rows = [r for r in allrows if r["found"] and r["supported"]]
    if a.packages is not None:
        ids = [i for i in a.packages.split(",") if i]
        keys_in = [r["key"] for i in ids for r in packages.members(i, rows) if packages.state(WORK, SOURCES, r, roms)[0] != "blocked"]
        a.only = ",".join(keys_in)          # everything else the device holds is taken off below
    if a.only is not None:
        want = set(a.only.split(","))
        rows = [r for r in rows if r["key"] in want]
    selected = list(rows)
    skipped_manual = [r for r in rows if r["how"] == "manual"]
    rows = [r for r in rows if r["how"] != "manual"]
    serial = a.serial or ""
    st = state()
    mine = st.setdefault(serial, {})
    adopt(serial, allrows, mine)
    save_state(st)
    # the order: the big prepared ones first, then one call for the private copies
    jobs = [r for r in rows if r["how"] in ("switch", "mp4", "jak", "extra")]
    rom_rows = [r for r in rows if r["how"] == "rom"]
    total = len(jobs) + len(rom_rows) + 1
    marker = SyncMarker(serial)
    marker.start(len(jobs) + len(rom_rows))
    n = 0
    failed = []
    jak_support = []

    def fresh(r):
        k = mine.get(r["key"])
        ok = bool(k) and k["size"] == r["size"] and k["mtime"] == r["mtime"] and not a.force and r["key"] not in set((a.redo or "").split(","))
        lk = prep_extra.lib_key(r["core"], r["file"])
        if ok and lk in prep_extra.LIB_CORES:       # its game library is made for one engine id: a new app build means building it again
            ok = k.get("lib") == prep_extra.engine_id(lk)
        return ok

    def update_list(final=False):
        """The device's game list, rewritten from what is on the device now: after every finished game, so a sync that is stopped halfway
        still leaves the games that are complete listed (and playable)."""
        files = WORK / "library-files.json"
        listed = [r for r in selected if r["how"] == "manual" or (r["key"] in mine and r["title"] not in failed)]
        files.write_text(json.dumps([r["file"] for r in listed]))
        have = [r["core"] for r in listed if r["how"] in ("switch", "mp4", "jak", "extra", "manual")]
        return builder(serial, "library", "--roms", roms, "--existing-data", ",".join(sorted(set(have))), "--files-from", files, *([] if final else ["--quiet"]))

    def mark(r):
        mine[r["key"]] = dict(size=r["size"], mtime=r["mtime"])
        lk = prep_extra.lib_key(r["core"], r["file"])
        if lk in prep_extra.LIB_CORES:
            mine[r["key"]]["lib"] = prep_extra.engine_id(lk)
        save_state(st)
        update_list()          # one game at a time: this one is on the device and in its list before the next one starts

    # the games already on the device are reported at once, so the app can mark them before the long jobs start
    already = {r["key"] for r in jobs + rom_rows if fresh(r)}
    for r in jobs + rom_rows:
        if r["key"] in already:
            out(f"@@job {r['key']} skipped already copied")

    for r in jobs:
        n += 1
        out(f"@@progress {n - 1} {total}")
        if r["key"] in already:
            continue
        out(f"@@job {r['key']} start")
        marker.update(r["title"], n)
        out(f"== {r['title']} ==")
        core, k = r["core"], r["key"]
        ok = build_game(serial, r, a, roms)
        env = {"NEBULOS_LABEL": r["title"], "NEBULOS_STAGE": str(packages.stage(WORK, r))}
        if ok:
            push = {"switch": ["switch-push", core], "mp4": ["mp4-push"], "extra": ["extra-push", core], "jak": ["jak-push", k]}[r["how"]]
            ok = not builder(serial, *push, env_extra=env)
        if ok and r["how"] == "jak" and not jak_support:
            ok = not any([builder(serial, *s, env_extra=env) for s in (["extra-prepare", "--roms", roms, "jak"], ["extra-push", "jak"], ["extra-clean", "jak"])])
            jak_support.append(1)
        if ok:
            mark(r)
            out(f"@@job {k} done")
        else:
            failed.append(r["title"])
            out(f"@@job {k} failed")
    if rom_rows:
        for r in rom_rows:
            n += 1
            out(f"@@progress {n - 1} {total}")
            if r["key"] in already:
                continue
            out(f"@@job {r['key']} start")
            marker.update(r["title"], n)
            out(f"== {r['title']} ==")
            row_bad = not build_game(serial, r, a, roms)
            row_bad = row_bad or bool(builder(serial, "romcopy", "--roms", roms, "--file", r["file"], r["core"]))
            lk = prep_extra.lib_key(r["core"], r["file"])
            if lk in prep_extra.LIBRARIES and not row_bad:
                env = {"NEBULOS_LABEL": r["title"], "NEBULOS_STAGE": str(packages.stage(WORK, r))}
                row_bad = bool(builder(serial, "extra-push", lk, env_extra=env))
            if row_bad:
                failed.append(r["title"])
                out(f"@@job {r['key']} failed")
            else:
                mark(r)
                out(f"@@job {r['key']} done")
        native = [r["core"] for r in rom_rows if r["core"] in GAMECODE and r["key"] not in already]
        if native:
            out("== 3DS games: libraries built on this Mac ==")
            if builder(serial, "gamecode-push", *native):
                failed.append("3DS game libraries")
    if a.only is not None:
        # sync: a game the device has but the choice no longer holds goes off the device (its saves stay)
        keep = {r["key"] for r in selected}
        gone = [r for r in known_rows() if r["key"] in mine and r["key"] not in keep and r["how"] != "manual"]
        for r in gone:
            out(f"@@job {r['key']} start")
            marker.update(r["title"], n)
            out(f"== taking {r['title']} off the device ==")
            core = r["key"] if r["how"] == "jak" else r["core"]
            if builder(serial, "remove", "--how", r["how"], "--core", core, "--file", r["file"]):
                failed.append(r["title"])
                out(f"@@job {r['key']} failed")
            else:
                mine.pop(r["key"], None)
                save_state(st)
                update_list()
                out(f"@@job {r['key']} done removed")
    n += 1
    out(f"@@progress {n - 1} {total}")
    out("== game list ==")
    # the list once more at the end: the chosen games whose data is on the device (copied now or before), and the chosen ones the builder does not copy
    save_state(st)
    if update_list(final=True):
        failed.append("game list")
    out(f"@@progress {total} {total}")
    for r in skipped_manual:
        out(f"note: {r['title']} is listed, but its data is not made by this app yet; it stays as it is on the device")
    if failed:
        push_boxart(serial, a.boxart)       # (the games that did finish still get their art)
        out("not finished: " + ", ".join(failed))
        sys.exit(1)
    push_boxart(serial, a.boxart)
    out("everything is on the device")


def cmd_list(a):
    """Rewrites the device's game list from what the builder has copied (repair: a sync stopped before it wrote the list)."""
    serial = a.serial or ""
    allrows = plan(a.roms, a.keys)
    mine = state().get(serial, {})
    code, text, _ = adb(serial, "shell", f"cat /storage/emulated/0/Android/data/{PACKAGE}/files/nebulos-library.json")
    try:
        was = {g["file"] for g in json.loads(text)["games"]}
    except (ValueError, KeyError):
        was = set()
    listed = [r for r in allrows if r["found"] and r["supported"] and ((r["key"] in mine and r["how"] != "manual") or (r["how"] == "manual" and r["file"] in was))]
    files = WORK / "library-files.json"
    files.write_text(json.dumps([r["file"] for r in listed]))
    have = [r["core"] for r in listed if r["how"] in ("switch", "mp4", "jak", "extra", "manual")]
    sys.exit(builder(serial, "library", "--roms", str(VIEW), "--existing-data", ",".join(sorted(set(have))), "--files-from", files))


def main():
    global PACKAGE
    p = argparse.ArgumentParser()
    p.add_argument("--package", default=PACKAGE)
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("devices").set_defaults(f=cmd_devices)
    sub.add_parser("connection").set_defaults(f=cmd_connection)
    s = sub.add_parser("update"); s.add_argument("--serial"); s.add_argument("--apk", required=True); s.set_defaults(f=cmd_update)
    s = sub.add_parser("wireless"); s.add_argument("--serial"); s.add_argument("--ssid", default=""); s.set_defaults(f=cmd_wireless)
    s = sub.add_parser("scan"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.add_argument("--serial"); s.set_defaults(f=cmd_scan)
    s = sub.add_parser("app"); s.add_argument("--serial"); s.add_argument("--apk", required=True); s.set_defaults(f=cmd_app)
    s = sub.add_parser("install"); s.add_argument("--apk", required=True); s.add_argument("--serial"); s.add_argument("--fresh", action="store_true"); s.set_defaults(f=cmd_install)
    s = sub.add_parser("list"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.add_argument("--serial"); s.set_defaults(f=cmd_list)
    s = sub.add_parser("packages"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.add_argument("--serial"); s.set_defaults(f=cmd_packages)
    s = sub.add_parser("build"); s.add_argument("--roms", required=True); s.add_argument("--keys"); s.set_defaults(f=cmd_build)
    s = sub.add_parser("sync")
    s.add_argument("--roms", required=True); s.add_argument("--keys"); s.add_argument("--apk", required=True); s.add_argument("--serial")
    s.add_argument("--boxart", help="folder with the small box art to copy to the device"); s.add_argument("--packages", help="comma-separated collection ids: the device gets exactly these"); s.add_argument("--force", action="store_true"); s.add_argument("--redo", help="comma-separated keys to copy again"); s.add_argument("--only"); s.set_defaults(f=cmd_sync)
    for sp in sub.choices.values():
        sp.add_argument("--storage", choices=["auto", "card", "internal"], default="auto")
    a = p.parse_args()
    PACKAGE = a.package
    global STORAGE_MODE
    STORAGE_MODE = a.storage
    a.f(a)


if __name__ == "__main__":
    main()
