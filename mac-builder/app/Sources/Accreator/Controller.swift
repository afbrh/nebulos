import AppKit
import IOKit
import IOKit.usb

// MARK: - the window: the packages, the device, and one button

final class Controller: NSObject {
    let window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 920, height: 680), styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
    let devicePopup = NSPopUpButton()
    let freeLabel = NSTextField(labelWithString: "")
    let wirelessButton = NSButton(title: "Go wireless", target: nil, action: nil)
    let updateButton = NSButton(title: "Send update", target: nil, action: nil)
    let gearButton = NSButton(title: "", target: nil, action: nil)
    let cardRow = NSStackView()
    let connectGuide = NSTextField(wrappingLabelWithString: "")
    let summary = NSTextField(wrappingLabelWithString: "")
    let progress = OrangeBar()
    let sendButton = NSButton(title: "", target: nil, action: nil)
    let log = NSTextView()
    var logWindow: NSWindow?
    let settingsPopover = NSPopover()
    let romsLabel = NSTextField(labelWithString: ""), keysLabel = NSTextField(labelWithString: ""), apkLabel = NSTextField(labelWithString: "")

    var listing = Listing(packages: [], others: [])
    var cards: [String: PackageCard] = [:]
    var devices: [Device] = []
    var running: Process?
    var stopped = false
    var activity: NSObjectProtocol?
    var building = false                 // the running job is the Mac-side build (else a send to the device)
    var currentKey = "", currentStep = "", copyText = "", done = 0, total = 0
    var finished = Set<String>()
    var autoBuildTried = false
    var checking = false, checkAgain = false
    var artImages: [String: NSImage] = [:]

    var serial: String { devices.indices.contains(devicePopup.indexOfSelectedItem) ? devices[devicePopup.indexOfSelectedItem].serial : "" }
    var device: Device? { devices.indices.contains(devicePopup.indexOfSelectedItem) ? devices[devicePopup.indexOfSelectedItem] : nil }

    func start() {
        window.title = "Accreator"
        window.center()
        window.minSize = NSSize(width: 860, height: 660)
        if !Settings.apkBundled && Settings.apk.isEmpty {
            let guess = (builderDir as NSString).deletingLastPathComponent + "/app/build/outputs/apk/release/app-release.apk"
            if FileManager.default.fileExists(atPath: guess) { Settings.apk = guess }
        }
        if !Settings.keys.isEmpty {
            if Settings.keys != KeysStore.stored.path, FileManager.default.fileExists(atPath: Settings.keys) { KeysStore.upload(Settings.keys) }
            else if !KeysStore.isInstalled { Settings.keys = "" }
        } else if KeysStore.isInstalled { Settings.keys = KeysStore.stored.path }

        devicePopup.target = self; devicePopup.action = #selector(devicePicked)
        for (b, a) in [(wirelessButton, #selector(goWireless)), (updateButton, #selector(sendUpdate))] { b.target = self; b.action = a; b.isBordered = false; b.contentTintColor = brandOrange; b.isHidden = true }
        gearButton.image = NSImage(systemSymbolName: "gearshape.fill", accessibilityDescription: "Settings")?.withSymbolConfiguration(NSImage.SymbolConfiguration(pointSize: 20, weight: .regular))
        gearButton.imagePosition = .imageOnly; gearButton.isBordered = false; gearButton.contentTintColor = .white
        gearButton.toolTip = "Settings"; gearButton.target = self; gearButton.action = #selector(showSettings)
        freeLabel.textColor = .secondaryLabelColor
        let header = NSStackView(views: [devicePopup, freeLabel, NSView(), updateButton, wirelessButton, gearButton])
        header.spacing = 10

        cardRow.orientation = .horizontal
        cardRow.spacing = 24
        let cardScroll = NSScrollView()
        cardScroll.drawsBackground = false
        cardScroll.hasHorizontalScroller = true
        cardScroll.autohidesScrollers = true
        let holder = NSView()
        cardRow.translatesAutoresizingMaskIntoConstraints = false
        holder.translatesAutoresizingMaskIntoConstraints = false
        holder.addSubview(cardRow)
        cardScroll.documentView = holder
        NSLayoutConstraint.activate([
            holder.heightAnchor.constraint(equalTo: cardScroll.contentView.heightAnchor),
            holder.widthAnchor.constraint(greaterThanOrEqualTo: cardScroll.contentView.widthAnchor),
            cardRow.centerXAnchor.constraint(equalTo: holder.centerXAnchor), cardRow.centerYAnchor.constraint(equalTo: holder.centerYAnchor),
            cardRow.leadingAnchor.constraint(greaterThanOrEqualTo: holder.leadingAnchor), cardRow.trailingAnchor.constraint(lessThanOrEqualTo: holder.trailingAnchor),
            cardScroll.heightAnchor.constraint(greaterThanOrEqualToConstant: PackageCard.size.height + 8),
        ])

        connectGuide.isHidden = true
        summary.alignment = .center
        summary.textColor = .secondaryLabelColor
        progress.isHidden = true
        sendButton.isBordered = false
        sendButton.wantsLayer = true
        sendButton.layer?.backgroundColor = brandOrange.cgColor
        sendButton.layer?.cornerRadius = 10
        sendButton.target = self; sendButton.action = #selector(mainAction)
        sendButton.keyEquivalent = "\r"
        sendButton.widthAnchor.constraint(equalToConstant: 220).isActive = true
        sendButton.heightAnchor.constraint(equalToConstant: 44).isActive = true

        let stack = NSStackView(views: [header, cardScroll, connectGuide, summary, progress, sendButton])
        stack.orientation = .vertical
        stack.alignment = .centerX
        stack.spacing = 12
        stack.edgeInsets = NSEdgeInsets(top: 16, left: 20, bottom: 20, right: 20)
        for v in [header, cardScroll, connectGuide, summary, progress] as [NSView] { v.widthAnchor.constraint(equalTo: stack.widthAnchor, constant: -40).isActive = true }
        log.isEditable = false
        log.autoresizingMask = [.width]
        window.contentView = stack
        window.appearance = NSAppearance(named: .darkAqua)
        window.backgroundColor = .black
        restyle(stack)
        updateLabels()
        setButton("Send to Nova")
        window.makeKeyAndOrderFront(nil)
        watchUSB()
        refreshDevices()
        if Settings.roms.isEmpty { chooseRoms() }
        snapshotIfAsked()
    }

    /// For checking the layout: ACCREATOR_SNAPSHOT=<file.png> writes the window there once the packages are read, then quits.
    func snapshotIfAsked() {
        guard let path = ProcessInfo.processInfo.environment["ACCREATOR_SNAPSHOT"] else { return }
        Timer.scheduledTimer(withTimeInterval: 2, repeats: true) { [weak self] t in
            guard let self = self, !self.listing.packages.isEmpty, !self.checking, let v = self.window.contentView,
                  let rep = v.bitmapImageRepForCachingDisplay(in: v.bounds) else { return }
            t.invalidate()
            DispatchQueue.main.asyncAfter(deadline: .now() + 1) {
                v.layoutSubtreeIfNeeded()
                v.cacheDisplay(in: v.bounds, to: rep)
                try? rep.representation(using: .png, properties: [:])?.write(to: URL(fileURLWithPath: path))
                NSApp.terminate(nil)
            }
        }
    }

    // MARK: what the folder and the device hold

    func check() {
        guard !Settings.roms.isEmpty else { return }
        if checking { checkAgain = true; return }
        checking = true
        if listing.packages.isEmpty { summary.stringValue = "Looking for your games ..." }
        var args = ["packages", "--roms", Settings.roms]
        if !Settings.keys.isEmpty { args += ["--keys", Settings.keys] }
        if !serial.isEmpty { args += ["--serial", serial] }
        capture(args) { code, text in
            self.checking = false
            guard let l = try? JSONDecoder().decode(Listing.self, from: Data(text.utf8)) else { self.summary.stringValue = "Could not read the games folder."; return }
            self.listing = l
            if self.running == nil { self.summary.stringValue = "" }
            self.showCards()
            if self.checkAgain { self.checkAgain = false; self.check() } else { self.buildIfNeeded() }
        }
    }

    var chosen: Set<String> {
        get { Settings.packages ?? Set(listing.packages.filter { $0.games.contains { $0.onDevice } }.map { $0.id }) }
        set { Settings.packages = newValue }
    }

    var toBuild: [Game] { listing.packages.flatMap { $0.games }.filter { $0.state == "build" } }

    /// The first time (and whenever a game or the app changed): every package is built, without being asked.
    func buildIfNeeded() {
        guard running == nil, !autoBuildTried, !toBuild.isEmpty, ProcessInfo.processInfo.environment["ACCREATOR_NO_AUTOBUILD"] == nil else { showCards(); return }
        autoBuildTried = true
        build()
    }

    func cover(_ g: Game) -> NSImage? {
        let name = (g.file as NSString).deletingPathExtension
        if let i = artImages[name] { return i }
        for sub in ["boxart/square_clean", "boxart/square", "boxart"] {
            if let url = Bundle.main.url(forResource: name, withExtension: "jpg", subdirectory: sub), let img = NSImage(contentsOf: url) { artImages[name] = img; return img }
        }
        return nil
    }

    func ordered(_ p: Package) -> [Game] { p.games.sorted { NebulosOrder.before($0.title, $1.title) } }

    func gameCount(_ n: Int) -> String { "\(n) \(n == 1 ? "game" : "games")" }

    func showCards() {
        let shown = listing.packages.filter { !$0.games.isEmpty }
        if Set(shown.map { $0.id }) != Set(cards.keys) {
            cardRow.arrangedSubviews.forEach { $0.removeFromSuperview() }
            cards = [:]
            for p in shown {
                let c = PackageCard()
                c.translatesAutoresizingMaskIntoConstraints = false
                c.widthAnchor.constraint(equalToConstant: PackageCard.size.width).isActive = true
                c.heightAnchor.constraint(equalToConstant: PackageCard.size.height).isActive = true
                cards[p.id] = c
                cardRow.addArrangedSubview(c)
            }
        }
        for p in shown {
            guard let c = cards[p.id] else { continue }
            c.name = p.name
            c.covers = ordered(p).compactMap(cover)
            c.detail = "\(gameCount(p.playable.count))  ·  \(sizeText(p.playable.reduce(0) { $0 + $1.bytes }))"
            c.selected = chosen.contains(p.id)
            c.onClick = { [weak self] in
                guard let self = self, self.running == nil || self.building else { return }
                var s = self.chosen
                if s.contains(p.id) { s.remove(p.id) } else { s.insert(p.id) }
                self.chosen = s
                self.showCards()
            }
            c.menuProvider = { [weak self] in self?.gameMenu(p) }

            let waiting = p.games.filter { $0.state == "build" }.count
            let later = p.games.filter { $0.state == "device" }.count
            let left = p.games.count - p.playable.count
            let on = p.playable.filter { $0.onDevice }.count
            var parts: [String] = []
            var color = NSColor.secondaryLabelColor
            let mine = Set(p.games.map { $0.key })
            if running != nil && mine.contains(currentKey) {
                let title = p.games.first { $0.key == currentKey }?.title ?? ""
                parts = ["\(building ? "Building" : "Sending") \(title)"]
                color = brandOrange
                c.progress = Double(mine.intersection(finished).count) / Double(max(1, p.playable.count))
            } else {
                c.progress = nil
                if waiting > 0 { parts.append("\(waiting) to build") }
                else if on == p.playable.count && on > 0 { parts.append("On the Nova"); color = .systemGreen }
                else { parts.append("Ready to send"); color = .systemGreen }
                if on > 0 && on < p.playable.count { parts.append("\(on) of \(p.playable.count) on the Nova") }
                if later > 0 { parts.append("\(later) \(later == 1 ? "finishes" : "finish") on the Nova") }
                if left > 0 { parts.append("\(left) left out") }
            }
            c.status = parts.joined(separator: "  ·  ")
            c.statusColor = color
        }
        updateButtonAndFree()
    }

    func gameMenu(_ p: Package) -> NSMenu {
        let menu = NSMenu(); menu.autoenablesItems = false
        for g in ordered(p) {
            var tail = g.state == "build" ? "not built yet" : g.state == "ready" ? "" : g.note
            if g.onDevice { tail = tail.isEmpty ? "on the Nova" : "\(tail), on the Nova" }
            let it = NSMenuItem(title: g.title, action: nil, keyEquivalent: "")
            let line = NSMutableAttributedString(string: g.title, attributes: [.font: appFont(13)])
            if !tail.isEmpty { line.append(NSAttributedString(string: "   \(tail)", attributes: [.font: appFont(11), .foregroundColor: NSColor.secondaryLabelColor])) }
            it.attributedTitle = line
            menu.addItem(it)
        }
        return menu
    }

    // MARK: the one button

    func setButton(_ title: String) {
        sendButton.attributedTitle = NSAttributedString(string: title.uppercased(), attributes: [.font: appFont(17), .foregroundColor: NSColor.white])
    }

    func updateButtonAndFree() {
        setButton(running != nil ? "Stop" : "Send to Nova")
        let ready = running != nil || (device != nil && !listing.packages.isEmpty)
        sendButton.isEnabled = ready
        sendButton.layer?.backgroundColor = (ready ? brandOrange : NSColor(white: 0.25, alpha: 1)).cgColor
        freeLabel.stringValue = device.map { "\(sizeText($0.freeBytes)) free" } ?? ""
    }

    @objc func mainAction() { if running != nil { stop() } else { send() } }

    func build() {
        if KeysStore.summary() == nil && listing.packages.flatMap({ $0.games }).contains(where: { $0.state == "build" && $0.file.hasSuffix(".xci") }) {
            summary.stringValue = "The Switch games need your prod.keys: add them under the gear."
            return
        }
        var args = ["build", "--roms", Settings.roms]
        if !Settings.keys.isEmpty { args += ["--keys", Settings.keys] }
        run(args, building: true, title: "Building the packages")
    }

    func send() {
        guard device != nil else { alert("No device", "Plug the Nova in with USB (and allow debugging on it)."); return }
        guard !Settings.apkPath.isEmpty else { chooseApk(); return }
        let pick = chosen
        let leaving = listing.packages.filter { !pick.contains($0.id) }.flatMap { $0.games }.filter { $0.onDevice }.map { $0.title } + listing.others
        if !leaving.isEmpty {
            let a = NSAlert()
            a.messageText = "Take \(gameCount(leaving.count)) off the Nova?"
            let names = leaving.sorted().prefix(30).joined(separator: "\n") + (leaving.count > 30 ? "\n... and \(leaving.count - 30) more" : "")
            a.informativeText = names + "\n\nTheir game data is deleted from the device. Saves stay, so sending a package again brings the progress back."
            a.addButton(withTitle: "Take them off")
            a.addButton(withTitle: "Cancel")
            if a.runModal() != .alertFirstButtonReturn { return }
        } else if pick.isEmpty {
            alert("Nothing to send", "Tick a package first.")
            return
        }
        var args = ["sync", "--roms", Settings.roms, "--apk", Settings.apkPath, "--serial", serial, "--packages", pick.sorted().joined(separator: ",")]
        if !Settings.keys.isEmpty { args += ["--keys", Settings.keys] }
        if let art = Bundle.main.url(forResource: "boxart", withExtension: nil)?.path { args += ["--boxart", art] }
        run(args, building: false, title: "Sending to the Nova")
    }

    func run(_ args: [String], building isBuild: Bool, title: String) {
        guard running == nil else { return }
        building = isBuild
        currentKey = ""; currentStep = title; copyText = ""; done = 0; total = 0; finished = []
        append("---- \(title) ----")
        activity = ProcessInfo.processInfo.beginActivity(options: [.idleSystemSleepDisabled, .userInitiated], reason: title)
        for c in [devicePopup, gearButton] as [NSControl] { c.isEnabled = isBuild }
        progress.doubleValue = 0; progress.isHidden = false
        running = stream(args, line: { [weak self] l in self?.take(l) }, finished: { [weak self] code in
            guard let self = self else { return }
            self.running = nil
            if let a = self.activity { ProcessInfo.processInfo.endActivity(a); self.activity = nil }
            for c in [self.devicePopup, self.gearButton] as [NSControl] { c.isEnabled = true }
            self.progress.isHidden = true
            self.currentKey = ""
            self.append(code == 0 ? "---- finished ----" : "---- stopped or failed ----")
            let wasStopped = self.stopped; self.stopped = false
            if code != 0 && !wasStopped {
                self.alert(isBuild ? "Not everything was built" : "Not everything was sent", self.log.string.split(separator: "\n").suffix(8).joined(separator: "\n"))
            }
            self.summary.stringValue = ""
            self.showCards()
            self.loadDevices(then: { self.check() })
        })
        showCards()
        showStatus()
    }

    /// One line of the running script.
    func take(_ l: String) {
        if l.hasPrefix("@@job "), let r = (try! NSRegularExpression(pattern: #"^@@job (.+?) (start|done|skipped|failed)(?: .*)?$"#)).firstMatch(in: l, range: NSRange(l.startIndex..., in: l)),
           let a = Range(r.range(at: 1), in: l), let b = Range(r.range(at: 2), in: l) {
            let key = String(l[a])
            if l[b] == "start" { currentKey = key; copyText = "" } else { finished.insert(key) }
            showCards()
        } else if l.hasPrefix("@@progress ") {
            let p = l.split(separator: " ")
            if p.count >= 3, let a = Int(p[1]), let b = Int(p[2]) { done = a; total = b; progress.doubleValue = b > 0 ? Double(a) / Double(b) : 0 }
        } else if l.hasPrefix("@@copy ") {
            let p = l.split(separator: " ", maxSplits: 3)
            if p.count >= 3, let a = Int64(p[1]), let b = Int64(p[2]), b > 0 { copyText = "\(sizeText(a)) of \(sizeText(b))" }
        } else if !l.hasPrefix("@@") {
            append(l)
            var t = l.trimmingCharacters(in: .whitespaces)
            if t.hasPrefix("=="), t.hasSuffix("==") { t = String(t.dropFirst(2).dropLast(2)).trimmingCharacters(in: .whitespaces); copyText = "" }
            if !t.isEmpty { currentStep = t.count > 90 ? String(t.prefix(89)) + "…" : t }
        }
        showStatus()
    }

    func showStatus() {
        guard running != nil else { return }
        let head = total > 0 ? "\(min(done + 1, total)) of \(total)  ·  " : ""
        summary.stringValue = head + currentStep + (copyText.isEmpty ? "" : "  ·  " + copyText) + (building ? "\nYou can leave this running. Keep the Mac plugged in." : "")
    }

    @objc func stop() {
        guard let p = running else { return }
        stopped = true
        append("stopping ...")
        killTree(p.processIdentifier)
    }

    func append(_ s: String) {
        log.textStorage?.append(NSAttributedString(string: s + "\n", attributes: [.font: NSFont.monospacedSystemFont(ofSize: 11, weight: .regular), .foregroundColor: NSColor.labelColor]))
        log.scrollToEndOfDocument(nil)
    }

    func alert(_ title: String, _ text: String) {
        let a = NSAlert()
        a.messageText = title
        a.informativeText = text
        a.runModal()
    }

    // MARK: settings

    @objc func showSettings() {
        func row(_ title: String, _ label: NSTextField, _ action: Selector, _ button: String) -> NSStackView {
            let t = NSTextField(labelWithString: title); t.widthAnchor.constraint(equalToConstant: 130).isActive = true
            label.lineBreakMode = .byTruncatingMiddle
            label.widthAnchor.constraint(equalToConstant: 300).isActive = true
            let b = NSButton(title: button, target: self, action: action)
            let r = NSStackView(views: [t, label, b]); r.spacing = 8
            return r
        }
        var rows: [NSView] = [row("Games folder", romsLabel, #selector(chooseRoms), "Choose..."), row("Switch prod.keys", keysLabel, #selector(chooseKeys), "Upload...")]
        if !Settings.apkBundled { rows.append(row("Nebulos app (.apk)", apkLabel, #selector(chooseApk), "Choose...")) }
        rows.append(NSButton(title: "Show log", target: self, action: #selector(showLog)))
        if !toBuild.isEmpty && running == nil { rows.append(NSButton(title: "Build the packages now", target: self, action: #selector(buildNow))) }
        let s = NSStackView(views: rows)
        s.orientation = .vertical; s.alignment = .leading; s.spacing = 8
        s.edgeInsets = NSEdgeInsets(top: 16, left: 16, bottom: 16, right: 16)
        restyle(s)
        let vc = NSViewController(); vc.view = s
        settingsPopover.contentViewController = vc
        settingsPopover.contentSize = s.fittingSize
        settingsPopover.behavior = .transient
        updateLabels()
        settingsPopover.show(relativeTo: gearButton.bounds, of: gearButton, preferredEdge: .maxY)
    }

    @objc func buildNow() { settingsPopover.close(); build() }

    @objc func showLog() {
        settingsPopover.close()
        if logWindow == nil {
            let w = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 720, height: 420), styleMask: [.titled, .closable, .resizable], backing: .buffered, defer: false)
            w.title = "Accreator log"
            w.isReleasedWhenClosed = false
            w.appearance = NSAppearance(named: .darkAqua)
            let sc = NSScrollView(frame: w.contentView!.bounds)
            sc.autoresizingMask = [.width, .height]
            sc.hasVerticalScroller = true
            log.frame = sc.bounds
            sc.documentView = log
            w.contentView = sc
            w.center()
            logWindow = w
        }
        logWindow?.makeKeyAndOrderFront(nil)
    }

    func updateLabels() {
        romsLabel.stringValue = Settings.roms.isEmpty ? "not chosen" : Settings.roms
        keysLabel.stringValue = KeysStore.summary() ?? "none uploaded"
        apkLabel.stringValue = Settings.apk.isEmpty ? "not chosen" : Settings.apk
    }

    func pick(files: Bool, message: String, _ done: @escaping (String) -> Void) {
        settingsPopover.close()
        let p = NSOpenPanel()
        p.message = message
        p.canChooseFiles = files
        p.canChooseDirectories = !files
        p.allowsMultipleSelection = false
        p.begin { r in if r == .OK, let u = p.url { done(u.path) } }
    }

    @objc func chooseRoms() { pick(files: false, message: "Choose the folder that holds your game files") { Settings.roms = $0; self.autoBuildTried = false; self.updateLabels(); self.check() } }
    @objc func chooseKeys() {
        pick(files: true, message: "Choose your prod.keys (dumped from your own Switch): a copy is kept inside this program") { path in
            if KeysStore.upload(path) { self.autoBuildTried = false; self.updateLabels(); self.check() }
            else { self.alert("Could not copy the keys", "The file could not be read.") }
        }
    }
    @objc func chooseApk() { pick(files: true, message: "Choose the Nebulos app file (.apk)") { Settings.apk = $0; self.updateLabels() } }

    // MARK: device

    func styleHeaderPopups() {
        devicePopup.isBordered = false
        devicePopup.font = appFont(14)
        (devicePopup.cell as? NSPopUpButtonCell)?.arrowPosition = devicePopup.numberOfItems > 1 ? .arrowAtBottom : .noArrow
        for it in devicePopup.itemArray { it.attributedTitle = NSAttributedString(string: it.title, attributes: [.font: appFont(14), .foregroundColor: NSColor.labelColor]) }
    }

    func deviceChanged() {
        guard let d = device else {
            connectGuide.attributedStringValue = styledGuide(connectionGuide.isEmpty ? "Looking for a device ..." : connectionGuide)
            connectGuide.isHidden = false
            wirelessButton.isHidden = true
            updateButton.isHidden = true
            updateButtonAndFree()
            return
        }
        connectGuide.isHidden = true
        wirelessButton.isHidden = d.serial.contains(":")
        updateButton.isHidden = !d.installed
        updateButtonAndFree()
    }

    @objc func devicePicked() { deviceChanged(); check() }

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
            restyle(self.devicePopup)
            self.styleHeaderPopups()
            done()
        }
    }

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

}
