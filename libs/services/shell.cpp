// SPDX-License-Identifier: GPL-3.0-or-later
module daemon.services.shell;
import std;
import daemon.base.util;

namespace fs = std::filesystem;

namespace ide::shell {

namespace {

bool executable(const fs::path& p) {
    std::error_code ec;
    const auto st = fs::status(p, ec);
    return !ec && fs::is_regular_file(st) && (st.permissions() & fs::perms::owner_exec) != fs::perms::none;
}

// A path as a single-quoted fish string.
std::string quoted(const std::string& s) {
    std::string out = "'";
    for (char c : s) { if (c == '\'' || c == '\\') out += '\\'; out += c; }
    return out + "'";
}

}  // namespace

std::optional<Bundle> findBundle(const fs::path& exeDir, const fs::path& sourceDir) {
    std::error_code ec;
    Bundle b;
    std::vector<fs::path> bins, themes;
    if (const char* e = std::getenv("DAEMON_FISH"); e && *e) bins.emplace_back(e);
    if (!exeDir.empty()) {
        bins.push_back(exeDir.parent_path() / "lib/daemon/shell/fish");
        themes.push_back(exeDir.parent_path() / "share/daemon/shell/daemon.fish");
    }
    if (!sourceDir.empty()) {
#if defined(__aarch64__)
        bins.push_back(sourceDir / "third_party/fish/aarch64/fish");
#else
        bins.push_back(sourceDir / "third_party/fish/x86_64/fish");
#endif
        themes.push_back(sourceDir / "share/shell/daemon.fish");
    }
    for (const auto& p : bins) if (executable(p)) { b.fish = p; break; }
    for (const auto& p : themes) if (fs::is_regular_file(p, ec)) { b.theme = p; break; }
    if (b.fish.empty() || b.theme.empty()) return std::nullopt;
    return b;
}

std::expected<Launch, std::string> bundledLaunch(const Bundle& b, const fs::path& dataHome) {
    if (dataHome.empty()) return std::unexpected("no home directory");
    const fs::path config = dataHome / "daemon/shell/config";
    std::error_code ec;
    fs::create_directories(config / "fish", ec);
    if (ec) return std::unexpected("cannot create " + config.string());
    const std::string text = "# Written by Daemon at every start; edit ~/.config/daemon/shell.fish instead.\nsource " + quoted(b.theme.string()) + "\n";
    const fs::path file = config / "fish/config.fish";
    if (auto old = readFile(file); !old || *old != text)
        if (!writeFile(file, text)) return std::unexpected("cannot write " + file.string());
    Launch l;
    l.argv = {b.fish.string(), "-i"};
    l.bundled = true;
    if (const char* x = std::getenv("XDG_CONFIG_HOME"); x && *x) l.env.emplace_back("DAEMON_ORIG_XDG_CONFIG_HOME", x);
    l.env.emplace_back("XDG_CONFIG_HOME", config.string());
    return l;
}

}  // namespace ide::shell
