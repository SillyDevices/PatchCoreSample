// swift-tools-version: 5.9

import Foundation
import PackageDescription

let root = URL(fileURLWithPath: #filePath).deletingLastPathComponent()
let localPatchCore = ["PatchCore", "../PatchCore"].first { path in
    FileManager.default.fileExists(atPath: root.appendingPathComponent(path + "/Package.swift").path)
}
let patchCore: Package.Dependency = localPatchCore.map { .package(path: $0) }
    ?? .package(url: "https://github.com/SillyDevices/PatchCore.git", from: "0.6.0")

let package = Package(
    name: "PatchCoreSampleLibrary",
    products: [
        .library(
            name: "PatchCoreSampleWrapper",
            type: .dynamic,
            targets: ["PatchCoreSample", "PatchCoreSampleWrapper"]
        )
    ],
    dependencies: [patchCore],
    targets: [
        .target(
            name: "PatchCoreSample",
            dependencies: [.product(name: "PatchCoreWrapper", package: "patchcore")],
            path: "PatchCore-Sample/src/main/cpp",
            publicHeadersPath: "sample_include",
            swiftSettings: [.interoperabilityMode(.Cxx)]
        ),
        .target(
            name: "PatchCoreSampleWrapper",
            dependencies: ["PatchCoreSample"],
            path: "PatchCoreMultiplatform-Sample/src/iosMain/objC",
            publicHeadersPath: "include",
            swiftSettings: [.interoperabilityMode(.Cxx)],
            linkerSettings: [.linkedFramework("Foundation")]
        )
    ],
    cxxLanguageStandard: .cxx20
)
