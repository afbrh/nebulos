"""Read NSMBW-Maps/address-map.txt (NSMBW-Updated, by RoadrunnerWMC; originally Ninji and CLF78) and
convert addresses between game versions. Used by the multi-version tools (map_function_map.py, ...).

The file has one [VERSION] block per game version. Each block may "extend" another and then lists
inclusive address ranges of the parent version with a constant offset:
    [E1]
    extend P1
    80000000-800b4600: +0x0
    800b4630-800b463f: -0x20
An address of the parent version inside a range maps to address + offset in this version; an address
in no range has no counterpart (the map is strict on purpose: unmapped means "not portable").
P1 (PAL rev 1, the version this repo is written against) is the root: "80000000-*: +0x0".

    m = AddressMap.load()
    m.convert(0x801D2D60, "P1", "E1")   # -> 0x801D2C20, or None when unmapped
"""
import re
from pathlib import Path

DEFAULT_PATH = Path(__file__).resolve().parents[3] / "NSMBW-Maps" / "address-map.txt"
_RANGE = re.compile(r"^([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8}|\*):\s*([+-])0x([0-9A-Fa-f]+)")


class AddressMap:
    def __init__(self, parents, ranges):
        self.parents = parents  # version -> parent version (None for the root)
        self.ranges = ranges    # version -> [(start, end, offset)] in parent-version addresses

    @classmethod
    def load(cls, path=DEFAULT_PATH):
        parents, ranges, current = {}, {}, None
        for raw in Path(path).read_text(encoding="utf-8").splitlines():
            line = raw.split("#", 1)[0].strip()
            if not line:
                continue
            m = re.match(r"^\[(\w+)\]$", line)
            if m:
                current = m.group(1)
                parents[current] = None
                ranges[current] = []
                continue
            if line.startswith("extend "):
                parents[current] = line.split()[1]
                continue
            m = _RANGE.match(line)
            if m:
                start = int(m.group(1), 16)
                end = 0xFFFFFFFF if m.group(2) == "*" else int(m.group(2), 16)
                offset = int(m.group(4), 16) * (1 if m.group(3) == "+" else -1)
                ranges[current].append((start, end, offset))
        return cls(parents, ranges)

    def _down(self, addr, version):
        """Parent-version address -> `version` address, or None."""
        for start, end, offset in self.ranges[version]:
            if start <= addr <= end:
                return addr + offset
        return None

    def _up(self, addr, version):
        """`version` address -> parent-version address, or None (inverse of _down)."""
        hits = [a - o for s, e, o in self.ranges[version] for a in [addr] if s <= a - o <= e]
        return hits[0] if len(hits) == 1 else None

    def _chain(self, version):
        chain = [version]
        while self.parents[chain[-1]] is not None:
            chain.append(self.parents[chain[-1]])
        return chain  # version, parent, ..., root

    def convert(self, addr, src, dst):
        if src == dst:
            return addr
        a = addr
        for v in self._chain(src)[:-1]:  # up to the root
            a = self._up(a, v)
            if a is None:
                return None
        for v in reversed(self._chain(dst)[:-1]):  # down from the root
            a = self._down(a, v)
            if a is None:
                return None
        if self.parents.get(src) is None and src != dst:  # from P1: apply the translator-layout fixups
            for fs, fe, d in TRANSLATOR_BSS_FIXUPS.get(dst, ()):
                if fs <= addr <= fe:
                    a += d
        return a

    def flatten(self, version):
        """The version's ranges as P1-address ranges (start, end, offset), for a version that extends another
        through one or more parents (E2 extends E1 extends P1). Composes the maps range by range."""
        chain = self._chain(version)[:-1]       # version, ..., child of the root
        cur = [(0x80000000, 0xFFFFFFFF, 0)] if not chain else None
        rows = list(self.ranges[chain[-1]])      # the child of the root is already in P1 terms
        for v in reversed(chain[:-1]):
            out = []
            for s, e, o in rows:                # P1 range -> intermediate [s+o, e+o]
                for s2, e2, o2 in self.ranges[v]:
                    lo, hi = max(s + o, s2), min(e + o, e2)
                    if lo <= hi:
                        out.append((lo - o, hi - o, o + o2))
            rows = sorted(out)
        return rows


# Corrections to the community map where this project's translator places a REL's BSS differently from
# the real game (the translator puts it right after the last section, RelFile.cs; the map comes from a real
# console's memory). version -> [(P1 start, P1 end, delta added to the offset)]. Found 2026-12-05 on USA rev 2:
# d_basesNP's native copy of a P1 function built a state-ID table address 0x10 higher than the translated code
# (0x80994AE8 against 0x80994AD8), which made sStateMethod::finalize call through a non-object.
TRANSLATOR_BSS_FIXUPS = {
    "E2": [(0x80990820, 0x809A2C9F, -0x10)],
}


def apply_fixups(version, rows):
    """Split `rows` ((start, end, offset), P1 addresses) so the fixup spans carry their delta."""
    fix = TRANSLATOR_BSS_FIXUPS.get(version)
    if not fix:
        return rows
    out = []
    for s, e, o in rows:
        pieces = [(s, e)]
        for fs, fe, d in fix:
            nxt = []
            for ps, pe in pieces:
                lo, hi = max(ps, fs), min(pe, fe)
                if lo > hi:
                    nxt.append((ps, pe)); continue
                if ps < lo: nxt.append((ps, lo - 1))
                out.append((lo, hi, o + d))
                if hi < pe: nxt.append((hi + 1, pe))
            pieces = nxt
        out.extend((ps, pe, o) for ps, pe in pieces)
    return sorted(out)
