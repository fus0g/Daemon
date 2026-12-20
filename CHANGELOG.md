# Changelog

All notable changes to Daemon are listed here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the
project uses [Semantic Versioning](https://semver.org/) (see `docs/RELEASING.md`).

## [Unreleased]

## [0.24.0] - 2026-12-20

### Fixed
- Terminal: a touchpad could not scroll back (a swipe is a fraction of a line per event and every one was rounded to nothing); the movement now adds up. In a full-screen program such as `less` the wheel sent the arrow keys the wrong way round, and ignored application cursor mode.
- Terminal: the view stays on the same text while output arrives even when the scrollback is full; a selection follows the text it was made on. Making the panel smaller keeps the lines it pushed off the top.
- Terminal: dragging a selection past the top or bottom scrolls faster the further the pointer is outside.

### Added
- Terminal: a scrollbar over the whole history (click to jump, drag to move), Shift+PageUp / Shift+PageDown / Shift+Home / Shift+End to read the scrollback, and mouse reporting for programs that ask for it (vim, htop, less with mouse; hold Shift to select text instead).

### Changed
- darksister 0.33.0.

## [0.23.0] - 2026-12-10

### Fixed
- Running the tests overwrote your real `~/.config/daemon/state.json` (recent projects, trusted folders) with test data. The trust test wrote through the wrong environment variable. The whole test run now points every XDG folder at a throw-away directory, so tests cannot touch your own files.
- Search builds with GCC 15.2 and Ubuntu's GCC 16 snapshot (the regular expression is held through a pointer; the compilers crashed on a `std::regex` member in a module class).
- On compositors that draw their own window decorations (COSMIC, KDE, wlroots) Daemon lost its own title bar (logo, menu, close). It now asks for client-side decorations (darksister 0.24.0).
- The Tools page no longer shows parts of itself outside the dialog (the install command and buttons spilled below the card) or runs text off the edge on a small window: the summary and the install line wrap, a long purpose ends in "..." instead of being cut mid-word, and a long install command is shortened.

## [0.22.0] - 2026-12-09

### Changed
- The text buffer, syntax highlighter, editor document model, Markdown parser and layout, terminal emulator and terminal view, file-tree model and file operations, file tree view, tab strips and their model, the code editor view and minimap, the dialog controls (buttons, fields, check boxes, hit regions), the activity-bar pills, status row, list box, completion popup and prompt bar, the caret animation, the editor's mouse selection, the settings-page controls, the bottom panel (line view, header, selection) and the split-pane tree with its drop zones, context menus, tooltips, scrollbars and text-field helpers moved to the darksister library (0.21.0), so other programs can use them under the MIT licence. Daemon looks the same: twenty-four window states were compared pixel for pixel before and after.
- Daemon is now under the MIT licence (`LICENSE`). Releases up to and including 0.21.0 remain available under GPL-3.0-or-later. The bundled fish shell keeps its own licence (GPL-2.0), as a separate program that Daemon only starts.

## [0.21.0] - 2026-12-08

### Added
- Drawing on the CPU (a machine without Vulkan, or `IDE_SOFTWARE=1`) is much cheaper: only the parts of the window that changed are redrawn and sent to the screen, so a blinking caret or typing takes a few milliseconds instead of a whole 100 ms frame.
- X11 support: without a Wayland compositor Daemon opens on an X server, on the GPU (CPU when Vulkan cannot start), with translucent chrome and blur under a compositing manager, keyboard with compose and dead keys, mouse, clipboard of any size, files dropped on the window, window-manager maximize/fullscreen/move/resize and `Xft.dpi` scaling. `IDE_BACKEND=x11` or `wayland` forces one. Not on X11: input methods (IBus, Fcitx).
- Text in the interface is shaped: file names, labels and messages in Arabic, Hebrew (right to left, also mixed with English), Devanagari and other Indic scripts, Thai, Chinese, Japanese and Korean are laid out correctly, with kerning and ligatures, and characters the interface font lacks are taken from an installed font that has them. English text looks exactly as before. The editor keeps its fixed character grid.
- Fractional display scales: on a 125% or 150% screen Daemon now renders at the real resolution (crisp text and lines) instead of being enlarged by the compositor. `IDE_SCALE=1.5` tries a scale on any screen.
- Software rendering: when Vulkan cannot start (a virtual machine, an old GPU, no driver) Daemon now draws on the CPU instead of failing. `IDE_SOFTWARE=1` forces it, `0` forbids it. A full frame takes about 47 ms; the pixels match the GPU's to within 1/255.

### Changed
- The window's frame (title and toolbar row, editor area, output panel, sidebar, activity bar, status bar) and each editor pane's rows are now laid out by darksister's layout engine instead of hand-written arithmetic. Nothing looks different: ten window states were compared pixel for pixel before and after.
- The window and renderer framework (Wayland, Vulkan, drawing, fonts, icons) is now its own MIT-licensed project, [darksister](https://github.com/fus0g/darksister), that Daemon builds against (CMake downloads it when it configures; source tarballs carry it). Nothing changes for users. Building from a git checkout now needs `git` and network access, or `-DDARKSISTER_SOURCE_DIR`.

### Fixed
- Updates: a package installed inside a container (toolbox, distrobox) is updated with that container's package manager instead of being reported as "runs in a container". Only Daemon's own container image, which now says so in its `INSTALL_FORMAT` marker, is told to pull a newer image.

## [0.20.2] - 2026-12-03

### Changed
- Daemon checks GitHub for a newer release every time it starts (a few seconds after start-up), instead of at most once a day. Settings > General > Check for updates still turns it off.

### Fixed
- A launcher entry that Daemon wrote into `~/.local/share/applications` before a package was installed (it can point at a build folder) is removed once the package's own launcher exists, so the menu starts the installed version.

## [0.20.1] - 2026-12-02

0.20.0 was tagged but never published: its build stopped on two tests that assumed they were not run as root. Everything listed under 0.20.0 below is in this release.

### Fixed
- Two tests no longer assume they run as a non-root user.

## [0.20.0] - 2026-12-02

### Fixed
- `daemon --font-size` with something that is not a number prints a message instead of crashing.
- The launcher entry Daemon writes quotes the program path as the Desktop Entry specification requires, so a path with a quote, `$`, backtick or backslash works and cannot add keys.
- The portable installer (`install.sh`, the `.run` file) refuses an install folder whose name contains `"`, a backtick, `$`, `\`, `|` or `&`, instead of writing a broken launcher entry.
- Saving a file writes a temporary file next to it and renames it over the original, so a full disk or a crash during a save can no longer leave the file empty or half written. Permissions are kept and a symlink is saved through.
- Opening a pipe, a device file or a symlink to one (for example `/dev/zero`) no longer freezes Daemon or fills the memory, and a file over 256 MiB is refused before it is read instead of after.
- Markdown: deeply nested quotes and lists (for example a line of `>>>>>...`) no longer crash the preview; nesting past 24 levels is shown as plain text.
- Search: a regular expression can no longer crash or hang the search. Lines over 4000 characters (minified files) are skipped in regular-expression mode, and patterns that repeat a repeated group, like `(a+)+`, are refused with a message.
- Clipboard: another program that stops reading while you copy, or drips data while you paste, can no longer freeze Daemon for long (copy and paste give up after 2 seconds), and a program that closes the pipe early can no longer kill it.

### Security
- Folder trust: the first time a folder is opened Daemon asks whether you trust it. In Restricted Mode (also the answer to Enter or Esc) git hooks do not run and the debugger conditions, log messages and watch expressions from the project's `.daemon/debug.json` are not given to gdb. The answer is remembered per folder; Help > Folder Trust... changes it, and folders made with New Project are trusted. `DAEMON_TRUST_FOLDERS=1` skips the question for scripts.
- Terminal: the title a program sets keeps only printable characters and at most 200 of them.
- Markdown preview: a link inside a project that leads outside it (`../../etc/passwd`) is not opened, and a `mailto:` link that attaches a file is not handed to the mail program.
- Language server: a message that announces more than 256 MB, or a length that is not a number, is dropped instead of being buffered.
- Updates: the release check and the download use only https (also across redirects), the release answer is capped at 4 MB, and file names that are `.`, `..` or start with `-` are refused.
- Moving a file to the Trash of another drive refuses a `.Trash-<uid>` folder that is a symlink or belongs to someone else, so on a shared drive nobody can redirect what you delete.
- Pictures above 40 million pixels are refused (was 64 million), which bounds the memory a hostile image can take.
- Markdown preview no longer loads pictures from the web unless you turn on Settings > Markdown > Load images from the web: a README you did not write could otherwise make Daemon contact addresses of its choosing and report that you read it.
- Git blame and shader checking keep their scratch files in a private, unpredictably named folder instead of a guessable name in `/tmp`, so another user cannot plant a link or swap a file there.
- Debugger: a folder, program or argument containing a line break or control character is refused, so it cannot become a second gdb command.
- Git: a repository's `core.fsmonitor` setting (a command git runs on every status) is ignored, so opening a repository that came with its own `.git` folder cannot run a program.
- Opening a project no longer runs a program the project names: the compiler listed in `compile_commands.json` is only asked for its default C++ standard when it is found on PATH or is a root-owned system file.
- Terminal: pasted text no longer carries escape or other control characters, so text copied from a web page cannot end the bracketed paste early and run commands in your shell.
- Updates: the downloaded package is kept in a private folder in your cache (`~/.cache/daemon/updates`, owned by you and checked) instead of a predictable folder in `/tmp`, so another user on the machine cannot swap it before it is installed as root.

## [0.19.0] - 2026-12-02

### Added
- Updates: Daemon checks GitHub once a day for a newer release (Settings > General > Check for updates; Help > Check for Updates... asks right now) and tells you quietly: a chip in the status bar, one toast per version after 4 s without typing, and a panel with what is new. Update now downloads the file for how this copy was installed (deb, rpm, Arch, Slackware, Void, snap, Flatpak: the package manager, with the system's password prompt or, failing that, the terminal; AppImage and the portable archive replace themselves) after checking its SHA-256, and Restart now brings your tabs back. Copies managed by Nix, Guix, Gentoo, Solus, containers and source builds are only told about the release. See docs/UPDATES.md.
- `daemon --check-update` and `daemon --update [--yes]`.
- Packages carry `share/daemon/INSTALL_FORMAT`; the portable installer can replace a running copy.
- Copies installed from older packages have no updater: update them by hand once.

### Fixed
- Completion listed library names that would need a new `#include` above your own functions: typing `unw` showed `std::unwrap_reference` and friends before a template `unwrap` of the file, and with fewer letters it was far down the list. What is already in scope now comes first.
- The completion list and the parameter hint stayed on screen after clicking elsewhere or scrolling. Both now close, and an answer still on its way does not reopen them.
- Clicking an entry of the completion list now accepts it (the click used to go through to the text behind it); the wheel scrolls the list.

## [0.18.0] - 2026-12-01

### Added
- Many more ways to install: besides `.deb` and `.rpm` there are now Arch, Void and Slackware packages, a portable tarball, a `.run` installer, an AppImage, a snap, a Flatpak, a container recipe, and Nix / Gentoo / Guix / Solus recipes. The README has the command for each; docs/RELEASING.md says which are tested.
- Releases are built, checked and published by GitHub Actions from a version tag; every push is built and tested.
- README rewritten with the current features and a new screenshot.

### Fixed
- Installed packages had no icons on any machine without the source folder: the icon font was never installed.
- Packages did not start on older distributions such as Ubuntu 24.04: they needed glibc 2.43 and carried the build machine's libstdc++. They now need glibc 2.38, with the GCC runtime linked into the program.
- The `.rpm` depends on the Vulkan library itself instead of a Fedora package name.

## [0.17.1] - 2026-12-01

### Changed
- Bundled code updated to the latest upstream: stb_image 2.32 -> 2.34 (adds image size and GIF code-size checks against corrupt files), stb_truetype 1.26 -> 1.28 (font fixes), the xdg-shell and xdg-toplevel-icon protocol files (wording only). Already current: fish 4.9.3, Nerd Fonts 3.5.1, Material Design Icons 7.4.47, NanoSVG, the other two protocols.

## [0.17.0] - 2026-11-30

### Added
- Unused includes and imports are greyed out. Includes: what clangd reports as unused. C++20 modules: an `import` of a project module (or `std`) none of whose exported names appear in the file; modules that export operators, specializations or using-directives, and modules outside the project, are never greyed. Alt+Enter on a greyed line removes it (for includes: this one or all unused ones). Settings > Editor > Grey out unused includes and imports.

### Fixed
- Organize Imports (Ctrl+Shift+I) never removed unused includes, although 0.13.0 said it did: the reports were discarded before it saw them.

## [0.16.1] - 2026-11-30

### Fixed
- Text boxes (new project, new file / folder, rename, find / replace, go to line, open / save as, project search, commit message, debug console, settings) could not select text. They now share one line editor: Shift+arrows / Home / End select, Ctrl+arrows move by words, Ctrl+A, Ctrl+C / X / V (also Ctrl+Insert, Shift+Insert, Shift+Delete), Ctrl+Backspace / Delete remove words, Ctrl+Z / Y undo and redo, typing replaces the selection. With the mouse: click to place the caret, Shift+click or drag to select, double-click for a word. Rename preselects the name without its extension.

## [0.16.0] - 2026-11-30

### Added
- Nerd Fonts ship with Daemon: JetBrains Mono (now the default), Fira Code, Cascadia Code, Hack and the symbols font (also used as the icon fallback behind a system font). Settings > Editor > Code font.
- The Daemon shell: a two-line prompt with icons, ahead / behind and staged / modified / untracked counts, project type, jobs and exit code; used prompts shrink to the arrow; `edit file[:line]` opens files in the editor; `l` lists with icons; `mkcd`, `up`, `shell-help`; more abbreviations. One `git status` per prompt, without taking git's locks.

## [0.15.1] - 2026-11-30

### Fixed
- The `.rpm` could not be built with the new shell files (they were missing from its file list).

## [0.15.0] - 2026-11-30

### Added
- **The Daemon shell**: fish 4.9.3 now ships with Daemon and is what the integrated terminal starts, with a theme in the editor's colours, a short prompt (folder, git branch, exit code), history suggestions, completion with descriptions and a few abbreviations. It is private to Daemon (your shells and their setup are untouched); add your own settings in `~/.config/daemon/shell.fish`. Settings > Terminal > Shell: `system` brings back your login shell. Packages include it with its licence; from source, run `tools/fetch-fish.sh`.

### Fixed
- Terminal: private escape sequences such as `CSI > 4;1 m` were taken for ordinary ones (text came out underlined, the cursor could jump) in programs that set keyboard modes, fish among them.

## [0.14.0] - 2026-11-30

### Added
- Include / import fixes where the errors are: the hover popup over an "unknown name" error lists **Add #include <...>** / **Add import ...** buttons, the Problems tab shows an **Add include / import** button on such rows (it opens the file and applies the fix, or asks which one), and the status bar mentions Alt+Enter.

## [0.13.0] - 2026-11-30

### Added
- Automatic includes and imports for C/C++ (Settings > C/C++ intelligence > Add includes and imports automatically, on):
  - Accepting a completion that needs a header adds the `#include` in sorted order (the list shows `+ <vector>`). In a module unit that has a `std` module, standard headers become `import std;`.
  - Names that your project's **C++20 modules** export are offered even when the module is not imported yet (the list shows `import demo.shapes`); accepting adds the `import`, sorted, and writes the namespace when needed.
  - **Alt+Enter** on a line with an unknown name adds the include or import for it (a menu when there is more than one choice), and applies clangd's other quick fixes.
  - **Ctrl+Shift+I** (Edit > Organize Imports) sorts the include and import blocks, removes duplicates and the includes clangd reports as unused.

## [0.12.2] - 2026-11-30

### Fixed
- Explorer delete: choosing "Move to Trash" or "Delete Permanently" only showed a question that had to be answered with the keyboard, so with the mouse nothing seemed to happen. The question now has **Move to Trash** / **Delete** and **Cancel** buttons (Enter and Esc still work), and says when a folder's contents go with it.
- "Move to Trash" failed for files on another drive or file system than your home; they now go to that volume's `.Trash-<uid>` folder, as the freedesktop specification describes.

## [0.12.1] - 2026-11-19

### Changed
- The window's title (what the desktop overview and task switcher show) is now the project name - "ide - Daemon" - instead of the name of the open file; a `*` means some file has unsaved changes. Without a project it is still the file name.

## [0.12.0] - 2026-11-17

### Added
- New windows: **File > New Window** (Ctrl+Alt+N, also on the welcome screen) starts another Daemon with an empty window; **File > Open Folder in New Window...** (Ctrl+Alt+O) asks for a folder and opens it in its own window; right-click a folder in the explorer > **Open in New Window**; Shift+click a recent project on the welcome screen. Every window is its own process (`daemon --new-window [folder]`), so a crash or a long build in one does not touch the others. A new window does not reopen the last project.

## [0.11.0] - 2026-11-17

### Added
- Editor shortcuts: **Ctrl+D** duplicates the line (or the selection; Ctrl+Shift+D still works), **Ctrl+J** joins lines, **Ctrl+Shift+U** toggles upper / lower case of the selection or the word, **Ctrl+Enter** / **Ctrl+Shift+Enter** open a new indented line below / above without splitting the current one, **Alt+Shift+Up/Down** copy the line up / down, **Ctrl+Shift+Up/Down** move it (like Alt+Up/Down), **Ctrl+R** replace, **Ctrl+1..9** go to tab N (9: the last), **Ctrl+Shift+T** reopen the last closed tab, **Alt+Right** go forward after Alt+Left. Ctrl+C / Ctrl+X without a selection already copied / cut the whole line. The Selection, File and Go menus list them.

## [0.10.0] - 2026-11-17

### Added
- Parameter name hints (inlay hints) in C/C++: in a call, a small grey label with the parameter's name sits in front of each argument, as in the JetBrains IDEs - `SDL_Init(flags: SDL_INIT_VIDEO)`. The text after a label moves aside, and selection, caret, squiggles, completion popup and mouse clicks all take the labels into account. The hints come from clangd for the visible lines, refresh a moment after you stop typing, and are hidden on the line you are editing. Settings > Editor: Parameter name hints (on), Type hints (the deduced type after `auto`, off).

## [0.9.1] - 2026-11-17

### Changed
- Completion no longer loses keystrokes: a request used to be cancelled by the next key, so typing fast (or a slow CPU in power-saving mode) meant the answer never arrived. Now one request is in flight at a time, what you type meanwhile is remembered, and the answer is filtered with the longer text; a new request is made only when the list was cut off or the scope changed.
- Completion appears at once: the last answer for the same scope (`std::`, or a plain name) is shown immediately and replaced when clangd answers; without one, words from the file appear after 35 ms.
- The language server no longer waits behind other work: text goes to clangd from a writer thread (a big file could stall typing when clangd was busy), clangd runs at normal priority instead of nice 10 (only its background indexing is idle priority), keeps its preamble in memory, and no longer runs clang-tidy checks after every parse (Settings > C/C++ intelligence > Run clang-tidy checks turns them back on). Changes are sent after a pause in typing instead of every 120 ms.
- CMake builds, notebook cells and shader checks run at lower priority (Settings > Performance > Build at low priority), so the editor stays responsive while the compiler uses every core. Builds may take a little longer.

## [0.9.0] - 2026-11-17

### Added
- CMake files: folder and file name completion in arguments. Type a path (`src/`, `../`, `"${CMAKE_CURRENT_SOURCE_DIR}/include/`, `~/`) and the entries of that folder appear; picking a folder continues inside it. `${CMAKE_SOURCE_DIR}`, `${CMAKE_CURRENT_LIST_DIR}`, `${PROJECT_SOURCE_DIR}`, `${CMAKE_BINARY_DIR}` and friends are understood. Commands that take files offer their folder's entries next to the usual names without a slash: `add_subdirectory` only folders (the ones with a CMakeLists.txt first), `include` folders and `.cmake` files, `add_executable` / `add_library` / `target_sources` folders and source files, others everything. Hidden entries show once you type a dot.

## [0.8.0] - 2026-11-16

### Added
- GLSL inside C++ raw strings: `R"(...)"` / `R"GLSL(...)GLSL"` literals that hold a shader (recognised by `#version`, `gl_` variables, `void main` with uniforms / layouts, or a name such as `fragSrc` / `glsl` / `shader` in front) are highlighted with the GLSL rules, and get the same IntelliSense as a shader file: completion (struct members, swizzles, built-ins of the stage guessed from the name or contents), parameter hints, hover, F12 and error checking with glslc, with the messages on the right lines of the C++ file. Raw strings of any other kind are now highlighted as one multi-line string.
- Typing `}` on a line that only holds indentation moves it back one level (C, C++, GLSL, Java, JavaScript, TypeScript, Go, Rust).

### Fixed
- Shader error checking for OpenGL-style shaders no longer reports plain `uniform mat4 m;` as an error.

## [0.7.0] - 2026-11-16

### Added
- GLSL shaders: syntax highlighting for every shader extension (`.glsl .vert .frag .geom .tesc .tese .comp .mesh .task .rgen .rint .rahit .rchit .rmiss .rcall .vs .fs .tcs .tes .vsh .fsh .glslv .glslf ...`) and IntelliSense that needs no language server: completion of keywords, types, built-in functions and the built-in variables of the shader's stage (`gl_FragCoord` only in fragment shaders), the functions, structs, uniforms, blocks, macros, parameters and locals of the file, members after `.` (struct fields, block members, swizzles `xyz` / `rgb` / `stp`), `#` directives and `layout(...)` qualifiers; parameter hints for built-ins, your functions, struct and vector constructors; hover text; go to definition (F12); the structure view; and error checking with glslc or glslangValidator while you type (squiggles, Problems tab; Settings > Shaders chooses the target API). glslc is listed in Settings > Tools.

## [0.6.1] - 2026-11-16

### Changed
- Structure view icons are plainer: no coloured tiles, softer colours (one hue each for types, functions and data, grey for the rest).

## [0.6.0] - 2026-11-16

### Added
- Structure view: under the file explorer, the symbols of the current file as a tree - namespaces, classes, structs, enums, functions, methods, fields, constants (from clangd) or the headings of a Markdown file - each with a coloured icon, its type or signature in grey, and the symbol the cursor is in marked. Click to jump there, the arrow folds a branch, the header collapses the whole view and the divider above it can be dragged. Settings: Appearance > Structure view / Structure view height.

## [0.5.0] - 2026-11-16

### Added
- Parameter hints: while the cursor is inside a call, a small panel above it shows the signature with the parameter you are typing underlined, its type and name, the return type, and the parameter's documentation when there is some (more than one overload: "1/3"). It appears when you accept a function from the completion list, when you type `(` or `,`, and follows the cursor until you leave the call (Esc closes it). Works in notebook cells too.
- Completion list: a footer under the list shows the selected entry in full - return type, name and every parameter with its type - for functions, and for anything the list had to cut short.

## [0.4.2] - 2026-11-14

### Changed
- Completion order: types (classes, structs, enums, typedefs) come first, then namespaces and keywords, functions, variables and fields, and macros last; within that a same-case prefix beats a case-insensitive one, then the capitals of the name (`gw` finds `GLFWwindow`), then the server's own ranking. Things you accepted before come first. After `.` and `->` the server's order is kept. A name that is both a typedef and a struct is listed once.

### Fixed
- Autocomplete showed the wrong things when the list was long: clangd cut it at 100 entries and Daemon only filtered that old list while you typed on, so `GLFWwi` showed one unrelated macro and never `GLFWwindow`. Cut-off lists are now requested again for the longer prefix, and the limit is 1000.

## [0.4.1] - 2026-11-14

### Changed
- The toolchain check moved from its own dialog into Settings > Tools (Help > Check Toolchain... and the start-up reminder open that page; the welcome screen's "Check Tools" became "Settings"). "Don't remind me" is now the setting Tools > Remind me about missing tools (an earlier choice is carried over).

## [0.4.0] - 2026-11-14

### Added
- Settings (Ctrl+, or File > Settings...): a dialog with search and sections for everything Daemon can be configured for - editor (font size, tab width, spaces/tabs, indentation detection, closing brackets, minimap, breadcrumbs, cursor blink, reload on change), appearance (interface font size, animations, start maximized), general (reopen last project, restore tabs, tool reminders), git (change markers, blame), clangd (on/off, program, background index), terminal shell, notebook compiler and flags, Markdown web images. Changes apply at once and are saved to `~/.config/daemon/settings.json`, which can also be edited by hand and is reloaded when it changes.

### Changed
- Zooming the editor font (Ctrl+= / Ctrl+-) is saved as the font size setting.

## [0.3.1] - 2026-11-14

### Fixed
- Many open tabs no longer run out of the tab strip over the sidebar: tabs shrink to a minimum width, then the strip shows a window of tabs that follows the current one (mouse wheel over the strip scrolls it).
- Sessions only remember and restore files inside their own project. Switching projects no longer carries the previous project's tabs over (unsaved tabs are kept), and old sessions that contain other projects' files are cleaned up when restored.

## [0.2.0] - 2026-11-14

### Fixed
- Closing the window no longer waits for background jobs (a slow `git fetch`, a picture download) or a running notebook compile.
- Notebook completion could stay silent when you typed right after opening: clangd answered an empty list while it was still parsing
  and nothing asked again. It now starts when the notebook is shown, retries an empty answer while it warms up, and the toolbar says
  "IntelliSense: warming up" (or that it is off when clangd is missing). The toolbar also no longer overlaps its buttons in narrow panes.
- Notebooks: after clicking in a cell the caret kept following the mouse pointer (the end of the drag was never noticed), so the arrow
  keys seemed dead. The drag now ends when the button is released or a key is pressed.
- Notebooks: a failed cell no longer prints hundreds of lines of GCC output (every overload candidate and header in the include
  chain); only the errors, warnings and the first notes remain, and notebooks saved with the long form are shortened when opened.
- Stale clangd errors (`'xyz.h' file not found` for headers generated by the build, `module 'std' not found` while clangd was still
  building its module cache) stayed in the editor and the Problems tab although the project built fine. Files with such errors
  are now re-checked after every build and a few times shortly after clangd starts.

### Changed
- Title bar: the minimise and maximise buttons are gone; the logo (left, shows the menu bar) and the close button (right) are round pills like the activity bar.

### Added
- Notebook IntelliSense: completion, error squiggles and hover inside cells (clangd over a virtual file made of all code cells);
  the toolbar shows whether the notebook is in edit or command mode.
- C++ notebooks: `.dcxxnb` (Daemon's own name for the same nbformat-4 JSON) and `.ipynb` files open as notebooks with code and markdown cells, run on a built-in kernel (no Jupyter): every cell is
  compiled with GCC as a C++20 module and loaded into a persistent runner, so state carries over, `import std;` and user modules
  work. Toolbar and Jupyter-style command/edit modes, outputs and values under the cells, compile errors with cell positions, stop /
  restart, `%flags` / `%link` magics, `daemon --nb-run`. Needs GCC 15+.
- Problems tab: **Copy all** (and **Copy errors** when warnings are mixed in) puts every problem on the clipboard as `file:line:col: error: message` lines.
- Markdown preview: `Ctrl+Shift+V` (or the editor context menu) opens a live, read-only rendered view of a `.md` file beside it - headings, emphasis,
  code with syntax colours, tables, nested and task lists, quotes, links (web, anchors, relative files) and real images
  (PNG, JPEG, GIF, BMP, SVG incl. shields.io badges; local files and https URLs fetched with curl into `~/.cache/daemon/images`;
  `DAEMON_NO_REMOTE_IMAGES=1` disables downloads). Needs a new colour picture atlas in the Vulkan renderer (allocated only while
  a preview shows pictures) and bundles stb_image and NanoSVG (see `THIRD_PARTY_NOTICES.md`).
- Read-only buffers (`Buffer::readOnly`), a hand cursor over links.
- Sessions: the open files, split layout, active tab, cursor and scroll positions of each project are saved
  (`~/.local/state/daemon/sessions/`) and restored when the project is opened. A plain launch reopens the last project.
  Untitled buffers are not restored; unsaved edits are never replaced.

## [0.1.1] - 2026-11-12

### Fixed
- Window stayed frozen or ignored the mouse and keyboard after suspend/resume: the pointer and keyboard are now requested
  again when the compositor withdraws and re-announces them.
- Renderer recovers from a lost Vulkan device or surface by rebuilding itself, restarts after a resume, and no longer exits
  when frames fail for a while; a stall watchdog rebuilds it if frames stay stuck.
- Bounded fence and acquire waits so a stalled GPU cannot freeze the UI thread.

### Added
- Log file at `~/.local/state/daemon/daemon.log` (start-up, suspend/resume, renderer rebuilds, seat changes, stalls).

## [0.1.0] - 2026-11-11

First tagged release.

### Added
- Native Wayland + Vulkan 1.3 window with translucent, blurred chrome; layered C++23 module code base (`libs/` + `app/`).
- Editor: tabs, split panes, drag and drop, minimap, breadcrumbs, syntax highlighting, find/replace, animated caret.
- C/C++ intelligence through clangd, including C++20 modules (`import std;`), project-wide problems.
- CMake projects: configure, build, run, profiles, targets, clickable compiler errors.
- gdb debugger: breakpoints (conditional, logpoints, data, function, C++ throw), stepping, variables, watches, call stack, console.
- Git integration, project-wide search and replace, integrated terminal, file explorer with drag-to-move and live updates.
- Welcome screen, new-project wizard, system folder chooser.
- Toolchain check at start-up with distro-specific install commands and verified one-click downloads of clangd, CMake and Ninja.
- Dragon-winged helm logo, launcher entry and icons registered automatically.
- GPL-3.0-or-later licence, third-party notices, handoff and architecture documentation.

### Performance
- Prefers the integrated GPU, frame-paced presentation, bounded clangd resource use, idle editor does not wake up.

[Unreleased]: https://example.invalid/compare/v0.19.0...HEAD
[0.19.0]: https://example.invalid/compare/v0.18.0...v0.19.0
[0.18.0]: https://example.invalid/compare/v0.17.1...v0.18.0
[0.17.1]: https://example.invalid/compare/v0.17.0...v0.17.1
[0.17.0]: https://example.invalid/compare/v0.16.1...v0.17.0
[0.16.1]: https://example.invalid/compare/v0.16.0...v0.16.1
[0.16.0]: https://example.invalid/compare/v0.15.1...v0.16.0
[0.15.1]: https://example.invalid/compare/v0.15.0...v0.15.1
[0.15.0]: https://example.invalid/compare/v0.14.0...v0.15.0
[0.14.0]: https://example.invalid/compare/v0.13.0...v0.14.0
[0.13.0]: https://example.invalid/compare/v0.12.2...v0.13.0
[0.12.2]: https://example.invalid/compare/v0.12.1...v0.12.2
[0.12.1]: https://example.invalid/compare/v0.12.0...v0.12.1
[0.12.0]: https://example.invalid/compare/v0.11.0...v0.12.0
[0.11.0]: https://example.invalid/compare/v0.10.0...v0.11.0
[0.10.0]: https://example.invalid/compare/v0.9.1...v0.10.0
[0.9.1]: https://example.invalid/compare/v0.9.0...v0.9.1
[0.9.0]: https://example.invalid/compare/v0.8.0...v0.9.0
[0.8.0]: https://example.invalid/compare/v0.7.0...v0.8.0
[0.7.0]: https://example.invalid/compare/v0.6.1...v0.7.0
[0.6.1]: https://example.invalid/compare/v0.6.0...v0.6.1
[0.6.0]: https://example.invalid/compare/v0.5.0...v0.6.0
[0.5.0]: https://example.invalid/compare/v0.4.2...v0.5.0
[0.4.2]: https://example.invalid/compare/v0.4.1...v0.4.2
[0.4.1]: https://example.invalid/compare/v0.4.0...v0.4.1
[0.4.0]: https://example.invalid/compare/v0.3.1...v0.4.0
[0.3.1]: https://example.invalid/compare/v0.3.0...v0.3.1
[0.3.0]: https://example.invalid/compare/v0.2.0...v0.3.0
[0.2.0]: https://example.invalid/compare/v0.1.1...v0.2.0
[0.1.1]: https://example.invalid/compare/v0.1.0...v0.1.1
[0.1.0]: https://example.invalid/releases/tag/v0.1.0
