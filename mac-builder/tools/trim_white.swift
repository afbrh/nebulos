// Trims near-white margins off an image: swift tools/trim_white.swift <in> <out.png> [threshold 0-255, default 235] [extra inset in pixels, default 1]
import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

let args = CommandLine.arguments
guard args.count >= 3, let src = CGImageSourceCreateWithURL(URL(fileURLWithPath: args[1]) as CFURL, nil), let img = CGImageSourceCreateImageAtIndex(src, 0, nil) else { print("cannot read image"); exit(1) }
let thr = args.count > 3 ? Int(args[3]) ?? 235 : 235
let inset = args.count > 4 ? Int(args[4]) ?? 1 : 1
let w = img.width, h = img.height
var px = [UInt8](repeating: 0, count: w * h * 4)
let ctx = CGContext(data: &px, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
ctx.draw(img, in: CGRect(x: 0, y: 0, width: w, height: h))
func isWhite(_ x: Int, _ y: Int) -> Bool {
    let i = (y * w + x) * 4
    return Int(px[i]) >= thr && Int(px[i + 1]) >= thr && Int(px[i + 2]) >= thr
}
// a column / row counts as margin when (almost) all its pixels are white
func colWhite(_ x: Int) -> Bool { var n = 0; for y in 0..<h where !isWhite(x, y) { n += 1; if n > h / 50 { return false } }; return true }
func rowWhite(_ y: Int) -> Bool { var n = 0; for x in 0..<w where !isWhite(x, y) { n += 1; if n > w / 50 { return false } }; return true }
var l = 0, r = w - 1, t = 0, b = h - 1
while l < r && colWhite(l) { l += 1 }
while r > l && colWhite(r) { r -= 1 }
while t < b && rowWhite(t) { t += 1 }
while b > t && rowWhite(b) { b -= 1 }
// one pixel in, to lose the anti-aliased fringe
l += inset; t += inset; r -= inset; b -= inset
guard r > l, b > t, let out = img.cropping(to: CGRect(x: l, y: t, width: r - l + 1, height: b - t + 1)) else { print("nothing left after trimming"); exit(1) }
let dst = CGImageDestinationCreateWithURL(URL(fileURLWithPath: args[2]) as CFURL, UTType.png.identifier as CFString, 1, nil)!
CGImageDestinationAddImage(dst, out, nil)
guard CGImageDestinationFinalize(dst) else { print("cannot write"); exit(1) }
print("trimmed \(w)x\(h) -> \(r - l + 1)x\(b - t + 1) (left \(l), right \(w - 1 - r), top \(t), bottom \(h - 1 - b))")
