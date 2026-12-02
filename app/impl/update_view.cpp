// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.app / update_view - how an available update announces itself, from quiet to loud:
//   1. a chip at the right end of the status bar (always there while an update waits; never moves, never blinks),
//   2. a toast above the status bar that appears ONCE per version, and only when you have not typed for a few seconds,
//      leaves by itself after 14 s (hovering it keeps it) and never takes the keyboard,
//   3. a panel with the details (what is new, how it will be installed, progress) that opens when you click the chip.
// This is a demo for now: nothing is fetched or installed. Set DAEMON_DEMO_UPDATE=1 to see the real timing, or one of
// toast / chip / panel / progress / installing / done for a fixed state (screenshots).
module daemon.app;
import std;
import daemon.base.util;
import daemon.ui.input;
import daemon.text.buffer;
import daemon.ui.font;
import daemon.ui.draw;
import daemon.ui.geometry;
import daemon.app.theme;
import daemon.text.document;
import daemon.ui.icons;
import daemon.app.options;
namespace fs = std::filesystem;

namespace ide {

namespace {
constexpr char32_t kIconUpdate = 0xF06B0, kIconDownload = 0xF01DA, kIconBusy = 0xF006A, kIconDone = 0xF05E0, kIconClose = 0xF0156;
const Color kGreen = Color::rgb(0x6aab73);
using std::chrono::milliseconds;
using std::chrono::seconds;

// Formats that need an administrator password to install (everything that goes into the system).
bool needsPassword(const std::string& format) { return format != "appimage" && format != "tar" && format != "run"; }

std::string formatName(const std::string& f) {
    if (f == "appimage") return "AppImage";
    if (f == "tar") return "portable archive";
    if (f == "run") return ".run installer";
    return f + " package";
}

std::string distroName() {
    if (const auto text = readFile("/etc/os-release")) {
        const auto at = text->find("PRETTY_NAME=");
        if (at != std::string::npos) {
            const auto end = text->find('\n', at);
            std::string v = text->substr(at + 12, end == std::string::npos ? std::string::npos : end - at - 12);
            std::erase(v, '"');
            if (const auto paren = v.find(" ("); paren != std::string::npos) v.resize(paren);   // "Fedora Linux 45 (Workstation Edition)" -> "Fedora Linux 45"
            return v;
        }
    }
    return {};
}
}  // namespace

float App::updateAnim(Clock::time_point since, float secs) const {
    if (snapAnimations()) return 1.0f;
    return std::clamp(std::chrono::duration<float>(Clock::now() - since).count() / secs, 0.0f, 1.0f);
}

void App::updateDemoInit() {
    const char* env = std::getenv("DAEMON_DEMO_UPDATE");
    if (!env || !*env) return;
    const std::string mode = env;
    const auto now = Clock::now();
    upd_.current = std::string(version());
    upd_.latest = "0.19.0";
    const char* fmt = std::getenv("DAEMON_DEMO_FORMAT");
    upd_.format = fmt && *fmt ? fmt : "rpm";
    upd_.distro = distroName();
    upd_.asset = upd_.format == "appimage" ? "Daemon-0.19.0-x86_64.AppImage" : upd_.format == "deb" ? "daemon-ide_0.19.0-1_amd64.deb" : "daemon-ide-0.19.0-1.x86_64.rpm";
    upd_.notes = {"Completion lists what is in scope first", "The completion popup closes when you click away",
                  "Packages for many Linux distributions", "Update notifications, like this one"};
    upd_.stage = UpdateUi::Stage::Available;
    upd_.stageAt = now;
    if (mode == "1" || mode == "live") { upd_.live = true; upd_.appearAfter = now + seconds(4); return; }
    if (mode == "chip") { upd_.toastDone = true; return; }
    if (mode == "toast") { upd_.toastOpen = true; upd_.toastAt = now - seconds(2); upd_.toastDeadline = now + seconds(3600); return; }
    upd_.toastDone = true;
    upd_.panelOpen = true;
    upd_.panelAt = now - seconds(2);
    if (mode == "progress") { upd_.stage = UpdateUi::Stage::Downloading; upd_.progress = 0.62f; }
    else if (mode == "installing") upd_.stage = UpdateUi::Stage::Installing;
    else if (mode == "done") upd_.stage = UpdateUi::Stage::Done;
}

void App::updateStart() {
    upd_.stage = UpdateUi::Stage::Downloading;
    upd_.progress = 0;
    upd_.stageAt = Clock::now();
    upd_.panelOpen = true;
    upd_.panelAt = Clock::now();
    upd_.toastOpen = false;
    upd_.toastDone = true;
    dirty_ = true;
}

void App::updateTick(Clock::time_point now) {
    using Stage = UpdateUi::Stage;
    if (upd_.stage == Stage::Off) return;
    const bool over = upd_.toastOpen && upd_.toast.w > 0 && upd_.toast.contains(mx_, my_);
    if (over != upd_.hoverToast) { upd_.hoverToast = over; dirty_ = true; }
    if (upd_.live) {
        // The toast waits for a calm moment: window focused, nothing open, no typing or clicking for 4 s.
        const bool calm = focused_ && now - lastKeyAt_ >= seconds(4) && dlg_.kind == DlgKind::None && !menu_.open &&
                          prompt_.kind == PromptKind::None && !comp_.open && !hover_.show;
        if (upd_.stage == Stage::Available && !upd_.toastOpen && !upd_.toastDone && !upd_.panelOpen && now >= upd_.appearAfter && calm) {
            upd_.toastOpen = true;
            upd_.toastAt = now;
            upd_.toastDeadline = now + seconds(14);
            dirty_ = true;
        }
        if (upd_.toastOpen) {
            if (upd_.hoverToast) upd_.toastDeadline = std::max(upd_.toastDeadline, now + seconds(6));   // reading it: it stays
            if (now >= upd_.toastDeadline) { upd_.toastOpen = false; upd_.toastDone = true; dirty_ = true; }
            else dirty_ = true;   // the countdown line
        }
        if (upd_.stage == Stage::Downloading) {   // simulated transfer
            upd_.progress = std::min(1.0f, std::chrono::duration<float>(now - upd_.stageAt).count() / 6.0f);
            dirty_ = true;
            if (upd_.progress >= 1.0f) { upd_.stage = Stage::Installing; upd_.stageAt = now; }
        } else if (upd_.stage == Stage::Installing) {
            dirty_ = true;
            if (now - upd_.stageAt > milliseconds(2800)) { upd_.stage = Stage::Done; upd_.stageAt = now; }
        }
    }
}

std::optional<Clock::time_point> App::updateWake(Clock::time_point now) const {
    using Stage = UpdateUi::Stage;
    if (upd_.stage == Stage::Off || !upd_.live) return std::nullopt;
    if (upd_.stage == Stage::Downloading || upd_.stage == Stage::Installing) return now + milliseconds(40);
    if (upd_.toastOpen) return now - upd_.toastAt < milliseconds(400) || upd_.hoverToast ? now + milliseconds(40) : std::min(upd_.toastDeadline, now + milliseconds(250));
    if (upd_.stage == Stage::Available && !upd_.toastDone && !upd_.panelOpen) return std::max(upd_.appearAfter, now + seconds(2));   // waiting for a calm moment
    return std::nullopt;
}

bool App::updateKey(const KeyEvent& k) {
    if (upd_.stage == UpdateUi::Stage::Off || !upd_.panelOpen || k.key != Key::Escape) return false;
    upd_.panelOpen = false;
    dirty_ = true;
    return true;
}

bool App::updatePress(Button b) {
    using Stage = UpdateUi::Stage;
    if (upd_.stage == Stage::Off) return false;
    const auto hit = [&](const Rect& r) { return r.w > 0 && r.contains(mx_, my_); };
    const bool left = b == Button::Left;
    dirty_ = true;
    if (hit(upd_.chip)) {
        if (left) {
            upd_.panelOpen = !upd_.panelOpen;
            upd_.panelAt = Clock::now();
            if (upd_.panelOpen) { upd_.toastOpen = false; upd_.toastDone = true; }
        }
        return true;
    }
    if (upd_.toastOpen && hit(upd_.toast)) {
        if (!left) return true;
        if (hit(upd_.toastUpdate)) updateStart();
        else if (hit(upd_.toastLater) || hit(upd_.toastClose)) { upd_.toastOpen = false; upd_.toastDone = true; }
        else { upd_.panelOpen = true; upd_.panelAt = Clock::now(); upd_.toastOpen = false; upd_.toastDone = true; }   // "What's new" or the card itself
        return true;
    }
    if (upd_.panelOpen && hit(upd_.panel)) {
        if (!left) return true;
        if (hit(upd_.panelUpdate) && upd_.stage == Stage::Available) updateStart();
        else if (hit(upd_.panelUpdate) && upd_.stage == Stage::Downloading) { upd_.stage = Stage::Available; upd_.progress = 0; }   // Cancel
        else if (hit(upd_.panelSkip)) { upd_ = {}; }                                                                                 // this version: never again
        else if (hit(upd_.panelClose) || hit(upd_.panelLater)) upd_.panelOpen = false;
        else if (hit(upd_.panelRestart)) { setMessage("Demo: Daemon would restart now and bring your tabs back", false, 5); upd_.panelOpen = false; }
        return true;
    }
    if (upd_.panelOpen) upd_.panelOpen = false;   // a click elsewhere closes the panel; the click itself goes on to what is under it
    return false;
}

float App::drawUpdateChip(const Rect& r) {
    using Stage = UpdateUi::Stage;
    upd_.chip = {};
    if (upd_.stage == Stage::Off) return 0;
    const float s = S();
    std::string text;
    char32_t icon = kIconUpdate;
    Color ic = theme::caret;
    switch (upd_.stage) {
        case Stage::Available: text = upd_.latest; break;
        case Stage::Downloading: text = std::format("{}%", static_cast<int>(upd_.progress * 100)); icon = kIconDownload; break;
        case Stage::Installing: text = "Installing"; icon = kIconBusy; break;
        default: text = "Restart"; icon = kIconDone; ic = kGreen; break;
    }
    const int ip = std::max(12, static_cast<int>(std::round(uiH() * 0.95f)));
    const float h = std::round(r.h - 6 * s), w = std::round(10 * s + static_cast<float>(ip) + 6 * s + uiW(text) + 12 * s);
    const Rect c{r.w - std::round(12 * s) - w, r.y + std::round((r.h - h) / 2), w, h};
    upd_.chip = c;
    const bool hot = c.contains(mx_, my_);
    fill(c, upd_.panelOpen ? theme::accent.alpha(120) : Color::rgb(0xffffff, hot ? 34 : 16), h / 2);
    dl_.ring(font_, c.x, c.y, c.w, c.h, Color::rgb(0xffffff, upd_.panelOpen ? 70 : 34), h / 2, std::max(1.0f, std::round(s * 0.7f)));
    Icons::glyph(dl_, font_, c.x + 10 * s, c.y + (c.h - static_cast<float>(ip)) / 2, ip, icon, ic);
    uiLabel(c.x + 10 * s + static_cast<float>(ip) + 6 * s, c.y, c.h, text, theme::text);
    return w + std::round(24 * s);
}

void App::drawUpdateToast() {
    upd_.toast = upd_.toastUpdate = upd_.toastLater = upd_.toastMore = upd_.toastClose = {};
    if (upd_.stage != UpdateUi::Stage::Available || !upd_.toastOpen) return;
    const float s = S(), t = easeInOut(updateAnim(upd_.toastAt, 0.26f));
    const float w = std::round(352 * s), h = std::round(108 * s);
    const float x = L_.status.w - std::round(16 * s) - w, y = L_.status.y - std::round(10 * s) - h + (1.0f - t) * std::round(14 * s);
    const Rect r{x, y, w, h};
    upd_.toast = r;
    glassPanel(r, 14 * s);
    // icon disc
    const float d = std::round(34 * s);
    fill(r.x + 16 * s, r.y + 16 * s, d, d, theme::accent, d / 2);
    const int ip = std::max(14, static_cast<int>(std::round(20 * s)));
    Icons::glyph(dl_, font_, r.x + 16 * s + (d - static_cast<float>(ip)) / 2, r.y + 16 * s + (d - static_cast<float>(ip)) / 2, ip, kIconUpdate, Color::rgb(0xffffff));
    const float tx = r.x + 60 * s, maxX = r.right() - 40 * s;
    uiLabel(tx, r.y + 12 * s, uiH() + 6 * s, "Daemon " + upd_.latest + " is available", theme::text, maxX);
    uiLabel(tx, r.y + 12 * s + uiH() + 6 * s, uiH() + 4 * s, "You have " + upd_.current + "  -  " + formatName(upd_.format), theme::dim, r.right() - 14 * s);
    // close
    const float cs = std::round(24 * s);
    upd_.toastClose = {r.right() - cs - 8 * s, r.y + 8 * s, cs, cs};
    const bool chot = upd_.toastClose.contains(mx_, my_);
    if (chot) fill(upd_.toastClose, Color::rgb(0xffffff, 34), 6 * s);
    const int cp = std::max(10, static_cast<int>(std::round(13 * s)));
    Icons::glyph(dl_, font_, upd_.toastClose.x + (cs - static_cast<float>(cp)) / 2, upd_.toastClose.y + (cs - static_cast<float>(cp)) / 2, cp, kIconClose, chot ? theme::text : theme::dim);
    // buttons
    const float bh = std::round(30 * s), by = r.bottom() - bh - 14 * s;
    auto button = [&](Rect b, std::string_view label, bool primary) {
        const bool hot = b.contains(mx_, my_);
        if (primary) fill(b, hot ? theme::accent.mix(Color::rgb(0xffffff), 0.14f) : theme::accent, b.h / 2);
        else if (hot) fill(b, Color::rgb(0xffffff, 26), b.h / 2);
        uiLabelC(b.x + b.w / 2, b.y, b.h, label, primary ? Color::rgb(0xffffff) : (hot ? theme::text : theme::dim));
    };
    upd_.toastUpdate = {tx, by, std::round(96 * s), bh};
    upd_.toastLater = {upd_.toastUpdate.right() + 6 * s, by, std::round(72 * s), bh};
    upd_.toastMore = {r.right() - std::round(118 * s) - 14 * s, by, std::round(118 * s), bh};
    button(upd_.toastUpdate, "Update", true);
    button(upd_.toastLater, "Later", false);
    button(upd_.toastMore, "What's new", false);
    // a hairline that runs out: when the card will go away (it stops while the mouse is on it)
    if (upd_.live && !upd_.hoverToast) {
        const float total = 14.0f, left = std::clamp(std::chrono::duration<float>(upd_.toastDeadline - Clock::now()).count() / total, 0.0f, 1.0f);
        fill(r.x + 14 * s, r.bottom() - 3 * s, (r.w - 28 * s) * left, std::max(1.0f, std::round(1.5f * s)), theme::accent.alpha(150), 1 * s);
    }
}

void App::drawUpdatePanel() {
    using Stage = UpdateUi::Stage;
    upd_.panel = upd_.panelUpdate = upd_.panelSkip = upd_.panelClose = upd_.panelRestart = upd_.panelLater = {};
    if (upd_.stage == Stage::Off || !upd_.panelOpen) return;
    const float s = S();
    const bool root = needsPassword(upd_.format);
    const float w = std::round(380 * s);
    const int nNotes = static_cast<int>(upd_.notes.size());
    float h = 0;
    switch (upd_.stage) {
        case Stage::Available: h = 66 + 30 + 12 + 22 + 20.0f * static_cast<float>(nNotes) + 12 + 36 + 28 + 12; break;
        case Stage::Downloading: case Stage::Installing: h = 66 + 24 + 30 + 18 + 36 + 14; break;
        default: h = 66 + 44 + 14 + 36 + 14; break;
    }
    h = std::round(h * s);
    const Rect r{L_.status.w - std::round(16 * s) - w, L_.status.y - std::round(10 * s) - h, w, h};
    upd_.panel = r;
    glassPanel(r, 14 * s);
    const float pad = std::round(18 * s);
    const float d = std::round(34 * s);
    const bool done = upd_.stage == Stage::Done;
    fill(r.x + pad, r.y + pad, d, d, done ? kGreen.mix(Color::rgb(0x000000), 0.25f) : theme::accent, d / 2);
    const int ip = std::max(14, static_cast<int>(std::round(20 * s)));
    const char32_t gi = done ? kIconDone : upd_.stage == Stage::Downloading ? kIconDownload : upd_.stage == Stage::Installing ? kIconBusy : kIconUpdate;
    Icons::glyph(dl_, font_, r.x + pad + (d - static_cast<float>(ip)) / 2, r.y + pad + (d - static_cast<float>(ip)) / 2, ip, gi, Color::rgb(0xffffff));
    const float tx = r.x + pad + d + 12 * s, maxX = r.right() - 44 * s;
    const char* head = done ? "Updated" : upd_.stage == Stage::Downloading ? "Downloading" : upd_.stage == Stage::Installing ? "Installing" : "Update available";
    uiLabel(tx, r.y + pad - 3 * s, uiH() + 6 * s, std::format("{} - Daemon {}", head, upd_.latest), theme::text, maxX);
    uiLabel(tx, r.y + pad - 3 * s + uiH() + 6 * s, uiH() + 4 * s, done ? "Still running " + upd_.current + " until you restart" : "You have " + upd_.current, theme::dim, maxX);
    // close
    const float cs = std::round(24 * s);
    upd_.panelClose = {r.right() - cs - 10 * s, r.y + 10 * s, cs, cs};
    const bool chot = upd_.panelClose.contains(mx_, my_);
    if (chot) fill(upd_.panelClose, Color::rgb(0xffffff, 34), 6 * s);
    const int cp = std::max(10, static_cast<int>(std::round(13 * s)));
    Icons::glyph(dl_, font_, upd_.panelClose.x + (cs - static_cast<float>(cp)) / 2, upd_.panelClose.y + (cs - static_cast<float>(cp)) / 2, cp, kIconClose, chot ? theme::text : theme::dim);

    auto button = [&](Rect b, std::string_view label, bool primary, char32_t icon = 0) {
        const bool hot = b.contains(mx_, my_);
        if (primary) fill(b, hot ? theme::accent.mix(Color::rgb(0xffffff), 0.14f) : theme::accent, b.h / 2);
        else if (hot) fill(b, Color::rgb(0xffffff, 26), b.h / 2);
        const Color tc = primary ? Color::rgb(0xffffff) : (hot ? theme::text : theme::dim);
        if (icon) {
            const int bi = std::max(12, static_cast<int>(std::round(uiH() * 1.05f)));
            const float tw = uiW(label) + static_cast<float>(bi) + 8 * s, x0 = b.x + (b.w - tw) / 2;
            Icons::glyph(dl_, font_, x0, b.y + (b.h - static_cast<float>(bi)) / 2, bi, icon, tc);
            uiLabel(x0 + static_cast<float>(bi) + 8 * s, b.y, b.h, label, tc);
        } else uiLabelC(b.x + b.w / 2, b.y, b.h, label, tc);
    };
    const float bh = std::round(34 * s);
    float y = r.y + std::round(66 * s);
    const float lx = r.x + pad, rw = r.w - 2 * pad;
    auto divider = [&](float yy) { fill(lx, yy, rw, std::max(1.0f, std::round(0.8f * s)), theme::border); };

    if (upd_.stage == Stage::Available) {
        uiLabel(lx, y, std::round(30 * s), "Installed as", theme::dim);
        uiLabel(lx + std::round(96 * s), y, std::round(30 * s), formatName(upd_.format) + (upd_.distro.empty() ? "" : "  -  " + upd_.distro), theme::text, r.right() - pad);
        y += std::round(30 * s);
        divider(y + 4 * s);
        y += std::round(12 * s);
        uiLabel(lx, y, std::round(22 * s), "What's new", theme::dim);
        y += std::round(22 * s);
        for (const auto& n : upd_.notes) {
            fill(lx + 3 * s, y + (std::round(20 * s) - 4 * s) / 2, 4 * s, 4 * s, theme::accent.mix(Color::rgb(0xffffff), 0.25f), 2 * s);
            uiLabel(lx + 16 * s, y, std::round(20 * s), n, theme::text, r.right() - pad);
            y += std::round(20 * s);
        }
        y += std::round(12 * s);
        upd_.panelUpdate = {lx, y, std::round(140 * s), bh};
        upd_.panelSkip = {upd_.panelUpdate.right() + 8 * s, y, std::round(150 * s), bh};
        button(upd_.panelUpdate, "Update now", true, kIconDownload);
        button(upd_.panelSkip, "Skip this version", false);
        y += bh + std::round(8 * s);
        uiLabel(lx, y, std::round(20 * s), root ? "It asks for your password to install system-wide." : "No password needed; Daemon replaces itself.", theme::lineNum, r.right() - pad);
    } else if (upd_.stage == Stage::Downloading || upd_.stage == Stage::Installing) {
        const bool dl = upd_.stage == Stage::Downloading;
        uiLabel(lx, y, std::round(24 * s), dl ? upd_.asset : (root ? "Waiting for your password..." : "Replacing the installed copy..."), theme::dim, r.right() - pad);
        y += std::round(24 * s);
        const float bar = std::round(8 * s), by = y + std::round(10 * s);
        fill(lx, by, rw, bar, Color::rgb(0xffffff, 22), bar / 2);
        if (dl) fill(lx, by, std::max(bar, rw * upd_.progress), bar, theme::accent, bar / 2);
        else {   // a segment that runs along: nothing to measure while the package manager works
            const float ph = snapAnimations() ? 0.35f : std::fmod(std::chrono::duration<float>(Clock::now().time_since_epoch()).count() * 0.8f, 1.0f);
            const float sw = rw * 0.3f, sx = lx + (rw - sw) * ph;
            fill(sx, by, sw, bar, theme::accent, bar / 2);
        }
        y += std::round(30 * s);
        uiLabel(lx, y, std::round(18 * s), dl ? std::format("{}%  -  then Daemon {}", static_cast<int>(upd_.progress * 100), root ? "asks for your password" : "installs it") : "Do not close the window.", theme::lineNum, r.right() - pad);
        y += std::round(24 * s);
        upd_.panelUpdate = {lx, y, std::round(110 * s), bh};   // Cancel (while downloading)
        if (dl) button(upd_.panelUpdate, "Cancel", false);
        else upd_.panelUpdate = {};
    } else {
        uiLabel(lx, y, std::round(22 * s), "Restart Daemon to start using it.", theme::text, r.right() - pad);
        uiLabel(lx, y + std::round(22 * s), std::round(22 * s), "Your tabs, splits and cursors come back.", theme::dim, r.right() - pad);
        y += std::round(44 * s) + std::round(14 * s);
        upd_.panelRestart = {lx, y, std::round(140 * s), bh};
        upd_.panelLater = {upd_.panelRestart.right() + 8 * s, y, std::round(96 * s), bh};
        button(upd_.panelRestart, "Restart now", true, kIconBusy);
        button(upd_.panelLater, "Later", false);
    }
}

}  // namespace ide
