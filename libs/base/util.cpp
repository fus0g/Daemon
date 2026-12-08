// SPDX-License-Identifier: MIT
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

std::optional<std::filesystem::path> makeTempDir(std::string_view prefix) {
    std::error_code ec;
    std::string tmpl = (std::filesystem::temp_directory_path(ec) / (std::string(prefix) + "-XXXXXX")).string();
    if (ec || ::mkdtemp(tmpl.data()) == nullptr) return std::nullopt;
    return std::filesystem::path(tmpl);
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

}  // namespace ide
