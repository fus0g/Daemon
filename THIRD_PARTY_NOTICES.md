# Third-party notices

Daemon itself is GPL-3.0-or-later (`LICENSE`). It bundles the following third-party files, all of which are
compatible with GPLv3 and keep their own licences:

| Path | What | Licence |
|---|---|---|
| `third_party/stb/stb_truetype.h` | stb_truetype v1.28 (Sean Barrett), upstream commit 6b5799b | Public domain / MIT (dual, text at the end of the file) |
| `third_party/stb/stb_image.h` | stb_image v2.34 (Sean Barrett), upstream commit 6b5799b | Public domain / MIT (dual, text at the end of the file) |
| `third_party/nanosvg/nanosvg.h`, `nanosvgrast.h` | NanoSVG (Mikko Mononen), upstream commit 239e102 | zlib licence (text at the top of each file) |
| `third_party/fonts/materialdesignicons.ttf` | Material Design Icons 7.4.47 font (Pictogrammers) | Apache-2.0 for the font/icons (MIT for non-font files); full terms in `third_party/fonts/LICENSE-materialdesignicons.txt` |
| `third_party/wayland/xdg-shell.xml` | xdg-shell protocol | MIT-style (text in the file header) |
| `third_party/wayland/xdg-decoration-unstable-v1.xml` | xdg-decoration protocol | MIT-style (text in the file header) |
| `third_party/wayland/ext-background-effect-v1.xml` | ext-background-effect protocol | MIT-style (text in the file header) |
| `third_party/wayland/xdg-toplevel-icon-v1.xml` | xdg-toplevel-icon protocol | MIT-style (text in the file header) |

Apache-2.0 material is compatible with GPLv3 (it is not compatible with GPLv2-only). Keep the licence texts and
copyright notices above whenever you redistribute these files.

Not bundled, used at build/run time as system components: Wayland, xkbcommon, Vulkan loader/headers, the system
monospace font (e.g. Source Code Pro, OFL), clangd, gdb, git and CMake. They are not redistributed with this repository.
Generated protocol code (from the XML above) is produced at build time.

## Libraries bundled inside release packages
Packages have `libstdc++` and `libgcc` linked into the executable (GPL-3.0-or-later WITH GCC-exception-3.1, GCC Runtime Library
Exception). `tools/package.sh` ships these next to it (`<prefix>/lib/daemon`), unmodified, from the build machine:
`libwayland-client` and `libwayland-cursor` (MIT), `libxkbcommon` (MIT-style). Their licence texts are in the originating distribution packages
(`/usr/share/licenses/...`); include them if you redistribute the packages.

`tools/package.sh` also ships **fish** 4.9.3 (the fish-shell contributors), the shell of the integrated terminal, as the
unmodified official standalone binary in `<prefix>/lib/daemon/shell/fish`. It is a separate program that Daemon only starts.
Licence: GPL-2.0 for most of fish, with parts under the PSF, MIT and LGPL-2.0 licences; the texts are installed in
`<prefix>/share/doc/daemon/fish/` (`COPYING`, `license.rst`), next to `SOURCE`, the address of the matching source archive
(https://github.com/fish-shell/fish-shell/releases/download/4.9.3/fish-4.9.3.tar.xz). The binary is not stored in this
repository; `tools/fetch-fish.sh` downloads it with pinned SHA-256 checksums. If you redistribute Daemon packages, keep these
files and make the source available as GPL-2.0 requires.

`tools/package.sh` also ships **Nerd Fonts** 3.5.1 (https://github.com/ryanoasis/nerd-fonts) in `<prefix>/share/daemon/fonts`, the
official files unmodified: JetBrains Mono, Fira Code and Cascadia Code (Cove) patched (SIL Open Font License 1.1), Hack (MIT and
Bitstream Vera licences) and Symbols Nerd Font (MIT for the project; the icon sets keep their own licences). Each licence file is
installed in `<prefix>/share/daemon/fonts/licenses/`. The fonts are not stored in this repository; `tools/fetch-fonts.sh`
downloads them with pinned SHA-256 checksums.
