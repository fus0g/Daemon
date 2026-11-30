// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.services.shell - what the integrated terminal starts: the fish that ships with Daemon (with Daemon's theme and its own
// config folder), the login shell, or a program the user named.
export module daemon.services.shell;
import std;

export namespace ide::shell {

struct Launch {
    std::vector<std::string> argv;
    std::vector<std::pair<std::string, std::string>> env;   // on top of the inherited environment
    bool bundled = false;
};

struct Bundle {
    std::filesystem::path fish;    // the shipped binary
    std::filesystem::path theme;   // daemon.fish
};

// The shipped fish and theme: DAEMON_FISH, next to the program (<prefix>/lib/daemon/shell, <prefix>/share/daemon/shell) or
// the source tree. Empty when this build has none.
std::optional<Bundle> findBundle(const std::filesystem::path& exeDir, const std::filesystem::path& sourceDir);

// Writes the private config folder under `dataHome`/daemon/shell and returns how to start the shipped fish.
std::expected<Launch, std::string> bundledLaunch(const Bundle& b, const std::filesystem::path& dataHome);

}  // namespace ide::shell
