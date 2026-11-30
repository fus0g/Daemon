#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Downloads the Nerd Fonts that Daemon ships (official release, pinned SHA-256) into third_party/nerdfonts/. The fonts are not
# committed; run this once before building packages.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION=v3.5.1
OUT="$ROOT/third_party/nerdfonts"
BASE="https://github.com/ryanoasis/nerd-fonts/releases/download/$VERSION"
# archive, sha256, the one face taken from it
FONTS=(
  "JetBrainsMono 04d5e8f903693f9dd13e16f867e994834e681eb3c72c0d337a770dcda09010cf JetBrainsMonoNerdFontMono-Regular.ttf"
  "FiraCode 68e3bd6164864b8b514605bc34e3a87ac401c8c48682fcce6478c70263340207 FiraCodeNerdFontMono-Regular.ttf"
  "CascadiaCode ae598e9401e2846aa3ee364513715de0490b844a4b54f0768991f45f23aa8369 CaskaydiaCoveNerdFontMono-Regular.ttf"
  "Hack cdd389472e10e2261520140ff1b382b4f8a226af5fd0b2735b975d31151d9c3c HackNerdFontMono-Regular.ttf"
  "NerdFontsSymbolsOnly 01172f37db8543edb102e5cb5c64101c9f4686630804d49b419aa07b23a69996 SymbolsNerdFontMono-Regular.ttf"
)
if [[ "$(cat "$OUT/VERSION" 2>/dev/null)" == "$VERSION" ]]; then echo "Nerd Fonts $VERSION already in $OUT"; exit 0; fi
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
mkdir -p "$OUT/licenses"
for entry in "${FONTS[@]}"; do
  read -r name sum face <<<"$entry"
  curl -sSfL --max-time 300 -A daemon-ide-build -o "$TMP/$name.tar.xz" "$BASE/$name.tar.xz"
  echo "$sum  $TMP/$name.tar.xz" | sha256sum -c --quiet
  mkdir -p "$TMP/$name"
  tar -xJf "$TMP/$name.tar.xz" -C "$TMP/$name"
  install -m644 "$TMP/$name/$face" "$OUT/$face"
  for lic in "$TMP/$name"/LICENSE* "$TMP/$name"/OFL*; do
    [[ -f "$lic" ]] && install -m644 "$lic" "$OUT/licenses/$name-$(basename "$lic")"
  done
done
echo "$VERSION" > "$OUT/VERSION"
echo "Nerd Fonts $VERSION -> $OUT"
