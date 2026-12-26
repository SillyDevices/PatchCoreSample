#!/bin/bash
# Run with a booted ARM64 iOS simulator. No production test symbols required.
set -euo pipefail
cd "$(dirname "$0")/../.."
test_dir=PatchCoreSampleTest/ios
core=PatchCore
if [[ ! -f "$core/Package.swift" ]]; then core=../PatchCore; fi
kotlin_version=$(awk -F'"' '/^kotlin = / {print $2}' gradle/libs.versions.toml)
kn=${KONAN_HOME:-"$HOME/.konan/kotlin-native-prebuilt-macos-aarch64-$kotlin_version"}
target=arm64-apple-ios15.0-simulator
sdk=$(xcrun --sdk iphonesimulator --show-sdk-path)
out="$PWD/.build/ios-sample-test"
libs="$PWD/.build/arm64-apple-ios-simulator/debug"

./gradlew :PatchCoreMultiplatform-Sample:compileKotlinIosSimulatorArm64 "$@"
swift build --triple "$target" --sdk "$sdk"
xcrun --sdk iphonesimulator clang++ -target "$target" -std=c++20 -isysroot "$sdk" \
    -I"$core/PatchCore/src/main/cpp/include" -c "$test_dir/Render.cpp" -o "$out.o"
"$kn/bin/cinterop" -target ios_simulator_arm64 -def "$test_dir/Render.def" -o "$out-render"
main=build/classes/kotlin/iosSimulatorArm64/main
sample=PatchCoreMultiplatform-Sample/$main
"$kn/bin/konanc" -target ios_simulator_arm64 -o "$out" "$test_dir/SampleTest.kt" \
    -library "$out-render.klib" \
    -library "$core/PatchCoreMultiplatform/$main/klib/PatchCoreMultiplatform" \
    -library "$core/PatchCoreMultiplatform/$main/cinterop/PatchCoreMultiplatform-cinterop-libPatchCoreWrapper" \
    -library "$sample/klib/PatchCoreMultiplatform-Sample" \
    -library "$sample/cinterop/PatchCoreMultiplatform-Sample-cinterop-libPatchCoreSampleWrapper" \
    -linker-option "$out.o" -linker-option "-L$libs" -linker-option -lPatchCoreSampleWrapper \
    -linker-option -lPatchCoreWrapper -linker-option -lc++ -linker-option -rpath -linker-option "$libs"
xcrun simctl spawn "${SIMULATOR_UDID:-booted}" "$out.kexe"
