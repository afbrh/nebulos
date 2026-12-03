import AppKit

// MARK: - what the Python scripts report

struct Game: Decodable {
    let key, title, how, file: String
    let core: String?
    let found, supported: Bool
    let size: Int64
    let note: String?
    let onDevice: Bool?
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
    static var storage: String { get { d.string(forKey: "storage") ?? "internal" } set { d.set(newValue, forKey: "storage") } }
    static var apk: String { get { d.string(forKey: "apk") ?? "" } set { d.set(newValue, forKey: "apk") } }
    /// The Nebulos app file to put on the device: the one inside this program, else the one the user picked.
    static var apkPath: String {
        if let u = Bundle.main.url(forResource: "Nebulos", withExtension: "apk") { return u.path }
        return apk
    }
    static var apkBundled: Bool { Bundle.main.url(forResource: "Nebulos", withExtension: "apk") != nil }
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
func capture(_ args: [String], _ completion: @escaping (Int32, String) -> Void) {
    DispatchQueue.global().async {
        let p = pythonProcess(args)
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

// MARK: - the window

final class Controller: NSObject, NSTableViewDataSource, NSTableViewDelegate {
    let window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 1160, height: 760), styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
    let romsLabel = NSTextField(labelWithString: "")
    let keysLabel = NSTextField(labelWithString: "")
    let apkLabel = NSTextField(labelWithString: "")
    let devicePopup = NSPopUpButton()
    let storagePopup = NSPopUpButton()
    let deviceInfo = NSTextField(wrappingLabelWithString: "")
    let table = NSTableView()          // games on the Mac that are not in Nebulos yet
    let deviceTable = NSTableView()    // games in Nebulos on the device
    var left: [Game] = [], right: [Game] = []
    var adds = Set<String>(), removals = Set<String>()
    let log = NSTextView()
    let progress = NSProgressIndicator()
    let summary = NSTextField(wrappingLabelWithString: "")
    let copyLabel = NSTextField(labelWithString: "")
    var sampleTime = Date(), sampleBytes: Int64 = 0, sampleLabel = "", speed = 0.0
    var jobsDone = 0.0, jobsTotal = 1.0
    let checkButton = NSButton(title: "Scan folder", target: nil, action: nil)
    let syncButton = NSButton(title: "Install / Sync to device", target: nil, action: nil)
    let stopButton = NSButton(title: "Stop", target: nil, action: nil)
    let allBox = NSButton(checkboxWithTitle: "Choose all", target: nil, action: nil)
    let removeAllBox = NSButton(checkboxWithTitle: "Remove all", target: nil, action: nil)
    var sortKey = "title", sortAscending = true

    var games: [Game] = []
    var status: [String: String] = [:]
    var devices: [Device] = []
    var running: Process?
    var stopped = false
    var activity: NSObjectProtocol?

    var serial: String { devices.indices.contains(devicePopup.indexOfSelectedItem) ? devices[devicePopup.indexOfSelectedItem].serial : "" }
    var device: Device? { devices.indices.contains(devicePopup.indexOfSelectedItem) ? devices[devicePopup.indexOfSelectedItem] : nil }

    func start() {
        window.title = "Accreator"
        window.center()
        if !Settings.apkBundled && Settings.apk.isEmpty {
            let guess = (builderDir as NSString).deletingLastPathComponent + "/app/build/outputs/apk/release/app-release.apk"
            if FileManager.default.fileExists(atPath: guess) { Settings.apk = guess }
        }

        func pathRow(_ title: String, _ label: NSTextField, _ action: Selector) -> NSStackView {
            let t = NSTextField(labelWithString: title)
            t.widthAnchor.constraint(equalToConstant: 210).isActive = true
            label.lineBreakMode = .byTruncatingMiddle
            label.setContentHuggingPriority(.defaultLow, for: .horizontal)
            let b = NSButton(title: "Choose...", target: self, action: action)
            let row = NSStackView(views: [t, label, b])
            row.spacing = 8
            return row
        }
        let rows = NSStackView(views: [
            pathRow("Games folder (your ROMs)", romsLabel, #selector(chooseRoms)),
            pathRow("Switch keys (prod.keys)", keysLabel, #selector(chooseKeys)),
        ] + (Settings.apkBundled ? [] : [pathRow("Nebulos app file (.apk)", apkLabel, #selector(chooseApk))]))
        rows.orientation = .vertical
        rows.alignment = .leading
        rows.spacing = 6

        let devLabel = NSTextField(labelWithString: "Device")
        devLabel.widthAnchor.constraint(equalToConstant: 210).isActive = true
        let refresh = NSButton(title: "Refresh", target: self, action: #selector(refreshDevices))
        devicePopup.target = self
        devicePopup.action = #selector(devicePicked)
        let devRow = NSStackView(views: [devLabel, devicePopup, refresh])
        devRow.spacing = 8
        let stoLabel = NSTextField(labelWithString: "Game data goes on")
        stoLabel.widthAnchor.constraint(equalToConstant: 210).isActive = true
        storagePopup.target = self
        storagePopup.action = #selector(storageChanged)
        let stoRow = NSStackView(views: [stoLabel, storagePopup])
        stoRow.spacing = 8
        deviceInfo.textColor = .secondaryLabelColor
        deviceInfo.font = .systemFont(ofSize: 12)

        func setup(_ t: NSTableView, _ cols: [(String, String, Double)]) -> NSScrollView {
            for (id, title, w) in cols {
                let c = NSTableColumn(identifier: NSUserInterfaceItemIdentifier(id))
                c.title = title
                c.width = w
                if id == "title" { c.minWidth = 150 }
                if id != "send" && id != "remove" { c.sortDescriptorPrototype = NSSortDescriptor(key: id, ascending: true) }
                t.addTableColumn(c)
            }
            t.dataSource = self
            t.delegate = self
            t.rowHeight = 20
            let sc = NSScrollView()
            sc.documentView = t
            sc.hasVerticalScroller = true
            sc.heightAnchor.constraint(greaterThanOrEqualToConstant: 300).isActive = true
            return sc
        }
        let leftScroll = setup(table, [("send", "Add", 40), ("title", "Game", 260), ("how", "How", 150), ("size", "Size", 65)])
        let rightScroll = setup(deviceTable, [("remove", "Remove", 56), ("title", "Game", 330), ("size", "Size", 65)])
        func heading(_ t: String) -> NSTextField { let l = NSTextField(labelWithString: t); l.font = .boldSystemFont(ofSize: 13); return l }
        let leftCol = NSStackView(views: [heading("On your Mac, not in Nebulos yet"), leftScroll, allBox])
        let rightCol = NSStackView(views: [heading("In Nebulos on the device"), rightScroll, removeAllBox])
        for c in [leftCol, rightCol] { c.orientation = .vertical; c.alignment = .leading; c.spacing = 6 }
        leftScroll.widthAnchor.constraint(equalTo: leftCol.widthAnchor).isActive = true
        rightScroll.widthAnchor.constraint(equalTo: rightCol.widthAnchor).isActive = true
        let tableScroll = NSStackView(views: [leftCol, rightCol])
        tableScroll.orientation = .horizontal
        tableScroll.distribution = .fillEqually
        tableScroll.alignment = .top
        tableScroll.spacing = 16

        checkButton.target = self; checkButton.action = #selector(check)
        syncButton.target = self; syncButton.action = #selector(syncDevice)
        syncButton.bezelStyle = .rounded
        syncButton.keyEquivalent = "\r"
        stopButton.target = self; stopButton.action = #selector(stop)
        stopButton.isEnabled = false
        allBox.target = self; allBox.action = #selector(toggleAll(_:))
        allBox.allowsMixedState = true
        removeAllBox.target = self; removeAllBox.action = #selector(toggleRemoveAll(_:))
        removeAllBox.allowsMixedState = true
        let buttons = NSStackView(views: [checkButton, syncButton, stopButton])
        buttons.spacing = 8

        progress.isIndeterminate = false
        progress.minValue = 0
        progress.maxValue = 1
        progress.style = .bar
        summary.textColor = .secondaryLabelColor
        copyLabel.textColor = .secondaryLabelColor
        copyLabel.font = .monospacedDigitSystemFont(ofSize: 12, weight: .regular)
        copyLabel.lineBreakMode = .byTruncatingMiddle

        log.isEditable = false
        log.font = .monospacedSystemFont(ofSize: 11, weight: .regular)
        let logScroll = NSScrollView()
        logScroll.documentView = log
        logScroll.hasVerticalScroller = true
        logScroll.heightAnchor.constraint(greaterThanOrEqualToConstant: 160).isActive = true
        log.autoresizingMask = [.width]

        let stack = NSStackView(views: [rows, devRow, stoRow, deviceInfo, tableScroll, buttons, progress, copyLabel, summary])
        stack.orientation = .vertical
        stack.alignment = .leading
        stack.spacing = 10
        stack.edgeInsets = NSEdgeInsets(top: 16, left: 16, bottom: 16, right: 16)
        for v in [tableScroll, progress, rows, devRow] { v.widthAnchor.constraint(equalTo: stack.widthAnchor, constant: -32).isActive = true }
        window.contentView = stack
        window.makeKeyAndOrderFront(nil)
        updateLabels()
        refreshDevices()   // scans the folder once the device is known (what is on it decides the right-hand list)
    }

    // MARK: labels and state

    func updateLabels() {
        func show(_ l: NSTextField, _ v: String, _ none: String) { l.stringValue = v.isEmpty ? none : v; l.textColor = v.isEmpty ? .systemRed : .labelColor }
        show(romsLabel, Settings.roms, "not chosen")
        show(keysLabel, Settings.keys, "not chosen (needed for the Switch games)")
        show(apkLabel, Settings.apk, "not chosen")
        if Settings.apkBundled { apkLabel.stringValue = "bundled with this program" }
    }

    func setBusy(_ busy: Bool) {
        [checkButton, syncButton, allBox, removeAllBox].forEach { $0.isEnabled = !busy }
        stopButton.isEnabled = busy
        if busy {
            activity = ProcessInfo.processInfo.beginActivity(options: [.idleSystemSleepDisabled, .userInitiated], reason: "Copying games to the device")
        } else if let a = activity { ProcessInfo.processInfo.endActivity(a); activity = nil }
    }

    func append(_ s: String) {
        log.textStorage?.append(NSAttributedString(string: s + "\n", attributes: [.font: NSFont.monospacedSystemFont(ofSize: 11, weight: .regular), .foregroundColor: NSColor.labelColor]))
        log.scrollToEndOfDocument(nil)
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

    func reloadTables() {
        left = games.filter { $0.onDevice != true }
        right = games.filter { $0.onDevice == true }
        table.reloadData(); deviceTable.reloadData()
    }

    @objc func toggleChosen(_ b: NSButton) {
        let g = games[b.tag]
        if b.state == .on { adds.insert(g.key) } else { adds.remove(g.key) }
        status[g.key] = baseStatus(g)
        reloadTables()
        updateSummary()
    }

    @objc func toggleRemove(_ b: NSButton) {
        let g = games[b.tag]
        if b.state == .on { removals.insert(g.key) } else { removals.remove(g.key) }
        status[g.key] = baseStatus(g)
        reloadTables()
        updateSummary()
    }

    @objc func toggleAll(_ b: NSButton) {
        let on = b.state != .off
        for g in left where g.supported && g.found { if on { adds.insert(g.key) } else { adds.remove(g.key) } }
        refreshStatus(); reloadTables(); updateSummary()
    }

    @objc func toggleRemoveAll(_ b: NSButton) {
        let on = b.state != .off
        for g in right where g.supported { if on { removals.insert(g.key) } else { removals.remove(g.key) } }
        refreshStatus(); reloadTables(); updateSummary()
    }

    func updateAllBox() {
        let a = left.filter { $0.supported && $0.found }
        let n = a.filter { isChosen($0) }.count
        allBox.isEnabled = !a.isEmpty && running == nil
        allBox.state = n == 0 ? .off : n == a.count ? .on : .mixed
        let r = right.filter { $0.supported }
        let m = r.filter { !isChosen($0) }.count
        removeAllBox.isEnabled = !r.isEmpty && running == nil
        removeAllBox.state = m == 0 ? .off : m == r.count ? .on : .mixed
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
        updateAllBox()
        let supported = games.filter { $0.supported }
        let chosen = supported.filter { isChosen($0) }
        let add = chosen.filter { $0.onDevice != true }
        let remove = supported.filter { !isChosen($0) && $0.onDevice == true }
        let total = add.reduce(Int64(0)) { $0 + $1.size }
        var parts = ["\(chosen.count) of \(supported.count) chosen"]
        if !add.isEmpty { parts.append("\(add.count) to add (\(sizeText(total)))") }
        if !remove.isEmpty { parts.append("\(remove.count) to remove") }
        summary.stringValue = games.isEmpty ? "" : parts.joined(separator: "  ·  ")
        summary.textColor = .secondaryLabelColor
        if storageFree > 0 && total > 0 {
            let removed = remove.reduce(Int64(0)) { $0 + $1.size }
            let need = total, have = storageFree + removed
            if need > have { summary.stringValue += "  ·  Not enough space (need \(sizeText(need)), \(sizeText(have)) free)"; summary.textColor = .systemRed }
            else { summary.stringValue += "  ·  \(sizeText(have - need)) left after" }
        }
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
    @objc func chooseKeys() { pick(files: true, message: "Choose your prod.keys (dumped from your own Switch)") { Settings.keys = $0; self.updateLabels() } }
    @objc func chooseApk() { pick(files: true, message: "Choose the Nebulos app file (.apk)") { Settings.apk = $0; self.updateLabels() } }

    // MARK: device

    @objc func refreshDevices() { loadDevices(then: { if !Settings.roms.isEmpty { self.check() } }) }

    func loadDevices(then done: @escaping () -> Void) {
        capture(["devices"]) { code, text in
            self.devices = (try? JSONDecoder().decode([Device].self, from: Data(text.utf8))) ?? []
            self.devicePopup.removeAllItems()
            self.devices.forEach { self.devicePopup.addItem(withTitle: "\($0.model) (\($0.serial))") }
            if self.devices.isEmpty { self.devicePopup.addItem(withTitle: "no device found: connect it with USB and allow debugging") }
            self.deviceChanged()
            done()
        }
    }

    /// The two places the big game data can go, with what each has free; the card only when one is in the device.
    func fillStorage() {
        storagePopup.removeAllItems()
        let free = device?.freeBytes ?? 0
        storagePopup.addItem(withTitle: "Internal storage" + (free > 0 ? " (\(sizeText(free)) free)" : ""))
        storagePopup.lastItem?.representedObject = "internal"
        if device?.card == true {
            storagePopup.addItem(withTitle: "SD card (\(sizeText(device?.cardFreeBytes ?? 0)) free)")
            storagePopup.lastItem?.representedObject = "card"
        } else if Settings.storage == "card" { Settings.storage = "internal" }
        if let i = storagePopup.itemArray.firstIndex(where: { ($0.representedObject as? String) == Settings.storage }) { storagePopup.selectItem(at: i) }
        updateSummary()
    }

    @objc func storageChanged() {
        Settings.storage = (storagePopup.selectedItem?.representedObject as? String) ?? "internal"
        updateSummary()
    }

    var storageFree: Int64 { Settings.storage == "card" ? (device?.cardFreeBytes ?? 0) : (device?.freeBytes ?? 0) }

    @objc func devicePicked() { deviceChanged(); if !Settings.roms.isEmpty { check() } }

    @objc func deviceChanged() {
        guard let d = device else { deviceInfo.stringValue = "Needs adb (Android platform-tools) and USB debugging switched on in the device's developer options."; return }
        var t = d.installed ? "Nebulos is installed." : "Nebulos is not installed yet: Install / Sync puts it on the device."
        if d.installed { t += d.allFiles ? " All files access is on." : " All files access is OFF: switch it on for Nebulos in the device's settings (Apps > Nebulos > Permissions > All files access)." }
        t += " \(sizeText(d.freeBytes)) free in the device's own storage."
        deviceInfo.stringValue = t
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
            if l.hasPrefix("@@") { onLine(l) } else { self.append(l) }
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
        guard device != nil else { alert("No device", "Connect the device with USB and press Refresh."); return }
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
        progress.doubleValue = 0
        games.forEach { if isChosen($0) { status[$0.key] = "waiting" } else if $0.onDevice == true && $0.supported { status[$0.key] = "waiting to be removed" } }
        reloadTables()
        begin(args, title: "Installing Nebulos and syncing the games", onLine: { l in
            let p = l.split(separator: " ", maxSplits: 3).map(String.init)
            if p.count >= 3, p[0] == "@@job" {
                let text: [String: String] = ["start": "working...", "done": "done", "skipped": "already on the device", "failed": "FAILED"]
                self.status[p[1]] = p.count > 3 && p[3] == "removed" ? "removed" : (text[p[2]] ?? p[2])
                self.reloadTables()
            } else if p.count >= 3, p[0] == "@@progress", let a = Double(p[1]), let b = Double(p[2]), b > 0 {
                self.jobsDone = a; self.jobsTotal = b
                self.progress.doubleValue = a / b
            } else if p.count >= 3, p[0] == "@@copy", let done = Int64(p[1]), let total = Int64(p[2]), total > 0 {
                self.showCopy(done: done, total: total, label: p.count > 3 ? p[3] : "")
            }
        }, after: { _ in self.copyLabel.stringValue = ""; self.adds = []; self.removals = []; self.check() })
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
        progress.doubleValue = min(1, (jobsDone + frac) / jobsTotal)
        var t = "\(label) (\(Int(jobsDone) + 1) of \(Int(jobsTotal))): \(sizeText(done)) of \(sizeText(total))"
        if speed > 0 {
            let left = Double(total - done) / speed
            t += String(format: "   %.1f MB/s   %@ left", speed / 1048576, left >= 90 ? "\(Int(left / 60 + 0.5)) min" : "\(Int(left)) s")
        }
        copyLabel.stringValue = t
    }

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
        if id == "send" || id == "remove" {
            let b = NSButton(checkboxWithTitle: "", target: self, action: id == "send" ? #selector(toggleChosen(_:)) : #selector(toggleRemove(_:)))
            b.tag = games.firstIndex { $0.key == g.key } ?? 0
            b.state = (id == "send" ? isChosen(g) : !isChosen(g)) ? .on : .off
            b.isEnabled = g.found && g.supported && running == nil
            return b
        }
        let cell = NSTextField(labelWithString: "")
        cell.lineBreakMode = .byTruncatingTail
        let st = status[g.key] ?? ""
        switch id {
        case "title": cell.stringValue = g.title
        case "how": cell.stringValue = howText(g)
        case "size": cell.stringValue = sizeText(g.size)
        default:
            cell.stringValue = st
            cell.textColor = ["done", "already on the device", "on the device"].contains(st) ? .systemGreen : st == "FAILED" ? .systemRed : .labelColor
        }
        if !g.supported { cell.textColor = .tertiaryLabelColor }
        return cell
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

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.run()
