#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Downloads the fish shell that Daemon ships for its integrated terminal (official standalone release, pinned and checksum
# verified) into third_party/fish/<arch>/. The binary is not committed; run this once before building packages.
#
#   tools/fetch-fish.sh [x86_64|aarch64]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION=4.9.3
ARCH="${1:-$(uname -m)}"
case "$ARCH" in
  x86_64)  SUM=8f643d10ad1abb0ef7072764c01ceb5cf61b2d373fda400cf60f0bad69b7e095 ;;
  aarch64) SUM=57349f0111728c64b703a84e611aa97ff4d1fa8466385d64e67bd5bc3ffa49fc ;;
  *) echo "no fish build for $ARCH" >&2; exit 1 ;;
esac
SRCSUM=20998a25f73217ddcc19f499055fd587e9912d1ad6e7109120fbcf2871f0b98c
OUT="$ROOT/third_party/fish/$ARCH"
BASE="https://github.com/fish-shell/fish-shell/releases/download/$VERSION"
if [[ -x "$OUT/fish" && "$(cat "$OUT/VERSION" 2>/dev/null)" == "$VERSION" && -f "$OUT/license.rst" ]]; then echo "fish $VERSION already in $OUT"; exit 0; fi
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
curl -sSfL --max-time 300 -A daemon-ide-build -o "$TMP/bin.tar.xz" "$BASE/fish-$VERSION-linux-$ARCH.tar.xz"
curl -sSfL --max-time 300 -A daemon-ide-build -o "$TMP/src.tar.xz" "$BASE/fish-$VERSION.tar.xz"
printf '%s  %s\n' "$SUM" "$TMP/bin.tar.xz" "$SRCSUM" "$TMP/src.tar.xz" | sha256sum -c --quiet
mkdir -p "$TMP/bin" "$TMP/src" "$OUT"
tar -xJf "$TMP/bin.tar.xz" -C "$TMP/bin"
tar -xJf "$TMP/src.tar.xz" -C "$TMP/src" "fish-$VERSION/COPYING" "fish-$VERSION/doc_src/license.rst"
install -m755 "$TMP/bin/fish" "$OUT/fish"
install -m644 "$TMP/src/fish-$VERSION/COPYING" "$OUT/COPYING"
install -m644 "$TMP/src/fish-$VERSION/doc_src/license.rst" "$OUT/license.rst"
echo "Source: $BASE/fish-$VERSION.tar.xz" > "$OUT/SOURCE"
echo "$VERSION" > "$OUT/VERSION"
echo "fish $VERSION ($ARCH) -> $OUT"
