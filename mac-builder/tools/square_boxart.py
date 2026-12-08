#!/usr/bin/env python3
"""Makes the Square view's art: every cover redrawn to a 360x360 square that keeps the title and the system marking (the PlayStation 2 / Wii bar,
the Game Boy spine, the 3DS side strip) inside the square.  Reads the originals fetch_boxart.py downloaded (dl/*.png), writes <out>/<game>.jpg.
--clean makes the other variant (Settings > VIEW > CLEAN): the same squares with the system marking left off.
Three recipes, by cover shape:
  keep      already square (Game Boy / GBA cartridges-in-box): just resized.
  window    tall covers (PS2, Wii, GameCube, Wii U, NES): the top bar (PS2 / Wii / Wii U) stays on top, and the rest is cropped to the part that holds the title.
            WINDOW[game] = where that part sits, 0 = top ... 1 = bottom.
  extend    wide covers (N64, SNES, 3DS, DS): the whole cover is kept, and the square's spare top / bottom (or sides) is filled from the cover's own
            edges (a blurred, feathered continuation), so nothing is cut off.
Usage: python3 tools/square_boxart.py [--clean] <dl folder> <out folder> [<app/boxart: small supplied covers for the games with no original>]
The art is publisher artwork: output is never committed (see app/.gitignore)."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

S = 360
# tall covers: (header bar kind, window position 0..1)
WINDOW = {
    "Dark Chronicle": ("black", 0.60), "Dark Cloud": ("black", 0.0), "God of War": ("black", 0.0), "ICO": ("black", 0.0),
    "Jak 3": ("black", 0.0), "Jak II": ("black", 0.1), "Jak and Daxter The Precursor Legacy": ("black", 0.05),
    "Shadow of the Colossus": ("black", 0.1), "Sly 2 - Band of Thieves": ("black", 0.5), "Sly 3 - Honor Among Thieves": ("black", 0.0),
    "Sly Cooper and the Thievius Raccoonus": ("black", 0.2),
    "Metroid - Other M": (None, 1.0), "Metroid Prime 3 - Corruption": (None, 1.0), "Metroid Prime Trilogy": (None, 0.0),
    "Super Mario Galaxy 2": (None, 0.0), "Super Mario Galaxy": (None, 0.0),
    "Metroid Prime 2 - Echoes": (None, 1.0), "Super Smash Bros Melee": (None, 0.0), "The Legend of Zelda - Twilight Princess": (None, 0.0),
    "The Legend of Zelda - The Wind Waker": ("blue", 1.0), "The Legend of Zelda - Twilight Princess (GameCube)": (None, 0.0),
    "The Legend of Zelda - Twilight Princess": ("blue", 1.0),
    # Switch covers (supplied images): the red Switch tab, top-left, is copied back on when the window is cut from lower down
    "Metroid - Dread": ("switch", 1.0), "Metroid Prime": ("switch", 1.0), "Metroid Prime 4 - Beyond": ("switch", 1.0), "New Super Mario Bros. U Deluxe": ("switch", 0.5),
    "Pokemon Shield": ("switch", 1.0), "Super Mario 3D World + Bowser's Fury": ("switch", 0.5), "Super Mario Bros Wonder": ("switch", 1.0),
    "Super Mario Odyssey": ("switch", 1.0), "The Legend of Zelda - Breath of the Wild": ("switch", 1.0), "The Legend of Zelda - Echoes of Wisdom": ("switch", 1.0),
    "The Legend of Zelda - Tears of the Kingdom": ("switch", 1.0), "The Legend of Zelda - Skyward Sword": ("switch", 1.0),
    "The Legend of Zelda - Link's Awakening": ("switch", 0.2),
}
# Wii covers where the logo is a tab in the top-right corner: when the window is cut from lower down, the tab is copied back on
TAB = {"Metroid - Other M", "Metroid Prime 3 - Corruption"}
EXTEND_TALL = {"Super Mario Sunshine", "Metroid", "Super Mario Bros", "Super Mario Bros 3", "The Legend of Zelda", "The Legend of Zelda II - The Adventure of Link"}


BAR = {"black": 0.094, "white": 0.070, "blue": 0.080}   # the top bar's height as a share of the cover's height (PS2 / Wii / Wii U)


def header_rows(im, kind):
    return round(im.size[1] * BAR[kind]) if kind in BAR else 0


def resize(im, w, h): return im.resize((w, h), Image.LANCZOS)


def window(im, kind, pos, tab=False):
    w, h = im.size
    hb = header_rows(im, kind)
    body = im.crop((0, hb, w, h))
    take = w - hb                                   # window height so that bar + window is square
    y0 = int(round((body.size[1] - take) * pos))
    sq = Image.new("RGB", (w, w))
    if hb: sq.paste(im.crop((0, 0, w, hb)), (0, 0))
    sq.paste(body.crop((0, y0, w, y0 + take)), (0, hb))
    sq = resize(sq, S, S)
    if kind == "switch" and pos > 0:
        tw, th = round(w * 0.24), round(w * 0.24)
        sq.paste(resize(im.crop((0, 0, tw, th)), round(tw * S / w), round(th * S / w)), (0, 0))
    if tab:
        tw, th = round(w * 0.24), round(h * 0.075)
        sq.paste(resize(im.crop((w - tw, 0, w, th)), round(tw * S / w), round(th * S / w)), (S - round(tw * S / w), 0))
    return sq


def extend(im):
    w, h = im.size
    k = S / max(w, h)
    fw, fh = max(1, round(w * k)), max(1, round(h * k))
    fit = resize(im, fw, fh)
    # background: the cover scaled to fill the square, heavily blurred, then the sharp cover feathered over it
    kc = S / min(w, h)
    cover = resize(im, max(S, round(w * kc)), max(S, round(h * kc)))
    cx, cy = (cover.size[0] - S) // 2, (cover.size[1] - S) // 2
    bg = cover.crop((cx, cy, cx + S, cy + S)).filter(ImageFilter.GaussianBlur(14))
    ox, oy = (S - fw) // 2, (S - fh) // 2
    m = np.ones((fh, fw), dtype=np.float32)
    f = 18
    for i in range(f):
        v = (i + 1) / (f + 1)
        if oy > 0: m[i, :] = np.minimum(m[i, :], v); m[fh - 1 - i, :] = np.minimum(m[fh - 1 - i, :], v)
        if ox > 0: m[:, i] = np.minimum(m[:, i], v); m[:, fw - 1 - i] = np.minimum(m[:, fw - 1 - i], v)
    mask = Image.fromarray((m * 255).astype(np.uint8))
    bg.paste(fit, (ox, oy), mask)
    return bg


# ---- the "clean" variant: the same squares with the system marking left off (no PlayStation 2 / Wii bar, no GAME BOY spine, no 3DS strip, no Switch tab) ----
SPINE = {   # side the system strip is on, and how much of the width it takes
    **{n: ("left", 0.20) for n in ("Pokemon - Blue Version", "Pokemon - Red Version", "Pokemon - Yellow Version - Special Pikachu Edition",
                                    "Metroid - II Return of Samus", "Super Mario Land", "Super Mario Land 2 - 6 Golden Coins")},
    **{n: ("left", 0.20) for n in ("Pokemon - Gold Version", "Pokemon - Silver Version", "Pokemon - Crystal Version", "The Legend of Zelda - Link's Awakening DX",
                                    "The Legend of Zelda - Oracle of Ages", "The Legend of Zelda - Oracle of Seasons")},
    **{n: ("left", 0.20) for n in ("Pokemon - FireRed Version", "Pokemon - Ruby Version", "Pokemon - Emerald Version", "Metroid - Fusion", "Metroid - Zero Mission",
                                    "The Legend of Zelda - The Minish Cap")},
    **{n: ("right", 0.115) for n in ("The Legend of Zelda - A Link Between Worlds", "The Legend of Zelda - Majora's Mask 3D", "The Legend of Zelda - Ocarina of Time 3D",
                                     "Metroid - Samus Returns")},
    **{n: ("left", 0.17) for n in ("The Legend of Zelda - Phantom Hourglass", "The Legend of Zelda - Spirit Tracks")},
}
TOP_CUT = {"Metroid Prime 2 - Echoes": 0.09, "Super Smash Bros Melee": 0.09, "The Legend of Zelda - Twilight Princess (GameCube)": 0.09, "Super Mario Sunshine": 0.0,
           "Metroid - Other M": 0.0, "Metroid Prime 3 - Corruption": 0.0, "Metroid Prime Trilogy": 0.10, "Super Mario Galaxy 2": 0.10, "Super Mario Galaxy": 0.10}


# Hand-made changes for the clean variant, from the game-by-game review: name -> (x0, y0, side) of the square cut from the original, in its pixels
# (the cut may use `extend` when it runs past the edge of the cover).
CLEAN_BOX = {
    "ICO": (0, 72, 512),
    "Jak 3": (0, 72, 512),
    "Jak II": (0, 72, 512),
    "Jak and Daxter The Precursor Legacy": (0, 75, 512),
    "Shadow of the Colossus": (0, 82, 512),
    "Sly 2 - Band of Thieves": (0, 92, 512),    # all three heads and the title; the rating and Sony logo are below
    "Sly 3 - Honor Among Thieves": (20, 72, 456),   # punched in a little, same top edge
    "Sly Cooper and the Thievius Raccoonus": (0, 90, 512),
    "Metroid": (0, 22, 359),             # NES: full width, down to just under the Nintendo logo (no blurred sides)
    "Metroid Prime 2 - Echoes": (0, 144, 512),   # GameCube: from the helmet to the bottom of ECHOES (logo bar and rating/Nintendo corner outside)
    "Metroid Prime 3 - Corruption": (0, 156, 512),   # Wii: from the helmet to the bottom of CORRUPTION (Wii tab, rating and Nintendo logo outside)
    "Metroid Prime 4 - Beyond": (3, 73, 174),   # a plain crop from the helmet's lower half down to the bottom of BEYOND
    "Metroid Prime Trilogy": (0, 152, 512),   # title and the COLLECTORS EDITION banner; the Wii swoosh is above, the rating and Nintendo logo below
    "New Super Mario Bros. U Deluxe": (2, 42, 176),   # panned up so Mario's eyes are in; starts just under the Switch tab
    "Pokemon - Red Version": (106, 14, 404),
    "Pokemon - Yellow Version - Special Pikachu Edition": (106, 10, 400),
    "Pokemon - Gold Version": (118, 10, 374),
    "Pokemon - Silver Version": (118, 10, 374),
    "Pokemon - Crystal Version": (118, 6, 376),
    "Pokemon - FireRed Version": (120, 10, 364),   # GBA: stops above the Game Boy Advance Wireless Adapter badge in the corner
    "Pokemon - Ruby Version": (116, 12, 396),
    "Pokemon - Emerald Version": (126, 14, 386),   # GBA: spine outside; title, EMERALD VERSION and Rayquaza; the Get Connected badge and bottom row are below
    "Pokemon - Blue Version": (102, 14, 410),   # Game Boy: spine outside; POKEMON title and Blastoise; the version label and bottom row are below
    "Pokemon Shield": (1, 108, 178),         # a plain crop from the wings down to the bottom of SHIELD (Switch tab and Zamazenta's head are above)
    "Shadow of the Colossus": (0, 76, 512),   # below the PlayStation 2 bar; the NTSC box is painted out
    "Super Mario 3D World + Bowser's Fury": (1, 55, 178),   # down to the bottom of FURY (Mario's face is above)
    "Super Mario 64": (0, 0, 357),            # N64: the left square: castle, Mario and the whole title; the N64 badge and rating on the right are outside
    "Super Mario Bros": (0, 34, 355),          # NES, like Metroid: full width, down to just under the Nintendo logo
    "Super Mario Bros 3": (0, 2, 357),          # NES: the title and Mario's face; the tagline, seal and Nintendo / Entertainment System logos are below
    "Super Mario Bros Wonder": (1, 108, 178),   # from Mario's eyes to the bottom of WONDER
    "Super Mario Galaxy": (0, 74, 512),        # Wii: the title and Mario; the Wii swoosh above is painted out, the rating and Nintendo logo are below
    "Super Mario Galaxy 2": (0, 70, 512),      # Wii: title, Mario and Yoshi; the Wii swoosh is painted out; rating and Nintendo logo are below
    "Super Mario Land": (102, 0, 410),          # Game Boy: spine outside; the title and Mario; the bottom text row is below
    "Super Mario Land 2 - 6 Golden Coins": (110, 0, 402),   # the Game Pak badge is left in (every fill smudged)
    "Super Mario Odyssey": (0, 102, 180),       # Switch: Cappy down to the bottom of ODYSSEY; the tab and Mario's face are above
    "Super Mario Sunshine": (36, 204, 440),      # GameCube: Mario and the whole title (no blurred sides); logo bar above, Nintendo logo and seal below
    "Super Mario World": (8, -16, 384),    # a little zoomed out; the black of the box border fills any space above and below the art         # SNES: the whole title, Mario and Yoshi; the right-hand strip is outside, the logo at the bottom is painted black
    "Super Smash Bros Melee": (5, 84, 500),     # GameCube: the logo bar above, the Best Seller badge, rating and Nintendo logo below
    "The Legend of Zelda": (0, 150, 330),       # NES: the title centred, with the shield above and the tagline below; the seal and the Nintendo / Entertainment System logos are painted out
    "The Legend of Zelda - A Link Between Worlds": (30, 0, 410),   # 3DS: the title and the Triforce; the strip on the right and the bottom row are outside
    "The Legend of Zelda - A Link to the Past": (8, -47, 410),   # SNES: the whole title; the box border (black) fills above and below the art; right strip outside
    "The Legend of Zelda - Breath of the Wild": (1, 80, 178),   # Switch: Link's head down to the bottom of BREATH OF THE WILD
    "The Legend of Zelda - Echoes of Wisdom": (1, 104, 178),   # Switch: Zelda and the whole title; the tab and the villain above
    "The Legend of Zelda - Link's Awakening": (1, 70, 178),   # Switch: the egg, the title and Link; the tab is painted out
    "The Legend of Zelda - Link's Awakening DX": (110, 0, 386),   # Game Boy Color: spine outside; the whole title, shield and sword; the rating, Nintendo logo and the secret-dungeon burst are below
    "The Legend of Zelda - Majora's Mask 3D": (30, 0, 412),   # 3DS: the whole title, the mask-moon and Link; strip on the right and the bottom row are outside
    "The Legend of Zelda - Ocarina of Time": (41, 0, 357),   # N64: a plain square, right of the shield's left edge, so the title fits and the hilt runs off the top
    "The Legend of Zelda - Ocarina of Time 3D": (58, 0, 372),   # 3DS: the whole title, shield, sword and Epona; the strip on the right and the bottom row are outside
    "The Legend of Zelda - Oracle of Ages": (116, 38, 384),   # Game Boy Color: spine outside; Link and the whole title; the Nintendo logo, rating and the bottom row are outside
    "The Legend of Zelda - Oracle of Seasons": (116, 38, 384),   # as Oracle of Ages
    "The Legend of Zelda - Phantom Hourglass": (132, 118, 341),   # DS: strip on the left outside; the whole title and the heroes; the Nintendo logo is below
    "The Legend of Zelda - Skyward Sword": (1, 100, 178),   # Switch: Link's face down to the bottom of Skyward Sword HD
    "The Legend of Zelda - Spirit Tracks": (176, 12, 336),   # DS: strip on the left outside; the whole title, Link and the Phantom; the Nintendo logo is below
    "The Legend of Zelda - Tears of the Kingdom": (1, 110, 178),   # Switch: the title and the emblem; the tab and Link on the cliff are above
    "The Legend of Zelda - The Minish Cap": (126, 14, 372),   # GBA: spine and badge outside; the whole title and Link; the rating and Nintendo logo are below
    "The Legend of Zelda - The Wind Waker": (20, 212, 410),   # Wii U: Link and the whole title; the bar, the rating (left) and the Nintendo logo are outside
    "The Legend of Zelda - Twilight Princess": (22, 198, 392),   # Wii U HD: Link, Midna and the whole title centred; the bar, the amiibo badge and the Nintendo logo are outside
    "The Legend of Zelda - Twilight Princess (GameCube)": (40, 120, 450),   # GameCube: the whole title and Link's face; the logo bar, rating and Nintendo logo are outside
    "The Legend of Zelda II - The Adventure of Link": (0, 120, 359),   # NES: the ZELDA II plate, the sword and the whole title; the seal is painted out, the Nintendo logo is below
    "Metroid Prime": (0, 72, 180),         # Remastered: a plain crop from the title up (the top of the helmet is out of the frame)
    "Metroid - Dread": (0, 84, 180),     # down enough to show Samus' visor, still ending just under DREAD
    "Metroid - Fusion": (80, 0, 432),   # punched in: title fills the width, stops above the rating and Nintendo logo
    "Metroid - II Return of Samus": (108, 0, 404),   # punched in like Fusion: title fills the width, stops above the Nintendo logo and seal
    "Metroid - Other M": (36, 252, 440),   # a little closer than the full width; a bit above the bottom so more of Samus is in
    "Metroid - Samus Returns": (20, 0, 418),   # 3DS: the strip on the right is outside; stops above the "Playable in 2D and 3D" bar
    "Metroid - Super Metroid": (0, 8, 292),   # SNES: title, Samus and Ridley's head; stops above the SUPER NINTENDO logo
    "Metroid - Zero Mission": (112, 5, 390),   # punched in like Fusion: title fills the width, stops above the rating box
    "God of War": (0, 71, 512),          # below the thin white line under the PlayStation 2 bar
    "Dark Cloud": (0, 72, 512),          # starts below the thin white line under the PlayStation 2 bar
    "Dark Chronicle": (0, 172, 410),     # punched in so the title is nearer the middle; stops above the USK rating diamond
}


# Patches painted over before the cut: name -> [(x0, y0, x1, y1, dx, dy)]: that box is replaced by the same-sized piece of the cover at (+dx, +dy), feathered
RETOUCH = {
    "Dark Cloud": [(424, 60, 512, 108, -100, 0)],      # the NTSC U/C box
    "Metroid - Dread": [(3, 244, 34, 293, "left")],
    "The Legend of Zelda II - The Adventure of Link": [(244, 414, 359, 512, "flat")],      # the Nintendo seal
    "The Legend of Zelda - Twilight Princess": [(8, 540, 80, 640, "inpaint"), (360, 606, 457, 640, "inpaint")],      # the ESRB box
    "The Legend of Zelda - The Wind Waker": [(10, 540, 74, 640, "inpaint"), (360, 604, 457, 640, "inpaint")],      # the ESRB box and the Nintendo logo
    "The Legend of Zelda - Tears of the Kingdom": [(3, 248, 33, 293, "inpaint")],      # the ESRB box
    "The Legend of Zelda - Spirit Tracks": [(86, 368, 146, 432, "inpaint")],      # the ESRB box
    "The Legend of Zelda - Skyward Sword": [(3, 248, 33, 293, "inpaint")],      # the ESRB box
    "The Legend of Zelda - Phantom Hourglass": [(124, 350, 142, 426, "rightcol"), (432, 424, 510, 459, "inpaint"), (120, 428, 200, 459, "inpaint")],      # the right edge of the ESRB box
    "The Legend of Zelda - Oracle of Seasons": [("poly", [(398, 512), (512, 512), (512, 344)])],
    "The Legend of Zelda - Oracle of Ages": [("poly", [(398, 512), (512, 512), (512, 344)])],      # the corner banner (ONLY FOR Game Boy Color)
    "The Legend of Zelda - Ocarina of Time": [(378, 0, 412, 64, "left")],      # the tip of the N64 flap at the top-right edge
    "The Legend of Zelda - Majora's Mask 3D": [(8, 376, 62, 418, "inpaint")],      # the top of the ESRB box
    "The Legend of Zelda - Echoes of Wisdom": [(3, 246, 33, 294, "inpaint")],      # the ESRB box
    "The Legend of Zelda - A Link to the Past": [(196, 304, 420, 357), (0, 300, 70, 357, "rightcol"), (190, 0, 404, 14, "rightcol")],      # the SUPER NINTENDO logo, the Nintendo seal and the red bar, on black
    "The Legend of Zelda - A Link Between Worlds": [(8, 368, 66, 446, "inpaint")],      # the top of the ESRB box
    "The Legend of Zelda": [(246, 416, 359, 512, "flat"), (8, 472, 262, 512, "flat")],      # the Nintendo seal, the Nintendo / Entertainment System logo and REV-A
    "Super Mario World": [(196, 304, 420, 357), (0, 300, 70, 357, "rightcol"), (190, 0, 404, 14, "rightcol")],      # the SUPER NINTENDO logo and the Nintendo seal, on the black strip
    "Super Mario Sunshine": [(428, 578, 508, 668, "inpaint")],      # the ESRB Everyone box
    "Super Mario Odyssey": [(2, 258, 30, 297, "inpaint")],      # the ESRB Everyone box
    "Super Mario Land": [(434, 106, 509, 200, "inpaint")],      # the "Official Game Boy Game Pak" badge
    "Super Mario Galaxy 2": [("poly", [(296, 0), (512, 0), (512, 105), (480, 105), (450, 105), (420, 105), (400, 105), (380, 100), (360, 90), (335, 77), (315, 62), (296, 44)])],      # the Wii swoosh
    "Super Mario Galaxy": [("poly", [(296, 0), (512, 0), (512, 108), (480, 107), (450, 105), (420, 100), (400, 95), (375, 85), (350, 77), (330, 66), (310, 52), (296, 36)])],      # the Wii swoosh, along its curve (the title is not touched)
    "Super Mario Bros Wonder": [(2, 246, 34, 293, "inpaint")],      # the ESRB Everyone box
    "Super Mario 3D World + Bowser's Fury": [(0, 0, 45, 42, "inpaint")],      # the Switch tab
    "Shadow of the Colossus": [(420, 56, 512, 104, 290, 76, 380, 120)],      # the NTSC U/C box, from the plain sky beside it
    "Pokemon Shield": [(5, 242, 39, 291, "inpaint")],      # the ESRB Everyone box (filled from the pale area to its right)
    "Metroid Prime Trilogy": [(7, 602, 78, 668)],      # the top of the ESRB Teen box
    "Metroid Prime 4 - Beyond": [(6, 243, 36, 266)],      # the top of the ESRB Teen box
    "Metroid Prime 3 - Corruption": [(7, 618, 78, 676)],      # the top of the ESRB Teen box
    "Metroid Prime 2 - Echoes": [(7, 602, 76, 656)],      # the top of the ESRB Teen box
    "Metroid Prime": [(0, 0, 54, 54, 0, 52, 34, 92, "flip"), (3, 243, 36, 262, "left")],      # the Switch tab, from the plain dark wall just under it
    "Metroid - Super Metroid": [(195, 298, 420, 357), (14, 304, 78, 354)],      # the SUPER NINTENDO logo and the Nintendo seal
    "Metroid - Samus Returns": [(6, 372, 66, 424)],      # the ESRB Everyone 10+ box
    "Metroid - Other M": [(9, 606, 79, 710), (401, 676, 505, 710)],      # the ESRB Teen box and the Nintendo logo
    "Metroid - II Return of Samus": [(426, 138, 498, 238)],      # the "Official Game Boy Game Pak" badge
    "Metroid - Fusion": [(430, 388, 498, 440)],      # top of the ESRB box: the square now reaches a little below it          # the ESRB Teen box
    "God of War": [(418, 60, 512, 102, -100, 0)],
    "ICO": [(424, 64, 512, 102, 283, 74, 343, 112)],   # source: the plain background between the C and the O
    "Jak II": [(428, 54, 512, 94, 300, 72, 350, 88)],      # plain blue sky above the title
    "Jak 3": [(428, 58, 508, 92, 240, 72, 310, 104)],   # plain dark background; stops short of the red blade tip at the right edge
    "Jak and Daxter The Precursor Legacy": [(434, 71, 506, 92)],   # blended across from both sides: the background changes colour here
    "Sly 3 - Honor Among Thieves": [(418, 60, 512, 104, -100, 0)],
}


def despine(im, x_end, color=(14, 28, 26)):
    """The pale (grey / white) part of the left `x_end` columns is painted with the cover's dark background, row by row (the colour just right of the strip,
    carried across rows where a letter is in the way); the coloured letters that run over the spine stay."""
    full = np.asarray(im).astype(np.float32)
    a = full[:, :x_end]
    mx, mn = a.max(axis=2), a.min(axis=2)
    m = ((mx - mn) < 38)
    mask = Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))
    w = (np.asarray(mask).astype(np.float32) / 255)[:, :, None]
    xs = np.arange(x_end)[None, :, None]
    w = w * np.clip((x_end - xs) / 18.0, 0, 1)                  # the painted strip fades out into the cover over its last 18 columns
    side = full[:, x_end + 2:x_end + 12].mean(axis=1)                       # the background just right of the strip, per row
    ok = (side.max(axis=1) - side.min(axis=1) < 40) & (side.max(axis=1) < 90)
    ys = np.arange(len(side))
    bg = np.stack([np.interp(ys, ys[ok], side[ok, c]) for c in range(3)], axis=1) if ok.any() else np.tile(np.array(color, dtype=np.float32), (len(side), 1))
    for c in range(3):
        bg[:, c] = np.convolve(np.pad(bg[:, c], 8, mode="edge"), np.ones(17) / 17, mode="valid")
    full[:, :x_end] = a * (1 - w) + bg[:, None, :] * w
    return Image.fromarray(full.clip(0, 255).astype(np.uint8))


DESPINE = {"Metroid - Fusion": 134}     # the spine strip is painted out so the title's far-left tip, which runs over it, can stay in the square


def retouch(name, im):
    if name in DESPINE: im = despine(im, DESPINE[name])
    for r in RETOUCH.get(name, ()):
        if r[0] == "poly":         # ("poly", [(x, y), ...]): the polygon is filled in from its surroundings by OpenCV's inpainting
            import cv2
            arr = np.asarray(im).copy()
            mask = np.zeros(arr.shape[:2], np.uint8)
            cv2.fillPoly(mask, [np.array(r[1], np.int32)], 255)
            im = Image.fromarray(cv2.inpaint(arr, mask, 25, cv2.INPAINT_NS))
            continue
        if len(r) == 5 and r[4] == "inpaint":    # (x0, y0, x1, y1, "inpaint"): the box is filled in from its surroundings by OpenCV's inpainting (needs opencv-python)
            import cv2
            x0, y0, x1, y1 = r[:4]
            arr = np.asarray(im).copy()
            mask = np.zeros(arr.shape[:2], np.uint8); mask[y0:y1, x0:x1] = 255
            im = Image.fromarray(cv2.inpaint(arr, mask, 7, cv2.INPAINT_TELEA))
            continue
        if len(r) == 6 and r[4] == "right":        # (x0, y0, x1, y1, "right", row): per row, the colours beside the box blended across it; above `row` the right-hand colour is not trusted (something else is there) and the left one is used alone
            x0, y0, x1, y1 = r[:4]
            a = np.asarray(im).astype(np.float32)
            t = np.linspace(0, 1, x1 - x0)[None, :, None]
            for y in range(y0, y1):
                lc = a[y, max(0, x0 - 6):max(1, x0 - 2)].mean(axis=0)
                rc = a[y, x1 + 3:x1 + 5].mean(axis=0) if y >= r[5] else lc
                a[y, x0:x1] = (lc * (1 - t) + rc * t)[0]
            im = Image.fromarray(a.clip(0, 255).astype(np.uint8))
            continue
        if len(r) == 5 and r[4] == "flat":      # (x0, y0, x1, y1, "flat"): the box is painted the median colour of the pixels in a ring around it (a plain background)
            x0, y0, x1, y1 = r[:4]
            a = np.asarray(im).copy()
            H, W = a.shape[:2]
            ring = np.ones((H, W), bool)
            ring[max(0, y0 - 8):min(H, y1 + 8), max(0, x0 - 8):min(W, x1 + 8)] = True
            inner = np.zeros((H, W), bool); inner[max(0, y0 - 2):min(H, y1 + 2), max(0, x0 - 2):min(W, x1 + 2)] = True
            m = np.zeros((H, W), bool); m[max(0, y0 - 8):min(H, y1 + 8), max(0, x0 - 8):min(W, x1 + 8)] = True
            m &= ~inner
            col = np.median(a[m], axis=0)
            a[y0:y1, x0:x1] = col
            im = Image.fromarray(a)
            continue
        if len(r) == 5 and r[4] == "hblend":     # (x0, y0, x1, y1, "hblend"): each row is blended from the colours just left of the box to those just right of it, then softened
            x0, y0, x1, y1 = r[:4]
            a = np.asarray(im).astype(np.float32)
            t = np.linspace(0, 1, x1 - x0)[None, :, None]
            left = a[y0:y1, x0 - 4:x0 - 1].mean(axis=1, keepdims=True)
            right = a[y0:y1, x1 + 1:x1 + 5].mean(axis=1, keepdims=True)
            a[y0:y1, x0:x1] = left * (1 - t) + right * t
            tmp = Image.fromarray(a.clip(0, 255).astype(np.uint8))
            soft = tmp.crop((x0, y0, x1, y1)).filter(ImageFilter.GaussianBlur(5))
            tmp.paste(soft, (x0, y0))
            im = tmp
            continue
        if len(r) == 5 and r[4] == "rightcol":    # (x0, y0, x1, y1, "rightcol"): each row of the box takes the colour of the few columns just right of it (plain sky there)
            x0, y0, x1, y1 = r[:4]
            a = np.asarray(im).astype(np.float32)
            a[y0:y1, x0:x1] = a[y0:y1, x1 + 1:x1 + 5].mean(axis=1, keepdims=True)
            im = Image.fromarray(a.clip(0, 255).astype(np.uint8))
            continue
        if len(r) in (4, 5):   # (x0, y0, x1, y1[, "left"]): each row of the box is filled by blending the pixels just left and right of it, or ("left") by the left ones alone
            x0, y0, x1, y1 = r[:4]
            a = np.asarray(im).astype(np.float32)
            t = np.linspace(0, 1, x1 - x0)[None, :, None]
            left, right = a[y0:y1, x0 - 3:x0 - 1].mean(axis=1, keepdims=True), a[y0:y1, x1 + 1:x1 + 3].mean(axis=1, keepdims=True)
            a[y0:y1, x0:x1] = (right if r[4] == "right" else left) if len(r) == 5 else left * (1 - t) + right * t
            im = Image.fromarray(a.clip(0, 255).astype(np.uint8))
            continue
        if len(r) in (8, 9):   # (x0, y0, x1, y1, sx0, sy0, sx1, sy1[, "flip"]): the source box is stretched over the target box (turned upside down for "flip")
            x0, y0, x1, y1, sx0, sy0, sx1, sy1 = r[:8]
            piece = im.crop((sx0, sy0, sx1, sy1)).resize((x1 - x0, y1 - y0), Image.BICUBIC)
            if len(r) == 9: piece = piece.transpose(Image.FLIP_TOP_BOTTOM)
        else:
            x0, y0, x1, y1, dx, dy = r
            piece = im.crop((x0 + dx, y0 + dy, x1 + dx, y1 + dy))
        m = Image.new("L", piece.size, 0)
        m.paste(255, (6 if x0 > 0 else 0, 6 if y0 > 0 else 0, piece.size[0] - (6 if x1 < im.size[0] else 0), piece.size[1] - (6 if y1 < im.size[1] else 0)))
        im.paste(piece, (x0, y0), m.filter(ImageFilter.GaussianBlur(4)))
    return im


# Squares made by cutting a band of rows out of the cover and closing the gap (the two sides are cross-faded): name -> (first row kept, cut from, cut to, last row kept).
# The result must come out square (width = rows kept).
CARVE = {
    # name -> (first row, last row, protected rows relative to the first): shrunk to a square by seam carving instead of a cut
    "Metroid Prime X": (16, 252, [(0, 60), (166, 236)]),      # the helmet and the title (+ its logo disc) keep their size; the plain parts in between give way
}
SPLICE = {
    "Metroid Prime X": (16, 92, 146, 250),        # Remastered: whole helmet to the title with room above and below; the hips are taken in
    "Metroid - Dread": (40, 150, 194, 264),     # more of the red behind Samus, and the title nearer her: the stomach is taken in
}


def seam_carve_rows(im, n, protect=()):
    """Content-aware shrink: removes `n` rows, one wandering seam at a time, taking the ones through the plainest parts of the picture
    (so a figure stays in one piece instead of being cut). `protect` = [(row0, row1)] kept as they are."""
    a = np.asarray(im).astype(np.float32)
    prot = np.zeros(a.shape[0], dtype=bool)
    for r0, r1 in protect: prot[r0:r1] = True
    for _ in range(n):
        g = a.mean(axis=2)
        gy, gx = np.gradient(g)
        e = np.abs(gx) + np.abs(gy)
        e[prot] += 1e4
        h, w = e.shape
        cost = e.T.copy()                       # work on the transpose: a vertical seam of the transpose is a horizontal seam of the picture
        cw, ch = cost.shape                     # (w, h)
        acc = cost.copy()
        for x in range(1, cw):
            prev = acc[x - 1]
            m = np.minimum(prev, np.minimum(np.roll(prev, 1), np.roll(prev, -1)))
            m[0] = min(prev[0], prev[1]); m[-1] = min(prev[-1], prev[-2])
            acc[x] += m
        y = int(np.argmin(acc[-1])); path = [y]
        for x in range(cw - 2, -1, -1):
            lo, hi = max(0, y - 1), min(ch, y + 2)
            y = lo + int(np.argmin(acc[x, lo:hi])); path.append(y)
        path = path[::-1]                       # path[x] = row removed in column x
        out = np.zeros((h - 1, w, 3), dtype=np.float32)
        prot2 = np.zeros(h - 1, dtype=bool)
        for x in range(w):
            r = path[x]
            out[:, x] = np.delete(a[:, x], r, axis=0)
        # the protected rows keep their count: recompute the mask from how many removed rows came before each (rows near the title move up together)
        a = out
        prot = np.concatenate([prot[:-1]]) if False else prot[:-1]
    return Image.fromarray(a.clip(0, 255).astype(np.uint8))


def splice(im, top, c0, c1, bottom, fade=12):
    a = np.asarray(im).astype(np.float32)
    head, tail = a[top:c0 + fade], a[c1 - fade:bottom]          # they overlap by `fade` rows in the new picture
    w = np.linspace(0, 1, fade)[:, None, None]
    mix = head[-fade:] * (1 - w) + tail[:fade] * w
    out = np.concatenate([head[:-fade], mix, tail[fade:]], axis=0)
    return Image.fromarray(out.clip(0, 255).astype(np.uint8))


# Cut a box (x0, y0, width, height) that is not square and squeeze it into one (a few percent at most), for a title that is wider than the cover is tall.
# Whole box, undistorted, with the blurred fill above and below (the picture is wider than tall): name -> (x0, y0, x1, y1)
WIDE_FILL = {"The Legend of Zelda - Majora's Mask": (6, 0, 400, 357), }
# The same, but the strips above and below are the picture mirrored (where blurring would smear a sword or the like off the edge)
MIRROR_FILL = {}
SQUEEZE = {"Super Smash Bros": (0, 0, 410, 374)}


def lttp_gold(im, S=360, body_w=326):
    """A Link to the Past, clean variant: no blurred bars. The gold of the box is fitted with a smooth surface (a quadratic in x and y, over the pixels that are plainly gold) and painted
    over the whole square, even past the art; the art rectangle (feathered at its edges) and the sword's hilt and tip, which stand on the black strips, are laid on top, centred in the square."""
    a = np.asarray(im.convert("RGB")).astype(np.float64); H, W, _ = a.shape
    X1, Y0, Y1 = 419, 24, 303
    yy, xx = np.mgrid[Y0:Y1, 0:X1]
    P = a[Y0:Y1, :X1].reshape(-1, 3)
    def feats(x, y):
        x = x / X1; y = (y - Y0) / (Y1 - Y0)
        return np.stack([np.ones_like(x), x, y, x * y, x * x, y * y], -1)
    F = feats(xx.astype(float), yy.astype(float)).reshape(-1, 6)
    keep = (P[:, 1] > 0.80 * P[:, 0]) & (P[:, 2] < 0.75 * P[:, 1]) & (P[:, 0] > 120)
    for _ in range(8):
        coef = np.linalg.lstsq(F[keep], P[keep], rcond=None)[0]
        res = np.abs(F @ coef - P).max(axis=1); keep = res < 16
    alpha = np.zeros((H, X1), np.float32)
    rx0, rx1, ry0, ry1 = 6, X1 - 6, Y0 + 5, Y1 - 5
    alpha[ry0:ry1, rx0:rx1] = 1
    for y0, y1 in ((4, ry0 + 3), (ry1 - 3, 352)):       # the hilt above and the tip below: only the sword's own (light / brown) pixels
        box = a[y0:y1, 86:118]; alpha[y0:y1, 86:118] = np.maximum(alpha[y0:y1, 86:118], (box.max(axis=2) > 70).astype(np.float32))
    al = Image.fromarray((alpha * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(4))
    s = body_w / (X1 - 12)
    lay = Image.fromarray(np.dstack([a[:, :X1].clip(0, 255).astype(np.uint8), np.asarray(al)]), "RGBA").resize((round(X1 * s), round(H * s)), Image.LANCZOS)
    ox, oy = S / 2 - (X1 / 2) * s, S / 2 - ((Y0 + Y1) / 2) * s
    u, v = np.meshgrid(np.arange(S), np.arange(S))
    sx = ((u - ox) / s).clip(-0.15 * X1, 1.15 * X1); sy = ((v - oy) / s).clip(Y0 - 0.15 * (Y1 - Y0), Y1 + 0.15 * (Y1 - Y0))
    bg = (feats(sx, sy).reshape(-1, 6) @ coef).reshape(S, S, 3).clip(0, 255).astype(np.uint8)
    out = Image.fromarray(bg).convert("RGBA"); out.alpha_composite(lay, (round(ox), round(oy)))
    return out.convert("RGB")


def make_clean(name, im):
    if name == "The Legend of Zelda - A Link to the Past": return lttp_gold(im)
    im = retouch(name, im.convert("RGB"))
    w, h = im.size
    if name in MIRROR_FILL:
        c = im.crop(MIRROR_FILL[name]); a = np.asarray(c); pad = 0     # all of the mirrored strip goes below the picture: at the top the sword just runs off the edge
        return resize(Image.fromarray(np.pad(a, ((pad, a.shape[1] - a.shape[0] - pad), (0, 0), (0, 0)), mode="reflect")), S, S)
    if name in WIDE_FILL:
        return extend(im.crop(WIDE_FILL[name]))
    if name in SQUEEZE:
        x0, y0, cw, ch = SQUEEZE[name]
        return resize(im.crop((x0, y0, x0 + cw, y0 + ch)), S, S)
    if name in CARVE:
        top, bottom, protect = CARVE[name]
        sq = seam_carve_rows(im.crop((0, top, im.size[0], bottom)), (bottom - top) - im.size[0], protect)
        return resize(sq, S, S)
    if name in SPLICE:
        sq = splice(im, *SPLICE[name])
        return resize(sq, S, S) if abs(sq.size[0] - sq.size[1]) <= 3 else extend(sq)
    if name in CLEAN_BOX:
        x0, y0, side = CLEAN_BOX[name]
        return resize(im.crop((x0, y0, x0 + side, y0 + side)), S, S)
    if name in SPINE:
        side, f = SPINE[name]
        c = round(w * f)
        im = im.crop((c, 0, w, h)) if side == "left" else im.crop((0, 0, w - c, h))
        return extend(im)
    if name in WINDOW:
        kind, pos = WINDOW[name]
        if kind in BAR: im = im.crop((0, header_rows(im, kind), w, h))
        elif name in TOP_CUT and TOP_CUT[name]: im = im.crop((0, round(h * TOP_CUT[name]), w, h))
        if kind == "switch" and name.endswith("Link's Awakening"): pos = 0.4
        w, h = im.size
        y0 = round((h - w) * pos)
        return resize(im.crop((0, y0, w, y0 + w)), S, S)
    if name == "Super Mario Sunshine":
        return extend(im.crop((0, round(h * 0.085), w, h)))
    if name in ("Super Mario 64", "Super Smash Bros", "The Legend of Zelda - Ocarina of Time", "The Legend of Zelda - Majora's Mask"):
        return extend(im)     # the N64 corner badge is part of the picture
    return make(name, im)


def make(name, im):
    im = im.convert("RGB")
    w, h = im.size
    if name in WINDOW: return window(im, *WINDOW[name], tab=name in TAB)
    if abs(w - h) <= 4: return resize(im, S, S)
    if name in EXTEND_TALL or w >= h: return extend(im)
    return extend(im)


if __name__ == "__main__":
    clean = "--clean" in sys.argv
    sys.argv = [a for a in sys.argv if a != "--clean"]
    src, out = Path(sys.argv[1]), Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
    todo = {f.stem: f for f in sorted(src.glob("*.png"))}
    for extra in sys.argv[3:]:        # covers that only exist as the supplied, already small, images (Switch games): used when no original is there
        for f in sorted(Path(extra).glob("*.jpg")):
            if f.stem in WINDOW and f.stem not in todo: todo[f.stem] = f
    for stem, f in sorted(todo.items()):
        (make_clean if clean else make)(stem, Image.open(f)).save(out / (stem + ".jpg"), quality=86)
        print(stem)
