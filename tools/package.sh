#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds distributable packages of Daemon into dist/. Releases are built by .github/workflows/packages.yml.
#
#   tools/package.sh [format...]      (default: all)
#     deb rpm arch slackware tar run appimage snap source recipes
#
# One Release build is made in build-release/ with the GCC runtime linked in, installed into a staging tree together with the
# Wayland and xkbcommon libraries (found through the RUNPATH), and then wrapped once per format. Needs: cmake, ninja, strip, tar, xz, ar, libstdc++.a.
# rpm needs rpmbuild; arch needs zstd; snap needs mksquashfs; appimage downloads a pinned appimagetool; source needs git.
# `all` skips a format whose tool is missing; naming the format makes that an error.
# The result needs glibc >= 2.38 (Ubuntu 24.04+, Debian 13+, Fedora 39+, Arch, openSUSE Tumbleweed).
# Other formats are made from the tarball: packaging/{flatpak,void,alpine,nix,gentoo,guix,solus,container}.
#
# Environment: SKIP_BUILD=1 packages the existing staging tree; BUILD_DIR and DIST_DIR move build-release/ and dist/.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
ALL=(deb rpm arch slackware tar run appimage snap source recipes)
TARGETS=("$@"); STRICT=1
if [[ ${#TARGETS[@]} -eq 0 || "${TARGETS[0]}" == all ]]; then TARGETS=("${ALL[@]}"); STRICT=0; fi
for t in "${TARGETS[@]}"; do
  [[ " ${ALL[*]} " == *" $t "* ]] || { echo "unknown format '$t' (${ALL[*]})" >&2; exit 2; }
done

VERSION="$(sed -n 's/^project(daemon VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)"
[[ -n "$VERSION" ]] || { echo "cannot read the version from CMakeLists.txt" >&2; exit 1; }
HASH="$(git rev-parse --short HEAD 2>/dev/null || echo nogit)"
if git describe --tags --exact-match --match "v$VERSION" >/dev/null 2>&1; then
  DEB_VERSION="$VERSION-1"; RPM_RELEASE="1"
else   # untagged commit: sorts before the real release
  DEB_VERSION="$VERSION~git$HASH-1"; RPM_RELEASE="0.1.git$HASH"
fi
case "$(uname -m)" in
  x86_64)  ARCH=x86_64; DEB_ARCH=amd64 ;;
  aarch64) ARCH=aarch64; DEB_ARCH=arm64 ;;
  *) echo "unsupported architecture $(uname -m)" >&2; exit 1 ;;
esac
MAINTAINER="$(git config user.name 2>/dev/null || echo Daemon) <$(git config user.email 2>/dev/null || echo noreply@example.invalid)>"
HOMEPAGE="https://github.com/fus0g/Daemon"
DESCRIPTION="Native Wayland + Vulkan C++ IDE"
LONGDESC="Daemon is a code editor and IDE for Linux with clangd intelligence (C++20 modules aware), CMake projects, a gdb debugger, git, project search and an integrated terminal."
DIST="${DIST_DIR:-$ROOT/dist}"; BUILD="${BUILD_DIR:-$ROOT/build-release}"; STAGE="$BUILD/stage"
TARBALL="daemon-ide-$VERSION-linux-$ARCH.tar.xz"
mkdir -p "$DIST" "$BUILD"

# missing <tool>: true (after saying so) when it is not installed; fatal when the format was asked for by name.
missing() {
  command -v "$1" >/dev/null && return 1
  echo "   $1 not found - cannot build this format" >&2
  [[ $STRICT == 0 ]] || exit 1
  return 0
}

stage() {
  echo "== Fetching the shell and fonts Daemon ships"
  tools/fetch-fish.sh
  tools/fetch-fonts.sh
  echo "== Building Daemon $VERSION ($HASH) Release"
  cmake -S . -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDAEMON_STATIC_RUNTIME=ON >/dev/null
  cmake --build "$BUILD" --target daemon
  echo "== Staging"
  rm -rf "$STAGE"
  DESTDIR="$STAGE" cmake --install "$BUILD" --prefix /usr >/dev/null
  strip --strip-unneeded "$STAGE/usr/bin/daemon"
  # The small Wayland libraries travel with the program (RUNPATH $ORIGIN/../lib/daemon).
  mkdir -p "$STAGE/usr/lib/daemon"
  local lib path
  for lib in libwayland-client.so.0 libwayland-cursor.so.0 libxkbcommon.so.0; do
    path="$(ldd "$STAGE/usr/bin/daemon" | awk -v l="$lib" '$1==l {print $3}')"
    [[ -n "$path" ]] && cp -L "$path" "$STAGE/usr/lib/daemon/$lib"
  done
  install -Dm644 LICENSE "$STAGE/usr/share/doc/daemon/copyright"
  install -Dm644 THIRD_PARTY_NOTICES.md "$STAGE/usr/share/doc/daemon/THIRD_PARTY_NOTICES.md"
  install -Dm644 CHANGELOG.md "$STAGE/usr/share/doc/daemon/CHANGELOG.md"
  sed -i 's|^Exec=daemon %F|Exec=/usr/bin/daemon %F|' "$STAGE/usr/share/applications/daemon.desktop"
  echo "   $(du -sh "$STAGE" | cut -f1) staged"
}

# The format marker: share/daemon/INSTALL_FORMAT tells the running program how it was installed, so it can update itself the
# right way (libs/services/update.cpp). The portable payload writes its own (tar / run).
mark_format() {
  case "$1" in
    deb|rpm|arch|slackware|appimage|snap) mkdir -p "$STAGE/usr/share/daemon"; echo "$1" > "$STAGE/usr/share/daemon/INSTALL_FORMAT" ;;
  esac
}

# ------------------------------------------------------------------ .deb
make_deb() {
  local out="$DIST/daemon-ide_${DEB_VERSION}_${DEB_ARCH}.deb" w="$BUILD/deb"
  rm -rf "$w"; mkdir -p "$w/control"
  local size; size=$(du -sk "$STAGE" | cut -f1)
  cat > "$w/control/control" <<EOF
Package: daemon-ide
Version: $DEB_VERSION
Architecture: $DEB_ARCH
Maintainer: $MAINTAINER
Installed-Size: $size
Depends: libc6 (>= 2.38), libvulkan1, libwayland-client0, libwayland-cursor0, libxkbcommon0
Recommends: clangd, cmake, ninja-build, gdb, git, mesa-vulkan-drivers
Section: devel
Priority: optional
Homepage: $HOMEPAGE
Description: $DESCRIPTION
 $LONGDESC
EOF
  ( cd "$STAGE" && find usr -type f -print0 | sort -z | xargs -0 md5sum ) > "$w/control/md5sums"
  tar --owner=0 --group=0 --numeric-owner -C "$w/control" -cJf "$w/control.tar.xz" .
  tar --owner=0 --group=0 --numeric-owner -C "$STAGE" -cJf "$w/data.tar.xz" usr
  echo "2.0" > "$w/debian-binary"
  rm -f "$out"
  ( cd "$w" && ar rc "$out" debian-binary control.tar.xz data.tar.xz )
  echo "   $out"
}

# ------------------------------------------------------------------ .rpm
make_rpm() {
  missing rpmbuild && return 0
  local w="$BUILD/rpm"; rm -rf "$w"; mkdir -p "$w"/{BUILD,RPMS,SOURCES,SPECS,SRPMS}
  cat > "$w/SPECS/daemon-ide.spec" <<EOF
%global debug_package %{nil}
%global __strip /bin/true
%global __provides_exclude_from ^%{_prefix}/lib/daemon/.*
Name:           daemon-ide
Version:        $VERSION
Release:        $RPM_RELEASE
Summary:        $DESCRIPTION
License:        GPL-3.0-or-later
URL:            $HOMEPAGE
Requires:       libvulkan.so.1()(64bit)
Recommends:     clang-tools-extra cmake ninja-build gdb git mesa-vulkan-drivers
%description
$LONGDESC

%install
mkdir -p %{buildroot}
cp -a $STAGE/usr %{buildroot}/usr

%files
%license %{_docdir}/daemon/copyright
%doc %{_docdir}/daemon/THIRD_PARTY_NOTICES.md
%doc %{_docdir}/daemon/CHANGELOG.md
%{_docdir}/daemon/LICENSE-materialdesignicons.txt
%{_bindir}/daemon
%{_prefix}/lib/daemon
%{_datadir}/daemon
%{_docdir}/daemon/fish
%{_datadir}/applications/daemon.desktop
%{_datadir}/icons/hicolor/*/apps/daemon.*
EOF
  rpmbuild -bb --define "_topdir $w" --target "$ARCH" "$w/SPECS/daemon-ide.spec" >"$w/rpmbuild.log" 2>&1 || { tail -20 "$w/rpmbuild.log" >&2; return 1; }
  cp "$w"/RPMS/*/*.rpm "$DIST/"
  echo "   $(ls "$DIST"/daemon-ide-"$VERSION"-"$RPM_RELEASE"*.rpm)"
}

# ------------------------------------------------------------------ Arch Linux .pkg.tar.zst
make_arch() {
  missing zstd && return 0
  local w="$BUILD/arch" out="$DIST/daemon-ide-$VERSION-$RPM_RELEASE-$ARCH.pkg.tar.zst"
  rm -rf "$w"; mkdir -p "$w"; cp -a "$STAGE/usr" "$w/usr"
  cat > "$w/.PKGINFO" <<EOF
pkgname = daemon-ide
pkgbase = daemon-ide
pkgver = $VERSION-$RPM_RELEASE
pkgdesc = $DESCRIPTION
url = $HOMEPAGE
builddate = $(date +%s)
packager = $MAINTAINER
size = $(du -sb "$STAGE" | cut -f1)
arch = $ARCH
license = GPL-3.0-or-later
depend = glibc
depend = vulkan-icd-loader
optdepend = clang: code intelligence (clangd)
optdepend = cmake: CMake projects
optdepend = ninja: C++ modules builds
optdepend = gdb: debugger
optdepend = git: source control
EOF
  tar --owner=0 --group=0 --numeric-owner -C "$w" --zstd -cf "$out" .PKGINFO usr
  echo "   $out"
}

# ------------------------------------------------------------------ Slackware .txz
make_slackware() {
  local w="$BUILD/slackware" out="$DIST/daemon-ide-$VERSION-$ARCH-1_daemon.txz"
  rm -rf "$w"; mkdir -p "$w/install"; cp -a "$STAGE/usr" "$w/usr"
  cat > "$w/install/slack-desc" <<EOF
daemon-ide: daemon-ide ($DESCRIPTION)
daemon-ide:
daemon-ide: A code editor and IDE for Linux with clangd intelligence, CMake
daemon-ide: projects, a gdb debugger, git, project search and a terminal.
daemon-ide:
daemon-ide: Homepage: $HOMEPAGE
daemon-ide:
daemon-ide:
daemon-ide:
daemon-ide:
daemon-ide:
EOF
  tar --owner=0 --group=0 --numeric-owner -C "$w" -cJf "$out" ./usr ./install
  echo "   $out"
}

# ------------------------------------------------------------------ portable .tar.xz and self-extracting .run
# The tree is relocatable: unpack anywhere and run bin/daemon, or use install.sh.
payload() {
  local w="$BUILD/tar" d="$BUILD/tar/daemon-ide-$VERSION"
  rm -rf "$w"; mkdir -p "$d"; cp -a "$STAGE/usr/." "$d/"
  echo "$1" > "$d/share/daemon/INSTALL_FORMAT"
  sed -i 's|^Exec=.*|Exec=daemon %F|' "$d/share/applications/daemon.desktop"
  install -m755 packaging/install.sh "$d/install.sh"
}
make_tar() {
  payload tar
  tar --owner=0 --group=0 --numeric-owner -C "$BUILD/tar" -cJf "$DIST/$TARBALL" "daemon-ide-$VERSION"
  echo "   $DIST/$TARBALL"
}
make_run() {
  payload run
  local out="$DIST/daemon-ide-$VERSION-$ARCH.run"
  cat > "$out" <<EOF
#!/bin/sh
# Daemon $VERSION installer. Usage: sh $(basename "$out") [prefix]   (default: ~/.local)
set -e
tmp="\$(mktemp -d)"
trap 'rm -rf "\$tmp"' EXIT
sed '1,/^__ARCHIVE__\$/d' "\$0" | tar -xJf - -C "\$tmp"
sh "\$tmp/daemon-ide-$VERSION/install.sh" "\$@"
exit 0
__ARCHIVE__
EOF
  tar --owner=0 --group=0 --numeric-owner -C "$BUILD/tar" -cJf - "daemon-ide-$VERSION" >> "$out"
  chmod +x "$out"
  echo "   $out"
}

# ------------------------------------------------------------------ AppImage
APPIMAGETOOL_VERSION=1.9.1
APPIMAGETOOL_SHA256=ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0   # x86_64
make_appimage() {
  [[ $ARCH == x86_64 ]] || { echo "   no pinned appimagetool for $ARCH - skipping" >&2; return 0; }
  missing curl && return 0
  missing file && return 0
  local cache="${XDG_CACHE_HOME:-$HOME/.cache}/daemon-packaging" tool
  tool="$cache/appimagetool-$APPIMAGETOOL_VERSION-$ARCH.AppImage"
  mkdir -p "$cache"
  if [[ ! -x "$tool" ]]; then
    curl -fsSL -o "$tool.part" "https://github.com/AppImage/appimagetool/releases/download/$APPIMAGETOOL_VERSION/appimagetool-$ARCH.AppImage"
    echo "$APPIMAGETOOL_SHA256  $tool.part" | sha256sum -c --quiet || { rm -f "$tool.part"; echo "appimagetool checksum mismatch" >&2; return 1; }
    chmod +x "$tool.part"; mv "$tool.part" "$tool"
  fi
  local app="$BUILD/appimage/Daemon.AppDir" out="$DIST/Daemon-$VERSION-$ARCH.AppImage"
  rm -rf "$BUILD/appimage"; mkdir -p "$app"
  cp -a "$STAGE/usr" "$app/usr"
  cp assets/daemon.svg "$app/daemon.svg"
  cp assets/icons/256x256/daemon.png "$app/daemon.png"
  sed 's|^Exec=.*|Exec=daemon %F|' assets/daemon.desktop > "$app/daemon.desktop"
  printf '#!/bin/sh\nexec "$(dirname "$(readlink -f "$0")")/usr/bin/daemon" "$@"\n' > "$app/AppRun"
  chmod +x "$app/AppRun"
  ARCH="$ARCH" APPIMAGE_EXTRACT_AND_RUN=1 "$tool" --no-appstream "$app" "$out" >"$BUILD/appimage/log" 2>&1 || { tail -20 "$BUILD/appimage/log" >&2; return 1; }
  echo "   $out"
}

# ------------------------------------------------------------------ Snap (classic: an IDE needs the host's tools)
make_snap() {
  missing mksquashfs && return 0
  local w="$BUILD/snap" out="$DIST/daemon-ide_${VERSION}_${DEB_ARCH}.snap"
  rm -rf "$w"; mkdir -p "$w/meta/gui"; cp -a "$STAGE/usr" "$w/usr"
  cat > "$w/meta/snap.yaml" <<EOF
name: daemon-ide
version: '$VERSION'
summary: $DESCRIPTION
description: $LONGDESC
base: core24
grade: stable
confinement: classic
architectures: [$DEB_ARCH]
apps:
  daemon-ide:
    command: usr/bin/daemon
EOF
  cp assets/icons/256x256/daemon.png "$w/meta/gui/icon.png"
  sed 's|^Exec=.*|Exec=daemon-ide %F|; s|^Icon=.*|Icon=${SNAP}/meta/gui/icon.png|' assets/daemon.desktop > "$w/meta/gui/daemon-ide.desktop"
  rm -f "$out"
  mksquashfs "$w" "$out" -noappend -comp xz -all-root -no-xattrs -no-fragments >/dev/null
  echo "   $out"
}

# ------------------------------------------------------------------ source tarball (committed files + the darksister it builds with)
# The UI framework is a separate project that CMake downloads when it configures. A source tarball is built offline too
# (Alpine, distribution builders), so it carries the copy this build used under third_party/darksister, which CMake prefers.
darksister_dir() {
  local d
  for d in "${DARKSISTER_SOURCE_DIR:-}" "$BUILD/_deps/darksister-src" build/_deps/darksister-src; do
    [[ -n "$d" && -f "$d/CMakeLists.txt" ]] && { echo "$d"; return 0; }
  done
  return 1
}
make_source() {
  missing git && return 0
  local out="$DIST/daemon-ide-$VERSION-source.tar.gz" dd tmp="$BUILD/source.tar"
  mkdir -p "$BUILD"
  git archive --format=tar --prefix="daemon-ide-$VERSION/" -o "$tmp" HEAD
  if dd="$(darksister_dir)"; then
    tar --append -f "$tmp" --exclude-vcs --exclude=build --transform "s,^\./,daemon-ide-$VERSION/third_party/darksister/," -C "$dd" .
  else
    echo "   warning: darksister was not found (build first, or set DARKSISTER_SOURCE_DIR): the tarball will need network access to build" >&2
  fi
  gzip -9 -c "$tmp" > "$out"
  rm -f "$tmp"
  echo "   $out"
}

# ------------------------------------------------------------------ recipes that point at the release tarball
make_recipes() {
  [[ -f "$DIST/$TARBALL" ]] || make_tar
  local sha out="$DIST/recipes"
  sha="$(sha256sum "$DIST/$TARBALL" | cut -d' ' -f1)"
  rm -rf "$out"; mkdir -p "$out/gentoo" "$out/guix" "$out/solus" "$out/nix"
  fill() { sed "s/@VERSION@/$VERSION/g; s/@SHA256@/$sha/g" "$1" > "$2"; }
  fill packaging/gentoo/daemon-ide-bin.ebuild "$out/gentoo/daemon-ide-bin-$VERSION.ebuild"
  fill packaging/guix/daemon-ide.scm "$out/guix/daemon-ide.scm"
  fill packaging/solus/package.yml "$out/solus/package.yml"
  cp packaging/nix/package.nix "$out/nix/package.nix"
  tar --owner=0 --group=0 --numeric-owner -C "$DIST" -cJf "$DIST/daemon-ide-$VERSION-recipes.tar.xz" recipes
  rm -rf "$out"
  echo "   $DIST/daemon-ide-$VERSION-recipes.tar.xz"
}

if [[ -z "${SKIP_BUILD:-}" && "${TARGETS[*]}" != source ]]; then stage; fi
for t in "${TARGETS[@]}"; do
  echo "== Packaging $t"
  mark_format "$t"
  "make_$t"
done
echo "== Done: $(ls -1 "$DIST" | tr '\n' ' ')"
