<div align="center">

<img src="docs/images/logo.svg" width="112" alt="Daemon logo">

# Daemon

**A fast, native C++ IDE for Linux — Wayland, Vulkan, no toolkit.**

![Version](https://img.shields.io/badge/version-0.22.0-c1121f.svg)
[![License: MIT](https://img.shields.io/badge/license-MIT-c1121f.svg)](LICENSE)
![C++23](https://img.shields.io/badge/C%2B%2B-23%20%2B%20modules-00599C.svg)
![Platform](https://img.shields.io/badge/platform-Linux%20%C2%B7%20Wayland-555.svg)
![Renderer](https://img.shields.io/badge/renderer-Vulkan%201.3-a41e22.svg)

<img src="docs/images/screenshot.jpg" alt="Daemon with a C++ project: parameter name hints, a greyed unused include, structure view and program output" width="900">

</div>

Daemon is an IDE written from scratch in **C++23 with C++20 modules**. It talks to Wayland directly and draws its whole interface
with a small **Vulkan 1.3** renderer. It starts quickly, idles without waking the CPU and prefers the integrated GPU, so it stays
usable on a laptop in power-saving mode.

[Features](#features) · [Install](#install) · [Build from source](#build-from-source) · [Shortcuts](#shortcuts) · [Documentation](#documentation)

## Features

### Editor
- Tabs with drag and drop, split panes, minimap, breadcrumbs, bracket matching, animated caret, zoom.
- Syntax highlighting, find and replace, go to line, comment toggle, duplicate / move / join / delete lines, case toggle.
- Detects each file's indentation, closes brackets and quotes, keeps CRLF, reloads files changed on disk.
- Selection, word moves, clipboard and undo in every text box of the IDE.

### C and C++
- [clangd](https://clangd.llvm.org) completion (types first, with full signatures), parameter hints, **parameter name and type
  hints in the code**, diagnostics, hover, go to definition, header / source switch, project-wide Problems list.
- **C++20 modules**: `import std;` and your own modules.
- **Automatic includes and imports**, quick fix on `Alt+Enter`, Organize Imports, and **unused includes and imports greyed out**.
- **Structure view** of the current file under the file tree.

### Build, run and debug
- **CMake**: configure, build, run and reload from the toolbar; profiles, targets, program arguments, clickable compiler errors;
  completion of file and folder paths in `CMakeLists.txt`.
- Programs run on a real pseudo-terminal, so prompts and `std::cin` work.
- **gdb debugger**: breakpoints (conditional, logpoints, data, function, C++ throw), stepping, call stack and threads, variables
  and watches, STL pretty-printing, hover values, debug console.

### Git and search
- Change markers, inline blame, stage / commit / fetch / pull / push, history graph, branches.
- Project-wide search and replace with regex, case, whole word and include / exclude globs.

### Terminal
- Built-in truecolor terminal with its own **Daemon shell**: a bundled [fish](https://fishshell.com) with a git-aware prompt,
  history suggestions and `edit file:line` to open files in the editor. Your own shell setup is not touched; you can switch to your
  login shell in Settings.
- Bundled Nerd Fonts: JetBrains Mono (default), Fira Code, Cascadia Code, Hack.

### Shaders, notebooks and Markdown
- **GLSL** completion, signatures, hover, go to definition and compiler diagnostics — also for shaders inside C++ raw strings.
- **C++ notebooks** (`.dcxxnb`, `.ipynb`): run cells with a built-in kernel (GCC 15+), no Jupyter needed.
- **Markdown preview** beside the editor, with images.

### Projects and interface
- Welcome screen, new-project wizard (C++, modules, library, C), recent projects, multiple windows.
- Sessions: open tabs, splits and cursor positions come back.
- File explorer with icons, git status, drag to move, rename, copy / paste and trash.
- Settings dialog (`Ctrl+,`) with a toolchain check that shows what is missing.
- Translucent window chrome with compositor blur, client-side decorations, HiDPI.

## Install

### Requirements
- x86_64 Linux with a **Wayland** session and a **Vulkan 1.3** GPU and driver
- **glibc 2.38 or newer** (Ubuntu 24.04+, Debian 13+, Fedora 39+, Arch, openSUSE Tumbleweed, ...)

### Download
Get the file for your system from the [releases page](https://github.com/fus0g/Daemon/releases) and run the command in the folder
you downloaded it to. `SHA256SUMS` lists the checksums (`sha256sum -c SHA256SUMS --ignore-missing`). If there is no release yet,
[build from source](#build-from-source).

### By distribution

| Distribution | File | Install |
|---|---|---|
| Ubuntu, Debian, Mint, Pop!_OS | `daemon-ide_*_amd64.deb` | `sudo apt install ./daemon-ide_*_amd64.deb` |
| Fedora, RHEL, Rocky, Alma | `daemon-ide-*.x86_64.rpm` | `sudo dnf install ./daemon-ide-*.x86_64.rpm` |
| openSUSE Tumbleweed | `daemon-ide-*.x86_64.rpm` | `sudo zypper install --allow-unsigned-rpm ./daemon-ide-*.x86_64.rpm` |
| Arch, Manjaro, EndeavourOS | `daemon-ide-*.pkg.tar.zst` | `sudo pacman -U ./daemon-ide-*.pkg.tar.zst` |
| Void (glibc) | `daemon-ide-*.xbps` | `xbps-rindex -a daemon-ide-*.xbps && sudo xbps-install --repository="$PWD" daemon-ide` |
| Slackware (current) | `daemon-ide-*_daemon.txz` | `sudo installpkg daemon-ide-*_daemon.txz` |

Start it with `daemon`, `daemon path/to/project` or from your application menu.

**Alpine** is not supported yet: its GCC 15.2 crashes while compiling Daemon. On **Void**, use the `.xbps`; the portable formats
below need `libffi.so.8`, which Void does not ship.

### Any distribution

**AppImage** — one file, nothing to install:
```sh
chmod +x Daemon-*.AppImage
./Daemon-*.AppImage            # without FUSE: APPIMAGE_EXTRACT_AND_RUN=1 ./Daemon-*.AppImage
```

**Installer script** — into `~/.local` (or give another prefix):
```sh
sh daemon-ide-*.run
```

**Portable archive** — runs from where you unpack it; `install.sh` is optional:
```sh
tar -xJf daemon-ide-*-linux-x86_64.tar.xz
./daemon-ide-*/bin/daemon
```

**Flatpak**:
```sh
flatpak install --user ./daemon-ide-*.flatpak
flatpak run io.github.fus0g.Daemon
```

**Snap**:
```sh
sudo snap install --dangerous --classic ./daemon-ide_*.snap
daemon-ide
```

> The Flatpak and the snap are **not sandboxed**: an IDE has to run your compiler, debugger and shell, so both have full access to
> your system. The installer script and the portable archive need the Vulkan loader (`libvulkan1` / `vulkan-loader`) and `libffi.so.8`.

### NixOS, Gentoo, Guix, Solus (experimental)
Download `daemon-ide-*-recipes.tar.xz` and unpack it with `tar -xJf`.

```sh
# Nix (also needs the daemon-ide-<version>-linux-x86_64.tar.xz next to it)
nix-build -E 'with import <nixpkgs> {}; callPackage ./recipes/nix/package.nix { src = ./daemon-ide-<version>-linux-x86_64.tar.xz; version = "<version>"; }'
./result/bin/daemon

# Gentoo: copy the ebuild into a local overlay, then
#   <overlay>/dev-util/daemon-ide-bin/daemon-ide-bin-<version>.ebuild
sudo ebuild <overlay>/dev-util/daemon-ide-bin/daemon-ide-bin-<version>.ebuild manifest
sudo emerge dev-util/daemon-ide-bin

# Guix
guix package -f recipes/guix/daemon-ide.scm

# Solus
cd recipes/solus && sudo solbuild build package.yml && sudo eopkg install ./*.eopkg
```

### Container
With the `.deb` in the current folder and this repository's [Containerfile](packaging/container/Containerfile):
```sh
podman build -f path/to/Containerfile -t daemon-ide .
```
The command to run it on your Wayland session is at the top of that file.

### Tools Daemon uses
They are optional and not part of the packages (except where a package manager installs them as recommendations).
**Settings ▸ Tools** shows what is missing and can fetch clangd, CMake and Ninja for you.

| Tool | For |
|---|---|
| `clangd` | code intelligence |
| `g++` or `clang++`, `cmake`, `ninja` | building projects |
| `gdb` | debugging |
| `git` | source control |
| `glslc` or `glslangValidator` | shader errors |
| `curl` | remote images in the Markdown preview, tool downloads |

## Build from source

Daemon needs **GCC 15+** (developed with GCC 16) and **CMake 4.3** — the experimental `import std` switch in
[CMakeLists.txt](CMakeLists.txt) belongs to that CMake series — plus Ninja, the Wayland, xkbcommon and Vulkan development files, and
`glslc` or `libshaderc_shared`.

```sh
# Fedora
sudo dnf install gcc-c++ libstdc++-devel cmake ninja-build wayland-devel libxkbcommon-devel vulkan-headers vulkan-loader-devel glslc
# Arch (check that the CMake version matches)
sudo pacman -S gcc cmake ninja wayland libxkbcommon vulkan-headers vulkan-icd-loader shaderc
```

```sh
git clone https://github.com/fus0g/Daemon.git
cd Daemon
tools/fetch-fish.sh      # optional: the terminal's shell (checksum-verified download)
tools/fetch-fonts.sh     # optional: Nerd Fonts (same)
cmake -S . -B build -G Ninja
cmake --build build
./build/app/daemon
./build/tests/daemon_tests
```

Install it for your user with `cmake --install build --prefix ~/.local`. How packages are made: [RELEASING](docs/RELEASING.md).

## Shortcuts

| Keys | Action |
|---|---|
| `Ctrl+,` | settings |
| `Ctrl+O` / `Ctrl+Shift+O` | open file / folder |
| `Ctrl+Alt+N` / `Ctrl+Alt+O` | new window / open a folder in a new window |
| `Ctrl+N` `Ctrl+S` `Ctrl+W` `Ctrl+Q` | new, save, close tab, quit |
| `Ctrl+Shift+T` / `Ctrl+1`…`9` | reopen closed tab / go to tab |
| `Ctrl+F` / `Ctrl+H` / `Ctrl+G` | find / replace / go to line |
| `Ctrl+D` / `Ctrl+Shift+K` / `Ctrl+J` | duplicate / delete / join lines |
| `Alt+Up/Down` / `Alt+Shift+Up/Down` | move / copy lines |
| `Ctrl+/` / `Ctrl+Shift+U` | toggle comment / toggle case |
| `Ctrl+Space` | completion |
| `Alt+Enter` / `Ctrl+Shift+I` | quick fix / organize imports |
| `F12` / `Alt+Left` / `Alt+O` | go to definition / back / header-source |
| `Ctrl+B` / `Ctrl+Shift+E` | toggle sidebar / focus explorer |
| `Ctrl+Shift+F` / `Ctrl+Shift+G` / `Ctrl+Shift+M` | project search / source control / problems |
| ``Ctrl+` `` | terminal |
| `Ctrl+Shift+V` | Markdown preview |
| `Ctrl+F9` / `Shift+F10` / `Shift+F9` | build / run / debug |
| `F9` `F10` `F11` `Shift+F11` `F5` | breakpoint, step over, into, out, continue |

The full list is in the [user guide](docs/USER_GUIDE.md#keys).

### Command line and environment

| Option / variable | Effect |
|---|---|
| `daemon [file or folder...]` | open them (without arguments: your last project) |
| `--new-window` | do not reopen the last project |
| `--version`, `--help` | version, options |
| `--nb-run in.dcxxnb [out]` | run a notebook without a window |
| `IDE_FONT`, `IDE_UI_FONT` | code / interface font files |
| `IDE_CLANGD=/path` | clangd binary |
| `IDE_GPU=<index>` | choose the Vulkan device |
| `IDE_SCALE=1.5` | pretend the screen is at 150% (for checking fractional scales on a 100% display; needs compositor support for `wp_viewporter`) |
| `IDE_BACKEND=x11` / `wayland` | force the windowing system (default: Wayland, falling back to X11 when no compositor answers) |
| `IDE_SOFTWARE=1` / `0` | draw on the CPU / never draw on the CPU (by default the CPU renderer takes over by itself only when Vulkan cannot start) |
| `DAEMON_OPAQUE=1` | no translucency |

## Documentation

[User guide](docs/USER_GUIDE.md) · [Features](docs/FEATURES.md) · [Architecture](docs/ARCHITECTURE.md) ·
[Subsystems](docs/SUBSYSTEMS.md) · [Development](docs/DEVELOPMENT.md) · [Design](docs/DESIGN.md) ·
[Known issues](docs/KNOWN_ISSUES.md) · [Releasing](docs/RELEASING.md) · [Changelog](CHANGELOG.md)

```
app/             the IDE (class App, one implementation file per feature)
libs/services/   clangd, CMake, git, gdb, search, terminal emulator, project, explorer   (no UI)
libs/text/       buffer, syntax highlighting, document editing
libs/base/       utilities, JSON, processes / PTYs
tests/           headless unit tests
```

The window and renderer framework (Wayland, Vulkan, drawing, fonts, icons) is its own MIT-licensed project,
[darksister](https://github.com/fus0g/darksister), which CMake downloads when it configures (so building needs `git` and network access).

## Contributing

Issues and pull requests are welcome. Build and run the tests before sending a change, keep commits focused, and look at the
screenshot output (`--screenshot`) for UI changes. AI agents and new contributors should start with [AGENTS.md](AGENTS.md).

## License

Daemon is free software under the **MIT licence** — see [LICENSE](LICENSE). (Releases up to 0.21.0 were published under the GNU
General Public License v3.0 or later.) Bundled third-party files
and their licences are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
