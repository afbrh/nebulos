import SwiftUI
import NebulosShared

@main
struct NebulosDuoApp: App {
    var body: some Scene {
        WindowGroup { ComposeView().ignoresSafeArea().background(Color.black).preferredColorScheme(.dark) }
    }
}

struct ComposeView: UIViewControllerRepresentable {
    func makeUIViewController(context: Context) -> UIViewController { MainViewControllerKt.MainViewController() }
    func updateUIViewController(_ vc: UIViewController, context: Context) {}
}
