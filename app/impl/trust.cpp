// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.app / trust - part of the App implementation (see app.cppm for the class).
//
// A folder you did not write can ask Daemon to run things for you: git hooks, and debugger conditions, log messages and watch
// expressions saved in .daemon/debug.json. Daemon asks once per folder whether to trust it. Without trust ("Restricted Mode")
// those are left off; reading, editing, building and debugging still work (building and running always run the project's code).
module daemon.app;
import std;
import daemon.base.util;
import darksister.input;
import darksister.font;
import darksister.draw;
import darksister.geometry;
import daemon.app.theme;
import daemon.services.explorer;
import daemon.services.project;
import daemon.services.git;
using namespace darksister;

namespace ide {

void App::trustCheck() {
    if (!explorer_.isOpen()) { trust_ = Trust::Trusted; git::restricted() = false; return; }
    // Scripted runs (screenshots, tests) have nobody to ask.
    if (const char* e = std::getenv("DAEMON_TRUST_FOLDERS"); e && *e) {
        trust_ = std::string_view(e) == "0" ? Trust::Restricted : Trust::Trusted;
        git::restricted() = trust_ != Trust::Trusted;
        return;
    }
    trust_ = trustOf(state_, explorer_.rootPath());
    if (trust_ == Trust::Unknown) { trust_ = Trust::Restricted; trustOpen(); }   // restricted until the answer comes
    git::restricted() = trust_ != Trust::Trusted;
}

void App::trustAnswer(Trust t) {
    if (explorer_.isOpen()) {
        setTrust(state_, explorer_.rootPath(), t);
        saveState(state_);
    }
    trust_ = t;
    git::restricted() = t != Trust::Trusted;
    if (t == Trust::Trusted) setMessage("Trusted " + explorer_.rootPath().filename().string(), false, 3);
    else setMessage("Restricted Mode: debugger expressions from the project and git hooks are off (Help > Folder Trust...)", false, 6);
    dlgClose();
}

void App::drawTrust(const Rect& r) {
    const float s = S(), pad = std::round(32 * s), rad = std::round(12 * s);
    fill(r.x, r.y, r.w, r.h, theme::sideBg, rad);
    const float lx = r.x + pad, rw = r.w - 2 * pad;
    dl_.titleText(font_, lx, r.y + std::round(26 * s), "Do you trust this folder?", theme::text);
    float y = r.y + std::round(26 * s) + font_.titleLineHeight() + std::round(10 * s);
    const float lh = std::round(uiH() + 6 * s);
    uiLabel(lx, y, lh, explorer_.rootPath().string(), theme::dim, lx + rw);   // the folder, cut at the end when it is long
    y += lh + std::round(14 * s);

    auto paragraph = [&](const std::string& text, const Color& c) {
        std::string cur, word;
        std::vector<std::string> lines;
        auto flush = [&] {
            if (word.empty()) return;
            const std::string next = cur.empty() ? word : cur + " " + word;
            if (uiW(next) <= rw || cur.empty()) cur = next; else { lines.push_back(cur); cur = word; }
            word.clear();
        };
        for (char ch : text) { if (ch == ' ') flush(); else word += ch; }
        flush();
        if (!cur.empty()) lines.push_back(cur);
        for (const auto& line : lines) { uiLabel(lx, y, lh, line, c, lx + rw); y += lh; }
        y += std::round(8 * s);
    };
    paragraph("A project can ask Daemon to run things for you: git hooks, and the debugger conditions, log messages and watch expressions saved in .daemon/debug.json.", theme::text);
    paragraph("If you wrote this code, or trust whoever did, trust the folder. If you are not sure, stay in Restricted Mode: those things stay off.", theme::text);
    paragraph("Either way, building and running a project runs its code.", theme::dim);

    const float bh = std::round(34 * s), by = r.bottom() - bh - std::round(26 * s);
    const float w1 = std::round(uiW("Trust Folder") + 44 * s), w2 = std::round(uiW("Restricted Mode") + 44 * s);
    dlgButton({r.right() - pad - w1, by, w1, bh}, "Trust Folder", kDlgTrust, true);
    dlgButton({r.right() - pad - w1 - std::round(12 * s) - w2, by, w2, bh}, "Restricted Mode", kDlgRestrict, false);
    uiLabel(lx, by, bh, "Enter or Esc: Restricted Mode", theme::lineNum, r.right() - pad - w1 - w2 - std::round(24 * s));
}

}  // namespace ide
