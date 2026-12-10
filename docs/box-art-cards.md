# Box-art card style (set 2026-12-10, from Ocarina of Time)

Every card should look like the Ocarina of Time card: art fills a square, the game's logo sits in the middle of it, dark glow and shadow behind the logo.

**Shortcut.** Give Claude: the game's file name (no extension), a background image, a logo image (transparent background). Claude runs

    /Users/ry/Desktop/claude/longshot-venv/bin/python3 mac-builder/tools/make_card.py "<game name>" <background> <logo> [--anchor-y 0..1] [--anchor-x 0..1]

`--zoom 0.75` crops in closer (the square is that fraction of the shorter side; Link's Awakening uses 0.75 with `--anchor-y 0.52`). `--light` makes the halo and shadow white instead of black, for logos with dark lettering (Majora's Mask 3D: `--zoom 0.9 --anchor-y 0.05 --light`). `--inset 20` trims a poster's white border off every edge first (A Link to the Past: `--inset 20 --anchor-y 0 --light --logo-dy 0.07`; `--logo-dy` lowers (+) or raises (-) the logo by a fraction of the card, for a logo whose main word sits off-centre, which also drops the poster's own title at the bottom). `--preview out.png` shows the result without installing anything. Without it the script writes the card into every box-art folder
(Accreator.app, the repo copies, `boxart-square/`) and pushes it to the Nova.

**The numbers** (all fractions of the card's side S, so they hold at any size):
- Background: largest square that fits. `--anchor-y` 0 = top, 1 = bottom (default 1, for tall key art with the character low); `--anchor-x` for wide art (default 0.5). Choose the anchor so the subject is centred.
- Logo: width 0.92 S, centred horizontally AND vertically, aspect kept.
- Halo behind the logo: logo alpha grown 13/915 S, blurred 18/654 S, black 75 %.
- Drop shadow: logo alpha moved right 5/654 S and down 8/654 S, blurred 5/654 S, black 95 %.
- Outputs: master PNG at the background's size, 360x360 JPEG q92 (`square`, `square_clean`), 180x180 JPEG (plain cover folder).

**Files.** Inputs are supplied by the user (AVIF is fine; the script converts it with `sips`). Masters: `boxart-square/<name>.master.png`. Art is publisher artwork: never committed (gitignored).
**After a push** the files are on the Nova at once, but the running launcher can keep showing the old card for a while (it caches the art; Home, force-stop and touching the folders did not always refresh it on 2026-12-10). It shows the new card after the launcher restarts or comes back from a long time in the background. Check the files with `adb shell ls -la .../files/boxart/square`.
Reference result: `boxart-square/The Legend of Zelda - Ocarina of Time.master.png` (key art 915x1080 cropped to the bottom 915x915, `game-logo.avif`).
