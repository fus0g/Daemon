// SPDX-License-Identifier: GPL-3.0-or-later
// update - implementation of module daemon.services.update.
module;
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
module daemon.services.update;
import std;
import daemon.base.util;
import daemon.base.json;
import daemon.base.process;

namespace ide::update {

namespace {

constexpr std::string_view kRepoUrl = "https://github.com/fus0g/Daemon/";
constexpr std::string_view kApiUrl = "https://api.github.com/repos/fus0g/Daemon/releases/latest";

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// KEY=value (quotes removed) from an os-release style text.
std::string osValue(const std::string& text, std::string_view key) {
    const std::string needle = std::string(key) + "=";
    std::size_t at = 0;
    while (at < text.size()) {
        const auto end = text.find('\n', at);
        const std::string line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
        if (line.starts_with(needle)) {
            std::string v = line.substr(needle.size());
            std::erase(v, '"');
            std::erase(v, '\'');
            return v;
        }
        if (end == std::string::npos) break;
        at = end + 1;
    }
    return {};
}

std::string shellQuote(const std::string& s) {
    const bool safe = !s.empty() && std::ranges::all_of(s, [](unsigned char c) { return std::isalnum(c) || std::string_view("_@%+=:,./-").find(static_cast<char>(c)) != std::string_view::npos; });
    if (safe) return s;
    std::string o = "'";
    for (char c : s) { if (c == '\'') o += "'\\''"; else o += c; }
    return o + "'";
}

std::string joinQuoted(const std::vector<std::string>& argv) {
    std::string out;
    for (const auto& a : argv) { if (!out.empty()) out += ' '; out += shellQuote(a); }
    return out;
}

std::string originOf(std::string_view url) {
    const auto scheme = url.find("://");
    if (scheme == std::string_view::npos) return {};
    const auto slash = url.find('/', scheme + 3);
    return std::string(url.substr(0, slash));
}

bool run(std::vector<std::string> argv, std::string* out = nullptr, int timeoutMs = 60000, const std::atomic<bool>* cancel = nullptr) {
    ProcessOptions o;
    o.argv = std::move(argv);
    auto r = Process::runCapture(o, timeoutMs, cancel);
    if (out) *out = r.output;
    return r.error.empty() && !r.timedOut && r.exitCode == 0;
}

std::string lastLines(const std::string& text, int n) {
    std::vector<std::string> lines;
    std::size_t at = 0;
    while (at < text.size()) {
        const auto end = text.find('\n', at);
        std::string l = trim(text.substr(at, end == std::string::npos ? std::string::npos : end - at));
        if (!l.empty()) lines.push_back(std::move(l));
        if (end == std::string::npos) break;
        at = end + 1;
    }
    std::string out;
    for (std::size_t i = lines.size() > static_cast<std::size_t>(n) ? lines.size() - static_cast<std::size_t>(n) : 0; i < lines.size(); ++i) out += (out.empty() ? "" : "\n") + lines[i];
    return out;
}

}  // namespace

// ------------------------------------------------------------------ versions

Version parseVersion(std::string_view t) {
    if (!t.empty() && (t.front() == 'v' || t.front() == 'V')) t.remove_prefix(1);
    int part[3] = {0, 0, 0};
    int n = 0;
    std::size_t i = 0;
    while (n < 3) {
        std::size_t j = i;
        long val = 0;
        while (j < t.size() && std::isdigit(static_cast<unsigned char>(t[j]))) {
            val = val * 10 + (t[j] - '0');
            ++j;
            if (val > 1'000'000) return {};
        }
        if (j == i) return {};
        part[n++] = static_cast<int>(val);
        i = j;
        if (i < t.size() && t[i] == '.') ++i; else break;
    }
    if (n < 2) return {};
    if (i < t.size() && t[i] != '+' && t[i] != '-') return {};
    Version v;
    v.major = part[0]; v.minor = part[1]; v.patch = part[2];
    v.valid = true;
    v.pre = i < t.size() && t[i] == '-';
    return v;
}

bool isNewer(std::string_view latest, std::string_view current) {
    const Version a = parseVersion(latest), b = parseVersion(current);
    if (!a.valid || !b.valid) return false;
    const auto ka = std::tuple(a.major, a.minor, a.patch), kb = std::tuple(b.major, b.minor, b.patch);
    if (ka != kb) return ka > kb;
    return b.pre && !a.pre;   // 0.19.0 is newer than 0.19.0-rc1; a development build "0.19.0+abc" is not older than 0.19.0
}

// ------------------------------------------------------------------ formats

std::string_view formatId(Format f) {
    switch (f) {
        case Format::Deb: return "deb";
        case Format::Rpm: return "rpm";
        case Format::Arch: return "arch";
        case Format::Slackware: return "slackware";
        case Format::Void: return "void";
        case Format::Tar: return "tar";
        case Format::Run: return "run";
        case Format::AppImage: return "appimage";
        case Format::Snap: return "snap";
        case Format::Flatpak: return "flatpak";
        case Format::Managed: return "managed";
        case Format::Container: return "container";
        case Format::Source: return "source";
        default: return "unknown";
    }
}

Format formatFromId(std::string_view id) {
    for (Format f : {Format::Deb, Format::Rpm, Format::Arch, Format::Slackware, Format::Void, Format::Tar, Format::Run, Format::AppImage,
                     Format::Snap, Format::Flatpak, Format::Managed, Format::Container, Format::Source})
        if (id == formatId(f)) return f;
    return Format::Unknown;
}

std::string formatLabel(Format f) {
    switch (f) {
        case Format::Deb: return "deb package";
        case Format::Rpm: return "rpm package";
        case Format::Arch: return "Arch package";
        case Format::Slackware: return "Slackware package";
        case Format::Void: return "Void package";
        case Format::Tar: return "portable archive";
        case Format::Run: return ".run installer";
        case Format::AppImage: return "AppImage";
        case Format::Snap: return "snap";
        case Format::Flatpak: return "Flatpak";
        case Format::Managed: return "package-manager install";
        case Format::Container: return "container";
        case Format::Source: return "source build";
        default: return "unknown install";
    }
}

Install detect(const Environment& e) {
    Install in;
    in.exe = e.exe;
    in.prefix = e.exe.parent_path().parent_path();
    in.distroId = lower(osValue(e.osRelease, "ID"));
    in.distro = osValue(e.osRelease, "PRETTY_NAME");
    if (const auto paren = in.distro.find(" ("); paren != std::string::npos) in.distro.resize(paren);   // "Fedora Linux 45 (Workstation Edition)"
    const std::string like = lower(osValue(e.osRelease, "ID_LIKE")), ids = in.distroId + " " + like;
    const std::string path = e.exe.string();
    auto managed = [&](std::string note) { in.format = Format::Managed; in.note = std::move(note); return in; };

    if (e.container) { in.format = Format::Container; in.note = "Daemon runs in a container: pull or build a newer image."; return in; }
    if (path.starts_with("/nix/store/")) return managed("Installed with Nix: update it the way you installed it.");
    if (path.starts_with("/gnu/store/")) return managed("Installed with Guix: guix pull && guix package -u daemon-ide");
    if (path.starts_with("/opt/daemon-ide/")) return managed("Installed with Gentoo: sudo emerge --update dev-util/daemon-ide-bin");
    if (!e.appimage.empty()) {
        in.format = Format::AppImage;
        in.appimage = e.appimage;
        in.writable = e.appimageDirWritable;
        in.selfUpdate = true;
        return in;
    }
    if (path.find("/snap/daemon-ide/") != std::string::npos) { in.format = Format::Snap; in.manager = "snap"; in.selfUpdate = true; return in; }
    if (path.find("/flatpak/app/io.github.fus0g.Daemon/") != std::string::npos) {
        in.format = Format::Flatpak;
        in.manager = "flatpak";
        in.systemFlatpak = path.starts_with("/var/lib/flatpak/");
        in.selfUpdate = true;
        return in;
    }
    if (e.buildTree) { in.format = Format::Source; in.note = "Built from source: git pull and rebuild."; return in; }

    const Format f = formatFromId(trim(e.marker));
    switch (f) {
        case Format::Deb: in.manager = "apt"; break;
        case Format::Rpm:
            in.manager = ids.find("suse") != std::string::npos ? "zypper"
                       : (ids.find("fedora") != std::string::npos || ids.find("rhel") != std::string::npos || ids.find("centos") != std::string::npos || ids.find("rocky") != std::string::npos || ids.find("almalinux") != std::string::npos) ? "dnf" : "rpm";
            break;
        case Format::Arch: in.manager = "pacman"; break;
        case Format::Slackware: in.manager = "upgradepkg"; break;
        case Format::Void: in.manager = "xbps"; break;
        case Format::Tar: case Format::Run: in.writable = e.prefixWritable; break;
        case Format::Managed: return managed("Updated by your package manager.");
        case Format::Container: in.format = f; in.note = "Daemon runs in a container: pull or build a newer image."; return in;
        default: break;
    }
    if (f == Format::Unknown || f == Format::Source || f == Format::Snap || f == Format::Flatpak || f == Format::AppImage) {
        in.format = Format::Unknown;
        in.note = "Daemon cannot tell how it was installed: download the new version from the releases page.";
        return in;
    }
    in.format = f;
    in.selfUpdate = true;
    return in;
}

Install detectHere() {
    Environment e;
    std::error_code ec;
    std::string exe = fs::read_symlink("/proc/self/exe", ec).string();
    if (exe.ends_with(" (deleted)")) exe.resize(exe.size() - 10);
    e.exe = exe;
    if (const char* ai = std::getenv("APPIMAGE"); ai && *ai) e.appimage = ai;
    const fs::path prefix = e.exe.parent_path().parent_path();
    if (auto m = readFile(prefix / "share/daemon/INSTALL_FORMAT")) e.marker = *m;
    if (auto o = readFile("/etc/os-release")) e.osRelease = *o;
    e.container = fs::exists("/.dockerenv", ec) || fs::exists("/run/.containerenv", ec);
    e.buildTree = fs::exists(prefix / "CMakeCache.txt", ec);
    e.prefixWritable = ::access(prefix.c_str(), W_OK) == 0 && ::access((prefix / "bin").c_str(), W_OK) == 0;
    if (!e.appimage.empty()) e.appimageDirWritable = ::access(fs::path(e.appimage).parent_path().c_str(), W_OK) == 0;
    return detect(e);
}

// ------------------------------------------------------------------ the release

std::optional<Release> parseRelease(std::string_view text) {
    auto j = json::parse(std::string(text));
    if (!j || !(*j)["tag_name"].isString()) return std::nullopt;
    if ((*j)["draft"].boolean() || (*j)["prerelease"].boolean()) return std::nullopt;
    Release r;
    r.tag = (*j)["tag_name"].str();
    r.version = r.tag;
    if (!r.version.empty() && (r.version.front() == 'v' || r.version.front() == 'V')) r.version.erase(0, 1);
    if (!parseVersion(r.version).valid) return std::nullopt;
    r.notes = (*j)["body"].str();
    r.page = (*j)["html_url"].str();
    if (const auto* assets = (*j)["assets"].array())
        for (const auto& a : *assets) {
            Asset out;
            out.name = a["name"].str();
            out.url = a["browser_download_url"].str();
            out.size = static_cast<long long>(a["size"].num());
            const std::string digest = a["digest"].str();
            if (digest.starts_with("sha256:")) out.sha256 = lower(digest.substr(7));
            if (!out.name.empty() && !out.url.empty()) r.assets.push_back(std::move(out));
        }
    return r;
}

std::vector<std::string> noteLines(std::string_view body, std::size_t maxLines, std::size_t maxChars) {
    std::vector<std::string> out;
    std::size_t at = 0;
    const std::string text(body);
    while (at < text.size() && out.size() < maxLines) {
        const auto end = text.find('\n', at);
        std::string line = trim(text.substr(at, end == std::string::npos ? std::string::npos : end - at));
        at = end == std::string::npos ? text.size() : end + 1;
        if (!(line.starts_with("- ") || line.starts_with("* "))) continue;
        line = trim(line.substr(2));
        for (std::string_view junk : {"**", "`"})
            for (auto p = line.find(junk); p != std::string::npos; p = line.find(junk)) line.erase(p, junk.size());
        if (line.empty()) continue;
        if (line.size() > maxChars) {   // a whole sentence if one fits, otherwise cut at a word
            std::size_t cut = std::string::npos;
            for (std::string_view sep : {". ", ": "}) { const auto p = line.find(sep); if (p != std::string::npos && p <= maxChars && (cut == std::string::npos || p < cut)) cut = p; }
            if (cut != std::string::npos) line.resize(cut);
            else {
                line.resize(maxChars - 3);
                if (const auto sp = line.rfind(' '); sp != std::string::npos && sp > maxChars / 2) line.resize(sp);
                while (!line.empty() && (static_cast<unsigned char>(line.back()) & 0xC0) == 0x80) line.pop_back();   // never end inside a UTF-8 sequence
                if (!line.empty() && (static_cast<unsigned char>(line.back()) & 0x80)) line.pop_back();
                line += "...";
            }
        }
        out.push_back(std::move(line));
    }
    return out;
}

std::string assetName(Format f, std::string_view v, std::string_view arch) {
    if (arch != "x86_64") return {};   // only x86_64 packages are built
    switch (f) {
        case Format::Deb: return std::format("daemon-ide_{}-1_amd64.deb", v);
        case Format::Rpm: return std::format("daemon-ide-{}-1.x86_64.rpm", v);
        case Format::Arch: return std::format("daemon-ide-{}-1-x86_64.pkg.tar.zst", v);
        case Format::Slackware: return std::format("daemon-ide-{}-x86_64-1_daemon.txz", v);
        case Format::Void: return std::format("daemon-ide-{}_1.x86_64.xbps", v);
        case Format::Tar: case Format::Run: return std::format("daemon-ide-{}-linux-x86_64.tar.xz", v);   // the .run installer holds the same files
        case Format::AppImage: return std::format("Daemon-{}-x86_64.AppImage", v);
        case Format::Snap: return std::format("daemon-ide_{}_amd64.snap", v);
        case Format::Flatpak: return std::format("daemon-ide-{}-x86_64.flatpak", v);
        default: return {};
    }
}

std::optional<Asset> pickAsset(const Release& r, Format f, std::string_view arch) {
    const std::string want = assetName(f, r.version, arch);
    if (want.empty()) return std::nullopt;
    for (const auto& a : r.assets) if (a.name == want) return a;
    return std::nullopt;
}

bool allowedUrl(std::string_view url, std::string_view overrideApi) {
    if (url.starts_with(kRepoUrl)) return true;
    if (!overrideApi.empty()) {
        const std::string origin = originOf(overrideApi);
        return !origin.empty() && url.starts_with(origin + "/");
    }
    return false;
}

std::string apiUrl() {
    if (const char* e = std::getenv("DAEMON_UPDATE_API"); e && *e) return e;
    return std::string(kApiUrl);
}

Check checkLatest(std::string_view current) {
    Check c;
    std::string body;
    const std::string ua = "daemon-ide/" + std::string(current);   // nothing about the user or the machine
    std::vector<std::string> curl = {"curl", "-fsSL", "--max-time", "20", "--retry", "1", "--max-filesize", "4000000", "-A", ua, "-H", "Accept: application/vnd.github+json"};
    if (!std::getenv("DAEMON_UPDATE_API")) curl.insert(curl.end(), {"--proto", "=https", "--proto-redir", "=https", "--max-redirs", "5"});
    curl.insert(curl.end(), {"--url", apiUrl()});
    if (!run(curl, &body, 40000)) {
        c.error = "Could not reach GitHub (is curl installed and the network up?)";
        return c;
    }
    auto r = parseRelease(body);
    if (!r) { c.error = "GitHub's answer was not a release"; return c; }
    c.ok = true;
    c.newer = isNewer(r->version, current);
    c.release = std::move(*r);
    return c;
}

// ------------------------------------------------------------------ installing

std::vector<Step> plan(const Install& in, const fs::path& file, std::string_view) {
    const std::string f = file.string();
    switch (in.format) {
        case Format::Deb: return {{"Installing the package", {"apt-get", "install", "-y", f}, true}};
        case Format::Rpm:
            if (in.manager == "zypper") return {{"Installing the package", {"zypper", "--non-interactive", "install", "--allow-unsigned-rpm", f}, true}};
            if (in.manager == "dnf") return {{"Installing the package", {"dnf", "install", "-y", f}, true}};
            return {{"Installing the package", {"rpm", "-U", f}, true}};
        case Format::Arch: return {{"Installing the package", {"pacman", "-U", "--noconfirm", f}, true}};
        case Format::Slackware: return {{"Installing the package", {"upgradepkg", "--install-new", f}, true}};
        case Format::Void:
            return {{"Installing the package", {"sh", "-c", "d=$(dirname \"$1\") && xbps-rindex -a \"$1\" && xbps-install -y -u --repository=\"$d\" daemon-ide", "sh", f}, true}};
        case Format::Snap: return {{"Installing the snap", {"snap", "install", "--dangerous", "--classic", f}, true}};
        case Format::Flatpak:
            return {{"Installing the Flatpak", {"flatpak", "install", "-y", "--reinstall", in.systemFlatpak ? "--system" : "--user", f}, in.systemFlatpak}};
        case Format::Tar: case Format::Run:
            return {{"Replacing the installed files",
                     {"sh", "-c", "d=$(mktemp -d) && tar -xJf \"$1\" -C \"$d\" && sh \"$d\"/daemon-ide-*/install.sh \"$2\"; r=$?; rm -rf \"$d\"; exit $r", "sh", f, in.prefix.string()},
                     !in.writable}};
        default: return {};
    }
}

std::string shellCommand(const std::vector<Step>& steps) {
    std::string out;
    for (const auto& s : steps) {
        if (!out.empty()) out += " && ";
        out += (s.root ? "sudo " : "") + joinQuoted(s.argv);
    }
    return out;
}

std::string restartProgram(const Install& in) { return in.format == Format::AppImage ? in.appimage.string() : in.exe.string(); }

std::optional<std::string> sha256File(const fs::path& file) {
    std::string out;
    if (!run({"sha256sum", file.string()}, &out, 300000) || out.size() < 64) return std::nullopt;
    return lower(out.substr(0, 64));
}

namespace {

// <cache>/daemon/updates, created if needed. Empty when it cannot be made safe: a symlink, a folder of another user, or one that
// others can write to is refused instead of used.
fs::path privateDownloadDir() {
    fs::path base;
    if (const char* x = std::getenv("XDG_CACHE_HOME"); x && *x) base = x;
    else if (const char* h = std::getenv("HOME"); h && *h) base = fs::path(h) / ".cache";
    else return {};
    const fs::path dir = base / "daemon" / "updates";
    std::error_code ec;
    fs::create_directories(dir, ec);
    struct stat st{};
    if (::lstat(dir.c_str(), &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != ::getuid()) return {};
    // Readable by everyone (a package manager's sandbox user may need to read the file), writable only by the owner.
    if (::chmod(dir.c_str(), 0755) != 0) return {};
    return dir;
}

}  // namespace

DownloadResult download(const Asset& a, toolchain::Progress& p, std::atomic<int>* step, const std::atomic<bool>* cancel) {
    DownloadResult r;
    const char* over = std::getenv("DAEMON_UPDATE_API");
    if (a.sha256.size() != 64) { r.error = "The release publishes no SHA-256 checksum for this file; refusing to install an unverified download"; return r; }
    if (!allowedUrl(a.url, over ? over : "")) { r.error = "The download address is not in the Daemon repository"; return r; }
    if (a.name.empty() || a.name == "." || a.name == ".." || a.name.find('/') != std::string::npos || a.name.front() == '-') { r.error = "Unexpected file name"; return r; }
    // The package is installed as root afterwards, so nobody else may be able to replace it: the folder lives in the user's own
    // cache (never in a shared /tmp), must be a real directory owned by this user, and only the owner may write to it.
    std::error_code ec;
    const fs::path dir = privateDownloadDir();
    if (dir.empty()) { r.error = "Cannot create a private folder for the download"; return r; }
    const fs::path file = dir / a.name;
    fs::remove(file, ec);
    if (step) *step = 0;
    p.setPhase("Downloading");
    p.done = 0;
    p.total = a.size;
    std::atomic<bool> stop{false};
    std::thread poller([&] {   // the transfer blocks inside the child process; watch the growing file
        while (!stop) {
            std::error_code e2;
            const auto sz = fs::exists(file, e2) ? fs::file_size(file, e2) : 0;
            if (!e2) p.done = static_cast<long long>(sz);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
    std::vector<std::string> curl = {"curl", "-fL", "--retry", "3", "-sS"};
    if (!over || !*over) curl.insert(curl.end(), {"--proto", "=https", "--proto-redir", "=https", "--max-redirs", "5"});   // never plain http (tests may name another server)
    curl.insert(curl.end(), {"-o", file.string(), "--url", a.url});
    const bool ok = run(curl, nullptr, 3'600'000, cancel);
    stop = true;
    poller.join();
    if (!ok) { fs::remove(file, ec); r.error = cancel && *cancel ? "Cancelled" : "The download failed"; return r; }
    p.done = a.size > 0 ? a.size : p.done.load();
    if (step) *step = 1;
    p.setPhase("Verifying");
    const auto sum = sha256File(file);
    if (!sum) { fs::remove(file, ec); r.error = "sha256sum is not available"; return r; }
    if (*sum != a.sha256) { fs::remove(file, ec); r.error = "Checksum mismatch - the download was discarded"; return r; }
    fs::permissions(file, fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read | fs::perms::others_read, ec);
    r.ok = true;
    r.file = file;
    return r;
}

namespace {

Applied replaceAppImage(const Install& in, const fs::path& file) {
    Applied r;
    std::error_code ec;
    const fs::path target = in.appimage;
    if (target.empty() || !fs::exists(target, ec)) { r.error = "Cannot find the AppImage that is running"; return r; }
    fs::path fresh = target;
    fresh += ".new";
    fs::copy_file(file, fresh, fs::copy_options::overwrite_existing, ec);
    if (ec) { r.error = "Cannot write next to the AppImage (" + target.parent_path().string() + "): " + ec.message(); return r; }
    fs::permissions(fresh, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec | fs::perms::others_read | fs::perms::others_exec, ec);
    fs::path backup = target;
    backup += ".old";
    fs::copy_file(target, backup, fs::copy_options::overwrite_existing, ec);   // the way back; best effort
    ec.clear();
    fs::rename(fresh, target, ec);   // atomic: the running copy keeps its inode, the next start gets the new one
    if (ec) { fs::remove(fresh, ec); r.error = "Cannot replace the AppImage: " + ec.message(); return r; }
    r.ok = true;
    r.log = "Replaced " + target.string() + " (the previous version is kept as " + backup.filename().string() + ")\n";
    return r;
}

std::vector<std::string> elevated(const std::vector<std::string>& argv, Elevation how) {
    std::vector<std::string> out;
    if (how == Elevation::Sudo) out = {"sudo"};
    else if (how == Elevation::Pkexec) { const auto pk = findExecutable("pkexec"); out = {pk ? *pk : "pkexec"}; }
    if (how == Elevation::Pkexec) {   // pkexec wants an absolute program path
        const auto abs = findExecutable(argv[0]);
        out.push_back(abs ? *abs : argv[0]);
        out.insert(out.end(), argv.begin() + 1, argv.end());
    } else out.insert(out.end(), argv.begin(), argv.end());
    return out;
}

}  // namespace

Applied apply(const Install& in, const fs::path& file, std::string_view version, Elevation how) {
    if (in.format == Format::AppImage) return replaceAppImage(in, file);
    Applied r;
    const auto steps = plan(in, file, version);
    if (steps.empty()) { r.error = "Daemon does not know how to install this kind of copy"; return r; }
    const bool isRoot = ::geteuid() == 0;
    const bool needsRoot = !isRoot && std::ranges::any_of(steps, [](const Step& s) { return s.root; });
    if (needsRoot && how == Elevation::Pkexec && !findExecutable("pkexec")) { r.needsTerminal = true; r.command = shellCommand(steps); return r; }
    for (const auto& st : steps) {
        const auto argv = st.root && !isRoot ? elevated(st.argv, how) : st.argv;
        ProcessOptions o;
        o.argv = argv;
        const auto res = Process::runCapture(o, 3'600'000);
        r.log += "$ " + joinQuoted(argv) + "\n" + res.output + "\n";
        if (!res.error.empty()) { r.error = res.error; return r; }
        if (res.exitCode != 0) {
            if (st.root && how == Elevation::Pkexec && (res.exitCode == 126 || res.exitCode == 127)) {
                if (res.output.find("No authentication agent") != std::string::npos) { r.needsTerminal = true; r.command = shellCommand(steps); return r; }
                r.error = res.exitCode == 127 ? "The password prompt was dismissed" : "Not authorised to install";
                return r;
            }
            r.error = std::format("{} failed (exit code {})", st.label, res.exitCode);
            if (const std::string tail = lastLines(res.output, 3); !tail.empty()) r.error += ": " + tail;
            return r;
        }
    }
    r.ok = true;
    return r;
}

}  // namespace ide::update
