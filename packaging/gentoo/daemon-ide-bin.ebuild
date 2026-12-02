# SPDX-License-Identifier: GPL-3.0-or-later
# Binary ebuild of Daemon @VERSION@. Release tarball SHA-256: @SHA256@
# Put it in a local overlay under dev-util/daemon-ide-bin/ and run `ebuild <file> manifest`.

EAPI=8

inherit desktop xdg

DESCRIPTION="Native Wayland + Vulkan C++ IDE"
HOMEPAGE="https://github.com/fus0g/Daemon"
SRC_URI="https://github.com/fus0g/Daemon/releases/download/v${PV}/daemon-ide-${PV}-linux-x86_64.tar.xz"
S="${WORKDIR}/daemon-ide-${PV}"

LICENSE="GPL-3+"
SLOT="0"
KEYWORDS="-* ~amd64"
RESTRICT="strip"

RDEPEND="
	>=sys-libs/glibc-2.38
	dev-libs/wayland
	media-libs/vulkan-loader
	x11-libs/libxkbcommon
"

QA_PREBUILT="*"

src_install() {
	insinto /opt/daemon-ide
	doins -r lib share
	exeinto /opt/daemon-ide/bin
	doexe bin/daemon
	[[ -f lib/daemon/shell/fish ]] && fperms +x /opt/daemon-ide/lib/daemon/shell/fish
	echo managed > "${T}/INSTALL_FORMAT"   # Portage updates it, not Daemon
	insinto /opt/daemon-ide/share/daemon
	doins "${T}/INSTALL_FORMAT"
	dosym ../../opt/daemon-ide/bin/daemon /usr/bin/daemon
	domenu share/applications/daemon.desktop
	local f
	for f in share/icons/hicolor/*/apps/daemon.*; do
		insinto "/usr/${f%/*}"
		doins "${f}"
	done
}
