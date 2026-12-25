#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

if ! command -v geode >/dev/null 2>&1; then
  echo "Geode CLI was not found. Install Geode CLI 4+ first." >&2
  exit 1
fi

if [[ -z "${ANDROID_NDK_ROOT:-}" && -z "${ANDROID_NDK_HOME:-}" ]]; then
  echo "Set ANDROID_NDK_ROOT (or ANDROID_NDK_HOME) to your Android NDK directory." >&2
  exit 1
fi

# Install the matching Geode Android64 binaries if they are not installed yet.
geode sdk install-binaries -p android64
geode build -p android64

echo
echo "Android64 build finished. Look for the .geode package in build-android64/."
