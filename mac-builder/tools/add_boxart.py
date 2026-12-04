#!/usr/bin/env python3
"""Adds box art you supply to the Box Art view: python3 tools/add_boxart.py <folder with images> [--out DIR]
Each image is matched to a game by its file name (it only has to be close to the game's name: "odyssey.png", "Super Mario Odyssey box.jpg"),
shrunk to a 180-pixel-wide JPEG and written to app/boxart/<game file name>.jpg. Rebuild Accreator (app/build_app.sh) to bundle them.
The art folder is git-ignored: supplied art stays on this Mac."""
import argparse, difflib, re, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import games

ap = argparse.ArgumentParser()
ap.add_argument("folder")
ap.add_argument("--out", default=str(HERE.parent / "app" / "boxart"))
ap.add_argument("--inset", type=int, default=2, help="with --trim: pixels to cut beyond the detected case border")
ap.add_argument("--trim", action="store_true", help="first cut the white margin and the clear-plastic case border off each image (tools/trim_case.swift)")
a = ap.parse_args()
out = Path(a.out); out.mkdir(parents=True, exist_ok=True)


def norm(s):
    s = s.lower().replace("&", " and ").replace("+", " ")
    s = re.sub(r"\b(box|boxart|art|cover|front|nintendo|switch|hd|remastered|deluxe|us|usa|eu|jpg|png|the|version|edition)\b", " ", s)
    s = re.sub(r"[^a-z0-9]+", " ", s)
    return re.sub(r"\s+", " ", s).strip()


by_stem = {}
for name in games.GAMES:
    by_stem.setdefault(name.rsplit(".", 1)[0], name)
titles = {stem: norm(games.title_of(n)) for stem, n in by_stem.items()}
extra = {"Metroid Prime": ["prime remastered", "metroid prime remastered"], "The Legend of Zelda - Skyward Sword": ["skyward sword hd", "skyward sword"],
         "Pokemon Shield": ["pokemon shield", "shield"], "The Legend of Zelda - Tears of the Kingdom": ["totk", "tears of the kingdom"],
         "The Legend of Zelda - Breath of the Wild": ["botw", "breath of the wild"], "The Legend of Zelda - Echoes of Wisdom": ["eow", "echoes of wisdom"],
         "The Legend of Zelda - Link's Awakening": ["links awakening", "link s awakening"], "New Super Mario Bros. U Deluxe": ["nsmbu", "nsmbud", "new super mario bros u"],
         "Metroid - Dread": ["dread"], "Super Mario Bros Wonder": ["wonder"], "Metroid Prime 4 - Beyond": ["prime 4", "beyond"], "Super Mario 3D World + Bowser's Fury": ["3d world", "bowsers fury", "bowser s fury"]}
for stem, alts in extra.items():
    titles[stem + "|alts"] = " ".join(norm(x) for x in alts)

done, unmatched = [], []
for img in sorted(Path(a.folder).iterdir()):
    if img.suffix.lower() not in (".png", ".jpg", ".jpeg", ".webp", ".heic", ".avif", ".tif", ".tiff", ".bmp", ".gif"):
        continue
    f = norm(img.stem)
    scored = []
    if img.stem in by_stem:             # a file named exactly like the game wins over any fuzzy match
        scored.append((2.0, img.stem))
    else:
        for stem, t in titles.items():
            if stem.endswith("|alts"):
                continue
            cand = [t] + ([titles[stem + "|alts"]] if stem + "|alts" in titles else [])
            r = max(max(difflib.SequenceMatcher(None, f, c).ratio(), 1.0 if f and (f in c or c in f) and len(f) > 3 else 0) for c in cand)
            scored.append((r, stem))
    scored.sort(reverse=True)
    best = scored[0]
    if best[0] < 0.6:
        unmatched.append(img.name); continue
    dst = out / f"{best[1]}.jpg"
    srcimg = img
    if a.trim:
        srcimg = Path("/tmp") / f"trim-{img.stem}.png"
        t = subprocess.run(["swift", str(HERE / "trim_case.swift"), str(img), str(srcimg), str(a.inset)], capture_output=True, text=True)
        if t.returncode: srcimg = img
    r = subprocess.run(["sips", "-s", "format", "jpeg", "-s", "formatOptions", "70", "--resampleWidth", "180", str(srcimg), "--out", str(dst)], capture_output=True, text=True)
    if r.returncode:
        unmatched.append(img.name + " (could not read)"); continue
    w = subprocess.run(["sips", "-g", "pixelWidth", "-g", "pixelHeight", str(dst)], capture_output=True, text=True).stdout
    wh = [int(x) for x in re.findall(r"pixel(?:Width|Height): (\d+)", w)]
    note = "  (wide image: it will sit in the middle of the tile)" if len(wh) == 2 and wh[0] > wh[1] * 1.1 else ""
    done.append(f"{img.name}  ->  {best[1]}{note}" + ("" if best[0] >= 0.8 else f"   (match {best[0]:.2f}: check)"))
print("\n".join(done) or "nothing matched")
if unmatched:
    print("\nnot matched to a game:", ", ".join(unmatched))
