// SPDX-License-Identifier: GPL-3.0-or-later
// cli - command line handling and the process entry point of Daemon (implementation unit of daemon.app).
module;
#include <csignal>
#include <unistd.h>
module daemon.app;
import std;
import daemon.base.util;
import daemon.base.process;
import daemon.services.notebook;
import daemon.services.settings;
import daemon.services.toolchain;
import daemon.services.update;

namespace {

// daemon --nb-run notebook.dcxxnb [out.dcxxnb]: executes the C++ cells headlessly (also used by the tests).
int runNotebook(const std::string& in, const std::string& out) {
    auto text = ide::readFile(in);
    if (!text) { std::println(std::cerr, "daemon: cannot read {}", in); return 2; }
    auto nb = ide::nb::parseNotebook(*text);
    if (!nb) { std::println(std::cerr, "daemon: {}", nb.error()); return 2; }
    if (!nb->isCpp()) { std::println(std::cerr, "daemon: only C++ notebooks can be run"); return 2; }
    const int failed = ide::nb::runAll(*nb, std::filesystem::absolute(in).string(), &std::cout);
    const std::string target = out.empty() ? in : out;
    if (!ide::writeFile(target, ide::nb::serializeNotebook(*nb))) { std::println(std::cerr, "daemon: cannot write {}", target); return 2; }
    std::println(std::cerr, "{} cell(s) failed; written to {}", failed, target);
    return failed == 0 ? 0 : 1;
}

// daemon --check-update / --update [--yes]: the same check and install as the window does, for scripts and terminals.
// Exit codes: 0 up to date (or updated), 10 an update is available (--check-update), 3 this copy cannot update itself,
// 4 the install command needs a terminal, 1 an error.
int runUpdate(bool install, bool yes) {
    namespace up = ide::update;
    const auto inst = up::detectHere();
    const std::string current(ide::version());
    std::println("Daemon {} - {}{}", current, up::formatLabel(inst.format), inst.distro.empty() ? std::string() : " on " + inst.distro);
    const auto check = up::checkLatest(current);
    if (!check.ok) { std::println(std::cerr, "daemon: {}", check.error); return 1; }
    const auto& rel = check.release;
    if (!check.newer) { std::println("Up to date (the latest release is {}).", rel.version); return 0; }
    std::println("Update available: {} -> {}", current, rel.version);
    for (const auto& n : up::noteLines(rel.notes)) std::println("  - {}", n);
    if (!install) { std::println("Run `daemon --update` to install it."); return 10; }
    if (!inst.selfUpdate) { std::println("Daemon cannot install this update itself. {}\nRelease page: {}", inst.note, rel.page); return 3; }
    const auto asset = up::pickAsset(rel, inst.format);
    if (!asset) { std::println(std::cerr, "daemon: release {} has no file for this installation", rel.version); return 1; }
    if (!yes) {
        std::print("Install {} now? [y/N] ", rel.version);
        std::string line;
        if (!std::getline(std::cin, line) || (line != "y" && line != "Y" && line != "yes")) { std::println("Not installing."); return 0; }
    }
    ide::toolchain::Progress progress;
    std::atomic<int> step{0};
    std::println("Downloading {} ...", asset->name);
    const auto dl = up::download(*asset, progress, &step);
    if (!dl.ok) { std::println(std::cerr, "daemon: {}", dl.error); return 1; }
    std::println("Checksum ok. Installing ...");
    const auto how = ::geteuid() == 0 ? up::Elevation::Direct : (::isatty(0) ? up::Elevation::Sudo : up::Elevation::Pkexec);
    const auto done = up::apply(inst, dl.file, rel.version, how);
    if (done.needsTerminal) { std::println("Run this to install it:\n  {}", done.command); return 4; }
    if (!done.ok) { std::println(std::cerr, "daemon: {}\n{}", done.error, done.log); return 1; }
    std::println("Updated to {}. Start Daemon again to use it.", rel.version);
    return 0;
}

void usage() {
    std::println("daemon - a Wayland + Vulkan code editor\n\n"
                 "usage: daemon [options] [file|folder...]\n\n"
                 "  --font-size <px>        font size in logical pixels (default 15)\n"
                 "  --screenshot <out.png>  render a few frames, save a PNG and exit\n"
                 "  --keys <script>         replay keys, e.g. \"ctrl+f|t:main|enter\" (for testing)\n"
                 "  --nb-run <file.ipynb|.dcxxnb> [out]\n"
                 "                          run every cell of a C++ notebook (no window), print the output, write the results\n"
                 "  --check-update          ask GitHub whether a newer version exists (exit code 10: yes)\n"
                 "  --update [--yes]        install the newest version the way this copy was installed\n"
                 "  -v, --version           print the version and exit\n"
                 "  -h, --help              show this help\n\n"
                 "environment: IDE_FONT=<ttf/otf>  IDE_UI_FONT=<ttf/otf>  IDE_GPU=<index>  IDE_VALIDATE=1");
}

}  // namespace

// Called by main() (a plain translation unit that does not need to import any module).
extern "C" int daemon_main(int argc, char** argv) {
    std::signal(SIGPIPE, SIG_IGN);   // a program that closes its end of a pipe must not be able to kill us (clipboard, shell, tools)
    ide::setLogSink([](std::string_view m) { ide::logLine(m); });   // the UI framework reports through Daemon's own log
    ide::settings::current() = ide::settings::load();
    ide::Options opts;
    for (int i = 1; i < argc; ++i) {
        std::string_view a = argv[i];
        if (a == "-h" || a == "--help") { usage(); return 0; }
        if (a == "-v" || a == "--version") { std::println("Daemon {}", ide::versionFull()); return 0; }
        if (a == "--nb-run" && i + 1 < argc) {
            const std::string in = argv[++i];
            return runNotebook(in, i + 1 < argc && argv[i + 1][0] != '-' ? std::string(argv[++i]) : std::string());
        }
        if (a == "--check-update") return runUpdate(false, false);
        if (a == "--update") { bool yes = false; for (int j = i + 1; j < argc; ++j) yes = yes || std::string_view(argv[j]) == "--yes" || std::string_view(argv[j]) == "-y"; return runUpdate(true, yes); }
        if (a == "--new-window") { opts.newWindow = true; continue; }
        if (a == "--screenshot" && i + 1 < argc) { opts.screenshot = argv[++i]; continue; }
        if (a == "--keys" && i + 1 < argc) { opts.keys = argv[++i]; continue; }
        if (a == "--font-size" && i + 1 < argc) {
            const std::string_view v = argv[++i];
            float size = 0;
            const auto parsed = std::from_chars(v.data(), v.data() + v.size(), size);
            if (parsed.ec != std::errc() || parsed.ptr != v.data() + v.size() || !(size > 0)) { std::println(std::cerr, "--font-size needs a number, not '{}'", v); return 2; }
            opts.fontSize = size;
            continue;
        }
        if (a.starts_with("--")) { std::println(std::cerr, "unknown option: {}", a); usage(); return 2; }
        opts.files.emplace_back(a);
    }

    auto app = std::make_unique<ide::App>(std::move(opts));
    if (auto r = app->init(); !r) {
        std::println(std::cerr, "daemon: {}", r.error());
        return 1;
    }
    const int rc = app->run();
    const auto restart = app->restartTarget();   // "Restart now" after an update: start the new version once this window is gone
    const auto t0 = std::chrono::steady_clock::now();
    app.reset();
    ide::logLine(std::format("shutdown took {} ms", std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()));
    std::cout.flush();
    std::cerr.flush();
    if (restart && !restart->empty()) ide::spawnDetached({*restart});
    std::_Exit(rc);   // background jobs may still be running (a git fetch, a download): do not wait for them or race their statics
}
