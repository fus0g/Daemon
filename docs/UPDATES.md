# Updates

Daemon can tell you that a newer version exists and install it the way this copy was installed. Nothing is ever installed without a
click. Code: `libs/services/update.*` (decisions and commands, no UI), `app/impl/update_view.cpp` (notification and panel),
`app/cli.cpp` (`--check-update`, `--update`).

## What you see
Three layers, from quiet to loud (design: restrained, nothing moves when its text changes):
1. a **chip** at the right end of the status bar while an update waits (fixed width; progress is a hairline inside it);
2. a **toast** above the status bar, once per version, only after 4 s without typing or clicking; it leaves after 14 s (hovering keeps
   it) and never takes the keyboard;
3. a **panel** (click the chip, the toast's "What's new", or Help > Check for Updates...): what is new, how it will be installed,
   progress (Download - Verify - Install), restart.
`Skip this version` hides it for good. Settings > General > "Check for updates" turns the check off;
`DAEMON_NO_UPDATE_CHECK=1` does too. The first check shows a one-time note that it happens.

## The check
Every time it starts (15 seconds after start-up, 6 when a newer version was found earlier) Daemon asks
`https://api.github.com/repos/fus0g/Daemon/releases/latest` with a generic user agent (`daemon-ide/<version>`). Only stable
releases count. The result (version number, time, skipped version) is kept in `state.json`; it is never sent anywhere.
Development builds ("source build") do not check.

## How it knows how it was installed
Every package carries `share/daemon/INSTALL_FORMAT` (written by `tools/package.sh`): deb, rpm, arch, slackware, void, tar, run,
appimage, snap, flatpak; Daemon's own container image writes `container`. Checks that win over the marker: `$APPIMAGE`, the program's path under
`/snap/`, `/flatpak/`, `/nix/store`, `/gnu/store` or `/opt/daemon-ide`. Nix, Guix, Gentoo and Solus write `managed` into the marker
themselves. A CMake build directory means "source build". Running inside a container does not change anything: a package
installed in a toolbox or distrobox is updated with that container's package manager. Without any of that the format is unknown.
`daemon --check-update` prints what was detected.

## What happens per format
| Format | File | Install step | Password |
|---|---|---|---|
| deb | `daemon-ide_<v>-1_amd64.deb` | `apt-get install -y <file>` | yes |
| rpm | `daemon-ide-<v>-1.x86_64.rpm` | `dnf install -y` / `zypper --non-interactive install --allow-unsigned-rpm` / `rpm -U` (by distribution) | yes |
| Arch | `daemon-ide-<v>-1-x86_64.pkg.tar.zst` | `pacman -U --noconfirm` | yes |
| Slackware | `daemon-ide-<v>-x86_64-1_daemon.txz` | `upgradepkg --install-new` | yes |
| Void | `daemon-ide-<v>_1.x86_64.xbps` | `xbps-rindex -a` then `xbps-install -y -u --repository=<dir> daemon-ide` | yes |
| snap | `daemon-ide_<v>_amd64.snap` | `snap install --dangerous --classic` | yes |
| Flatpak | `daemon-ide-<v>-x86_64.flatpak` | `flatpak install -y --reinstall --user\|--system` | system installs only |
| AppImage | `Daemon-<v>-x86_64.AppImage` | the new file is written next to the old one and renamed over it; the old stays as `.old` | no |
| tarball / `.run` | `daemon-ide-<v>-linux-x86_64.tar.xz` | unpacked, its `install.sh` copies over the old files for the same prefix | only for system prefixes |
| Nix, Guix, Gentoo, Solus, container, source | - | Daemon only tells you; "Open release page" | - |

Passwords: the system's graphical prompt (`pkexec`, polkit). Without `pkexec` the same command is typed into Daemon's terminal, where
you enter your password yourself; Daemon never sees it. After installing: "Restart now" quits and starts the new version; tabs and
cursors come back with the session.

## Safety
- Downloads come only from `https://github.com/fus0g/Daemon/`; the file name must be the one `tools/package.sh` produces for the
  detected format; x86_64 only.
- The release must publish a SHA-256 digest for the file (GitHub does for every asset); a mismatch deletes the download.
- The file goes into `~/.cache/daemon/updates`, a folder that must be a real directory owned by you (it is refused otherwise); it is readable by everyone so the package manager can read it, but only you can write to it.
- Not done yet: signing the checksums, so a compromised GitHub account could publish a bad release (see KNOWN_ISSUES).

## Command line
`daemon --check-update` (exit 10: an update exists), `daemon --update [--yes]`. Exit codes: 0 up to date or updated, 3 this copy
cannot update itself, 4 the command needs a terminal, 1 error.

## Tested in CI
`.github/workflows/packages.yml` job `update-flow` installs each freshly built package in a container (Ubuntu, Debian, Fedora, Arch),
then runs `tools/test-update.sh`: the real `daemon --check-update` and `daemon --update --yes` as root against a fake newer release
(a `file://` folder). It proves the detection from the real marker, the file choice, the checksum and the distribution's own install
command (the package is the same one, so the version does not change). It may fail without blocking a release (`continue-on-error`).

## Testing without GitHub
`DAEMON_UPDATE_API=http://127.0.0.1:PORT/latest.json` replaces GitHub (and is the only other place downloads may come from). Serve a
fake release (a JSON like GitHub's, the files, correct `digest` fields) with `python3 -m http.server` and run the real binary
from a copy of a portable install (`bin/daemon` + `share/daemon/INSTALL_FORMAT` containing `tar`) or with `APPIMAGE=<copy>`:
the whole flow, including a wrong checksum and a download from another address, runs without root. `DAEMON_DEMO_UPDATE` shows the
design with fake data (docs/DEVELOPMENT.md).
