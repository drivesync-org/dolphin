#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
output="$(realpath -m "${1:-dist}")"
name=drivesync-dolphin
top="$(mktemp -d)"
trap 'rm -rf "$top"' EXIT
mkdir -p "$top/SOURCES" "$output"
bash scripts/prepare-sources.sh "$top/SOURCES"
mode=-ba
if [[ "${SRPM_ONLY:-0}" == 1 ]]; then mode=-bs; fi
rpmbuild --define "_topdir $top" "$mode" "packaging/rpm/$name.spec"
find "$top" -type f -name '*.rpm' -exec cp -- '{}' "$output/" \;
