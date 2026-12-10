#!/usr/bin/env python3
"""Makes one game's box-art card in the house style set with Ocarina of Time (2026-12-10): a square crop of the background art, the game's logo
centred on it, a dark halo and a drop shadow behind the logo so it stands out.

  python3 tools/make_card.py "The Legend of Zelda - Ocarina of Time" background.avif logo.avif [--anchor-y 1.0] [--anchor-x 0.5] [--zoom 1.0] [--light] [--inset 0] [--logo-dy 0] [--no-push]

The first argument is the game's file name without the extension (the name the art files use: `<name>.jpg`). Background and logo may be PNG, JPEG or
AVIF (AVIF goes through macOS `sips`). The logo should have a transparent background.

THE RECIPE (docs: nebulos/docs/box-art-cards.md)
  * Background: the largest square that fits (side = the shorter side), full width of a tall image. Which part is kept: --anchor-y (0 = top, 1 = bottom;
    default 1.0, which suits tall key art with the character low) and --anchor-x (0 = left, 1 = right; default 0.5) for wide images.
    --zoom crops in closer: the square is that fraction of the shorter side (default 1 = the whole width). Pick it so the
    subject sits in the middle of the square.
  * Logo: 92 % of the card width, centred both ways (the logo's own bounding box, as supplied), aspect ratio kept.
  * Halo: the logo's alpha grown by 13/915 of the card, blurred 18/654 of the card, black at 75 %.  Shadow: the logo's alpha moved right 5/654 and down
    8/654 of the card, blurred 5/654, black at 95 %.  (The two numbers differ because the recipe was tuned on a 654 px card, then reused at 915 px with
    the same proportions.)
  * Output: master PNG at the background's size (kept in boxart-square/<name>.master.png), 360x360 JPEG (quality 92) for the `square` and `square_clean`
    folders, 180x180 JPEG for the plain cover folder.  Written into the Accreator app's boxart folders and the repo's copies, then pushed to the Nova
    (unless --no-push), and the launcher is sent Home so it reloads the art.
Needs Pillow: run it with /Users/ry/Desktop/claude/longshot-venv/bin/python3 (the system Python has none).
The art is publisher artwork: output is never committed (see app/.gitignore)."""
import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageChops, ImageFilter

REPO = Path(__file__).resolve().parents[2]            # .../nebulos
ACCREATOR = Path("/Users/ry/Desktop/Accreator.app/Contents/Resources/boxart")
REPO_BOXARTS = [REPO / "mac-builder/app/Accreator.app/Contents/Resources/boxart", REPO / "mac-builder/app/boxart"]
ADB = Path.home() / "Library/Android/sdk/platform-tools/adb"
SERIAL = "ced121b5"
DEVICE_DIR = "/sdcard/Android/data/com.noryan.nebulos/files/boxart"

LOGO_WIDTH = 0.92
HALO_GROW, HALO_BLUR, HALO_OPACITY = 13 / 915, 18 / 654, 0.75
SHADOW_DX, SHADOW_DY, SHADOW_BLUR, SHADOW_OPACITY = 5 / 654, 8 / 654, 5 / 654, 0.95


def load(path):
    p = Path(path).expanduser()
    if p.suffix.lower() == ".avif":
        tmp = Path(tempfile.mkdtemp()) / "x.png"
        subprocess.run(["sips", "-s", "format", "png", str(p), "--out", str(tmp)], check=True, capture_output=True)
        p = tmp
    return Image.open(p).convert("RGBA")


def build(bg, logo, ax, ay, zoom=1.0, light=False, inset=0, dy=0.0):
    if inset:
        bg = bg.crop((inset, inset, bg.width - inset, bg.height - inset))
    side = round(min(bg.size) * zoom)
    x0 = round((bg.width - side) * ax)
    y0 = round((bg.height - side) * ay)
    card = bg.crop((x0, y0, x0 + side, y0 + side))
    S = side
    w = int(S * LOGO_WIDTH)
    h = round(logo.height * w / logo.width)
    logo = logo.resize((w, h), Image.LANCZOS)
    x, y = (S - w) // 2, (S - h) // 2 + round(S * dy)   # dy: lower (+) or raise (-) the logo, as a fraction of the card
    alpha = Image.new("L", (S, S), 0)
    alpha.paste(logo.getchannel("A"), (x, y))
    grow = max(1, round(S * HALO_GROW)) | 1                       # MaxFilter wants an odd size
    halo = alpha.filter(ImageFilter.MaxFilter(grow)).filter(ImageFilter.GaussianBlur(S * HALO_BLUR)).point(lambda v: int(v * HALO_OPACITY))
    shadow = ImageChops.offset(alpha, round(S * SHADOW_DX), round(S * SHADOW_DY)).filter(ImageFilter.GaussianBlur(S * SHADOW_BLUR)).point(lambda v: int(v * SHADOW_OPACITY))
    black = Image.new("RGBA", (S, S), (255, 255, 255, 255) if light else (0, 0, 0, 255))   # light = white halo and shadow, for dark logos
    for m in (halo, shadow):
        layer = black.copy()
        layer.putalpha(m)
        card.alpha_composite(layer)
    card.alpha_composite(logo, (x, y))
    return card.convert("RGB")


def adb(*a):
    return subprocess.run([str(ADB), "-s", SERIAL, *a], capture_output=True, text=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name", help="game file name without extension, e.g. 'The Legend of Zelda - Ocarina of Time'")
    ap.add_argument("background")
    ap.add_argument("logo")
    ap.add_argument("--anchor-x", type=float, default=0.5)
    ap.add_argument("--anchor-y", type=float, default=1.0)
    ap.add_argument("--zoom", type=float, default=1.0, help="crop in: the square is this fraction of the shorter side (0.75 = closer in); default 1")
    ap.add_argument("--light", action="store_true", help="white halo and shadow instead of black (for logos with dark lettering)")
    ap.add_argument("--inset", type=int, default=0, help="pixels to trim off every edge of the background first (a poster's white border)")
    ap.add_argument("--logo-dy", type=float, default=0.0, help="move the logo down (+) or up (-) by this fraction of the card, for logos whose main word sits off-centre")
    ap.add_argument("--no-push", action="store_true", help="do not copy to the Nova")
    ap.add_argument("--preview", help="write only the master PNG here and stop (nothing installed)")
    a = ap.parse_args()

    card = build(load(a.background), load(a.logo), a.anchor_x, a.anchor_y, a.zoom, a.light, a.inset, a.logo_dy)
    if a.preview:
        card.save(a.preview)
        print("preview:", a.preview, card.size)
        return
    master = REPO / "boxart-square" / f"{a.name}.master.png"
    master.parent.mkdir(exist_ok=True)
    card.save(master)
    tmp = Path(tempfile.mkdtemp())
    sq, cov = tmp / "sq.jpg", tmp / "cov.jpg"
    card.resize((360, 360), Image.LANCZOS).save(sq, quality=92)
    card.resize((180, 180), Image.LANCZOS).save(cov, quality=92)
    fn = f"{a.name}.jpg"
    for root in [ACCREATOR] + REPO_BOXARTS:
        if not root.is_dir():
            continue
        shutil.copy(cov, root / fn)
        for sub in ("square", "square_clean"):
            if (root / sub).is_dir():
                shutil.copy(sq, root / sub / fn)
    for d, src in (("sq1", sq), ("src", cov)):
        if (REPO / "boxart-square" / d).is_dir():
            shutil.copy(src, REPO / "boxart-square" / d / fn)
    print("installed:", fn, "master", master)
    if not a.no_push:
        if adb("get-state").stdout.strip() != "device":
            print("Nova not connected: copy skipped (the next Accreator sync carries the art)")
            return
        busy = adb("shell", "pidof", "com.noryan.nebulos:longshot").stdout.strip()
        adb("push", str(cov), f"{DEVICE_DIR}/{fn}")
        adb("push", str(sq), f"{DEVICE_DIR}/square/{fn}")
        adb("push", str(sq), f"{DEVICE_DIR}/square_clean/{fn}")
        adb("shell", "input", "keyevent", "KEYCODE_HOME")      # the launcher reloads its art when it comes back to the front
        print("pushed to the Nova" + (" (a game is running: its card shows after it closes)" if busy else ""))


if __name__ == "__main__":
    sys.exit(main())
