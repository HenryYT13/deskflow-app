// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "DeskFlowIOSCore",
    platforms: [.iOS(.v16), .macOS(.v12)],
    products: [
        .library(name: "DeskFlowIOSCore", targets: ["DeskFlowIOSCore"])
    ],
    targets: [
        .target(name: "DeskFlowIOSCore"),
        .testTarget(name: "DeskFlowIOSCoreTests", dependencies: ["DeskFlowIOSCore"])
    ]
)
