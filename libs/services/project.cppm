// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.project — project templates (the "New Project" flow) and the recent-projects list.
export module daemon.services.project;
import std;
import daemon.base.json;
import daemon.base.process;
import daemon.base.util;

namespace fs = std::filesystem;

export namespace ide {

struct ProjectTemplate {
    std::string id, name, description;
    bool isC = false;        // C instead of C++
    bool needsModules = false;
};

const std::vector<ProjectTemplate>& projectTemplates();

struct NewProjectSpec {
    std::string templateId = "cpp-exe";
    std::string name;
    fs::path parent;
    std::string standard = "20";   // C++: 17 / 20 / 23, C: 11 / 17
    bool initGit = true;
};

struct CreatedProject {
    fs::path dir;
    fs::path mainFile;   // the file to open first
    std::string note;    // non-fatal remark (e.g. git not found)
};

// Empty string when valid, otherwise a short human-readable problem.
std::string validateProjectName(std::string_view name);

namespace project_detail {

inline std::string replaceAll(std::string s, std::string_view from, std::string_view to) {
    for (std::size_t at = 0; (at = s.find(from, at)) != std::string::npos; at += to.size()) s.replace(at, from.size(), to);
    return s;
}

inline std::string identOf(std::string_view name) {
    std::string out;
    for (char c : name) out += (std::isalnum(static_cast<unsigned char>(c)) ? c : '_');
    if (out.empty() || std::isdigit(static_cast<unsigned char>(out.front()))) out.insert(out.begin(), '_');
    return out;
}

bool write(const fs::path& p, const std::string& text, std::string& err);

}  // namespace project_detail

// Creates the project directory with its files (and optionally a git repository).
std::expected<CreatedProject, std::string> createProject(const NewProjectSpec& spec);

// ---- persistent state: recent projects and the last "new project" location

struct DaemonState {
    std::vector<std::string> recent;
    std::string lastLocation;
    bool setupMuted = false;   // the user asked not to be reminded about missing tools
    std::string lastProject;   // reopened on a plain launch together with its saved session
    // update notifications (see app/impl/update_view.cpp)
    long long updateChecked = 0;     // when GitHub was last asked (seconds since the epoch)
    std::string updateLatest;        // the newest version it knew of, so the notice can show without asking again
    std::string updateSkipped;       // "Skip this version"
    std::string updateToasted;       // the version the toast has already been shown for
    bool updateNotice = false;       // the one-time note that Daemon checks for updates has been shown
    std::vector<std::string> trusted;      // folders whose authors the user trusts (their sub-folders too)
    std::vector<std::string> restricted;   // folders the user chose to keep in Restricted Mode (so they are not asked again)
};

// Whether the user has decided about a project folder. Restricted Mode turns off what a project can make Daemon run by itself:
// debugger conditions, log messages and watch expressions from .daemon/debug.json, and git hooks.
enum class Trust { Unknown, Trusted, Restricted };
Trust trustOf(const DaemonState& st, const fs::path& root);
void setTrust(DaemonState& st, const fs::path& root, Trust t);   // Unknown forgets the decision

fs::path stateFile();

// Where the open tabs / split layout of the project rooted at `root` are kept ($XDG_STATE_HOME/daemon/sessions/<hash>.json).
fs::path sessionFile(const std::string& root);

DaemonState loadState();

void saveState(const DaemonState& st);

// Moves `path` to the front of the recent list (newest first, de-duplicated, at most 12 entries).
inline void addRecent(DaemonState& st, const std::string& path) {
    std::erase(st.recent, path);
    st.recent.insert(st.recent.begin(), path);
    if (st.recent.size() > 12) st.recent.resize(12);
}

}  // namespace ide
