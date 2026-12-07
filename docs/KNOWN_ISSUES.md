# Known issues, untested paths, roadmap

## Verified by the previous agent
Unit tests (all pass) and screenshots with scripted keys: editor, explorer, search/replace on a scratch folder, terminal (`ls`, `echo`,
Ctrl+L), welcome/new-project dialogs, debugger sessions on a small CMake project (breakpoints, conditional + logpoint, watch, stepping,
frames, variable expansion, console evaluation, clean exit), file watching (external create/modify), restructured build.

## Not verified with real input (scripts cannot move a mouse)
Explorer drag-and-drop moves · terminal mouse selection/paste/vim/htop · rename/delete via the sidebar card · zenity folder flow ·
debugger: gutter click, right-click editor menu, hover action buttons (edit value, add watch, data breakpoint, remove), threads,
C++ throw breakpoint, set next statement · search result hover buttons (replace/dismiss) and Replace All confirmation ·
the welcome screen "disappears and comes back" report (fixed by keeping it visible while the sidebar prompt is open; unconfirmed).

## Updates (see docs/UPDATES.md)
Verified: version logic, install detection, release parsing, asset choice and the install commands (unit tests); the whole check -
download - checksum - install flow for the portable archive and the AppImage against a fake local release server, from the command line
and from the window; a wrong checksum and a download from another address are refused; the real GitHub release parses.
The package-manager installs for deb, rpm and Arch are exercised by the CI job `update-flow` (never run yet when this was written).
**Not verified** (needs root or other distributions): zypper, upgradepkg, xbps, snap, flatpak, the polkit password prompt, the terminal fallback, restarting after an update, and mouse hover on the notice.
Releases up to 0.18.0 have no updater and no INSTALL_FORMAT marker. Checksums are not signed. Only x86_64.

## Known limitations
- Breakpoints keep their original line numbers when the file is edited above them.
- Logpoints stop briefly (the gdb console shows "Breakpoint N, ..." lines for them).
- No disassembly/registers/memory views (use the Debug console: `disassemble`, `info registers`, `x/16x ptr`).
- Replace-in-files writes to disk and skips files with unsaved edits; undo history of an open file is reset when it reloads.
- Project search does not search inside symlinked directories differently from `git ls-files`; very large result sets are capped at 20 000 matches.
- `App` is a single large class (implementation split by feature). Further decomposition (debugger/search/terminal as separate
  classes with narrow interfaces) is possible but is a design change, not a file move.
- Folder chooser needs `zenity`; otherwise the built-in browser is used.
- clangd must be installed for intelligence; gdb for debugging; git for the Git features.

- Restricted Mode (folder trust) covers git hooks and the expressions from `.daemon/debug.json`. It does not cover git's other configured commands (a `textconv` filter, a `core.sshCommand`), and building or running a project runs its code whatever the answer. The debugger part is not exercised by a test (it needs a running gdb session); the dialog, the stored decisions and the git hooks are.

- Configuring Daemon downloads darksister from GitHub (`FetchContent`), so a fresh clone needs `git` and network access. Source tarballs
  carry it; a build without network from a git checkout needs `-DDARKSISTER_SOURCE_DIR=<checkout>`.

- Text shaping covers the interface (labels, tabs, the file tree ...). The editor, terminal and debugger use a fixed character grid: one cell per code point, with font fallback but no shaping, no ligatures, and a wide (CJK) character occupies one cell. A text field's caret follows code points, which is right for left-to-right text but not yet for editing right-to-left text.

## Compiler constraints
See "Compiler quirks" in `docs/DEVELOPMENT.md` (GCC 16 module bugs; clean the build dir if module files look corrupt).

## Roadmap ideas (none started)
Clone-from-URL on the welcome screen · terminal tabs/splits · in-editor find overlay instead of the bottom prompt bar ·
breakpoint line tracking on edits · disassembly/registers panels · test explorer · formatting (clang-format) · rename symbol / code
actions through LSP · keymap customisation and colour themes · Windows/macOS are out of scope (Wayland + Vulkan only).

## X11
- Not implemented: input methods (XIM, IBus, Fcitx), drag-and-drop sources, and screens that are not 24 / 30 / 32 bit TrueColor. Compose and dead keys work.
- Vulkan on X11 needs libxcb.so.1 and a driver with VK_KHR_xcb_surface (Mesa has both); without them the CPU renderer is used.
- Verified only against Xwayland on one machine (with its compositing manager); native Xorg without a compositor, and other window managers, are untested. Blur works only where the compositor honours `_KDE_NET_WM_BLUR_BEHIND_REGION`.
- File drops arrive only on X11; Wayland does not deliver them yet.
