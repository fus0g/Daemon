#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Makes the Void Linux .xbps from the release tarball. Run on Void:  packaging/void/build.sh <tarball> <outdir>
set -e
tarball="$(readlink -f "$1")"; out="$(readlink -f "$2")"
version="$(basename "$tarball" | sed 's/^daemon-ide-\([0-9.]*\)-linux.*/\1/')"
w="$(mktemp -d)"; trap 'rm -rf "$w"' EXIT
tar -xJf "$tarball" -C "$w"
mkdir -p "$w/root/usr"
cp -a "$w/daemon-ide-$version/bin" "$w/daemon-ide-$version/lib" "$w/daemon-ide-$version/share" "$w/root/usr/"
# Void's libffi is older than the one the bundled Wayland library wants, so this package uses Void's own libraries.
rm -rf "$w/root/usr/lib/daemon/"libwayland-*.so* "$w/root/usr/lib/daemon/"libxkbcommon.so*
echo void > "$w/root/usr/share/daemon/INSTALL_FORMAT"
cd "$out"
xbps-create -A "$(xbps-uhelper arch)" -n "daemon-ide-${version}_1" -s "Native Wayland + Vulkan C++ IDE" \
  -l "GPL-3.0-or-later" -H "https://github.com/fus0g/Daemon" -D "vulkan-loader>=0 wayland>=0 libxkbcommon>=0" "$w/root"
