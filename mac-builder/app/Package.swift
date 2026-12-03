// swift-tools-version:5.9
import PackageDescription

let package = Package(
    name: "Accreator",
    platforms: [.macOS(.v13)],
    targets: [.executableTarget(name: "Accreator", path: "Sources/Accreator")]
)
