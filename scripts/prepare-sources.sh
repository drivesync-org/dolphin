#!/usr/bin/env bash
set -euo pipefail
output="$(realpath -m "$1")"
mkdir -p "$output"
cd "$(dirname "$0")/.."
version="$(cat VERSION)"
metadata="$(python3 scripts/release-metadata.py "v$version")"
rpm_version="$(sed -n 's/^rpm_version=//p' <<< "$metadata")"
name=drivesync-dolphin
# Include the working tree's build inputs, never Git data or local build outputs.
tar --transform="s|^|$name-$rpm_version/|" --exclude=__pycache__ -czf "$output/$name-$rpm_version.tar.gz" \
    rpkg.conf VERSION LICENSE README.md CMakeLists.txt Makefile actions.cpp actions.json files.h folders.cpp overlay.cpp test.cpp mock.py \
    icons data tests packaging scripts containers docs
archive=dolphin-26.12.0.tar.gz
curl -fsSL --retry 3 https://codeload.github.com/KDE/dolphin/tar.gz/refs/tags/v26.12.0 -o "$output/$archive"
echo "0fc2829b58f2d9d5ea1eeb9525ce84bcd3e03fcfd0e034112c0b270fd63f8194  $output/$archive" | sha256sum -c - >&2
