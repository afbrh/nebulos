import AppKit

final class AppDelegate: NSObject, NSApplicationDelegate {
    let controller = Controller()
    func applicationDidFinishLaunching(_ n: Notification) {
        let main = NSMenu()
        let appItem = NSMenuItem(); main.addItem(appItem)
        let appMenu = NSMenu(); appItem.submenu = appMenu
        appMenu.autoenablesItems = false
        appMenu.delegate = controller   // the settings, then Quit (Controller.menuNeedsUpdate)
        controller.menuNeedsUpdate(appMenu)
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

// orange for everything the system would draw in its blue accent: checkmarks, menu arrows, selection, the default button
UserDefaults.standard.set(1, forKey: "AppleAccentColor")
UserDefaults.standard.set("1.000000 0.419608 0.290196 Other", forKey: "AppleHighlightColor")

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.run()
