import AppKit
import CoreText
import IOKit
import IOKit.usb

// MARK: - the font: the same pixel face Nebulos uses (res/font/hylian_pixel.ttf, copied into the program by build_app.sh)

let pixelDescriptor: CTFontDescriptor? = {
    guard let url = Bundle.main.url(forResource: "hylian_pixel", withExtension: "ttf") else { return nil }
    CTFontManagerRegisterFontsForURL(url as CFURL, .process, nil)
    return (CTFontManagerCreateFontDescriptorsFromURL(url as CFURL) as? [CTFontDescriptor])?.first
}()

func appFont(_ size: CGFloat) -> NSFont {
    if let d = pixelDescriptor, let f = NSFont(descriptor: d as NSFontDescriptor, size: size) { return f }
    return .systemFont(ofSize: size)
}

/// Gives every label, button and menu under `v` the pixel face (keeping the size it already had, or 13).
func restyle(_ v: NSView) {
    if let t = v as? NSTextField { t.font = appFont(t.font?.pointSize ?? 13) }
    else if let b = v as? NSButton { b.font = appFont(13) }
    else if let p = v as? NSPopUpButton { p.font = appFont(13); p.bezelColor = brandOrange; p.menu?.items.forEach { $0.attributedTitle = NSAttributedString(string: $0.title, attributes: [.font: appFont(13)]) } }
    else if let tv = v as? NSTableView { tv.tableColumns.forEach { $0.headerCell.font = appFont(13) } }
    else if let tx = v as? NSTextView { tx.font = appFont(12) }
    v.subviews.forEach(restyle)
}

// MARK: - what the Python scripts report

struct Game: Decodable {
    let key, title, how, file: String
    let core: String?
    let found, supported: Bool
    let size: Int64
    let note: String?
    let onDevice: Bool?
}

// MARK: - the order Nebulos shows its games in (kept in step with ui/NebulosRoot.kt and ui/ReleaseOrder.kt)

enum NebulosOrder {
    static let series: [(String, String)] = [("metroid prime", "Metroid Prime"), ("metroid - prime", "Metroid Prime"), ("metroid", "Metroid"),
        ("the legend of zelda", "The Legend of Zelda"), ("super mario", "Super Mario"), ("sly ", "Sly Cooper"), ("jak ", "Jak and Daxter"),
        ("ratchet ", "Ratchet & Clank"), ("pokemon", "Pokemon"), ("pokémon", "Pokemon"), ("dark cloud", "Dark Cloud"), ("god of war", "God of War")]
    static let pinned = ["The Legend of Zelda", "Metroid", "Metroid Prime", "Super Mario", "PS2"]
    static let ps2Cores: Set<String> = ["jak", "darkcloud", "darkchronicle", "ico", "sotc", "gow"]
    static let release: [String: [String]] = [
        "Metroid": ["=metroid", "zero mission", "metroid - ii", "samus returns", "super metroid", "fusion", "other m", "dread"],
        "Metroid Prime": ["prime", "echoes", "prime 2", "hunters", "prime 3", "corruption", "trilogy", "federation force", "prime 4"],
        "The Legend of Zelda": ["=the legend of zelda", "zelda ii", "adventure of link", "a link to the past", "awakening dx", "awakening", "ocarina of time", "ocarina of time 3d", "mask",
            "mask 3d", "oracle of seasons", "oracle of ages", "four swords", "wind waker", "wind waker hd", "four swords adventures", "minish cap",
            "twilight princess", "twilight princess hd", "phantom hourglass", "spirit tracks", "skyward sword", "a link between worlds",
            "triforce heroes", "breath of the wild", "tears of the kingdom", "echoes of wisdom"],
        "Super Mario": ["=super mario bros", "super mario bros 2", "super mario bros 3", "super mario land", "super mario world", "super mario land 2",
            "super mario all-stars", "super mario world 2", "super mario 64", "super mario sunshine", "super mario bros new", "super mario galaxy",
            "super mario bros wii", "super mario galaxy 2", "super mario 3d land", "super mario bros new 2", "super mario bros u deluxe",
            "super mario 3d world", "super mario odyssey", "super mario bros wonder"],
        "Sly Cooper": ["thievius", "sly 2", "sly 3"],
        "Jak and Daxter": ["jak and daxter", "jak ii", "jak 3", "jak x"],
        "Ratchet & Clank": ["=ratchet & clank", "going commando", "up your arsenal", "deadlocked"],
        "Pokemon": ["- red version", "- firered", "- silver version", "- ruby version", "- emerald", "- brilliant diamond"],
        "Dark Cloud": ["=dark cloud", "dark cloud 2"],
        "God of War": ["=god of war", "god of war ii"],
    ]

    static func seriesOf(_ title: String) -> String? { series.first { title.lowercased().hasPrefix($0.0) }?.1 }
    static func isOtherM(_ title: String) -> Bool { title.range(of: "^metroid\\W*other\\W*m\\b", options: [.regularExpression, .caseInsensitive]) != nil }
    static func rank(_ series: String, _ title: String) -> Int {
        guard let keys = release[series] else { return Int.max }
        let t = title.lowercased().replacingOccurrences(of: "é", with: "e").trimmingCharacters(in: .whitespaces)
        var best = -1, bestLen = -1
        for (i, k) in keys.enumerated() {
            let exact = k.hasPrefix("=")
            let hit = exact ? t == String(k.dropFirst()) : t.contains(k)
            let len = exact ? Int.max : k.count
            if hit && len > bestLen { best = i; bestLen = len }
        }
        return best < 0 ? Int.max : best
    }
    /// true when `a` comes before `b` in Nebulos's list.
    static func before(_ a: Game, _ b: Game) -> Bool {
        func heading(_ g: Game) -> String? { ps2Cores.contains(g.core ?? "") ? "PS2" : seriesOf(g.title) }
        func pin(_ g: Game) -> Int { pinned.firstIndex(of: heading(g) ?? "") ?? pinned.count }
        func place(_ g: Game) -> String { (seriesOf(g.title) ?? g.title).lowercased() }
        func rel(_ g: Game) -> Int { seriesOf(g.title).map { rank($0, g.title) } ?? 0 }
        if pin(a) != pin(b) { return pin(a) > pin(b) }
        if place(a) != place(b) { return place(a) > place(b) }
        if isOtherM(a.title) != isOtherM(b.title) { return !isOtherM(a.title) }
        if rel(a) != rel(b) { return rel(a) < rel(b) }
        return a.title.lowercased() < b.title.lowercased()
    }
}

struct Device: Decodable {
    let serial, model: String
    let installed, allFiles: Bool
    let freeBytes: Int64
    let card: Bool?
    let cardFreeBytes: Int64?
}

// MARK: - saved choices

enum Settings {
    static let d = UserDefaults.standard
    static var roms: String { get { d.string(forKey: "roms") ?? "" } set { d.set(newValue, forKey: "roms") } }
    static var keys: String { get { d.string(forKey: "keys") ?? "" } set { d.set(newValue, forKey: "keys") } }
    /// The games the user ticked. Never set yet (nil): the games already on the device are ticked.
    static var chosen: Set<String>? {
        get { d.object(forKey: "chosen") == nil ? nil : Set(d.stringArray(forKey: "chosen") ?? []) }
        set { if let v = newValue { d.set(Array(v).sorted(), forKey: "chosen") } else { d.removeObject(forKey: "chosen") } }
    }
    /// A Nebulos app file the user picked, used only when none is bundled with this program.
    /// Where the big game data goes: "internal" or "card".
    /// "boxart" (each game as its box art in a grid) or "list" (the game names in lists)
    static var view: String { get { d.string(forKey: "view") ?? "list" } set { d.set(newValue, forKey: "view") } }
    static var storage: String { get { d.string(forKey: "storage") ?? "internal" } set { d.set(newValue, forKey: "storage") } }
    /// How long each game took last time (seconds), and how fast copies to the device ran (bytes per second): the sync's time estimate learns from them.
    static var jobSeconds: [String: Double] { get { d.dictionary(forKey: "jobSeconds") as? [String: Double] ?? [:] } set { d.set(newValue, forKey: "jobSeconds") } }
    static var copySpeed: Double { get { d.double(forKey: "copySpeed") } set { d.set(newValue, forKey: "copySpeed") } }
    static var apk: String { get { d.string(forKey: "apk") ?? "" } set { d.set(newValue, forKey: "apk") } }
    /// The Nebulos app file to put on the device: the one inside this program, else the one the user picked.
    static var apkPath: String {
        if let u = Bundle.main.url(forResource: "Nebulos", withExtension: "apk") { return u.path }
        return apk
    }
    static var apkBundled: Bool { Bundle.main.url(forResource: "Nebulos", withExtension: "apk") != nil }
}

// MARK: - the Switch keys: uploaded into the app (a private copy), not pointed at by a path

enum KeysStore {
    static var stored: URL {
        let dir = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0].appendingPathComponent("Accreator", isDirectory: true)
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true, attributes: [.posixPermissions: 0o700])
        return dir.appendingPathComponent("prod.keys")
    }
    static var isInstalled: Bool { FileManager.default.fileExists(atPath: stored.path) }

    /// Copies the chosen file into the app (replacing any earlier upload); the scripts are pointed at the copy.
    @discardableResult static func upload(_ path: String) -> Bool {
        let dst = stored
        if path != dst.path {
            try? FileManager.default.removeItem(at: dst)
            do { try FileManager.default.copyItem(atPath: path, toPath: dst.path) } catch { return false }
        }
        try? FileManager.default.setAttributes([.posixPermissions: 0o600], ofItemAtPath: dst.path)
        Settings.keys = dst.path
        return true
    }

    /// What is installed: the newest master key (the Switch firmware generation the keys reach) and how many keys.
    static func summary() -> String? {
        guard isInstalled, let text = try? String(contentsOf: stored, encoding: .utf8) else { return nil }
        var newest = -1, count = 0
        for line in text.split(whereSeparator: \.isNewline) {
            guard let eq = line.firstIndex(of: "=") else { continue }
            count += 1
            let name = line[..<eq].trimmingCharacters(in: .whitespaces)
            if name.hasPrefix("master_key_"), let n = Int(name.dropFirst("master_key_".count), radix: 16), !name.hasPrefix("master_key_source"), n > newest { newest = n }
        }
        guard count > 0 else { return "no keys found in this file" }
        return (newest >= 0 ? "master key \(String(format: "%02X", newest)) · " : "") + "\(count) keys"
    }
}

// MARK: - running the scripts

let builderDir: String = {
    if let u = Bundle.main.url(forResource: "builder_dir", withExtension: "txt"), let s = try? String(contentsOf: u, encoding: .utf8) {
        return s.trimmingCharacters(in: .whitespacesAndNewlines)
    }
    return ProcessInfo.processInfo.environment["NEBULOS_BUILDER_DIR"] ?? FileManager.default.currentDirectoryPath
}()

func pythonProcess(_ args: [String]) -> Process {
    let p = Process()
    p.executableURL = URL(fileURLWithPath: "/usr/bin/env")
    p.arguments = ["python3", "-u", builderDir + "/sync.py"] + args
    var env = ProcessInfo.processInfo.environment
    env["PATH"] = "/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin"
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    p.environment = env
    p.currentDirectoryURL = URL(fileURLWithPath: builderDir)
    return p
}

/// A short command whose whole output is wanted (JSON).
func capture(_ args: [String], env: [String: String] = [:], _ completion: @escaping (Int32, String) -> Void) {
    DispatchQueue.global().async {
        let p = pythonProcess(args)
        if !env.isEmpty { p.environment = (p.environment ?? [:]).merging(env) { $1 } }
        let pipe = Pipe()
        p.standardOutput = pipe
        p.standardError = FileHandle.nullDevice
        do { try p.run() } catch { DispatchQueue.main.async { completion(-1, "\(error)") }; return }
        let data = pipe.fileHandleForReading.readDataToEndOfFile()
        p.waitUntilExit()
        DispatchQueue.main.async { completion(p.terminationStatus, String(decoding: data, as: UTF8.self)) }
    }
}

/// A long command: every output line (stdout and stderr together) is handed over on the main thread.
func stream(_ args: [String], line: @escaping (String) -> Void, finished: @escaping (Int32) -> Void) -> Process {
    let p = pythonProcess(args)
    let pipe = Pipe()
    p.standardOutput = pipe
    p.standardError = pipe
    var buffer = Data()
    let lock = NSLock()
    func drain(_ flush: Bool) {
        lock.lock()
        var lines: [String] = []
        while let i = buffer.firstIndex(of: 10) {
            lines.append(String(decoding: buffer[buffer.startIndex..<i], as: UTF8.self))
            buffer.removeSubrange(buffer.startIndex...i)
        }
        if flush && !buffer.isEmpty { lines.append(String(decoding: buffer, as: UTF8.self)); buffer.removeAll() }
        lock.unlock()
        if !lines.isEmpty { DispatchQueue.main.async { lines.forEach(line) } }
    }
    pipe.fileHandleForReading.readabilityHandler = { h in
        let d = h.availableData
        if d.isEmpty { return }
        lock.lock(); buffer.append(d); lock.unlock()
        drain(false)
    }
    p.terminationHandler = { p in
        pipe.fileHandleForReading.readabilityHandler = nil
        let rest = pipe.fileHandleForReading.readDataToEndOfFile()
        lock.lock(); buffer.append(rest); lock.unlock()
        drain(true)
        DispatchQueue.main.async { finished(p.terminationStatus) }
    }
    do { try p.run() } catch { DispatchQueue.main.async { line("could not start python3: \(error)"); finished(-1) } }
    return p
}

/// Stops a process and everything it started (the copy programs under it).
func killTree(_ pid: Int32) {
    let r = Process()
    let pipe = Pipe()
    r.executableURL = URL(fileURLWithPath: "/usr/bin/pgrep")
    r.arguments = ["-P", "\(pid)"]
    r.standardOutput = pipe
    try? r.run()
    r.waitUntilExit()
    let kids = String(decoding: pipe.fileHandleForReading.readDataToEndOfFile(), as: UTF8.self).split(separator: "\n").compactMap { Int32($0) }
    kids.forEach(killTree)
    kill(pid, SIGTERM)
}

func sizeText(_ b: Int64) -> String {
    if b <= 0 { return "" }
    return b >= 1 << 30 ? String(format: "%.1f GB", Double(b) / 1073741824) : String(format: "%.0f MB", max(1, Double(b) / 1048576))
}

// MARK: - the left list's title is the games folder: click shows its path, double-click chooses another

final class FolderTitle: NSTextField {
    var onClick: (Int) -> Void = { _ in }
    override func mouseDown(with event: NSEvent) { onClick(event.clickCount) }
    override func resetCursorRects() { addCursorRect(bounds, cursor: .pointingHand) }
}

// MARK: - the Sync button: the word "Sync" on an orange square ("Stop" while a sync runs)

final class SyncButton: NSButton {
    var busy = false { didSet { needsDisplay = true } }
    override func draw(_ dirtyRect: NSRect) {
        let w = bounds.width, h = bounds.height
        let text = (busy ? "Stop" : "Sync").uppercased() as NSString
        let attrs: [NSAttributedString.Key: Any] = [.font: appFont(18), .foregroundColor: NSColor.white]
        let size = text.size(withAttributes: attrs)
        text.draw(at: NSPoint(x: (w - size.width) / 2, y: (h - size.height) / 2), withAttributes: attrs)
    }
}

// MARK: - the progress bar, in Nebulos's orange (the system bar cannot be recolored)

final class OrangeBar: NSView {
    var doubleValue: Double = 0 { didSet { needsDisplay = true } }
    override var intrinsicContentSize: NSSize { NSSize(width: NSView.noIntrinsicMetric, height: 8) }
    override func draw(_ dirtyRect: NSRect) {
        let r = bounds
        NSColor(white: 1, alpha: 0.12).setFill()
        NSBezierPath(roundedRect: r, xRadius: r.height / 2, yRadius: r.height / 2).fill()
        let w = max(r.height, r.width * CGFloat(min(1, max(0, doubleValue))))
        NSColor(srgbRed: 1.0, green: 0x6B / 255.0, blue: 0x4A / 255.0, alpha: 1).setFill()   // BrandOrange 0xFF6B4A
        NSBezierPath(roundedRect: NSRect(x: 0, y: 0, width: w, height: r.height), xRadius: r.height / 2, yRadius: r.height / 2).fill()
    }
}

// MARK: - a tickable game's row carries a small check box (orange with a white tick when ticked)

/// The small check box of a game: an outline, or Nebulos orange with a white "+" (to add) or "-" (to remove) when ticked.
func drawTickBox(_ box: NSRect, marked: Bool, minus: Bool) {
    let orange = NSColor(srgbRed: 1.0, green: 0x6B / 255.0, blue: 0x4A / 255.0, alpha: 1)
    let path = NSBezierPath(roundedRect: box, xRadius: 2, yRadius: 2)
    if marked {
        orange.setFill(); path.fill()
        let sign = NSBezierPath()
        sign.move(to: NSPoint(x: box.minX + 3, y: box.midY)); sign.line(to: NSPoint(x: box.maxX - 3, y: box.midY))
        if !minus { sign.move(to: NSPoint(x: box.midX, y: box.minY + 3)); sign.line(to: NSPoint(x: box.midX, y: box.maxY - 3)) }
        sign.lineWidth = 1.8; sign.lineCapStyle = .round
        NSColor.white.setStroke(); sign.stroke()
    } else {
        NSColor(white: 1, alpha: 0.45).setStroke()
        path.lineWidth = 1; path.stroke()
    }
}

/// The loading bar of the game being synced: orange filled from the left by `frac`, or (no `frac`: a step with no measurable progress) a band sliding across.
func syncFillRect(in r: NSRect, frac: Double?, phase: Double) -> NSRect {
    if let f = frac { return NSRect(x: r.minX, y: r.minY, width: r.width * CGFloat(min(1, max(0, f))), height: r.height) }
    let bw = r.width * 0.3
    let x = r.minX + CGFloat(phase) * (r.width + bw) - bw
    let clipped = NSRect(x: x, y: r.minY, width: bw, height: r.height).intersection(r)
    return clipped.isNull ? .zero : clipped
}

/// A small green check mark (a game that is finished while the sync goes on).
func drawDoneCheck(_ box: NSRect, flipped: Bool = false) {
    let p = NSBezierPath()
    let lo = flipped ? box.maxY - 3 : box.minY + 3, hi = flipped ? box.minY + 2.5 : box.maxY - 2.5   // (a table row's y axis points down)
    p.move(to: NSPoint(x: box.minX + 2, y: box.midY)); p.line(to: NSPoint(x: box.minX + 5, y: lo)); p.line(to: NSPoint(x: box.maxX - 1.5, y: hi))
    p.lineWidth = 2; p.lineCapStyle = .round; p.lineJoinStyle = .round
    NSColor.systemGreen.setStroke(); p.stroke()
}

final class HighlightRow: NSTableRowView {
    var marked = false
    var minus = false   // the right list marks games to take off the device: "-" instead of "+"
    var boxed = false   // a game that can be ticked gets a small check box at the left
    var dim = false, active = false, done = false   // while a sync runs: all rows are greyed; the game being synced carries the bar; finished ones a check
    var frac: Double? { didSet { needsDisplay = true } }
    var phase = 0.0 { didSet { needsDisplay = true } }
    override func drawBackground(in dirtyRect: NSRect) {
        if active {
            brandOrange.withAlphaComponent(0.15).setFill(); bounds.fill()
            brandOrange.withAlphaComponent(0.6).setFill(); syncFillRect(in: bounds, frac: frac, phase: phase).fill()
        }
        guard boxed else { return }   // (no row highlight: the check box alone shows what is ticked)
        let box = NSRect(x: 9, y: bounds.midY - 6, width: 12, height: 12)
        if done { drawDoneCheck(box, flipped: isFlipped); return }
        if dim && !active { NSGraphicsContext.current?.cgContext.setAlpha(0.35) }
        drawTickBox(box, marked: marked, minus: minus)
    }
}

// MARK: - the Box Art view: a grid of tiles, each a game's box art with its check box below

final class TickBox: NSView {
    var marked = false { didSet { needsDisplay = true } }
    var minus = false { didSet { needsDisplay = true } }
    var done = false { didSet { needsDisplay = true } }
    override var intrinsicContentSize: NSSize { NSSize(width: 16, height: 16) }
    override func draw(_ dirtyRect: NSRect) {
        let r = NSRect(x: 2, y: 2, width: 12, height: 12)
        if done { drawDoneCheck(r) } else { drawTickBox(r, marked: marked, minus: minus) }
    }
}

final class GameTile: NSView {
    var onClick: (() -> Void)?
    var menuProvider: (() -> NSMenu?)?
    let fill = NSView()      // the loading bar, laid over the cover of the game being synced
    var active = false { didSet { fill.isHidden = !active; needsLayout = true } }
    var frac: Double? { didSet { needsLayout = true } }
    var phase = 0.0 { didSet { needsLayout = true } }
    override init(frame: NSRect) {
        super.init(frame: frame)
        fill.wantsLayer = true
        fill.layer?.backgroundColor = brandOrange.withAlphaComponent(0.6).cgColor
        fill.layer?.cornerRadius = 6
        fill.isHidden = true
        addSubview(fill)
    }
    required init?(coder: NSCoder) { fatalError() }
    override func layout() {
        super.layout()
        fill.frame = active ? syncFillRect(in: bounds, frac: frac, phase: phase) : .zero
    }
    override func mouseDown(with event: NSEvent) { onClick?() }
    override func menu(for event: NSEvent) -> NSMenu? { menuProvider?() }
}

/// Always four covers across, shoulder to shoulder with the same gap everywhere: the covers grow and shrink with the list's width.
final class FourWideLayout: NSCollectionViewFlowLayout {
    static let gap: CGFloat = 10
    override func prepare() {
        let w = collectionView?.bounds.width ?? 480
        let g = FourWideLayout.gap
        let tileW = max(40, floor((w - 5 * g) / 4))
        itemSize = NSSize(width: tileW, height: tileW)       // square covers
        minimumInteritemSpacing = g
        minimumLineSpacing = g
        let side = max(g, floor((w - 4 * tileW - 3 * g) / 2))   // what is left over is split evenly left and right
        sectionInset = NSEdgeInsets(top: g, left: side, bottom: g, right: side)
        super.prepare()
    }
    override func shouldInvalidateLayout(forBoundsChange newBounds: NSRect) -> Bool { newBounds.width != collectionView?.bounds.width }
}

/// How a game looks while a sync runs: everything greyed (`dim`), the one being synced carries the bar (`active`, `frac`/`phase`), finished ones a check (`done`).
struct SyncLook { var dim = false, active = false, done = false; var frac: Double?; var phase = 0.0 }

final class GameGridItem: NSCollectionViewItem {
    static let id = NSUserInterfaceItemIdentifier("GameGridItem")
    let tile = GameTile(), art = NSImageView(), caption = NSTextField(wrappingLabelWithString: ""), box = TickBox(), boxBack = NSView()

    override func loadView() {
        view = tile
        art.imageScaling = .scaleProportionallyUpOrDown
        art.imageAlignment = .alignCenter
        art.wantsLayer = true
        art.layer?.cornerRadius = 6
        art.layer?.masksToBounds = true
        art.layer?.backgroundColor = NSColor(white: 0.13, alpha: 1).cgColor
        caption.alignment = .center
        caption.font = appFont(11)
        caption.textColor = .white
        // the check box sits INSIDE the cover, in its lower right corner, on a dark rounded backing so it shows on any art
        boxBack.wantsLayer = true
        boxBack.layer?.backgroundColor = NSColor(white: 0, alpha: 0.6).cgColor
        boxBack.layer?.cornerRadius = 5
        for v in [art, caption, boxBack, box] as [NSView] { v.translatesAutoresizingMaskIntoConstraints = false }
        tile.addSubview(art); tile.addSubview(tile.fill); tile.addSubview(caption); tile.addSubview(boxBack); tile.addSubview(box)
        NSLayoutConstraint.activate([
            art.topAnchor.constraint(equalTo: tile.topAnchor), art.bottomAnchor.constraint(equalTo: tile.bottomAnchor),
            art.leadingAnchor.constraint(equalTo: tile.leadingAnchor), art.trailingAnchor.constraint(equalTo: tile.trailingAnchor),
            caption.centerYAnchor.constraint(equalTo: art.centerYAnchor), caption.leadingAnchor.constraint(equalTo: art.leadingAnchor, constant: 6), caption.trailingAnchor.constraint(equalTo: art.trailingAnchor, constant: -6),
            box.trailingAnchor.constraint(equalTo: tile.trailingAnchor, constant: -8), box.bottomAnchor.constraint(equalTo: tile.bottomAnchor, constant: -8),
            box.widthAnchor.constraint(equalToConstant: 16), box.heightAnchor.constraint(equalToConstant: 16),
            boxBack.centerXAnchor.constraint(equalTo: box.centerXAnchor), boxBack.centerYAnchor.constraint(equalTo: box.centerYAnchor),
            boxBack.widthAnchor.constraint(equalToConstant: 24), boxBack.heightAnchor.constraint(equalToConstant: 24),
        ])
    }

    /// `image` nil: no box art for this game: its name fills the tile instead.
    func configure(_ g: Game, image: NSImage?, marked: Bool, minus: Bool, selectable: Bool, sync: SyncLook = SyncLook()) {
        art.image = image
        caption.isHidden = image != nil
        caption.stringValue = g.title
        art.toolTip = g.title
        box.marked = marked; box.minus = minus; box.done = sync.done; box.isHidden = !(selectable || sync.done); boxBack.isHidden = box.isHidden
        tile.alphaValue = !g.supported ? 0.4 : (sync.dim && !sync.active ? 0.4 : 1)
        tile.frac = sync.frac; tile.phase = sync.phase; tile.active = sync.active
    }
}

// MARK: - the window

final class Controller: NSObject, NSTableViewDataSource, NSTableViewDelegate, NSMenuDelegate, NSCollectionViewDataSource {
    let window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 1160, height: 760), styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
    let folderTitle = FolderTitle(labelWithString: "")
    let keysLabel = NSTextField(labelWithString: "")
    var keysButton: NSButton?
    let apkLabel = NSTextField(labelWithString: "")
    let devicePopup = NSPopUpButton()
    let storagePopup = NSPopUpButton()
    let installedLabel = NSTextField(labelWithString: "")   // device status, shown in the Paths panel
    let filesLabel = NSTextField(labelWithString: "")
    let freeLabel = NSTextField(labelWithString: "")
    let deviceHint = NSTextField(wrappingLabelWithString: "")
    let connectGuide = NSTextField(wrappingLabelWithString: "")   // the walk-through for connecting a device, drawn over the empty right-hand pane
    let table = NSTableView()          // games on the Mac that are not in Nebulos yet
    let deviceTable = NSTableView()    // games in Nebulos on the device
    var left: [Game] = [], right: [Game] = []
    var adds = Set<String>(), removals = Set<String>()
    let log = NSTextView()
    let progress = OrangeBar()
    let summary = NSTextField(wrappingLabelWithString: "")
    let leftCount = FolderTitle(labelWithString: ""), rightCount = FolderTitle(labelWithString: "")   // "N selected" at the end of each list's header; double-click: select all / none
    var plan: [(key: String, est: Double)] = [], finished = Set<String>(), currentKey = "", jobStart: Date?, tick: Timer?   // the sync's jobs and their time estimates
    var syncing = false, currentTitle = "", stepText = "", copyText = ""   // what the bottom text tells while a sync runs
    var sampleTime = Date(), sampleBytes: Int64 = 0, sampleLabel = "", speed = 0.0
    var jobsDone = 0.0, jobsTotal = 1.0
    let leftGrid = NSCollectionView(), rightGrid = NSCollectionView()   // the Box Art view's two grids
    var listScrolls: [NSScrollView] = [], gridScrolls: [NSScrollView] = []
    var artImages: [String: NSImage] = [:], artMissing = Set<String>()
    var pulled = false, pullObserver: Any?   // pull-down refresh of the left list
    let syncButton = SyncButton(title: "", target: nil, action: nil)
    var sortKey = "title", sortAscending = true

    var games: [Game] = []
    var status: [String: String] = [:]
    var devices: [Device] = []
    var running: Process?
    var stopped = false
    var activity: NSObjectProtocol?
    let pathsPanel = NSView()
    var pathsMonitor: Any?
    let pathsButton = NSButton(title: "Paths", target: nil, action: nil)
    let wirelessButton = NSButton(title: "Go wireless", target: nil, action: nil)
    let updateButton = NSButton(title: "Send update", target: nil, action: nil)

    var serial: String { devices.indices.contains(devicePopup.indexOfSelectedItem) ? devices[devicePopup.indexOfSelectedItem].serial : "" }
    var device: Device? { devices.indices.contains(devicePopup.indexOfSelectedItem) ? devices[devicePopup.indexOfSelectedItem] : nil }

    func start() {
        window.title = "Accreator"
        window.center()
        if !Settings.apkBundled && Settings.apk.isEmpty {
            let guess = (builderDir as NSString).deletingLastPathComponent + "/app/build/outputs/apk/release/app-release.apk"
            if FileManager.default.fileExists(atPath: guess) { Settings.apk = guess }
        }

        func pathRow(_ title: String, _ label: NSTextField, _ action: Selector, button: String = "Choose...") -> NSStackView {
            let t = NSTextField(labelWithString: title)
            t.widthAnchor.constraint(equalToConstant: 210).isActive = true
            label.lineBreakMode = .byTruncatingMiddle
            label.setContentHuggingPriority(.defaultLow, for: .horizontal)
            let b = NSButton(title: button, target: self, action: action)
            let row = NSStackView(views: [t, label, b])
            row.spacing = 8
            return row
        }
        func statusRow(_ title: String, _ value: NSView) -> NSStackView {
            let t = NSTextField(labelWithString: title)
            t.widthAnchor.constraint(equalToConstant: 210).isActive = true
            let row = NSStackView(views: [t, value])
            row.spacing = 8
            return row
        }
        let divider = NSBox(); divider.boxType = .separator
        let rows = NSStackView(views: [
            pathRow("Switch prod.keys", keysLabel, #selector(chooseKeys), button: "Upload..."),
        ] + (Settings.apkBundled ? [] : [pathRow("Nebulos app file (.apk)", apkLabel, #selector(chooseApk))]) + [
            divider,
            statusRow("Nebulos installed", installedLabel),
            statusRow("All files access", filesLabel),
            statusRow("Free in device storage", freeLabel),
            deviceHint,
        ])
        divider.widthAnchor.constraint(equalTo: rows.widthAnchor).isActive = true
        keysButton = rows.arrangedSubviews.compactMap { $0 as? NSStackView }.first { $0.arrangedSubviews.contains(keysLabel) }?.arrangedSubviews.last as? NSButton
        // keys chosen by an older version by path: take a private copy of them now
        if !Settings.keys.isEmpty {
            if Settings.keys != KeysStore.stored.path, FileManager.default.fileExists(atPath: Settings.keys) { KeysStore.upload(Settings.keys) }
            else if !KeysStore.isInstalled { Settings.keys = "" }
        } else if KeysStore.isInstalled { Settings.keys = KeysStore.stored.path }
        rows.orientation = .vertical
        rows.alignment = .leading
        rows.spacing = 6
        // The paths live in a drop-down panel behind a button at the top right, drawn over the window's own content (it never leaves the window)
        pathsPanel.wantsLayer = true
        pathsPanel.layer?.backgroundColor = NSColor(white: 0.16, alpha: 1).cgColor
        pathsPanel.layer?.borderColor = NSColor.separatorColor.cgColor
        pathsPanel.layer?.borderWidth = 1
        pathsPanel.layer?.cornerRadius = 10
        pathsPanel.shadow = { let sh = NSShadow(); sh.shadowBlurRadius = 12; sh.shadowColor = NSColor.black.withAlphaComponent(0.4); sh.shadowOffset = NSSize(width: 0, height: -4); return sh }()
        pathsPanel.isHidden = true
        rows.translatesAutoresizingMaskIntoConstraints = false
        pathsPanel.addSubview(rows)
        NSLayoutConstraint.activate([
            rows.leadingAnchor.constraint(equalTo: pathsPanel.leadingAnchor, constant: 16), rows.trailingAnchor.constraint(equalTo: pathsPanel.trailingAnchor, constant: -16),
            rows.topAnchor.constraint(equalTo: pathsPanel.topAnchor, constant: 16), rows.bottomAnchor.constraint(equalTo: pathsPanel.bottomAnchor, constant: -16),
        ])
        // Just a floating gear (no frame, no word); it turns orange when the panel holds something that needs attention
        pathsButton.title = ""
        pathsButton.image = NSImage(systemSymbolName: "gearshape.fill", accessibilityDescription: "Settings")?.withSymbolConfiguration(NSImage.SymbolConfiguration(pointSize: 20, weight: .regular))
        pathsButton.imagePosition = .imageOnly
        pathsButton.isBordered = false
        pathsButton.contentTintColor = .white
        pathsButton.toolTip = "Settings"
        pathsButton.target = self
        pathsButton.action = #selector(togglePaths)
        let header = NSStackView(views: [NSView(), pathsButton])
        header.spacing = 8

        devicePopup.target = self
        devicePopup.action = #selector(devicePicked)
        storagePopup.target = self
        storagePopup.action = #selector(storageChanged)
        wirelessButton.target = self
        wirelessButton.action = #selector(goWireless)
        wirelessButton.bezelStyle = .rounded
        wirelessButton.isHidden = true   // (only while the device is on the cable: see deviceChanged)
        updateButton.target = self
        updateButton.action = #selector(sendUpdate)
        updateButton.bezelStyle = .rounded
        updateButton.isHidden = true
        let deviceMenus = NSStackView(views: [devicePopup, storagePopup, updateButton, wirelessButton])   // device and where its game data goes, side by side
        deviceMenus.spacing = 8
        storagePopup.isHidden = true   // (only shown when there is a choice: see fillStorage)
        deviceHint.textColor = .systemRed
        deviceHint.font = appFont(12)
        deviceHint.isHidden = true

        func setup(_ t: NSTableView, _ cols: [(String, String, Double)]) -> NSScrollView {
            for (id, title, w) in cols {
                let c = NSTableColumn(identifier: NSUserInterfaceItemIdentifier(id))
                c.title = title
                c.headerCell.attributedStringValue = NSAttributedString(string: title, attributes: [.font: appFont(13), .foregroundColor: NSColor.white])
                c.width = w
                if id == "title" { c.minWidth = 150 }
                do { c.sortDescriptorPrototype = NSSortDescriptor(key: id, ascending: true) }
                t.addTableColumn(c)
            }
            t.columnAutoresizingStyle = .lastColumnOnlyAutoresizingStyle
            t.headerView = nil   // the bar above each list (folder path / device menu) is its header
            t.dataSource = self
            t.delegate = self
            t.target = self
            t.action = #selector(rowClicked(_:))   // a click on a game ticks it (it is then drawn highlighted)
            t.rowHeight = 20
            let sc = NSScrollView()
            sc.documentView = t
            sc.hasVerticalScroller = true
            sc.wantsLayer = true
            sc.layer?.cornerRadius = 8   // slightly rounded corners
            sc.layer?.masksToBounds = true
            sc.heightAnchor.constraint(greaterThanOrEqualToConstant: 300).isActive = true
            return sc
        }
        for t in [table, deviceTable] { let m = NSMenu(); m.delegate = self; m.autoenablesItems = false; t.menu = m }   // right-click a game: what is known about it
        let leftScroll = setup(table, [("title", "Game", 520)])
        let rightScroll = setup(deviceTable, [("title", "Game", 520)])
        func makeGrid(_ grid: NSCollectionView) -> NSScrollView {
            grid.collectionViewLayout = FourWideLayout()
            grid.dataSource = self
            grid.isSelectable = false
            grid.backgroundColors = [.black]
            grid.register(GameGridItem.self, forItemWithIdentifier: GameGridItem.id)
            let sc = NSScrollView()
            sc.documentView = grid
            sc.hasVerticalScroller = true
            sc.drawsBackground = true
            sc.backgroundColor = .black
            sc.wantsLayer = true
            sc.layer?.cornerRadius = 8
            sc.layer?.masksToBounds = true
            sc.heightAnchor.constraint(greaterThanOrEqualToConstant: 300).isActive = true
            sc.isHidden = true
            return sc
        }
        let leftGridScroll = makeGrid(leftGrid), rightGridScroll = makeGrid(rightGrid)
        connectGuide.font = appFont(14)
        connectGuide.textColor = .white
        connectGuide.isHidden = true
        connectGuide.translatesAutoresizingMaskIntoConstraints = false
        let guideHost = NSView()   // the guide sits in the right grid's own background, so it shows whenever that grid has no tiles
        guideHost.addSubview(connectGuide)
        NSLayoutConstraint.activate([
            connectGuide.topAnchor.constraint(equalTo: guideHost.topAnchor, constant: 24),
            connectGuide.leadingAnchor.constraint(equalTo: guideHost.leadingAnchor, constant: 24),
            connectGuide.trailingAnchor.constraint(equalTo: guideHost.trailingAnchor, constant: -24),
        ])
        rightGrid.backgroundView = guideHost
        listScrolls = [leftScroll, rightScroll]; gridScrolls = [leftGridScroll, rightGridScroll]
        func heading(_ t: String) -> NSTextField { let l = NSTextField(labelWithString: t); l.font = appFont(14); return l }
        // Both columns start with a 26 pt bar: the left one's title, and over the right list the device menu, centered (it names the device whose games the list shows)
        let leftHead = NSView(), rightHead = NSView()
        let leftTitle = folderTitle
        leftTitle.font = appFont(14)
        leftTitle.lineBreakMode = .byTruncatingMiddle
        leftTitle.toolTip = "The games folder: every game in it and in the folders inside it is listed (folders starting with _ or . are skipped). Double-click to choose another folder."
        leftTitle.onClick = { [weak self] n in
            guard self?.running == nil else { return }
            if Settings.roms.isEmpty || n >= 2 { self?.chooseRoms() }
        }
        for (count, isLeft) in [(leftCount, true), (rightCount, false)] {
            count.font = appFont(12)
            count.textColor = brandOrange
            count.toolTip = "Double-click: select all games in this list, or none if all are selected"
            count.onClick = { [weak self] n in if n >= 2 { self?.selectAll(left: isLeft) } }
        }
        for (bar, item, centered) in [(leftHead, leftTitle as NSView, true), (rightHead, deviceMenus as NSView, true)] {
            item.translatesAutoresizingMaskIntoConstraints = false
            bar.addSubview(item)
            bar.heightAnchor.constraint(equalToConstant: 26).isActive = true
            item.centerYAnchor.constraint(equalTo: bar.centerYAnchor).isActive = true
            if centered { item.centerXAnchor.constraint(equalTo: bar.centerXAnchor).isActive = true; item.leadingAnchor.constraint(greaterThanOrEqualTo: bar.leadingAnchor).isActive = true; item.trailingAnchor.constraint(lessThanOrEqualTo: bar.trailingAnchor).isActive = true }
            else { item.leadingAnchor.constraint(equalTo: bar.leadingAnchor).isActive = true }
        }
        // "N selected" centered under each list (double-click it: select all, or none when all are selected)
        var countBars: [NSView] = []
        for count in [leftCount, rightCount] {
            let bar = NSView()
            count.translatesAutoresizingMaskIntoConstraints = false
            bar.addSubview(count)
            NSLayoutConstraint.activate([
                bar.heightAnchor.constraint(equalToConstant: 36),
                count.centerXAnchor.constraint(equalTo: bar.centerXAnchor),
                count.centerYAnchor.constraint(equalTo: bar.centerYAnchor),
            ])
            countBars.append(bar)
        }
        let leftCol = NSStackView(views: [leftHead, leftScroll, leftGridScroll, countBars[0]])
        let rightCol = NSStackView(views: [rightHead, rightScroll, rightGridScroll, countBars[1]])
        countBars[0].widthAnchor.constraint(equalTo: leftCol.widthAnchor).isActive = true
        countBars[1].widthAnchor.constraint(equalTo: rightCol.widthAnchor).isActive = true
        leftHead.widthAnchor.constraint(equalTo: leftCol.widthAnchor).isActive = true
        rightHead.widthAnchor.constraint(equalTo: rightCol.widthAnchor).isActive = true
        for c in [leftCol, rightCol] { c.orientation = .vertical; c.alignment = .leading; c.spacing = 6 }
        leftScroll.widthAnchor.constraint(equalTo: leftCol.widthAnchor).isActive = true
        rightScroll.widthAnchor.constraint(equalTo: rightCol.widthAnchor).isActive = true
        leftGridScroll.widthAnchor.constraint(equalTo: leftCol.widthAnchor).isActive = true
        rightGridScroll.widthAnchor.constraint(equalTo: rightCol.widthAnchor).isActive = true
        // The two lists side by side, close together; the Sync button sits centered below them
        let tableScroll = NSStackView(views: [leftCol, rightCol])
        tableScroll.orientation = .horizontal
        tableScroll.distribution = .fillEqually
        tableScroll.alignment = .top
        tableScroll.spacing = 12
        // The Sync button sits in the row under the lists, centered between the two "Games to ..." counts, right up against the boxes
        let listsArea = NSView()
        tableScroll.translatesAutoresizingMaskIntoConstraints = false
        syncButton.translatesAutoresizingMaskIntoConstraints = false
        listsArea.addSubview(tableScroll)
        listsArea.addSubview(syncButton)
        NSLayoutConstraint.activate([
            tableScroll.leadingAnchor.constraint(equalTo: listsArea.leadingAnchor), tableScroll.trailingAnchor.constraint(equalTo: listsArea.trailingAnchor),
            tableScroll.topAnchor.constraint(equalTo: listsArea.topAnchor), tableScroll.bottomAnchor.constraint(equalTo: listsArea.bottomAnchor),
            syncButton.centerXAnchor.constraint(equalTo: listsArea.centerXAnchor),
            syncButton.centerYAnchor.constraint(equalTo: countBars[0].centerYAnchor),
        ])

        // Pull the left list down past its top (rubber band) far enough and the folder is scanned again
        leftScroll.verticalScrollElasticity = .allowed
        leftScroll.contentView.postsBoundsChangedNotifications = true
        pullObserver = NotificationCenter.default.addObserver(forName: NSView.boundsDidChangeNotification, object: leftScroll.contentView, queue: .main) { [weak self, weak leftScroll] _ in
            guard let self = self, let clip = leftScroll?.contentView else { return }
            let over = -(clip.bounds.origin.y + clip.contentInsets.top)   // how far the list is pulled past its top
            if over > 70, !self.pulled {
                self.pulled = true
                if self.running == nil { self.check() }
            } else if over <= 1 { self.pulled = false }
        }
        leftGridScroll.verticalScrollElasticity = .allowed
        leftGridScroll.contentView.postsBoundsChangedNotifications = true
        NotificationCenter.default.addObserver(forName: NSView.boundsDidChangeNotification, object: leftGridScroll.contentView, queue: .main) { [weak self, weak leftGridScroll] _ in
            guard let self = self, let clip = leftGridScroll?.contentView else { return }
            let over = -(clip.bounds.origin.y + clip.contentInsets.top)
            if over > 70, !self.pulled { self.pulled = true; if self.running == nil { self.check() } } else if over <= 1 { self.pulled = false }
        }
        syncButton.target = self; syncButton.action = #selector(syncOrStop)
        // A squarish orange button carrying a sync symbol (two arrows chasing each other); it shows a stop square while a sync runs
        syncButton.isBordered = false
        syncButton.title = ""
        syncButton.wantsLayer = true
        syncButton.layer?.backgroundColor = brandOrange.cgColor
        syncButton.layer?.cornerRadius = 8
        syncButton.setButtonType(.momentaryChange)
        syncButton.widthAnchor.constraint(equalToConstant: 96).isActive = true
        syncButton.heightAnchor.constraint(equalToConstant: 34).isActive = true
        showSyncSymbol(busy: false)
        syncButton.keyEquivalent = "\r"

        progress.isHidden = true   // only there while something is being copied
        summary.textColor = .secondaryLabelColor
        summary.alignment = .center

        log.isEditable = false
        log.font = appFont(12)
        let logScroll = NSScrollView()
        logScroll.documentView = log
        logScroll.hasVerticalScroller = true
        logScroll.heightAnchor.constraint(greaterThanOrEqualToConstant: 160).isActive = true
        log.autoresizingMask = [.width]

        let stack = NSStackView(views: [header, listsArea, progress, summary])
        stack.orientation = .vertical
        stack.alignment = .leading
        stack.spacing = 10
        stack.edgeInsets = NSEdgeInsets(top: 16, left: 16, bottom: 16, right: 16)
        for v in [listsArea, progress, header, summary] { v.widthAnchor.constraint(equalTo: stack.widthAnchor, constant: -32).isActive = true }
        let root = NSView()
        stack.translatesAutoresizingMaskIntoConstraints = false
        pathsPanel.translatesAutoresizingMaskIntoConstraints = false
        root.addSubview(stack)
        root.addSubview(pathsPanel)   // on top of the stack
        let wide = pathsPanel.widthAnchor.constraint(equalToConstant: 700); wide.priority = .defaultHigh
        NSLayoutConstraint.activate([
            stack.leadingAnchor.constraint(equalTo: root.leadingAnchor), stack.trailingAnchor.constraint(equalTo: root.trailingAnchor),
            stack.topAnchor.constraint(equalTo: root.topAnchor), stack.bottomAnchor.constraint(equalTo: root.bottomAnchor),
            pathsPanel.trailingAnchor.constraint(equalTo: root.trailingAnchor, constant: -16),
            pathsPanel.leadingAnchor.constraint(greaterThanOrEqualTo: root.leadingAnchor, constant: 16),
            pathsPanel.topAnchor.constraint(equalTo: header.bottomAnchor, constant: 4), wide,
        ])
        window.contentView = root
        window.appearance = NSAppearance(named: .darkAqua)   // the window itself keeps the system's dark grey; only the two game lists are true black (below)
        for t in [table, deviceTable] { t.backgroundColor = .black; t.enclosingScrollView?.backgroundColor = .black; t.enclosingScrollView?.drawsBackground = true }
        log.backgroundColor = .black
        restyle(root)
        applyView()
        window.makeKeyAndOrderFront(nil)
        updateLabels()
        watchUSB()
        refreshDevices()   // scans the folder once the device is known (what is on it decides the right-hand list)
    }

    @objc func togglePaths() {
        setPaths(pathsPanel.isHidden)
    }

    func setPaths(_ show: Bool) {
        pathsPanel.isHidden = !show
        if let m = pathsMonitor { NSEvent.removeMonitor(m); pathsMonitor = nil }
        if show {   // a click anywhere outside the panel (and its button) closes it again
            pathsMonitor = NSEvent.addLocalMonitorForEvents(matching: [.leftMouseDown, .rightMouseDown]) { [weak self] e in
                guard let self = self, e.window === self.window, let root = self.window.contentView else { return e }
                let p = root.convert(e.locationInWindow, from: nil)
                if !self.pathsPanel.frame.contains(p) && !self.pathsButton.convert(self.pathsButton.bounds, to: root).contains(p) { self.setPaths(false) }
                return e
            }
        }
    }

    // MARK: labels and state

    func updateLabels() {
        func show(_ l: NSTextField, _ v: String, _ none: String) { l.stringValue = v.isEmpty ? none : v; l.textColor = v.isEmpty ? .systemRed : .labelColor }
        folderTitle.stringValue = Settings.roms.isEmpty ? "Choose ROM folder" : Settings.roms   // always the whole path
        folderTitle.textColor = Settings.roms.isEmpty ? .systemRed : .labelColor
        if let sum = KeysStore.summary() { keysLabel.stringValue = sum; keysLabel.textColor = .labelColor }
        else { keysLabel.stringValue = "none uploaded (needed for the Switch games)"; keysLabel.textColor = .systemRed }
        keysButton?.title = KeysStore.isInstalled ? "Upload different..." : "Upload..."
        show(apkLabel, Settings.apk, "not chosen")
        if Settings.apkBundled { apkLabel.stringValue = "bundled with this program" }
    }

    /// The Game header of each list says how many games are ticked in it.
    func updateHeaders() {
        func games(_ n: Int, _ what: String) -> String { "\(n) \(n == 1 ? "Game" : "Games") to \(what)" }
        leftCount.stringValue = games(left.filter { $0.supported && $0.found && isChosen($0) }.count, "Add")
        rightCount.stringValue = games(right.filter { $0.supported && !isChosen($0) }.count, "Remove")
    }

    func showSyncSymbol(busy: Bool) {
        syncButton.busy = busy
        syncButton.toolTip = busy ? "Stop" : "Sync"
    }

    func setBusy(_ busy: Bool) {
        progress.isHidden = true      // (the bar is on the game being synced instead)
        syncing = busy
        for c in [devicePopup, storagePopup, pathsButton] as [NSControl] { c.isEnabled = !busy }
        if busy { setPaths(false) }
        animTimer?.invalidate(); animTimer = nil; activeFrac = nil
        tick?.invalidate(); tick = nil
        if busy {
            currentTitle = ""; stepText = ""; copyText = ""; currentKey = ""; jobStart = nil; finished = []; worked = []
            plan = plannedJobs(); worked = Set(plan.map { $0.key })
            refreshSyncText()
            tick = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in self?.refreshSyncText() }   // (the time left counts down on its own)
            animTimer = Timer.scheduledTimer(withTimeInterval: 1.0 / 30, repeats: true) { [weak self] _ in self?.animateActive() }
        } else { plan = [] }
        reloadTables()
        showSyncSymbol(busy: busy)   // one button: it starts the sync, and while one runs it stops it
        if busy {
            activity = ProcessInfo.processInfo.beginActivity(options: [.idleSystemSleepDisabled, .userInitiated], reason: "Copying games to the device")
        } else if let a = activity { ProcessInfo.processInfo.endActivity(a); activity = nil }
    }

    func append(_ s: String) {
        log.textStorage?.append(NSAttributedString(string: s + "\n", attributes: [.font: appFont(12), .foregroundColor: NSColor.labelColor]))
        log.scrollToEndOfDocument(nil)
    }

    /// Right-click on a game: its name, how it gets onto the device, and its size, as a small menu.
    func menuNeedsUpdate(_ menu: NSMenu) {
        menu.removeAllItems()
        let t = menu === table.menu ? table : deviceTable
        let rows = t === table ? left : right
        guard t.clickedRow >= 0, t.clickedRow < rows.count else { return }
        infoMenu(for: rows[t.clickedRow]).items.forEach { let it = $0.copy() as! NSMenuItem; menu.addItem(it) }
    }

    func infoMenu(for g: Game) -> NSMenu {
        let menu = NSMenu(); menu.autoenablesItems = false
        var lines = [g.title, howText(g)]
        if let n = g.note, g.supported, !n.isEmpty { lines.append(n) }
        if g.size > 0 { lines.append(sizeText(g.size)) }
        for (i, l) in lines.enumerated() {
            let it = NSMenuItem(title: l, action: nil, keyEquivalent: "")
            it.attributedTitle = NSAttributedString(string: l.uppercased(), attributes: [.font: appFont(i == 0 ? 14 : 12)])
            it.isEnabled = true
            menu.addItem(it)
        }
        return menu
    }

    func howText(_ g: Game) -> String {
        if !g.supported { return g.note ?? "no core for this game yet" }
        switch g.how {
        case "switch", "mp4": return "prepared on this Mac"
        case "jak": return "prepared on this Mac"
        case "manual": return "data kept on the device"
        default: return "private copy on the device"
        }
    }

    /// Wanted on the device afterwards: a game already there stays unless marked for removal; any other must be ticked to be added.
    func isChosen(_ g: Game) -> Bool { g.found && g.supported && (g.onDevice == true ? !removals.contains(g.key) : adds.contains(g.key)) }

    // MARK: how the games look while a sync runs

    var activeFrac: Double?, animPhase = 0.0, animTimer: Timer?, worked = Set<String>()

    func syncLook(_ g: Game) -> SyncLook {
        guard syncing else { return SyncLook() }
        let finishedKey = finished.contains(g.key)
        // only games the sync actually works on get a check (the ones ticked to add or remove, or that needed work): the games that just stay put do not
        let done = finishedKey && worked.contains(g.key)
        return SyncLook(dim: true, active: !finishedKey && g.key == currentKey, done: done, frac: activeFrac, phase: animPhase)
    }

    /// Moves the sliding band (and the bar) on the game being synced: only its row / tile is touched.
    func animateActive() {
        guard syncing, !currentKey.isEmpty else { return }
        animPhase += 0.02; if animPhase > 1 { animPhase = 0 }
        for (rows, t, grid) in [(left, table, leftGrid), (right, deviceTable, rightGrid)] {
            guard let i = rows.firstIndex(where: { $0.key == currentKey }), !finished.contains(currentKey) else { continue }
            if let v = t.rowView(atRow: i, makeIfNecessary: false) as? HighlightRow { v.active = true; v.frac = activeFrac; v.phase = animPhase }
            if let it = grid.item(at: IndexPath(item: i, section: 0)) as? GameGridItem { it.tile.active = true; it.tile.frac = activeFrac; it.tile.phase = animPhase }
        }
    }

    func reloadTables() {
        left = games.filter { $0.onDevice != true }
        right = games.filter { $0.onDevice == true }
        table.reloadData(); deviceTable.reloadData()
        leftGrid.reloadData(); rightGrid.reloadData()
    }

    // MARK: the layout: list on the left, art on the right

    /// Fixed layout: the games on the computer (left) are a list, the games on the device (right) are shown as art.
    func applyView() {
        listScrolls[0].isHidden = false; gridScrolls[0].isHidden = true
        listScrolls[1].isHidden = true; gridScrolls[1].isHidden = false
        reloadTables()
    }

    /// The small box art for a game, from the program's own boxart folder (nil when there is none: the tile shows the game's name).
    func boxArt(for g: Game) -> NSImage? {
        let name = (g.file as NSString).deletingPathExtension
        if let i = artImages[name] { return i }
        if artMissing.contains(name) { return nil }
        // the clean square; a game without one falls back to the marked square, then the plain cover
        for sub in ["boxart/square_clean", "boxart/square", "boxart"] {
            if let url = Bundle.main.url(forResource: name, withExtension: "jpg", subdirectory: sub), let img = NSImage(contentsOf: url) { artImages[name] = img; return img }
        }
        artMissing.insert(name)
        return nil
    }

    func collectionView(_ collectionView: NSCollectionView, numberOfItemsInSection section: Int) -> Int { collectionView === leftGrid ? left.count : right.count }

    func collectionView(_ collectionView: NSCollectionView, itemForRepresentedObjectAt indexPath: IndexPath) -> NSCollectionViewItem {
        let isLeft = collectionView === leftGrid
        let g = (isLeft ? left : right)[indexPath.item]
        let item = collectionView.makeItem(withIdentifier: GameGridItem.id, for: indexPath) as! GameGridItem
        item.configure(g, image: boxArt(for: g), marked: isLeft ? isChosen(g) : (g.supported && !isChosen(g)), minus: !isLeft, selectable: isLeft ? (g.found && g.supported) : g.supported, sync: syncLook(g))
        item.tile.onClick = { [weak self] in self?.toggleGame(g, inLeft: isLeft) }
        item.tile.menuProvider = { [weak self] in self?.infoMenu(for: g) }
        return item
    }

    @objc func rowClicked(_ t: NSTableView) {
        guard t.clickedRow >= 0 else { return }
        let rows = t === table ? left : right
        guard t.clickedRow < rows.count else { return }
        toggleGame(rows[t.clickedRow], inLeft: t === table)
    }

    /// Ticks or unticks a game (from a row of the list or a tile of the grid).
    func toggleGame(_ g: Game, inLeft: Bool) {
        guard running == nil else { return }
        if inLeft {
            guard g.found && g.supported else { return }
            if adds.contains(g.key) { adds.remove(g.key) } else { adds.insert(g.key) }
        } else {
            guard g.supported else { return }
            if removals.contains(g.key) { removals.remove(g.key) } else { removals.insert(g.key) }
        }
        status[g.key] = baseStatus(g)
        reloadTables()
        updateSummary()
    }

    func tableView(_ tableView: NSTableView, shouldSelectRow row: Int) -> Bool { false }

    func tableView(_ tableView: NSTableView, rowViewForRow row: Int) -> NSTableRowView? {
        let rows = tableView === table ? left : right
        let v = HighlightRow()
        if row < rows.count {
            let g = rows[row]
            v.marked = tableView === table ? isChosen(g) : (g.supported && !isChosen(g))
            v.boxed = tableView === table ? (g.found && g.supported) : g.supported
            v.minus = tableView !== table
            let l = syncLook(g)
            v.dim = l.dim; v.active = l.active; v.done = l.done; v.frac = l.frac; v.phase = l.phase
        }
        return v
    }

    /// Double-click a list's "N selected": tick every game in that list; again with all ticked: untick them all.
    func selectAll(left isLeft: Bool) {
        guard running == nil else { return }
        if isLeft {
            let all = left.filter { $0.supported && $0.found }
            let on = !all.allSatisfy { isChosen($0) }
            for g in all { if on { adds.insert(g.key) } else { adds.remove(g.key) } }
        } else {
            let all = right.filter { $0.supported }
            let on = !all.allSatisfy { !isChosen($0) }
            for g in all { if on { removals.insert(g.key) } else { removals.remove(g.key) } }
        }
        refreshStatus(); reloadTables(); updateSummary()
    }

    func applySort() {
        func val(_ g: Game) -> String {
            switch sortKey {
            case "how": return howText(g).lowercased()
            case "status": return (status[g.key] ?? "").lowercased()
            default: return g.title.lowercased()
            }
        }
        games.sort { a, b in
            if a.supported != b.supported { return a.supported }
            if sortKey == "title" { return sortAscending ? NebulosOrder.before(a, b) : NebulosOrder.before(b, a) }
            switch sortKey {
            case "size": if a.size != b.size { return sortAscending ? a.size < b.size : a.size > b.size }
            case "send":
                let x = isChosen(a), y = isChosen(b)
                if x != y { return sortAscending ? x && !y : !x && y }
            default:
                let x = val(a), y = val(b)
                if x != y { return sortAscending ? x < y : x > y }
            }
            return a.title.lowercased() < b.title.lowercased()
        }
    }

    func tableView(_ tableView: NSTableView, sortDescriptorsDidChange old: [NSSortDescriptor]) {
        guard let d = tableView.sortDescriptors.first, let k = d.key else { return }
        sortKey = k; sortAscending = d.ascending
        applySort(); reloadTables()
    }

    func baseStatus(_ g: Game) -> String {
        if !g.supported { return "" }
        let on = isChosen(g)
        if on { return g.onDevice == true ? "on the device" : "will be added" }
        return g.onDevice == true ? "will be removed" : ""
    }

    func refreshStatus() { games.forEach { status[$0.key] = baseStatus($0) } }

    func updateSummary() {
        updateHeaders()
        guard !syncing else { return }
        let supported = games.filter { $0.supported }
        let chosen = supported.filter { isChosen($0) }
        let add = chosen.filter { $0.onDevice != true }
        let remove = supported.filter { !isChosen($0) && $0.onDevice == true }
        let total = add.reduce(Int64(0)) { $0 + $1.size }
        var parts: [String] = []   // (only the space left after the sync: the counts are no longer shown)
        summary.stringValue = ""
        summary.textColor = .secondaryLabelColor
        if storageFree > 0 && total > 0 {
            let removed = remove.reduce(Int64(0)) { $0 + $1.size }
            let need = total, have = storageFree + removed
            if need > have { parts.append("Not enough space (need \(sizeText(need)), \(sizeText(have)) free)"); summary.textColor = .systemRed }
            else { parts.append("\(sizeText(have - need)) left after") }
        }
        let eta = plannedJobs().reduce(0) { $0 + $1.est }
        if eta > 0 { parts.append("takes about \(durationText(eta + 10))") }
        summary.stringValue = games.isEmpty ? "" : parts.joined(separator: "  ·  ")
    }

    // MARK: choices

    func pick(files: Bool, message: String, _ done: @escaping (String) -> Void) {
        let p = NSOpenPanel()
        p.message = message
        p.canChooseFiles = files
        p.canChooseDirectories = !files
        p.allowsMultipleSelection = false
        p.begin { r in if r == .OK, let u = p.url { done(u.path) } }
    }

    @objc func chooseRoms() { pick(files: false, message: "Choose the folder that holds your game files") { Settings.roms = $0; self.updateLabels(); self.check() } }
    @objc func chooseKeys() {
        pick(files: true, message: "Choose your prod.keys (dumped from your own Switch): a copy is kept inside this program") { path in
            if KeysStore.upload(path) { self.updateLabels(); if !Settings.roms.isEmpty { self.check() } }
            else { self.alert("Could not copy the keys", "The file could not be read.") }
        }
    }
    @objc func chooseApk() { pick(files: true, message: "Choose the Nebulos app file (.apk)") { Settings.apk = $0; self.updateLabels() } }

    // MARK: device

    // MARK: the device list follows the USB port: anything plugged in or pulled out makes the Mac tell us

    var usbPending: DispatchWorkItem?

    func watchUSB() {
        guard let port = IONotificationPortCreate(kIOMainPortDefault) else { return }
        IONotificationPortSetDispatchQueue(port, DispatchQueue.main)
        let me = Unmanaged.passUnretained(self).toOpaque()
        let callback: IOServiceMatchingCallback = { refcon, iterator in
            var armed = false
            while case let o = IOIteratorNext(iterator), o != 0 { IOObjectRelease(o); armed = true }
            _ = armed
            if let r = refcon { Unmanaged<Controller>.fromOpaque(r).takeUnretainedValue().usbChanged() }
        }
        for kind in [kIOFirstMatchNotification, kIOTerminatedNotification] {
            var it: io_iterator_t = 0
            guard IOServiceAddMatchingNotification(port, kind, IOServiceMatching("IOUSBHostDevice"), callback, me, &it) == KERN_SUCCESS else { continue }
            while case let o = IOIteratorNext(it), o != 0 { IOObjectRelease(o) }   // (arms the notification; the devices already there are not news)
        }
    }

    func usbChanged() {
        usbPending?.cancel()
        let w = DispatchWorkItem { [weak self] in self?.autoRefresh(retry: true) }
        usbPending = w
        DispatchQueue.main.asyncAfter(deadline: .now() + 2.0, execute: w)   // (adb needs a moment to notice a new device; several events come in a burst)
    }

    func autoRefresh(retry: Bool) {
        guard running == nil else { return }
        let before = devices.map { $0.serial }, selected = serial
        loadDevices(then: {
            if let i = self.devices.firstIndex(where: { $0.serial == selected }) { self.devicePopup.selectItem(at: i); self.deviceChanged() }
            let changed = self.devices.map { $0.serial } != before || self.serial != selected
            if changed { if !Settings.roms.isEmpty { self.check() } }
            else if retry { DispatchQueue.main.asyncAfter(deadline: .now() + 3.0) { self.autoRefresh(retry: false) } }   // (adb can be a few seconds behind the port)
        })
    }

    var connectionGuide = ""

    /// The guide in a plain system font with room between lines and steps (the pixel font is hard to read at this length): the first line as a heading, each numbered step hanging under its number.
    func styledGuide(_ text: String) -> NSAttributedString {
        let out = NSMutableAttributedString()
        let lines = text.components(separatedBy: "\n").filter { !$0.isEmpty }
        for (i, line) in lines.enumerated() {
            let numbered = line.range(of: #"^\d\.\s"#, options: .regularExpression) != nil
            let para = NSMutableParagraphStyle()
            para.lineSpacing = 4
            para.paragraphSpacing = numbered ? 14 : 12
            if numbered { para.headIndent = 26; para.firstLineHeadIndent = 0 }
            let heading = i == 0 && lines.count > 1
            let font = heading ? NSFont.systemFont(ofSize: 17, weight: .semibold) : NSFont.systemFont(ofSize: 15)
            let a = NSMutableAttributedString(string: line + (i == lines.count - 1 ? "" : "\n"), attributes: [
                .font: font, .paragraphStyle: para, .foregroundColor: heading ? brandOrange : NSColor(white: 0.92, alpha: 1)])
            if numbered { a.addAttributes([.font: NSFont.systemFont(ofSize: 15, weight: .bold), .foregroundColor: brandOrange], range: NSRange(location: 0, length: 2)) }
            out.append(a)
        }
        return out
    }
    var deviceWatch: Timer?

    /// With no device the Nova may be unplugged, USB debugging may be off, or the Allow prompt on the device may be waiting: ask adb and say which step is next.
    func loadConnectionGuide() {
        capture(["connection"]) { _, text in
            struct State: Decodable { let serial: String; let state: String }
            struct Info: Decodable { let adb: Bool; let states: [State] }
            let info = try? JSONDecoder().decode(Info.self, from: Data(text.utf8))
            let steps = """
            To connect your device (it only has to be done once):
            1. On the device open Settings > About, and tap "Build number" seven times to turn on Developer options.
            2. Open Settings > System > Developer options and switch on "USB debugging".
            3. Plug the device into this Mac with a USB cable that carries data (some cables only charge). If the device asks for a USB mode, pick "File transfer".
            4. On the device tap "Allow" when it asks "Allow USB debugging?" (tick "Always allow from this computer").
            Once it is connected you can press "Go wireless" (next to the device name): after that the cable is optional while the device and this Mac are on the same Wi-Fi.
            This list updates by itself when the device shows up.
            """
            if info == nil || info?.adb == false {
                self.connectionGuide = "Accreator needs Android's adb tool and cannot find it. Install it (in Terminal: brew install --cask android-platform-tools, or download \"SDK Platform-Tools\" from developer.android.com and put it in ~/Library/Android/sdk/platform-tools), then press Refresh.\n\n" + steps
            } else if let u = info?.states.first(where: { $0.state == "unauthorized" }) {
                self.connectionGuide = "The device (\(u.serial)) is plugged in but waiting for you: unlock it and tap \"Allow\" on the \"Allow USB debugging?\" question (tick \"Always allow from this computer\"). If no question appears, unplug the cable, plug it in again, or switch USB debugging off and on in Developer options."
            } else if let o = info?.states.first(where: { $0.state == "offline" }) {
                self.connectionGuide = "The device (\(o.serial)) is plugged in but not answering: unplug the cable and plug it in again. If it stays offline, switch USB debugging off and on in Developer options."
            } else if let o = info?.states.first {
                self.connectionGuide = "adb sees \"\(o.serial)\" in the state \"\(o.state)\": unplug and plug it in again, then press Refresh."
            } else {
                self.connectionGuide = steps
            }
            if self.devices.isEmpty { self.deviceChanged() }
        }
    }

    /// While there is no device, look again every few seconds (tapping Allow on the device makes no USB event).
    func watchForDevice() {
        deviceWatch?.invalidate(); deviceWatch = nil
        guard devices.isEmpty else { return }
        deviceWatch = Timer.scheduledTimer(withTimeInterval: 4.0, repeats: true) { [weak self] _ in
            guard let self = self, self.running == nil else { return }
            self.loadDevices(then: { if !self.devices.isEmpty && !Settings.roms.isEmpty { self.check() } })
        }
    }

    @objc func refreshDevices() { loadDevices(then: { if !Settings.roms.isEmpty { self.check() } }) }

    func loadDevices(then done: @escaping () -> Void) {
        capture(["devices"]) { code, text in
            self.devices = (try? JSONDecoder().decode([Device].self, from: Data(text.utf8))) ?? []
            self.devicePopup.removeAllItems()
            let models = self.devices.map { $0.model }
            self.devices.forEach { d in self.devicePopup.addItem(withTitle: models.filter { $0 == d.model }.count > 1 ? "\(d.model) (\(d.serial))" : d.model) }   // (the serial only tells two of the same model apart)
            if self.devices.isEmpty { self.devicePopup.addItem(withTitle: "no device: plug it in with USB") }
            if !self.devices.isEmpty { self.connectionGuide = "" }
            self.deviceChanged()
            if self.devices.isEmpty { self.loadConnectionGuide() }
            self.watchForDevice()
            restyle(self.devicePopup); restyle(self.storagePopup)
            self.styleHeaderPopups()
            done()
        }
    }

    /// The two places the big game data can go, with what each has free; the card only when one is in the device.
    /// The device and storage menus are drawn as plain header text, like the folder path above the other list (an arrow appears only when there is something to choose).
    func styleHeaderPopups() {
        for p in [devicePopup, storagePopup] {
            p.isBordered = false
            p.font = appFont(14)
            (p.cell as? NSPopUpButtonCell)?.arrowPosition = p.numberOfItems > 1 ? .arrowAtBottom : .noArrow
            for it in p.itemArray { it.attributedTitle = NSAttributedString(string: it.title, attributes: [.font: appFont(14), .foregroundColor: NSColor.labelColor]) }
            p.needsDisplay = true
        }
    }

    func fillStorage() {
        storagePopup.removeAllItems()
        let free = device?.freeBytes ?? 0
        storagePopup.addItem(withTitle: "Internal" + (free > 0 ? " (\(sizeText(free)) free)" : ""))
        storagePopup.lastItem?.representedObject = "internal"
        if device?.card == true {
            storagePopup.addItem(withTitle: "SD card (\(sizeText(device?.cardFreeBytes ?? 0)) free)")
            storagePopup.lastItem?.representedObject = "card"
        } else if Settings.storage == "card" { Settings.storage = "internal" }
        if let i = storagePopup.itemArray.firstIndex(where: { ($0.representedObject as? String) == Settings.storage }) { storagePopup.selectItem(at: i) }
        storagePopup.isHidden = storagePopup.numberOfItems < 2   // nothing to choose between without an SD card
        styleHeaderPopups()
        updateSummary()
    }

    @objc func storageChanged() {
        Settings.storage = (storagePopup.selectedItem?.representedObject as? String) ?? "internal"
        updateSummary()
    }

    var storageFree: Int64 { Settings.storage == "card" ? (device?.cardFreeBytes ?? 0) : (device?.freeBytes ?? 0) }

    /// Switch the cabled device to Wi-Fi debugging; afterwards the cable can go and the device shows up by its address.
    @objc func goWireless() { runWireless(ssid: "", password: "") }

    func runWireless(ssid: String, password: String) {
        guard !serial.isEmpty else { return }
        wirelessButton.isEnabled = false
        wirelessButton.title = "Connecting ..."
        var args = ["wireless", "--serial", serial]
        if !ssid.isEmpty { args += ["--ssid", ssid] }
        capture(args, env: password.isEmpty ? [:] : ["NEBULOS_WIFI_PASSWORD": password]) { _, text in
            struct R: Decodable { let ok: Bool; let message: String; let needsWifi: Bool? }
            let r = try? JSONDecoder().decode(R.self, from: Data(text.utf8))
            self.wirelessButton.isEnabled = true
            self.wirelessButton.title = "Go wireless"
            if r?.needsWifi == true, let creds = self.askWifi(retry: !ssid.isEmpty, note: r?.message ?? "") {
                self.runWireless(ssid: creds.0, password: creds.1); return
            }
            if r?.needsWifi == true { return }   // (the user cancelled the Wi-Fi question)
            self.alert(r?.ok == true ? "Wireless is on" : "Could not go wireless", r?.message ?? "No answer from the sync tool.")
            self.refreshDevices()
        }
    }

    /// The device is not on Wi-Fi: ask for the network to put it on (name and password; the password is passed on once and never stored).
    func askWifi(retry: Bool, note: String) -> (String, String)? {
        let a = NSAlert()
        a.messageText = "Put the device on Wi-Fi"
        a.informativeText = (retry ? note + "\n\n" : "") + "Type the name and password of the Wi-Fi network. Use the same network as this Mac. The password is sent to the device once and Accreator does not keep it. Leave the password empty for an open network."
        let name = NSTextField(frame: NSRect(x: 0, y: 30, width: 280, height: 24)); name.placeholderString = "Network name"
        if let cur = macWifiName() { name.stringValue = cur }
        let pw = NSSecureTextField(frame: NSRect(x: 0, y: 0, width: 280, height: 24)); pw.placeholderString = "Password"
        let box = NSView(frame: NSRect(x: 0, y: 0, width: 280, height: 56)); box.addSubview(name); box.addSubview(pw)
        a.accessoryView = box
        a.addButton(withTitle: "Join"); a.addButton(withTitle: "Cancel")
        a.window.initialFirstResponder = name.stringValue.isEmpty ? name : pw
        guard a.runModal() == .alertFirstButtonReturn, !name.stringValue.isEmpty else { return nil }
        return (name.stringValue, pw.stringValue)
    }

    /// The Wi-Fi network this Mac is on, when macOS says (it may not).
    func macWifiName() -> String? {
        let p = Process(); p.executableURL = URL(fileURLWithPath: "/usr/sbin/networksetup"); p.arguments = ["-getairportnetwork", "en0"]
        let pipe = Pipe(); p.standardOutput = pipe; p.standardError = FileHandle.nullDevice
        guard (try? p.run()) != nil else { return nil }
        let t = String(decoding: pipe.fileHandleForReading.readDataToEndOfFile(), as: UTF8.self)
        guard let r = t.range(of: "Network: ") else { return nil }
        return String(t[r.upperBound...]).trimmingCharacters(in: .whitespacesAndNewlines)
    }

    /// Copy this Accreator's Nebulos app to the device; the device offers it under Settings > Software update.
    @objc func sendUpdate() {
        guard !serial.isEmpty else { return }
        updateButton.isEnabled = false
        updateButton.title = "Sending ..."
        capture(["update", "--serial", serial, "--apk", Settings.apkPath]) { _, text in
            struct R: Decodable { let ok: Bool; let message: String }
            let r = try? JSONDecoder().decode(R.self, from: Data(text.utf8))
            self.updateButton.isEnabled = true
            self.updateButton.title = "Send update"
            self.alert(r?.ok == true ? "Update sent" : "Could not send the update", r?.message ?? "No answer from the sync tool.")
        }
    }

    @objc func devicePicked() { deviceChanged(); if !Settings.roms.isEmpty { check() } }

    @objc func deviceChanged() {
        func flag(_ l: NSTextField, _ on: Bool?, _ yes: String, _ no: String) {
            guard let on = on else { l.stringValue = "-"; l.textColor = .secondaryLabelColor; return }
            l.stringValue = on ? yes : no
            l.textColor = on ? .systemGreen : .systemRed
        }
        guard let d = device else {
            flag(installedLabel, nil, "", ""); flag(filesLabel, nil, "", ""); freeLabel.stringValue = "-"; freeLabel.textColor = .secondaryLabelColor
            connectGuide.attributedStringValue = styledGuide(connectionGuide.isEmpty ? "Looking for a device ..." : connectionGuide)
            connectGuide.isHidden = false
            deviceHint.isHidden = true
            pathsButton.contentTintColor = brandOrange
            wirelessButton.isHidden = true
            updateButton.isHidden = true
            return
        }
        connectGuide.isHidden = true
        wirelessButton.isHidden = d.serial.contains(":")
        updateButton.isHidden = !d.installed
        flag(installedLabel, d.installed, "YES", "NO: Install / Sync puts it on the device")
        flag(filesLabel, d.installed ? d.allFiles : nil, "ON", "OFF")
        freeLabel.stringValue = sizeText(d.freeBytes); freeLabel.textColor = .labelColor
        let problem = d.installed && !d.allFiles
        deviceHint.stringValue = problem ? "Switch All files access on for Nebulos in the device's settings (Apps > Nebulos > Permissions > All files access)." : ""
        deviceHint.textColor = .systemRed
        deviceHint.isHidden = !problem
        pathsButton.contentTintColor = problem ? brandOrange : .white   // (orange when the panel holds something that needs attention)
        restyle(pathsPanel)
        fillStorage()
    }

    // MARK: actions

    @objc func check() {
        guard !Settings.roms.isEmpty else { chooseRoms(); return }
        var args = ["scan", "--roms", Settings.roms, "--storage", Settings.storage]
        if !Settings.keys.isEmpty { args += ["--keys", Settings.keys] }
        if !serial.isEmpty { args += ["--serial", serial] }
        capture(args) { code, text in
            guard let g = try? JSONDecoder().decode([Game].self, from: Data(text.utf8)) else { self.append("could not read the folder"); return }
            self.games = g
            self.status = [:]
            self.refreshStatus()
            self.applySort()
            self.reloadTables()
            self.updateSummary()
        }
    }

    func begin(_ args: [String], title: String, onLine: @escaping (String) -> Void = { _ in }, after: @escaping (Int32) -> Void = { _ in }) {
        guard running == nil else { return }
        setBusy(true)
        append("---- \(title) ----")
        running = stream(args, line: { l in
            if l.hasPrefix("@@") { onLine(l) } else { self.append(l); self.noteStep(l) }
        }, finished: { code in
            self.running = nil
            self.setBusy(false)
            self.append(code == 0 ? "---- finished ----" : "---- stopped or failed ----")
            let wasStopped = self.stopped; self.stopped = false
            if code != 0 && !wasStopped {
                let tail = self.log.string.split(separator: "\n").suffix(8).joined(separator: "\n")
                self.alert("Stopped or failed", tail)
            }
            self.loadDevices(then: {})
            after(code)
        })
    }

    @objc func syncDevice() {
        guard !Settings.roms.isEmpty else { chooseRoms(); return }
        guard device != nil else { alert("No device", "Plug the device in with USB (and allow debugging on it): the list updates by itself."); return }
        guard !Settings.apkPath.isEmpty else { chooseApk(); return }
        let chosen = games.filter { isChosen($0) }
        let remove = games.filter { $0.supported && !isChosen($0) && $0.onDevice == true }
        if chosen.isEmpty && remove.isEmpty { alert("Nothing to do", "Tick the games to put on the device."); return }
        let needsKeys = chosen.contains { $0.how == "switch" || $0.how == "mp4" }
        if needsKeys && Settings.keys.isEmpty { alert("Keys missing", "The Switch games need your prod.keys. Choose them first."); return }
        if !remove.isEmpty {
            let a = NSAlert()
            a.messageText = "Take \(remove.count) game(s) off the device?"
            a.informativeText = remove.map { $0.title }.joined(separator: "\n") + "\n\nTheir game data is deleted from the device to free space. Their saves stay, so ticking them again later brings the progress back."
            a.addButton(withTitle: "Sync")
            a.addButton(withTitle: "Cancel")
            if a.runModal() != .alertFirstButtonReturn { return }
        }
        var args = ["sync", "--roms", Settings.roms, "--apk", Settings.apkPath, "--serial", serial, "--only", chosen.map { $0.key }.joined(separator: ",")]
        if !Settings.keys.isEmpty { args += ["--keys", Settings.keys] }
        args += ["--storage", Settings.storage]
        if let art = Bundle.main.url(forResource: "boxart", withExtension: nil)?.path { args += ["--boxart", art] }   // the small box art goes to the device too (Nebulos's Box Art view)
        progress.doubleValue = 0
        games.forEach { if isChosen($0) { status[$0.key] = "waiting" } else if $0.onDevice == true && $0.supported { status[$0.key] = "waiting to be removed" } }
        reloadTables()
        begin(args, title: "Installing Nebulos and syncing the games", onLine: { l in
            var p = l.split(separator: " ", maxSplits: 3).map(String.init)
            // a game's key can hold spaces (the plain copies are keyed by file name: "Metroid - Fusion.gba"): read it as everything before the state word
            if l.hasPrefix("@@job "), let m = l.range(of: #"^@@job (.+?) (start|done|skipped|failed)(?: (.*))?$"#, options: .regularExpression) {
                let t = String(l[m])
                let re = try! NSRegularExpression(pattern: #"^@@job (.+?) (start|done|skipped|failed)(?: (.*))?$"#)
                if let r = re.firstMatch(in: t, range: NSRange(t.startIndex..., in: t)) {
                    func g(_ i: Int) -> String? { Range(r.range(at: i), in: t).map { String(t[$0]) } }
                    p = ["@@job", g(1) ?? "", g(2) ?? ""] + (g(3).map { [$0] } ?? [])
                }
            }
            if p.count >= 3, p[0] == "@@job" {
                if p[2] == "start" { self.currentKey = p[1]; self.jobStart = Date(); self.activeFrac = nil; self.worked.insert(p[1]) }
                else {
                    if p[2] == "done", !(p.count > 3 && p[3] == "removed"), let st = self.jobStart, self.currentKey == p[1] { var t = Settings.jobSeconds; t[p[1]] = Date().timeIntervalSince(st); Settings.jobSeconds = t }
                    self.finished.insert(p[1])
                }
                if p[2] == "start" { self.currentTitle = self.games.first { $0.key == p[1] }?.title ?? ""; self.stepText = ""; self.copyText = ""; self.refreshSyncText() }
                let text: [String: String] = ["start": "working...", "done": "done", "skipped": "already on the device", "failed": "FAILED"]
                self.status[p[1]] = p.count > 3 && p[3] == "removed" ? "removed" : (text[p[2]] ?? p[2])
                self.reloadTables()
            } else if p.count >= 3, p[0] == "@@progress", let a = Double(p[1]), let b = Double(p[2]), b > 0 {
                self.jobsDone = a; self.jobsTotal = b
                self.progress.doubleValue = a / b
            } else if p.count >= 3, p[0] == "@@copy", let done = Int64(p[1]), let total = Int64(p[2]), total > 0 {
                self.showCopy(done: done, total: total, label: p.count > 3 ? p[3] : "")
            }
        }, after: { _ in self.currentTitle = ""; self.stepText = ""; self.copyText = ""; self.summary.stringValue = ""; self.adds = []; self.removals = []; self.check() })
    }

    /// While a sync runs the text at the bottom says how it is going: the game being worked on (n of m), the step, and the copy's size, speed and time left.
    /// A rough time for one game: what it took last time, else its size at the copy speed seen so far plus the build step the game needs.
    func estimateSeconds(_ g: Game) -> Double {
        if let t = Settings.jobSeconds[g.key] { return t }
        let speed = Settings.copySpeed > 0 ? Settings.copySpeed : 30 * 1_048_576
        let copy = Double(g.size) / speed
        switch g.how {
        case "switch", "mp4", "jak", "extra": return copy + 150
        default: return copy + 20
        }
    }

    func plannedJobs() -> [(key: String, est: Double)] {
        let adds = games.filter { isChosen($0) && $0.onDevice != true }.map { (key: $0.key, est: estimateSeconds($0)) }
        let removes = games.filter { $0.supported && !isChosen($0) && $0.onDevice == true }.map { (key: $0.key, est: 20.0) }
        return adds + removes
    }

    func durationText(_ s: Double) -> String {
        if s < 90 { return "\(max(1, Int(s.rounded()))) s" }
        let m = Int((s / 60).rounded())
        return m < 90 ? "\(m) min" : "\(m / 60) h \(m % 60) min"
    }

    func remainingSeconds() -> Double {
        var rem = 10.0
        for j in plan where !finished.contains(j.key) {
            if j.key == currentKey, let st = jobStart { rem += max(j.est - Date().timeIntervalSince(st), j.est * 0.1) } else { rem += j.est }
        }
        return rem
    }

    func refreshSyncText() {
        guard syncing else { return }
        var head = currentTitle.isEmpty ? "Starting..." : "\(currentTitle)  (\(min(Int(jobsDone) + 1, max(Int(jobsTotal) - 1, 1))) of \(max(Int(jobsTotal) - 1, 1)))"   // (the script counts one step more than there are games: the game list at the end)
        if !plan.isEmpty { head += " · about \(durationText(remainingSeconds())) left" }
        let detail = [stepText, copyText].filter { !$0.isEmpty }.joined(separator: " · ")
        summary.stringValue = detail.isEmpty ? head : head + "\n" + detail
        summary.textColor = .secondaryLabelColor
    }

    /// The newest plain output line says which step the sync is on ("== name ==" lines are headings).
    func noteStep(_ l: String) {
        var t = l.trimmingCharacters(in: .whitespaces)
        guard syncing, !t.isEmpty else { return }
        if t.hasPrefix("=="), t.hasSuffix("==") { t = String(t.dropFirst(2).dropLast(2)).trimmingCharacters(in: .whitespaces); copyText = ""; activeFrac = nil }   // a new step: back to the sliding band until it reports a copy
        stepText = t.count > 80 ? String(t.prefix(79)) + "…" : t
        refreshSyncText()
    }

    /// One progress line from a copy: the bar, the speed (smoothed over the last samples) and the time left.
    func showCopy(done: Int64, total: Int64, label: String) {
        let now = Date()
        if label != sampleLabel || done < sampleBytes { sampleLabel = label; sampleBytes = done; sampleTime = now; speed = 0 }
        else if now.timeIntervalSince(sampleTime) >= 2 {
            let inst = Double(done - sampleBytes) / now.timeIntervalSince(sampleTime)
            speed = speed == 0 ? inst : speed * 0.6 + inst * 0.4
            sampleBytes = done; sampleTime = now
        }
        let frac = Double(done) / Double(total)
        activeFrac = max(activeFrac ?? 0, frac)       // (the game's own bar only moves forward)
        progress.doubleValue = min(1, (jobsDone + frac) / jobsTotal)
        var t = "\(sizeText(done)) of \(sizeText(total))"
        if speed > 0 {
            let left = Double(total - done) / speed
            t += String(format: " · %.1f MB/s · %@ left", speed / 1048576, left >= 90 ? "\(Int(left / 60 + 0.5)) min" : "\(Int(left)) s")
        }
        if done == total, speed > 0 { Settings.copySpeed = Settings.copySpeed > 0 ? Settings.copySpeed * 0.5 + speed * 0.5 : speed }
        copyText = t
        refreshSyncText()
    }

    @objc func syncOrStop() { if running != nil { stop() } else { syncDevice() } }

    @objc func stop() {
        guard let p = running else { return }
        stopped = true
        append("stopping ...")
        killTree(p.processIdentifier)
    }

    func alert(_ title: String, _ text: String) {
        let a = NSAlert()
        a.messageText = title
        a.informativeText = text
        a.runModal()
    }

    // MARK: table

    func numberOfRows(in tableView: NSTableView) -> Int { tableView === table ? left.count : right.count }

    func tableView(_ tableView: NSTableView, viewFor tableColumn: NSTableColumn?, row: Int) -> NSView? {
        let g = tableView === table ? left[row] : right[row]
        let id = tableColumn?.identifier.rawValue ?? ""
        let cell = NSTextField(labelWithString: "")
        cell.font = appFont(13)
        cell.lineBreakMode = .byTruncatingTail
        let st = status[g.key] ?? ""
        switch id {
        case "title": cell.stringValue = g.title
        case "size": cell.stringValue = sizeText(g.size)
        default:
            cell.stringValue = st
            cell.textColor = ["done", "already on the device", "on the device"].contains(st) ? .systemGreen : st == "FAILED" ? .systemRed : .labelColor
        }
        if !g.supported { cell.textColor = .tertiaryLabelColor }
        let look = syncLook(g)
        if look.dim && !look.active { cell.textColor = .tertiaryLabelColor }
        // every cell sits in a wrapper, centered on the row (the Game cell with room at the left for the check box)
        let wrap = NSView()
        cell.translatesAutoresizingMaskIntoConstraints = false
        wrap.addSubview(cell)
        NSLayoutConstraint.activate([
            cell.leadingAnchor.constraint(equalTo: wrap.leadingAnchor, constant: id == "title" ? 22 : 0), cell.trailingAnchor.constraint(equalTo: wrap.trailingAnchor),
            cell.centerYAnchor.constraint(equalTo: wrap.centerYAnchor),
        ])
        return wrap
    }
}

// MARK: - the app

final class AppDelegate: NSObject, NSApplicationDelegate {
    let controller = Controller()
    func applicationDidFinishLaunching(_ n: Notification) {
        let main = NSMenu()
        let appItem = NSMenuItem(); main.addItem(appItem)
        let appMenu = NSMenu(); appItem.submenu = appMenu
        appMenu.addItem(withTitle: "Quit Accreator", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q")
        let editItem = NSMenuItem(); main.addItem(editItem)
        let edit = NSMenu(title: "Edit"); editItem.submenu = edit
        edit.addItem(withTitle: "Copy", action: #selector(NSText.copy(_:)), keyEquivalent: "c")
        edit.addItem(withTitle: "Select All", action: #selector(NSText.selectAll(_:)), keyEquivalent: "a")
        NSApp.mainMenu = main
        controller.start()
        NSApp.activate(ignoringOtherApps: true)
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ s: NSApplication) -> Bool { true }
    func applicationShouldTerminate(_ s: NSApplication) -> NSApplication.TerminateReply {
        if let p = controller.running { killTree(p.processIdentifier) }
        return .terminateNow
    }
}

// Nebulos's orange (#FF6B4A) for everything the system would draw in its blue accent: checkmarks, menu arrows, selection, the default button
UserDefaults.standard.set(1, forKey: "AppleAccentColor")                                 // (system orange, the closest the system has)
UserDefaults.standard.set("1.000000 0.419608 0.290196 Other", forKey: "AppleHighlightColor")   // selection highlight: exactly the Nebulos orange
let brandOrange = NSColor(srgbRed: 1.0, green: 0x6B / 255.0, blue: 0x4A / 255.0, alpha: 1)

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.run()
