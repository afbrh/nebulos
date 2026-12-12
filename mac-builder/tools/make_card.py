#!/usr/bin/env python3
"""Makes one game's box-art card in the house style set with Ocarina of Time (2026-12-10): a square crop of the background art, the game's logo
centred on it, a dark halo and a drop shadow behind the logo so it stands out.

  python3 tools/make_card.py "The Legend of Zelda - Ocarina of Time" background.avif logo.avif [--anchor-y 1.0] [--anchor-x 0.5] [--zoom 1.0] [--light] [--inset 0] [--logo-dy 0] [--logo-scale 1.0] [--final-zoom 1.0 --final-cx 0.5 --final-cy 0.5] [--flat] [--no-push]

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
  * Depth layers (the Depth view, 2026-12-10): the same run also writes the art alone (boxart-square/depth/depth_bg/<name>.jpg, 400 px) and the logo with its
    halo and shadow on transparent (depth_fg/<name>.png), and pushes them to the Nova's boxart/depth_bg and boxart/depth_fg.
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


def build(bg, logo, ax, ay, zoom=1.0, light=False, inset=0, dy=0.0, scale=1.0, fzoom=1.0, fcx=0.5, fcy=0.5, flat=False, light_below=None):
    if inset:
        bg = bg.crop((inset, inset, bg.width - inset, bg.height - inset))
    side = round(min(bg.size) * zoom)
    x0 = round((bg.width - side) * ax)
    y0 = round((bg.height - side) * ay)
    card = bg.crop((x0, y0, x0 + side, y0 + side))
    S = side
    w = int(S * LOGO_WIDTH * scale)
    h = round(logo.height * w / logo.width)
    logo = logo.resize((w, h), Image.LANCZOS)
    x, y = (S - w) // 2, (S - h) // 2 + round(S * dy)   # dy: lower (+) or raise (-) the logo, as a fraction of the card
    alpha = Image.new("L", (S, S), 0)
    alpha.paste(logo.getchannel("A"), (x, y))
    grow = max(1, round(S * HALO_GROW)) | 1                       # MaxFilter wants an odd size
    dark, white = (0, 0, 0, 255), (255, 255, 255, 255)
    main_color = white if light else dark                          # light = white halo and shadow, for dark logos
    parts = [(alpha, main_color)]
    if light_below is not None:      # the lower part of the logo gets the other colour (white if the rest is black, and the other way round): e.g. a logo whose top words are light and bottom word is black
        cut = y + round(h * light_below)
        upper = alpha.copy(); upper.paste(0, (0, cut, S, S))
        lower = alpha.copy(); lower.paste(0, (0, 0, S, cut))
        parts = [(upper, main_color), (lower, dark if light else white)]
    fg = Image.new("RGBA", (S, S), (0, 0, 0, 0))      # the logo with its halo and shadow on a transparent square (the depth view's front layer)
    if not flat:
        for part, color in parts:
            halo = part.filter(ImageFilter.MaxFilter(grow)).filter(ImageFilter.GaussianBlur(S * HALO_BLUR)).point(lambda v: int(v * HALO_OPACITY))
            shadow = ImageChops.offset(part, round(S * SHADOW_DX), round(S * SHADOW_DY)).filter(ImageFilter.GaussianBlur(S * SHADOW_BLUR)).point(lambda v: int(v * SHADOW_OPACITY))
            for m in (halo, shadow):
                layer = Image.new("RGBA", (S, S), color)
                layer.putalpha(m)
                fg.alpha_composite(layer)
    fg.alpha_composite(logo, (x, y))
    back = card.copy()                                 # the art alone (the depth view's back layer)
    card.alpha_composite(fg)
    card = card.convert("RGB")
    back = back.convert("RGB")
    if fzoom > 1:   # zoom the finished card (art and logo together) in about the point (fcx, fcy), keeping the size
        c = round(S / fzoom)
        x1 = min(max(round(S * fcx - c / 2), 0), S - c)
        y1 = min(max(round(S * fcy - c / 2), 0), S - c)
        card = card.crop((x1, y1, x1 + c, y1 + c)).resize((S, S), Image.LANCZOS)
        back = back.crop((x1, y1, x1 + c, y1 + c)).resize((S, S), Image.LANCZOS)
        fg = fg.crop((x1, y1, x1 + c, y1 + c)).resize((S, S), Image.LANCZOS)
    return card, back, fg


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
    ap.add_argument("--light-below", type=float, default=None, help="from this fraction of the logo's height down, the halo and shadow take the other colour (white if the rest is black, black if --light)")
    ap.add_argument("--inset", type=int, default=0, help="pixels to trim off every edge of the background first (a poster's white border)")
    ap.add_argument("--logo-scale", type=float, default=1.0, help="make the logo larger (>1) or smaller (<1) than the standard 92% width; default 1")
    ap.add_argument("--final-zoom", type=float, default=1.0, help="zoom the finished card (art and logo together) in by this factor, about --final-cx/--final-cy (fractions of the card, default the centre)")
    ap.add_argument("--final-cx", type=float, default=0.5)
    ap.add_argument("--final-cy", type=float, default=0.5)
    ap.add_argument("--flat", action="store_true", help="no halo and no drop shadow (for logos that bring their own glow)")
    ap.add_argument("--logo-dy", type=float, default=0.0, help="move the logo down (+) or up (-) by this fraction of the card, for logos whose main word sits off-centre")
    ap.add_argument("--no-push", action="store_true", help="do not copy to the Nova")
    ap.add_argument("--preview", help="write only the master PNG here and stop (nothing installed)")
    a = ap.parse_args()

    card, back, fg = build(load(a.background), load(a.logo), a.anchor_x, a.anchor_y, a.zoom, a.light, a.inset, a.logo_dy, a.logo_scale, a.final_zoom, a.final_cx, a.final_cy, a.flat, a.light_below)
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
    # The depth view's two layers (the art alone, 400 px JPEG; the logo with its halo and shadow, 400 px PNG), same file name as the card.
    depth = REPO / "boxart-square" / "depth"
    (depth / "depth_bg").mkdir(parents=True, exist_ok=True)
    (depth / "depth_fg").mkdir(parents=True, exist_ok=True)
    bgf, fgf = depth / "depth_bg" / fn, depth / "depth_fg" / f"{a.name}.png"
    back.resize((400, 400), Image.LANCZOS).save(bgf, quality=92)
    fg.resize((400, 400), Image.LANCZOS).save(fgf)
    print("installed:", fn, "master", master)
    if not a.no_push:
        if adb("get-state").stdout.strip() != "device":
            print("Nova not connected: copy skipped (the next Accreator sync carries the art)")
            return
        busy = adb("shell", "pidof", "com.noryan.nebulos:longshot").stdout.strip()
        adb("push", str(cov), f"{DEVICE_DIR}/{fn}")
        adb("push", str(sq), f"{DEVICE_DIR}/square/{fn}")
        adb("push", str(sq), f"{DEVICE_DIR}/square_clean/{fn}")
        adb("shell", "mkdir", "-p", f"{DEVICE_DIR}/depth_bg", f"{DEVICE_DIR}/depth_fg")
        adb("push", str(bgf), f"{DEVICE_DIR}/depth_bg/{fn}")
        adb("push", str(fgf), f"{DEVICE_DIR}/depth_fg/{a.name}.png")
        adb("shell", "input", "keyevent", "KEYCODE_HOME")      # the launcher reloads its art when it comes back to the front
        print("pushed to the Nova" + (" (a game is running: its card shows after it closes)" if busy else ""))


if __name__ == "__main__":
    sys.exit(main())
