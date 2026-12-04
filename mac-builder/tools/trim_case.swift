// Cuts the white margin AND the clear-plastic case border off a Switch box front scan:
//   swift tools/trim_case.swift <in> <out.png> [extra pixels to cut beyond the detected edge, default 2]
// Step 1: near-white margins (as trim_white.swift). Step 2: for each edge, the case border is the band of light, even pixels before the art starts;
// the art starts where the brightness profile (taken down the middle of the edge) jumps the most within the first 5% of the image.
import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

let args = CommandLine.arguments
guard args.count >= 3, let src = CGImageSourceCreateWithURL(URL(fileURLWithPath: args[1]) as CFURL, nil), let img0 = CGImageSourceCreateImageAtIndex(src, 0, nil) else { print("cannot read image"); exit(1) }
let extra = args.count > 3 ? Int(args[3]) ?? 2 : 2

func pixels(_ im: CGImage) -> [UInt8] {
    var px = [UInt8](repeating: 0, count: im.width * im.height * 4)
    let ctx = CGContext(data: &px, width: im.width, height: im.height, bitsPerComponent: 8, bytesPerRow: im.width * 4, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
    ctx.draw(im, in: CGRect(x: 0, y: 0, width: im.width, height: im.height))
    return px
}

// step 1: near-white margins
var img = img0
do {
    let w = img.width, h = img.height, px = pixels(img), thr = 235
    func white(_ x: Int, _ y: Int) -> Bool { let i = (y * w + x) * 4; return Int(px[i]) >= thr && Int(px[i + 1]) >= thr && Int(px[i + 2]) >= thr }
    func colWhite(_ x: Int) -> Bool { var n = 0; for y in 0..<h where !white(x, y) { n += 1; if n > h / 50 { return false } }; return true }
    func rowWhite(_ y: Int) -> Bool { var n = 0; for x in 0..<w where !white(x, y) { n += 1; if n > w / 50 { return false } }; return true }
    var l = 0, r = w - 1, t = 0, b = h - 1
    while l < r && colWhite(l) { l += 1 }
    while r > l && colWhite(r) { r -= 1 }
    while t < b && rowWhite(t) { t += 1 }
    while b > t && rowWhite(b) { b -= 1 }
    if r > l, b > t, l + (w - 1 - r) > 0 || t + (h - 1 - b) > 0, let c = img.cropping(to: CGRect(x: l, y: t, width: r - l + 1, height: b - t + 1)) { img = c }
}

// step 2: the case border
let w = img.width, h = img.height, px = pixels(img)
func lum(_ x: Int, _ y: Int) -> Double { let i = (y * w + x) * 4; return (Double(px[i]) * 0.3 + Double(px[i + 1]) * 0.59 + Double(px[i + 2]) * 0.11) }
func profile(vertical: Bool, fromStart: Bool, depth: Int) -> [Double] {
    (0..<depth).map { d in
        var s = 0.0, n = 0.0
        if vertical { let x = fromStart ? d : w - 1 - d; for y in stride(from: h / 5, to: h * 4 / 5, by: 2) { s += lum(x, y); n += 1 } }
        else { let y = fromStart ? d : h - 1 - d; for x in stride(from: w / 5, to: w * 4 / 5, by: 2) { s += lum(x, y); n += 1 } }
        return s / n
    }
}
func border(vertical: Bool, fromStart: Bool) -> Int {
    let depth = max(10, Int(0.065 * Double(w)))
    let p = profile(vertical: vertical, fromStart: fromStart, depth: depth)
    // the border is the light band at the edge: it ends at the LAST sharp brightness jump (>= 20) that still has light pixels before it
    var end = 0, sum = 0.0
    for i in 0..<(p.count - 1) {
        sum += p[i]
        if abs(p[i + 1] - p[i]) >= 20 && sum / Double(i + 1) > 150 { end = i + 1 }
    }
    return end
}
let bl = border(vertical: true, fromStart: true), br = border(vertical: true, fromStart: false)
let bt = border(vertical: false, fromStart: true), bb = border(vertical: false, fromStart: false)
let l = bl + (bl > 0 ? extra : 0), r = br + (br > 0 ? extra : 0), t = bt + (bt > 0 ? extra : 0), b = bb + (bb > 0 ? extra : 0)
guard w - l - r > 20, h - t - b > 20, let out = img.cropping(to: CGRect(x: l, y: t, width: w - l - r, height: h - t - b)) else { print("nothing left"); exit(1) }
let dst = CGImageDestinationCreateWithURL(URL(fileURLWithPath: args[2]) as CFURL, UTType.png.identifier as CFString, 1, nil)!
CGImageDestinationAddImage(dst, out, nil)
guard CGImageDestinationFinalize(dst) else { print("cannot write"); exit(1) }
print("\(img0.width)x\(img0.height) -> \(out.width)x\(out.height)  (case border: left \(bl), right \(br), top \(bt), bottom \(bb))")
