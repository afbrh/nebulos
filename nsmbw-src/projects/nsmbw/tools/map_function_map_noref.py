"""Write a version's function_map.txt from the community address map alone, with no PAL reference code.

Usage: python -I projects/nsmbw/tools/map_function_map_noref.py E2 NSMBW-Versions/E2 [out]

map_function_map.py proves each mapped function against PAL rev 1 code (NSMBW-Decomp/original). When only the
other version's disc is at hand (USA rev 2, 2026-12-05) this does the conversion and a weaker check: the
converted address must lie inside the version's code and hold a non-zero word. Nothing is proven identical.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import map_function_map as M  # noqa: E402
from nsmbw_address_map import AddressMap  # noqa: E402

v, code = sys.argv[1], Path(sys.argv[2])
out = Path(sys.argv[3]) if len(sys.argv) > 3 else code / "function_map.txt"
amap = AddressMap.load()
img = M.Image()
img.add_dol((code / "main.dol").read_bytes())
for name, load in M.REL_LOAD_P1.items():
    img.add_rel((code / (name + ".rel")).read_bytes(), amap.convert(load, "P1", v))
lines, unmapped, unreadable = [], 0, 0
for line in (M.ROOT / "projects" / "nsmbw" / "function_map.txt").read_text().splitlines():
    p = line.split(None, 1)
    if not p:
        continue
    new = amap.convert(int(p[0], 16), "P1", v)
    if new is None:
        unmapped += 1
    elif not img.word(new):
        unreadable += 1
    else:
        lines.append("%08X %s" % (new, p[1] if len(p) > 1 else ""))
out.write_text("\n".join(lines) + "\n")
print("%s: %d functions mapped, %d unmapped, %d unreadable or empty" % (v, len(lines), unmapped, unreadable))
