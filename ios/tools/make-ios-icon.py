#!/usr/bin/env python3
"""Renders the Nebulos launcher icon (app/src/main/res/drawable/ic_launcher_foreground.xml on black) to a 1024 px PNG for the iOS app icon.
Usage: make-ios-icon.py [out.png]. Plain Python (no extra packages): circles with sweep / radial gradients and two linear bars."""
import re, sys, zlib, struct, math
SZ = 1024
root = __file__.rsplit('/ios/tools/', 1)[0]
xml = open(root + '/app/src/main/res/drawable/ic_launcher_foreground.xml').read()
K = SZ / 108.0

def col(h):
    h = h.lstrip('#')
    if len(h) == 6: h = 'FF' + h
    a, r, g, b = (int(h[i:i + 2], 16) for i in (0, 2, 4, 6))
    return (r, g, b, a)

def ramp(stops, t):
    if t <= stops[0][0]: return stops[0][1]
    for (o0, c0), (o1, c1) in zip(stops, stops[1:]):
        if t <= o1:
            u = 0 if o1 == o0 else (t - o0) / (o1 - o0)
            return tuple(c0[i] + (c1[i] - c0[i]) * u for i in range(4))
    return stops[-1][1]

layers = []
for m in re.finditer(r'<path .*?</path>|<path [^>]*/>', xml, re.S):
    t = m.group(0)
    pd = re.search(r'pathData="([^"]*)"', t).group(1)
    g = re.search(r'<gradient ([^>]*)>', t)
    stops = [(float(o), col(c)) for o, c in re.findall(r'offset="([\d.]+)" android:color="(#[0-9A-Fa-f]+)"', t)]
    attrs = dict(re.findall(r'android:(\w+)="([^"]*)"', g.group(1))) if g else {}
    cm = re.match(r'M([\d.]+),([\d.]+)m-([\d.]+),0', pd)
    if cm:
        shape = ('c', float(cm.group(1)), float(cm.group(2)), float(cm.group(3)))
    else:
        rm = re.match(r'M([\d.]+),([\d.]+)H([\d.]+)V([\d.]+)H', pd)
        x0, y0, x1, y1 = float(rm.group(1)), float(rm.group(2)), float(rm.group(3)), float(rm.group(4))
        shape = ('r', x0, y0, x1, y1)
    layers.append((shape, attrs, stops))

buf = [[(0.0, 0.0, 0.0)] * SZ for _ in range(SZ)]
for shape, at, stops in layers:
    if shape[0] == 'c':
        _, cx, cy, r = shape
        x_lo, x_hi, y_lo, y_hi = cx - r - 1, cx + r + 1, cy - r - 1, cy + r + 1
    else:
        _, x0, y0, x1, y1 = shape
        x_lo, x_hi, y_lo, y_hi = x0, x1, y0, y1
    for py in range(max(0, int(y_lo * K)), min(SZ, int(y_hi * K) + 1)):
        y = (py + 0.5) / K
        row = buf[py]
        for px in range(max(0, int(x_lo * K)), min(SZ, int(x_hi * K) + 1)):
            x = (px + 0.5) / K
            if shape[0] == 'c':
                d = math.hypot(x - cx, y - cy)
                cov = min(1.0, max(0.0, (r - d) * K + 0.5))
            else:
                cov = 1.0 if (x0 <= x <= x1 and y0 <= y <= y1) else 0.0
            if cov <= 0: continue
            ty = at.get('type')
            if ty == 'sweep':
                tt = (math.atan2(y - float(at['centerY']), x - float(at['centerX'])) / (2 * math.pi)) % 1.0
            elif ty == 'radial':
                tt = math.hypot(x - float(at['centerX']), y - float(at['centerY'])) / float(at['gradientRadius'])
            else:
                sx, ex = float(at['startX']), float(at['endX'])
                tt = (x - sx) / (ex - sx)
            r_, g_, b_, a_ = ramp(stops, min(1.0, max(0.0, tt)))
            a = a_ / 255.0 * cov
            br, bg, bb = row[px]
            row[px] = (br * (1 - a) + r_ * a, bg * (1 - a) + g_ * a, bb * (1 - a) + b_ * a)

raw = bytearray()
for row in buf:
    raw.append(0)
    for r_, g_, b_ in row:
        raw += bytes((min(255, int(r_ + 0.5)), min(255, int(g_ + 0.5)), min(255, int(b_ + 0.5))))
def chunk(tag, data):
    c = struct.pack('>I', len(data)) + tag + data
    return c + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', SZ, SZ, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b'')
open(sys.argv[1] if len(sys.argv) > 1 else 'icon.png', 'wb').write(png)
