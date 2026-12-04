#!/usr/bin/env python3
"""Fetches the small box art for the games Accreator knows (Box Art view) from the libretro-thumbnails collection
(github.com/libretro-thumbnails, Named_Boxarts) and writes them as small JPEGs into ../app/boxart/<game file name>.jpg.
The Mac app bundles that folder (build_app.sh). The art is the publishers' copyrighted artwork: the folder is git-ignored and is never committed.
Nintendo Switch games have no art in that collection; their tiles show the game's name.
Usage: python3 tools/fetch_boxart.py [workdir]   (workdir caches the file lists and downloads; default: ../../nebulos-mac-builder-work/boxart)
"""
import json, os, re, subprocess, sys, urllib.parse, urllib.request, difflib
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import games
WORK = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE.parent.parent.parent / "nebulos-mac-builder-work" / "boxart"
WORK.mkdir(parents=True, exist_ok=True)
os.chdir(WORK)
OUTDIR = HERE.parent / "app" / "boxart"
REPOS = {"GB": "Nintendo_-_Game_Boy", "GBC": "Nintendo_-_Game_Boy_Color", "GBA": "Nintendo_-_Game_Boy_Advance", "N64": "Nintendo_-_Nintendo_64",
 "NES": "Nintendo_-_Nintendo_Entertainment_System", "SNES": "Nintendo_-_Super_Nintendo_Entertainment_System", "NDS": "Nintendo_-_Nintendo_DS",
 "N3DS": "Nintendo_-_Nintendo_3DS", "WII": "Nintendo_-_Wii", "GAMECUBE": "Nintendo_-_GameCube", "PS2": "Sony_-_PlayStation_2", "WIIU": "Nintendo_-_Wii_U"}


def api(url):
    req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
    return json.load(urllib.request.urlopen(req, timeout=90))


def file_list(k):
    """The names in a system's Named_Boxarts folder (cached)."""
    cache = Path(f"tree-{k}.json")
    if cache.is_file():
        return json.loads(cache.read_text())
    repo = REPOS[k]
    root = api(f"https://api.github.com/repos/libretro-thumbnails/{repo}/git/trees/master")
    sha = next(t["sha"] for t in root["tree"] if t["path"] == "Named_Boxarts")
    names = ["Named_Boxarts/" + t["path"] for t in api(f"https://api.github.com/repos/libretro-thumbnails/{repo}/git/trees/{sha}")["tree"] if t["path"].endswith(".png")]
    cache.write_text(json.dumps(names))
    return names


SYS = set(REPOS)
trees = {k: file_list(k) for k in SYS}

def base(n):
    n = n.split("/")[-1][:-4]
    return re.sub(r"\s*\([^)]*\)", "", n).strip()
BAD = ["Demo", "Beta", "Proto", "Virtual Console", "Switch Online", "Classic Mini", "Taikenban", "Sample", "Unl"]
def region_rank(n):
    pen = 20 if any(f"({'' if False else ''}" in n and b in n for b in BAD) else 0
    return pen + region_rank0(n)
def region_rank0(n):
    tag = n.split("/")[-1]
    for i, r in enumerate(["USA", "World", "Europe", "Japan"]):
        if r in tag: return i
    return 9
def norm(s):
    s = s.lower().replace("&", "and")
    s = re.sub(r"[^a-z0-9 ]", " ", s)
    s = re.sub(r"\b(the|version|edition)\b", " ", s)
    return re.sub(r"\s+", " ", s).strip()
def variants(t):
    v = {t}
    if t.startswith("The "): v.add(t[4:])
    m = re.match(r"^The (Legend of Zelda)(.*)$", t)
    if m: v.add(f"{m.group(1)}, The{m.group(2)}")
    return v
alias = {  # no-intro / redump names that differ from ours
 "Dark Chronicle": ["Dark Chronicle", "Dark Cloud 2"],
 "Jak II": ["Jak II", "Jak II - Renegade"],
 "Metroid - Super Metroid": ["Super Metroid"],
 "Pokemon - Yellow Version - Special Pikachu Edition": ["Pokemon - Yellow Version - Special Pikachu Edition", "Pokemon - Yellow Version"],
 "Super Mario Bros 3": ["Super Mario Bros. 3"],
 "Super Mario Bros": ["Super Mario Bros."],
 "Super Smash Bros": ["Super Smash Bros."],
 "ICO": ["ICO"],
}
out = {}
for name, (system, core, kind) in sorted(games.GAMES.items()):
    if system not in SYS: continue
    t = games.title_of(name)
    cands = trees[system]
    wantn = set()
    exact = []
    for a in alias.get(t, [t]):          # the first name that has any exact match wins
        wn = {norm(w) for w in variants(a)}
        exact = [c for c in cands if norm(base(c)) in wn]
        wantn |= wn
        if exact: break
    if exact:
        pick = sorted(exact, key=lambda c: (region_rank(c), len(c)))[0]; how = "exact"
    else:
        scored = sorted(((max(difflib.SequenceMatcher(None, norm(base(c)), w).ratio() for w in wantn), c) for c in cands), reverse=True)[:3]
        pick = scored[0][1] if scored and scored[0][0] > 0.82 else None; how = f"fuzzy {scored[0][0]:.2f}" if scored else "none"
        if not pick: out[name] = None; print("MISS", system, t, "| best:", [s[1] for s in scored]); continue
    out[name] = (system, pick); print(how.ljust(11), system.ljust(8), t, "->", pick.split("/")[-1])
Path("matches.json").write_text(json.dumps(out, indent=1))
print(sum(1 for v in out.values() if v), "of", len(out))


total = 0; failed = []
OUTDIR.mkdir(parents=True, exist_ok=True); Path("dl").mkdir(exist_ok=True)
for name, v in sorted(out.items()):
    if not v: continue
    system, path = v
    url = f"https://raw.githubusercontent.com/libretro-thumbnails/{REPOS[system]}/master/" + urllib.parse.quote(path)
    png = Path("dl") / (name.rsplit(".", 1)[0] + ".png")
    try:
        if not png.is_file():
            png.write_bytes(urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "curl/8"}), timeout=60).read())
        total += png.stat().st_size
        jpg = OUTDIR / (name.rsplit(".", 1)[0] + ".jpg")
        r = subprocess.run(["sips", "-s", "format", "jpeg", "-s", "formatOptions", "70", "--resampleWidth", "180", str(png), "--out", str(jpg)], capture_output=True, text=True)
        if r.returncode: failed.append((name, r.stderr[:80]))
    except Exception as e:
        failed.append((name, str(e)[:80]))
print("art in", OUTDIR, "-", len(list(OUTDIR.glob("*.jpg"))), "images; failed:", failed)
