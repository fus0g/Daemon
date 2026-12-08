# Third-party notices

Daemon itself is MIT-licensed (`LICENSE`); releases up to 0.21.0 were GPL-3.0-or-later. Third-party material it uses or ships:

| Path | What | Licence |
|---|---|---|
| `third_party/fish/` | fish shell (downloaded by `tools/fetch-fish.sh`, not stored here) | see below |
| `third_party/nerdfonts/` | Nerd Fonts (downloaded by `tools/fetch-fonts.sh`, not stored here) | OFL-1.1 / MIT, see the font files |

The window and renderer framework, [darksister](https://github.com/fus0g/darksister) (MIT), is a separate project that CMake downloads
at configure time (a source tarball of Daemon carries it in `third_party/darksister`). It bundles stb_truetype and stb_image (public
domain / MIT), NanoSVG (zlib), the Material Design Icons font (Apache-2.0) and four Wayland protocol XMLs (MIT-style); its own
`THIRD_PARTY_NOTICES.md` lists them with their licence texts. The release packages ship `materialdesignicons.ttf` with its licence
(`share/doc/daemon/LICENSE-materialdesignicons.txt`).

Apache-2.0 material may be used in an MIT-licensed project. Keep the licence texts and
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
