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
    let key, title, file, state, note: String
    let bytes: Int64
    let onDevice: Bool
}
struct Package: Decodable {
    let id, name: String
    let games: [Game]
    var playable: [Game] { games.filter { $0.state != "blocked" } }
}
struct Listing: Decodable {
    let packages: [Package]
    let others: [String]      // games on the device that are in no package
}

// MARK: - the order Nebulos shows its games in (kept in step with ui/NebulosRoot.kt and ui/ReleaseOrder.kt)

enum NebulosOrder {
    static let series: [(String, String)] = [("metroid", "Metroid"),
        ("the legend of zelda", "The Legend of Zelda"), ("super mario", "Super Mario"), ("sly ", "Sly Cooper"), ("jak ", "Jak and Daxter"),
        ("ratchet ", "Ratchet & Clank"), ("pokemon", "Pokemon"), ("pokémon", "Pokemon"), ("dark cloud", "Dark Cloud"), ("god of war", "God of War")]
    static let release: [String: [String]] = [
        "Metroid": ["=metroid", "zero mission", "metroid - ii", "samus returns", "super metroid", "fusion", "prime", "prime 2", "prime 3", "other m", "dread", "prime 4"],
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
    /// true when `a` comes before `b` in release order.
    static func before(_ a: String, _ b: String) -> Bool {
        let s = seriesOf(a), t = seriesOf(b)
        let x = s.map { rank($0, a) } ?? Int.max, y = t.map { rank($0, b) } ?? Int.max
        return x != y ? x < y : a.lowercased() < b.lowercased()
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
    /// The packages the user wants on the device. Never set yet (nil): the ones with games already there.
    static var packages: Set<String>? {
        get { d.object(forKey: "packages") == nil ? nil : Set(d.stringArray(forKey: "packages") ?? []) }
        set { if let v = newValue { d.set(Array(v).sorted(), forKey: "packages") } else { d.removeObject(forKey: "packages") } }
    }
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


// Nebulos's orange (#FF6B4A)
let brandOrange = NSColor(srgbRed: 1.0, green: 0x6B / 255.0, blue: 0x4A / 255.0, alpha: 1)
