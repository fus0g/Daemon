#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds the .apk in an Alpine container (as root):  packaging/alpine/build.sh <source.tar.gz> <outdir>
set -e
tarball="$(readlink -f "$1")"; out="$(readlink -f "$2")"; here="$(cd "$(dirname "$0")" && pwd)"
version="$(basename "$tarball" | sed 's/^daemon-ide-\([0-9.]*\)-source.*/\1/')"
apk add --no-cache alpine-sdk sudo
adduser -D builder; addgroup builder abuild; echo "builder ALL=(ALL) NOPASSWD: ALL" >> /etc/sudoers
mkdir -p /tmp/apk && cp "$tarball" /tmp/apk/
sed "s/@VERSION@/$version/" "$here/APKBUILD" > /tmp/apk/APKBUILD
chown -R builder /tmp/apk
su builder -c "abuild-keygen -a -n"
cp /home/builder/.config/abuild/*.rsa.pub /home/builder/.abuild/*.rsa.pub /etc/apk/keys/ 2>/dev/null || true   # either location
su builder -c "cd /tmp/apk && abuild checksum && abuild -r -P /tmp/apk/out"
find /tmp/apk/out -name '*.apk' -exec cp {} "$out/" \;
