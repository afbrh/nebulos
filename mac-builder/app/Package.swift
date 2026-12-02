// swift-tools-version:5.9
import PackageDescription

let package = Package(
    name: "NebulosBuilder",
    platforms: [.macOS(.v13)],
    targets: [.executableTarget(name: "NebulosBuilder", path: "Sources/NebulosBuilder")]
)
