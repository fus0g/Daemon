#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Runs the real `daemon --check-update` and `daemon --update --yes` against a fake newer release, inside a container as root with
# the package already installed.   tools/test-update.sh <deb|rpm|arch|void> <package file>
# The "release" is a folder: the package copied under the name a 9.9.9 release would give it, and a latest.json in GitHub's shape
# (file:// is allowed as the source for DAEMON_UPDATE_API). It proves the detection from the real marker, the file choice, the
# checksum and the distribution's own install command; it does not change the version (the package is the same one).
set -eu
fmt="$1"; pkg="$2"; v=9.9.9
case "$fmt" in
  deb)  name="daemon-ide_${v}-1_amd64.deb" ;;
  rpm)  name="daemon-ide-${v}-1.x86_64.rpm" ;;
  arch) name="daemon-ide-${v}-1-x86_64.pkg.tar.zst" ;;
  void) name="daemon-ide-${v}_1.x86_64.xbps" ;;
  *) echo "unknown format $fmt" >&2; exit 2 ;;
esac
rel=/srv/release
mkdir -p "$rel"
cp "$pkg" "$rel/$name"
sum="$(sha256sum "$rel/$name" | cut -d' ' -f1)"
size="$(wc -c < "$rel/$name" | tr -d ' ')"
cat > "$rel/latest.json" <<EOF
{"tag_name":"v$v","draft":false,"prerelease":false,"html_url":"file://$rel/","body":"- Test release",
 "assets":[{"name":"$name","browser_download_url":"file://$rel/$name","size":$size,"digest":"sha256:$sum"}]}
EOF
export DAEMON_UPDATE_API="file://$rel/latest.json"
echo "== marker: $(cat /usr/share/daemon/INSTALL_FORMAT 2>/dev/null || echo none)"
out="$(daemon --check-update)" && rc=0 || rc=$?
echo "$out"
[ "$rc" -eq 10 ] || { echo "expected exit code 10 (update available), got $rc" >&2; exit 1; }
case "$out" in *"$fmt"*|*"package"*) : ;; *) echo "the installation format was not recognised" >&2; exit 1 ;; esac
echo "== daemon --update --yes"
daemon --update --yes
echo "== still starts:"
daemon --version
