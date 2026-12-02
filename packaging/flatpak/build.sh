#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Wraps the release tarball in a Flatpak bundle:  packaging/flatpak/build.sh <tarball> <outdir>
# Needs flatpak with org.freedesktop.Platform and org.freedesktop.Sdk of $RUNTIME_VERSION installed.
#
# An IDE has to run the host's compiler, clangd, gdb, git and shell, so the launcher starts Daemon ON THE HOST
# (flatpak-spawn --host). The Flatpak is therefore a delivery format, not a sandbox; the host needs glibc >= 2.38.
set -euo pipefail
TARBALL="$(realpath "$1")"; OUT="$(realpath "$2")"
APP=io.github.fus0g.Daemon
RUNTIME_VERSION="${RUNTIME_VERSION:-25.08}"
VERSION="$(basename "$TARBALL" | sed 's/^daemon-ide-\([0-9.]*\)-linux.*/\1/')"
w="$(mktemp -d)"; trap 'rm -rf "$w"' EXIT
flatpak build-init "$w/app" "$APP" org.freedesktop.Sdk org.freedesktop.Platform "$RUNTIME_VERSION"
tar -xJf "$TARBALL" -C "$w"
cp -a "$w/daemon-ide-$VERSION"/{bin,lib,share} "$w/app/files/"
cat > "$w/app/files/bin/daemon-flatpak" <<'EOF'
#!/bin/sh
# app-path is where this app's files live as the host sees them
files="$(sed -n 's/^app-path=//p' /.flatpak-info)"
exec flatpak-spawn --host --watch-bus --directory="$PWD" "$files/bin/daemon" "$@"
EOF
chmod +x "$w/app/files/bin/daemon-flatpak"
share="$w/app/files/share"
echo flatpak > "$share/daemon/INSTALL_FORMAT"
mv "$share/applications/daemon.desktop" "$share/applications/$APP.desktop"
sed -i "s|^Exec=.*|Exec=daemon-flatpak %F|; s|^Icon=.*|Icon=$APP|" "$share/applications/$APP.desktop"
for f in "$share"/icons/hicolor/*/apps/daemon.*; do mv "$f" "$(dirname "$f")/$APP.${f##*.}"; done
flatpak build-finish "$w/app" --command=daemon-flatpak --socket=wayland --filesystem=host --talk-name=org.freedesktop.Flatpak
flatpak build-export "$w/repo" "$w/app"
flatpak build-bundle "$w/repo" "$OUT/daemon-ide-$VERSION-x86_64.flatpak" "$APP" \
  --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo
echo "$OUT/daemon-ide-$VERSION-x86_64.flatpak"
