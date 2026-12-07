// SPDX-License-Identifier: GPL-3.0-or-later
// util - implementation of module daemon.base.util.
module;
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
module daemon.base.util;
import std;
import darksister.util;

namespace ide {

void logLine(std::string_view msg) {
    static std::mutex mu;
    static std::ofstream file;
    static bool opened = false;
    std::lock_guard lock(mu);
    if (!opened) {
        opened = true;
        namespace fs = std::filesystem;
        fs::path dir;
        if (const char* x = std::getenv("XDG_STATE_HOME"); x && *x) dir = x;
        else if (const char* h = std::getenv("HOME"); h && *h) dir = fs::path(h) / ".local" / "state";
        if (!dir.empty()) {
            dir /= "daemon";
            std::error_code ec;
            fs::create_directories(dir, ec);
            auto path = dir / "daemon.log";
            auto size = fs::file_size(path, ec);
            file.open(path, !ec && size > 512 * 1024 ? std::ios::trunc : std::ios::app);
        }
    }
    auto now = std::chrono::system_clock::now();
    std::string line = std::format("{:%F %T} {}\n", std::chrono::floor<std::chrono::milliseconds>(now), msg);
    if (file.is_open()) { file << line; file.flush(); }
    std::cerr << line;
}

int displayCol(std::string_view line, int byteCol, int tabWidth) {
    int col = 0;
    std::size_t i = 0;
    const std::size_t end = std::min<std::size_t>(byteCol, line.size());
    while (i < end) {
        char32_t c = decodeUtf8(line, i);
        col += (c == '\t') ? tabWidth - col % tabWidth : 1;
    }
    return col;
}

int byteColAt(std::string_view line, int dcol, int tabWidth) {
    int col = 0;
    std::size_t i = 0;
    while (i < line.size()) {
        std::size_t start = i;
        char32_t c = decodeUtf8(line, i);
        int next = col + ((c == '\t') ? tabWidth - col % tabWidth : 1);
        if (dcol < next) {
            // Choose the nearer boundary.
            return (dcol - col) * 2 >= (next - col) ? static_cast<int>(i) : static_cast<int>(start);
        }
        col = next;
    }
    return static_cast<int>(line.size());
}

std::optional<std::filesystem::path> makeTempDir(std::string_view prefix) {
    std::error_code ec;
    std::string tmpl = (std::filesystem::temp_directory_path(ec) / (std::string(prefix) + "-XXXXXX")).string();
    if (ec || ::mkdtemp(tmpl.data()) == nullptr) return std::nullopt;
    return std::filesystem::path(tmpl);
}

bool writeFileAtomic(const std::filesystem::path& p, std::string_view data) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path target = p;
    if (fs::is_symlink(p, ec)) {                      // save the file the link points to, not the link
        const fs::path real = fs::canonical(p, ec);
        if (!ec) target = real;
    }
    struct stat st{};
    const bool exists = ::stat(target.c_str(), &st) == 0;
    if (exists && !S_ISREG(st.st_mode)) return writeFile(target, data);   // a device or a pipe: not ours to rename over
    std::string tmpl = (target.parent_path() / (".daemon-save-" + target.filename().string() + "-XXXXXX")).string();
    const int fd = ::mkstemp(tmpl.data());            // 0600, O_EXCL: nobody can plant a link there
    if (fd < 0) return writeFile(target, data);       // the folder is read-only: write in place
    bool ok = true;
    const char* at = data.data();
    std::size_t left = data.size();
    while (left > 0 && ok) {
        const ssize_t n = ::write(fd, at, left);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { ok = false; break; }
        at += n;
        left -= static_cast<std::size_t>(n);
    }
    if (ok && exists) { ::fchmod(fd, st.st_mode & 07777); (void)!::fchown(fd, st.st_uid, st.st_gid); }
    else if (ok) { const mode_t um = ::umask(0); ::umask(um); ::fchmod(fd, 0666 & ~um); }
    if (ok && ::fsync(fd) != 0) ok = false;
    if (::close(fd) != 0) ok = false;
    if (ok && ::rename(tmpl.c_str(), target.c_str()) != 0) ok = false;
    if (!ok) { const int e = errno; ::unlink(tmpl.c_str()); errno = e; }
    return ok;
}

bool isDaemonLauncherEntry(std::string_view text) {
    return text.starts_with("[Desktop Entry]\nType=Application\nName=Daemon\nGenericName=C++ IDE\nComment=Wayland + Vulkan C++ IDE\n");
}

std::string desktopExecArg(std::string_view s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        if (c < 0x20 || c == 0x7f) continue;
        if (c == '\\') out += R"(\\\\)";                                      // \ in the quoted string, doubled again for the file format
        else if (c == '"' || c == '`' || c == '$') { out += R"(\\)"; out += static_cast<char>(c); }
        else out += static_cast<char>(c);
    }
    return out + "\"";
}

bool writeFile(const std::filesystem::path& p, std::string_view data) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(data.data(), static_cast<std::streamsize>(data.size()));
    f.flush();
    return static_cast<bool>(f);
}

}  // namespace ide
