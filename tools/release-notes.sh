#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Prints the release message of a version, taken from its section of CHANGELOG.md.   tools/release-notes.sh 1.2.3
# Fails when CMakeLists.txt has another version or the changelog has nothing for it, so a bad tag is never published.
set -euo pipefail
cd "$(dirname "$0")/.."
version="${1:?usage: tools/release-notes.sh <version>}"
built="$(sed -n 's/^project(daemon VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)"
[[ "$version" == "$built" ]] || { echo "tag says $version but CMakeLists.txt says $built" >&2; exit 1; }
notes="$(awk -v head="## [$version]" '
  index($0, head) == 1 { on = 1; next }
  on && (/^## \[/ || /^\[[^]]*\]: /) { exit }
  on' CHANGELOG.md)"
[[ -n "${notes//[[:space:]]/}" ]] || { echo "CHANGELOG.md has no section for $version" >&2; exit 1; }
printf '%s\n\n' "$notes" | sed '/./,$!d'
cat <<EOF
---
**Install:** see [the instructions for your distribution](https://github.com/fus0g/Daemon/tree/v$version#install).
\`SHA256SUMS\` lists the checksums of the files below.
EOF
