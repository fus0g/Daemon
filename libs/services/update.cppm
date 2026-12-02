// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.services.update - finding out whether a newer Daemon exists, and installing it the way this copy was installed.
//
//   detect()       how was this copy installed? (a marker file written by the packaging, plus checks of $APPIMAGE and the path)
//   checkLatest()  asks GitHub for the newest stable release of the Daemon repository
//   pickAsset()    the file of that release that matches the installed format
//   download()     fetches it, refusing anything GitHub publishes no SHA-256 for, and checks the checksum
//   plan()/apply() the install itself: the package manager of the distribution, or replacing the AppImage / the unpacked copy
//
// Everything that decides something is a pure function (see tests/test_services.cpp); the few functions that touch the system
// (detectHere, checkLatest, download, apply) are thin. Nothing here ever runs without the user having asked for the update.
export module daemon.services.update;
import std;
import daemon.services.toolchain;   // Progress

namespace fs = std::filesystem;

export namespace ide::update {

// ---- versions
struct Version {
    int major = 0, minor = 0, patch = 0;
    bool valid = false;
    bool pre = false;   // "1.2.3-rc1": older than 1.2.3
};
// "v0.18.0", "0.18.0", "0.18.0+3f2a1bc" (a development build) and "0.19.0-rc1" are understood; anything else is invalid.
Version parseVersion(std::string_view text);
// True when `latest` is a newer release than `current`. A development build of the same version is not older than its release.
bool isNewer(std::string_view latest, std::string_view current);

// ---- how this copy was installed
enum class Format { Unknown, Deb, Rpm, Arch, Slackware, Void, Tar, Run, AppImage, Snap, Flatpak, Managed, Container, Source };
std::string_view formatId(Format f);                 // "deb", "rpm", ... (the contents of share/daemon/INSTALL_FORMAT)
Format formatFromId(std::string_view id);
std::string formatLabel(Format f);                   // "rpm package", "AppImage", ...

// Everything detect() looks at, so it can be tested without a system.
struct Environment {
    fs::path exe;
    std::string appimage;        // $APPIMAGE
    std::string marker;          // contents of <prefix>/share/daemon/INSTALL_FORMAT
    std::string osRelease;       // contents of /etc/os-release
    bool container = false;
    bool buildTree = false;      // the program sits in a CMake build directory
    bool prefixWritable = false;
    bool appimageDirWritable = false;
};

struct Install {
    Format format = Format::Unknown;
    std::string manager;         // apt, dnf, zypper, rpm, pacman, ...
    std::string distro, distroId;
    fs::path exe, prefix, appimage;
    bool systemFlatpak = false;
    bool writable = false;       // may this user replace the files (unpacked copy, AppImage)?
    bool selfUpdate = false;     // can Daemon do this update itself?
    std::string note;            // when it cannot: what to do instead
};
Install detect(const Environment& e);
Install detectHere();

// ---- the release
struct Asset {
    std::string name, url, sha256;   // sha256: lower-case hex, from the digest GitHub publishes for the asset
    long long size = 0;
};
struct Release {
    std::string tag, version, notes, page;
    std::vector<Asset> assets;
};
// A GitHub `releases/latest` document; nullopt for anything else and for drafts / pre-releases.
std::optional<Release> parseRelease(std::string_view json);
// The bullet points of the release notes, shortened to fit a line.
std::vector<std::string> noteLines(std::string_view body, std::size_t maxLines = 5, std::size_t maxChars = 96);
// The name tools/package.sh gives the file of this format ("" when there is none).
std::string assetName(Format f, std::string_view version, std::string_view arch = "x86_64");
std::optional<Asset> pickAsset(const Release& r, Format f, std::string_view arch = "x86_64");
// Downloads come only from the Daemon repository (or, for tests, from the server DAEMON_UPDATE_API names).
bool allowedUrl(std::string_view url, std::string_view overrideApi = {});

std::string apiUrl();            // https://api.github.com/repos/fus0g/Daemon/releases/latest, or $DAEMON_UPDATE_API

struct Check {
    bool ok = false;
    std::string error;
    Release release;
    bool newer = false;
};
// Blocking (run it on a worker thread).
Check checkLatest(std::string_view currentVersion);

// ---- installing
struct Step {
    std::string label;
    std::vector<std::string> argv;
    bool root = false;
};
// The commands that install `file`; empty for an AppImage (replaced in place) and for formats Daemon does not update.
std::vector<Step> plan(const Install& in, const fs::path& file, std::string_view version);

std::optional<std::string> sha256File(const fs::path& file);

struct DownloadResult {
    bool ok = false;
    std::string error;
    fs::path file;
};
// Blocking. `step` (when given) is set to 0 while downloading and 1 while the checksum is checked; `cancel` stops the transfer.
DownloadResult download(const Asset& a, toolchain::Progress& progress, std::atomic<int>* step = nullptr, const std::atomic<bool>* cancel = nullptr);

enum class Elevation { Direct, Pkexec, Sudo };
struct Applied {
    bool ok = false;
    std::string error, log;
    bool needsTerminal = false;   // no password prompt available: `command` is to be run in a terminal by the user
    std::string command;
};
// Blocking.
Applied apply(const Install& in, const fs::path& file, std::string_view version, Elevation how);
// The plan as one shell line (for a terminal): root steps get `sudo`.
std::string shellCommand(const std::vector<Step>& steps);
// What to start after the update: the AppImage file, or this program (without the " (deleted)" the kernel appends).
std::string restartProgram(const Install& in);

}  // namespace ide::update
