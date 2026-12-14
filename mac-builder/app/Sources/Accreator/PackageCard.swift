import AppKit

/// A collection as one thing to pick: a clump of its games' covers, its name, and where it stands.
final class PackageCard: NSView {
    var covers: [NSImage] = [] { didSet { needsDisplay = true } }     // front-most first
    var name = "" { didSet { needsDisplay = true } }
    var detail = "" { didSet { needsDisplay = true } }
    var status = "" { didSet { needsDisplay = true } }
    var statusColor = NSColor.secondaryLabelColor { didSet { needsDisplay = true } }
    var selected = false { didSet { needsDisplay = true } }
    var progress: Double? { didSet { needsDisplay = true } }          // a bar while this package is being built or copied
    var onClick: () -> Void = {}
    var menuProvider: () -> NSMenu? = { nil }

    static let size = NSSize(width: 380, height: 430)
    override var intrinsicContentSize: NSSize { PackageCard.size }
    override var isFlipped: Bool { true }
    override func resetCursorRects() { addCursorRect(bounds, cursor: .pointingHand) }
    override func menu(for event: NSEvent) -> NSMenu? { menuProvider() }

    private var listLink: NSRect { NSRect(x: bounds.midX - 80, y: bounds.maxY - 40, width: 160, height: 24) }

    override func mouseDown(with event: NSEvent) {
        let p = convert(event.locationInWindow, from: nil)
        if listLink.contains(p), let m = menuProvider() { m.popUp(positioning: nil, at: NSPoint(x: listLink.minX, y: listLink.maxY), in: self) }
        else { onClick() }
    }

    // where each cover of the clump sits (x, y from the clump's middle, tilt in degrees), back to front
    private static let spots: [(CGFloat, CGFloat, CGFloat)] = [(-98, 34, -13), (100, 38, 12), (-78, -40, -7), (80, -44, 8), (-32, 52, 5), (44, 18, -5), (-6, -10, 1)]

    override func draw(_ dirtyRect: NSRect) {
        let r = bounds.insetBy(dx: 2, dy: 2)
        let back = NSBezierPath(roundedRect: r, xRadius: 18, yRadius: 18)
        NSColor(white: selected ? 0.17 : 0.11, alpha: 1).setFill(); back.fill()
        (selected ? brandOrange : NSColor(white: 1, alpha: 0.14)).setStroke()
        back.lineWidth = selected ? 3 : 1; back.stroke()

        let middle = NSPoint(x: bounds.midX, y: 138)
        let side: CGFloat = 132
        let shown = Array(covers.prefix(PackageCard.spots.count).reversed())
        let spots = Array(PackageCard.spots.suffix(shown.count))
        for (img, spot) in zip(shown, spots) {
            NSGraphicsContext.saveGraphicsState()
            let t = NSAffineTransform()
            t.translateX(by: middle.x + spot.0, yBy: middle.y + spot.1)
            t.rotate(byDegrees: spot.2)
            t.concat()
            let box = NSRect(x: -side / 2, y: -side / 2, width: side, height: side)
            let shadow = NSShadow(); shadow.shadowBlurRadius = 10; shadow.shadowColor = NSColor.black.withAlphaComponent(0.7); shadow.shadowOffset = NSSize(width: 0, height: -4); shadow.set()
            let shape = NSBezierPath(roundedRect: box, xRadius: 12, yRadius: 12)
            NSColor(white: 0.2, alpha: 1).setFill(); shape.fill()
            NSShadow().set()
            shape.addClip()
            img.draw(in: box, from: .zero, operation: .sourceOver, fraction: 1, respectFlipped: true, hints: nil)
            NSColor(white: 1, alpha: 0.25).setStroke(); shape.lineWidth = 2; shape.stroke()
            NSGraphicsContext.restoreGraphicsState()
        }

        // the tick, top right
        let tick = NSRect(x: bounds.maxX - 46, y: 18, width: 28, height: 28)
        let ring = NSBezierPath(ovalIn: tick)
        if selected {
            brandOrange.setFill(); ring.fill()
            let c = NSBezierPath(); c.move(to: NSPoint(x: tick.minX + 7, y: tick.midY + 1)); c.line(to: NSPoint(x: tick.minX + 12, y: tick.midY + 6)); c.line(to: NSPoint(x: tick.maxX - 7, y: tick.midY - 6))
            c.lineWidth = 3; c.lineCapStyle = .round; c.lineJoinStyle = .round; NSColor.white.setStroke(); c.stroke()
        } else {
            NSColor(white: 0, alpha: 0.5).setFill(); ring.fill()
            NSColor(white: 1, alpha: 0.6).setStroke(); ring.lineWidth = 2; ring.stroke()
        }

        func line(_ text: String, _ size: CGFloat, _ color: NSColor, _ y: CGFloat, _ height: CGFloat) {
            let p = NSMutableParagraphStyle(); p.alignment = .center; p.lineBreakMode = .byWordWrapping
            (text as NSString).draw(in: NSRect(x: 16, y: y, width: bounds.width - 32, height: height), withAttributes: [.font: appFont(size), .foregroundColor: color, .paragraphStyle: p])
        }
        line(name.uppercased(), 30, .white, 274, 38)
        line(detail, 14, NSColor(white: 0.75, alpha: 1), 312, 20)
        line(status, 13, statusColor, 338, 40)
        if let f = progress {
            let bar = NSRect(x: 40, y: 380, width: bounds.width - 80, height: 6)
            NSColor(white: 1, alpha: 0.12).setFill(); NSBezierPath(roundedRect: bar, xRadius: 3, yRadius: 3).fill()
            brandOrange.setFill(); NSBezierPath(roundedRect: NSRect(x: bar.minX, y: bar.minY, width: max(6, bar.width * CGFloat(min(1, max(0, f)))), height: 6), xRadius: 3, yRadius: 3).fill()
        }
        line("SEE THE GAMES", 12, brandOrange, listLink.minY + 4, 18)
    }
}
