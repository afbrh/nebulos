import SwiftUI
import UIKit
import GameController
import NebulosShared

/// The app never turns with the device: one orientation is allowed at a time, so the accelerometer has nothing to rotate. It is always a landscape
/// (the picture's top toward the hinge while closed), from the launch screen on: Info.plist offers no portrait.
class AppDelegate: NSObject, UIApplicationDelegate {
    static var mask: UIInterfaceOrientationMask = SwitchHost.orientation().0
    private var timer: Timer?
    func application(_ application: UIApplication, supportedInterfaceOrientationsFor window: UIWindow?) -> UIInterfaceOrientationMask { AppDelegate.mask }

    func application(_ application: UIApplication, didFinishLaunchingWithOptions options: [UIApplication.LaunchOptionsKey: Any]? = nil) -> Bool {
        // (a run-loop timer, not a main-queue block: a running game pumps the run loop itself, and queued blocks would never run)
        timer = Timer.scheduledTimer(withTimeInterval: 0.5, repeats: true) { _ in AppDelegate.follow() }
        return true
    }

    /// A real game controller (in the simulator: NB_FAKE_PAD=1 stands in for one, NB_FAKE_PAD=0 ignores any it reports).
    static var controller: Bool {
        if let fake = ProcessInfo.processInfo.environment["NB_FAKE_PAD"] { return fake != "0" }
        return GCController.controllers().contains { $0.extendedGamepad != nil }
    }

    /// Turns the screen to what it should be now.
    static func follow() {
        let want = SwitchHost.orientation().0
        guard let scene = UIApplication.shared.connectedScenes.first as? UIWindowScene, want != mask else { return }
        mask = want
        for w in scene.windows { w.rootViewController?.setNeedsUpdateOfSupportedInterfaceOrientations() }
        scene.requestGeometryUpdate(.iOS(interfaceOrientations: want)) { _ in }
    }
}

@main
struct NebulosDuoApp: App {
    @UIApplicationDelegateAdaptor(AppDelegate.self) var appDelegate
    init() {
        // no game may read the accelerometer: SDL (the Ship ports) would otherwise turn it into a joystick
        setenv("SDL_ACCELEROMETER_AS_JOYSTICK", "0", 1)
    }
    var body: some Scene {
        WindowGroup { RootView() }
    }
}

struct RootView: View {
    @State private var statusBarShown = false      // hidden everywhere except while the Settings or a game's menu is open
    var body: some View {
        ComposeView().ignoresSafeArea().background(Color.black).preferredColorScheme(.dark)
            .statusBarHidden(!statusBarShown)
            .onAppear {
                IosChrome.shared.listener = { on in DispatchQueue.main.async { statusBarShown = on.boolValue } }
                IosChrome.shared.switchListener = { key in DispatchQueue.main.async { SwitchHost.launch(key) } }
                // for testing from the Mac: devicectl device process launch --environment-variables {"NB_LAUNCH":"totk"} starts that game
                if let key = ProcessInfo.processInfo.environment["NB_LAUNCH"] { DispatchQueue.main.asyncAfter(deadline: .now() + 1) { SwitchHost.launch(key) } }
            }
    }
}

/// What the Duo's hinge says. Closed = the cover screen is the one in use.
enum HingeState { static var closed: Bool? = nil }

struct ComposeView: UIViewControllerRepresentable {
    func makeUIViewController(context: Context) -> UIViewController {
        let vc = MainViewControllerKt.MainViewController()
        if #available(iOS 27.1, *) {
            vc.view.addInteraction(UIHingeInteraction { _, update in HingeState.closed = update.hinge.map { $0.status == .closed } })
        }
        return vc
    }
    func updateUIViewController(_ vc: UIViewController, context: Context) {}
}

/// Runs a Switch game (Skyward Sword HD, Link's Awakening, Echoes of Wisdom) inside this app: each is a framework (SwitchSshd / SwitchLas / SwitchEow) that holds the
/// recompiled game, the runtime and its own SDL3; the game takes over the main thread and the screen, always in landscape. When the Duo is closed, "up" is toward the hinge.
enum SwitchHost {
    /// The landscape that puts the picture's top toward the hinge while the Duo is closed, as a mask and as SDL's name for it.
    /// (Assumption: when the closed Duo is held upright, its hinge is on the LEFT edge; a device turned clockwise then has the hinge on top = interface orientation landscapeLeft.)
    static let hingeUp: (UIInterfaceOrientationMask, String) = (.landscapeLeft, "LandscapeLeft")
    static let open: (UIInterfaceOrientationMask, String) = (.landscapeRight, "LandscapeRight")

    static func orientation() -> (UIInterfaceOrientationMask, String, Bool) {
        let b = UIScreen.main.bounds
        let cover = HingeState.closed ?? (max(b.width, b.height) < 700)      // (no hinge report: the cover screen is the small one)
        return cover ? (hingeUp.0, hingeUp.1, true) : (open.0, open.1, false)
    }

    static func launch(_ key: String) {
        let name = key.prefix(1).uppercased() + key.dropFirst()
        guard let fws = Bundle.main.privateFrameworksPath else { return }
        let wiiU = key == "tphd" || key == "wwhd"      // (the Wii U games have their own frameworks and entry)
        let n3ds = key == "albw"                       // (the 3DS game: its own framework and entry)
        let lib = (wiiU ? "WiiU" : n3ds ? "N3ds" : "Switch") + name
        let fw = "\(fws)/\(lib).framework"
        guard let h = dlopen("\(fw)/\(lib)", RTLD_NOW), let sym = dlsym(h, wiiU ? "nb_wiiu_run" : n3ds ? "nb_n3ds_run" : "nb_switch_run") else {
            if let e = dlerror() { print("nebulos: \(lib): \(String(cString: e))") }
            alert("This game's library is not in the app."); return
        }
        typealias Run = @convention(c) (UnsafePointer<CChar>, UnsafePointer<CChar>, UnsafePointer<CChar>, UnsafePointer<CChar>, UnsafePointer<CChar>, Int32) -> Int32
        typealias RunWiiU = @convention(c) (UnsafePointer<CChar>, UnsafePointer<CChar>, UnsafePointer<CChar>, UnsafePointer<CChar>, Int32) -> Int32
        let docs = NSSearchPathForDirectoriesInDomains(.documentDirectory, .userDomainMask, true)[0]
        let root = "\(docs)/Nebulos/data/\(wiiU ? "wiiu" : n3ds ? "3ds" : "switch")-\(key)"
        let has = { (p: String) in FileManager.default.fileExists(atPath: "\(root)/\(p)") }
        guard wiiU ? has("game/code") : n3ds ? has("rom.cci") : (has("extracted/romfs") || has("extracted/romfs.bin")) else { alert("The game files for this game are not on the phone yet."); return }
        let sdl = orientation().1      // (every game here lies sideways)
        AppDelegate.follow()
        // the screen turns first, then the game starts (it blocks this thread until the process ends)
        // (started from the run loop, not a dispatch-queue block: the game pumps the run loop itself, and a running main-queue block would keep the queue's other blocks from ever running)
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.8) {
            CFRunLoopPerformBlock(CFRunLoopGetMain(), CFRunLoopMode.defaultMode.rawValue) {
                let mvk = "\(fws)/MoltenVK.framework/MoltenVK"
                if wiiU {
                    _ = unsafeBitCast(sym, to: RunWiiU.self)(key, root, mvk, sdl, 1)      // (1: the control bar layout, folded or unfolded)
                    exit(0)      // (the game has quit; like the Switch games, that ends the app)
                } else {
                    _ = unsafeBitCast(sym, to: Run.self)(key, root, fw, mvk, sdl, 1)
                }
            }
            CFRunLoopWakeUp(CFRunLoopGetMain())
        }
    }

    static func alert(_ text: String) {
        guard let vc = UIApplication.shared.connectedScenes.compactMap({ ($0 as? UIWindowScene)?.keyWindow?.rootViewController }).first else { return }
        let a = UIAlertController(title: "Nebulos", message: text, preferredStyle: .alert)
        a.addAction(UIAlertAction(title: "OK", style: .default))
        vc.present(a, animated: true)
    }
}
