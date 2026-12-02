#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Installs this unpacked copy of Daemon. Usage: ./install.sh [prefix]   (default: ~/.local)
set -e
src="$(cd "$(dirname "$0")" && pwd)"
prefix="${1:-$HOME/.local}"
mkdir -p "$prefix"
prefix="$(cd "$prefix" && pwd)"
# The prefix goes into the launcher entry through sed: these characters would change what is written (or quote it wrongly).
case "$prefix" in
  *[\"\`\$\\\|\&]*) echo "install.sh: the folder name must not contain any of  \" \` \$ \\ | &  ($prefix)" >&2; exit 1 ;;
esac
# --remove-destination: replace files by new ones instead of writing into them, so a running Daemon (whose binary and
# libraries are in use: "Text file busy") can update itself
cp -a --remove-destination "$src/bin" "$src/lib" "$src/share" "$prefix/"
sed -i "s|^Exec=.*|Exec=\"$prefix/bin/daemon\" %F|" "$prefix/share/applications/daemon.desktop"
echo "Installed Daemon to $prefix - run $prefix/bin/daemon"
