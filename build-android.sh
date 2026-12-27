#!/bin/sh
# Builds the Android versions (64- and 32-bit) and packs them with the last Windows build
# (build.bat) into one file for everybody: build-dist/ribomdev.gd-ai-bridge.geode
# Needs Android NDK r29 or newer (its path in ANDROID_NDK_ROOT) and once:
#   geode sdk install-binaries -p android64 && geode sdk install-binaries -p android32
set -e
cd "$(dirname "$0")"
mod=ribomdev.gd-ai-bridge.geode
for platform in android64 android32; do
    geode build -p $platform --ninja --config RelWithDebInfo --ndk "$ANDROID_NDK_ROOT" -- -DGEODE_DONT_INSTALL_MODS=ON \
        "-DGEODE_CODEGEN_CMAKE_ARGS=-DCMAKE_C_COMPILER=clang;-DCMAKE_CXX_COMPILER=clang++;-G Ninja"
done
mkdir -p build-dist
cp build-android64/$mod build-dist/
geode package merge build-dist/$mod build-android32/$mod build/$mod
