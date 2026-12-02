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
constexpr char32_t kIconUpdate = 0xF0CE2, kIconDownload = 0xF0B8F, kIconBusy = 0xF04E6, kIconDone = 0xF05E1, kIconClose = 0xF0156;   // outline icons: arrow-up-circle, download, sync, check-circle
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

// ---- drawing. One surface language with the rest of the IDE: an island fill with a 1 px ring, outlined pills, outline icons,
// dim secondary text. Nothing here changes size when its text changes (a moving status bar or a resizing popup is jarring).
void App::updateCard(const Rect& r) {
    const float s = S(), hair = std::max(1.0f, std::round(s * 0.7f)), rad = L_.radius;
    fill(r.x - 2 * s, r.y + 3 * s, r.w + 4 * s, r.h + 6 * s, Color{0, 0, 0, 38}, rad + 3 * s);   // a soft shadow lifts it off the editor
    fill(r, Color::rgb(0xffffff, 34), rad);
    fill(r.x + hair, r.y + hair, r.w - 2 * hair, r.h - 2 * hair, theme::sideBg, rad - hair);
}

void App::updatePill(const Rect& r, std::string_view label, bool primary, char32_t icon) {
    const float s = S();
    const bool hot = r.contains(mx_, my_);
    if (primary) fill(r, hot ? theme::accent.mix(Color::rgb(0xffffff), 0.14f) : theme::accent, r.h / 2);
    else {
        fill(r, Color::rgb(0xffffff, hot ? 60 : 34), r.h / 2);
        fill(r.x + 1, r.y + 1, r.w - 2, r.h - 2, hot ? Color::rgb(0x15171b) : Color::rgb(0x0a0b0d), r.h / 2 - 1);
    }
    const Color tc = primary ? Color::rgb(0xffffff) : theme::text;
    if (icon) {
        const int ip = std::max(13, static_cast<int>(std::round(uiH() * 1.1f)));
        const float tw = static_cast<float>(ip) + 8 * s + uiW(label), x0 = r.x + (r.w - tw) / 2;
        Icons::glyph(dl_, font_, x0, r.y + (r.h - static_cast<float>(ip)) / 2, ip, icon, tc);
        uiLabel(x0 + static_cast<float>(ip) + 8 * s, r.y, r.h, label, tc);
    } else uiLabelC(r.x + r.w / 2, r.y, r.h, label, tc);
}

void App::updateLink(const Rect& r, std::string_view label, bool right) {
    const bool hot = r.contains(mx_, my_);
    if (right) uiLabelR(r.right(), r.y, r.h, label, hot ? theme::text : theme::dim);
    else uiLabel(r.x, r.y, r.h, label, hot ? theme::text : theme::dim);
}

float App::drawUpdateChip(const Rect& r) {
    using Stage = UpdateUi::Stage;
    upd_.chip = {};
    if (upd_.stage == Stage::Off) return 0;
    const float s = S();
    const int ip = std::max(12, static_cast<int>(std::round(uiH() * 0.98f)));
    // The width is that of the longest thing it can say, so it never changes when the state does.
    const float textW = std::max({uiW(upd_.latest), uiW("Updating"), uiW("Restart")});
    const float h = std::round(r.h - 6 * s), w = std::round(11 * s + static_cast<float>(ip) + 7 * s + textW + 13 * s);
    const Rect c{r.w - std::round(12 * s) - w, r.y + std::round((r.h - h) / 2), w, h};
    upd_.chip = c;
    const bool hot = c.contains(mx_, my_) || upd_.panelOpen;
    fill(c, Color::rgb(0xffffff, hot ? 60 : 34), h / 2);
    fill(c.x + 1, c.y + 1, c.w - 2, c.h - 2, hot ? Color::rgb(0x15171b) : Color::rgb(0x0a0b0d), h / 2 - 1);
    std::string text;
    char32_t icon = kIconUpdate;
    Color ic = theme::caret, tc = theme::text;
    switch (upd_.stage) {
        case Stage::Available: text = upd_.latest; break;
        case Stage::Downloading: text = "Updating"; icon = kIconDownload; ic = theme::text; tc = theme::dim; break;
        case Stage::Installing: text = "Updating"; icon = kIconBusy; ic = theme::text; tc = theme::dim; break;
        default: text = "Restart"; icon = kIconDone; ic = kGreen; break;
    }
    const float x0 = c.x + 11 * s;
    Icons::glyph(dl_, font_, x0, c.y + (c.h - static_cast<float>(ip)) / 2, ip, icon, ic);
    uiLabel(x0 + static_cast<float>(ip) + 7 * s, c.y, c.h, text, tc);   // left-aligned in a box as wide as the longest text
    if (upd_.stage == Stage::Downloading) {   // progress is a hairline along the bottom of the pill, not a changing number
        const float bx = c.x + c.h / 2, bw = c.w - c.h, bh = std::max(1.5f, std::round(1.6f * s));
        fill(bx, c.bottom() - 4 * s, bw, bh, Color::rgb(0xffffff, 26), bh / 2);
        fill(bx, c.bottom() - 4 * s, std::max(bh, bw * upd_.progress), bh, theme::accent.mix(Color::rgb(0xffffff), 0.2f), bh / 2);
    }
    return w + std::round(22 * s);
}

void App::drawUpdateToast() {
    upd_.toast = upd_.toastUpdate = upd_.toastLater = upd_.toastMore = upd_.toastClose = {};
    if (upd_.stage != UpdateUi::Stage::Available || !upd_.toastOpen) return;
    const float s = S(), t = easeInOut(updateAnim(upd_.toastAt, 0.22f));
    const float w = std::round(344 * s), h = std::round(112 * s), pad = std::round(16 * s);
    const float x = L_.status.w - std::round(14 * s) - w, y = L_.status.y - std::round(10 * s) - h + (1.0f - t) * std::round(10 * s);
    const Rect r{x, y, w, h};
    upd_.toast = r;
    updateCard(r);
    const int ip = std::max(14, static_cast<int>(std::round(uiH() * 1.25f)));
    const float tx = r.x + pad + static_cast<float>(ip) + 10 * s;
    Icons::glyph(dl_, font_, r.x + pad, r.y + 14 * s + (std::round(22 * s) - static_cast<float>(ip)) / 2, ip, kIconUpdate, theme::caret);
    uiLabel(tx, r.y + 14 * s, std::round(22 * s), "Daemon " + upd_.latest + " is available", theme::text, r.right() - 44 * s);
    uiLabel(tx, r.y + 36 * s, std::round(20 * s), upd_.current + "  \xE2\x86\x92  " + upd_.latest + "   -   " + formatName(upd_.format), theme::dim, r.right() - pad);
    const float cs = std::round(24 * s);
    upd_.toastClose = {r.right() - cs - 10 * s, r.y + 11 * s, cs, cs};
    const bool chot = upd_.toastClose.contains(mx_, my_);
    if (chot) fill(upd_.toastClose, Color::rgb(0xffffff, 28), 6 * s);
    const int cp = std::max(10, static_cast<int>(std::round(13 * s)));
    Icons::glyph(dl_, font_, upd_.toastClose.x + (cs - static_cast<float>(cp)) / 2, upd_.toastClose.y + (cs - static_cast<float>(cp)) / 2, cp, kIconClose, chot ? theme::text : theme::dim);
    const float bh = std::round(30 * s), by = r.bottom() - bh - pad;
    upd_.toastUpdate = {tx, by, std::round(92 * s), bh};
    upd_.toastMore = {upd_.toastUpdate.right() + 8 * s, by, std::round(104 * s), bh};
    updatePill(upd_.toastUpdate, "Update", true);
    updatePill(upd_.toastMore, "What's new", false);
}

void App::drawUpdatePanel() {
    using Stage = UpdateUi::Stage;
    upd_.panel = upd_.panelUpdate = upd_.panelSkip = upd_.panelClose = upd_.panelRestart = upd_.panelLater = {};
    if (upd_.stage == Stage::Off || !upd_.panelOpen) return;
    const float s = S();
    const bool root = needsPassword(upd_.format);
    const float w = std::round(372 * s), h = std::round(336 * s), pad = std::round(20 * s);   // one height for every state: the card never resizes
    const Rect r{L_.status.w - std::round(14 * s) - w, L_.status.y - std::round(10 * s) - h, w, h};
    upd_.panel = r;
    updateCard(r);
    const float lx = r.x + pad, rw = r.w - 2 * pad;

    // header: icon, state, close
    const bool done = upd_.stage == Stage::Done;
    const char32_t gi = done ? kIconDone : upd_.stage == Stage::Downloading ? kIconDownload : upd_.stage == Stage::Installing ? kIconBusy : kIconUpdate;
    const int ip = std::max(15, static_cast<int>(std::round(uiH() * 1.3f)));
    const float hy = r.y + std::round(14 * s), hh = std::round(28 * s);
    Icons::glyph(dl_, font_, lx, hy + (hh - static_cast<float>(ip)) / 2, ip, gi, done ? kGreen : theme::caret);
    const char* head = done ? "Update installed" : upd_.stage == Stage::Downloading ? "Downloading update" : upd_.stage == Stage::Installing ? "Installing update" : "Update available";
    uiLabel(lx + static_cast<float>(ip) + 10 * s, hy, hh, head, theme::text, r.right() - 56 * s);
    const float cs = std::round(24 * s);
    upd_.panelClose = {r.right() - cs - 12 * s, hy + (hh - cs) / 2, cs, cs};
    const bool chot = upd_.panelClose.contains(mx_, my_);
    if (chot) fill(upd_.panelClose, Color::rgb(0xffffff, 28), 6 * s);
    const int cp = std::max(10, static_cast<int>(std::round(13 * s)));
    Icons::glyph(dl_, font_, upd_.panelClose.x + (cs - static_cast<float>(cp)) / 2, upd_.panelClose.y + (cs - static_cast<float>(cp)) / 2, cp, kIconClose, chot ? theme::text : theme::dim);

    // facts, as an aligned list
    float y = hy + hh + std::round(10 * s);
    const float rowH = std::round(24 * s), col = lx + std::round(78 * s);
    auto fact = [&](std::string_view key, const std::string& value, Color c = theme::text) {
        uiLabel(lx, y, rowH, key, theme::dim);
        uiLabel(col, y, rowH, value, c, r.right() - pad);
        y += rowH;
    };
    uiLabel(lx, y, rowH, "Version", theme::dim);
    float vx = uiLabel(col, y, rowH, upd_.current, theme::dim);
    vx = uiLabel(vx + 8 * s, y, rowH, "\xE2\x86\x92", theme::dim) + 8 * s;
    uiLabel(vx, y, rowH, upd_.latest, theme::text);
    y += rowH;
    fact("Package", formatName(upd_.format) + (upd_.distro.empty() ? "" : "  -  " + upd_.distro));
    fact("Install", root ? "Asks for your password" : "No password needed");
    y += std::round(12 * s);
    fill(lx, y, rw, std::max(1.0f, std::round(0.8f * s)), theme::border);
    y += std::round(14 * s);
    const float regionTop = y, regionH = std::round(122 * s);

    if (upd_.stage == Stage::Available) {
        uiLabel(lx, y, std::round(20 * s), "WHAT'S NEW", theme::lineNum);
        y += std::round(26 * s);
        for (const auto& n : upd_.notes) {
            fill(lx + 1 * s, y + (std::round(22 * s) - 3 * s) / 2, 3 * s, 3 * s, theme::dim, 1.5f * s);
            uiLabel(lx + 14 * s, y, std::round(22 * s), n, theme::text.mix(theme::dim, 0.25f), r.right() - pad);
            y += std::round(22 * s);
        }
    } else {
        // steps: Download - Verify - Install, so you can see what is going on and what comes next
        const int cur = done ? 3 : upd_.stage == Stage::Installing ? 2 : 0;
        const char* names[3] = {"Download", "Verify", "Install"};
        const float sw = rw / 3.0f;
        for (int i = 0; i < 3; ++i) {
            const float sx = lx + sw * static_cast<float>(i), rowY = y, rh = std::round(20 * s);
            const int di = std::max(11, static_cast<int>(std::round(uiH() * 0.85f)));
            if (i < cur) Icons::glyph(dl_, font_, sx, rowY + (rh - static_cast<float>(di)) / 2, di, 0xF012C, kGreen);   // check
            else {
                const float d = std::round(7 * s);
                if (i == cur) fill(sx + 2 * s, rowY + (rh - d) / 2, d, d, theme::caret, d / 2);
                else { fill(sx + 2 * s, rowY + (rh - d) / 2, d, d, Color::rgb(0xffffff, 40), d / 2); fill(sx + 3 * s, rowY + (rh - d) / 2 + 1 * s, d - 2 * s, d - 2 * s, theme::sideBg, (d - 2 * s) / 2); }
            }
            uiLabel(sx + static_cast<float>(di) + 7 * s, rowY, rh, names[i], i == cur ? theme::text : (i < cur ? theme::dim : theme::lineNum));
        }
        y += std::round(30 * s);
        const float bar = std::max(3.0f, std::round(4 * s));
        fill(lx, y, rw, bar, Color::rgb(0xffffff, 22), bar / 2);
        if (upd_.stage == Stage::Downloading) fill(lx, y, std::max(bar, rw * upd_.progress), bar, theme::accent, bar / 2);
        else if (done) fill(lx, y, rw, bar, kGreen, bar / 2);
        else {   // nothing to measure while the package manager works: a segment that runs along
            const float ph = snapAnimations() ? 0.35f : std::fmod(std::chrono::duration<float>(Clock::now().time_since_epoch()).count() * 0.8f, 1.0f);
            const float sg = rw * 0.28f;
            fill(lx + (rw - sg) * ph, y, sg, bar, theme::accent, bar / 2);
        }
        y += bar + std::round(10 * s);
        const float lh = std::round(20 * s);
        const std::string left = upd_.stage == Stage::Downloading ? upd_.asset : done ? "Daemon " + upd_.latest + " is installed" : (root ? "Waiting for your password" : "Replacing the installed copy");
        uiLabel(lx, y, lh, left, theme::dim, lx + rw - std::round(48 * s));
        if (upd_.stage == Stage::Downloading) uiLabelR(lx + rw, y, lh, std::format("{}%", static_cast<int>(upd_.progress * 100)), theme::text);   // right-aligned: it does not jitter
        y += lh + std::round(2 * s);
        const std::string hint = upd_.stage == Stage::Downloading ? (root ? "Then Daemon asks for your password to install it." : "Then Daemon replaces itself.")
                               : done ? "Restart to use it. Tabs and cursors come back." : "This takes a few seconds.";
        uiLabel(lx, y, lh, hint, theme::lineNum, r.right() - pad);
    }

    // actions: always in the same place
    const float bh = std::round(34 * s), by = r.bottom() - bh - std::round(18 * s);
    (void)regionTop; (void)regionH;
    if (upd_.stage == Stage::Available) {
        upd_.panelUpdate = {lx, by, std::round(132 * s), bh};
        updatePill(upd_.panelUpdate, "Update now", true, kIconDownload);
        upd_.panelSkip = {r.right() - pad - std::round(120 * s), by, std::round(120 * s), bh};
        updateLink(upd_.panelSkip, "Skip this version", true);
    } else if (upd_.stage == Stage::Downloading) {
        upd_.panelUpdate = {lx, by, std::round(96 * s), bh};   // Cancel
        updatePill(upd_.panelUpdate, "Cancel", false);
    } else if (done) {
        upd_.panelRestart = {lx, by, std::round(132 * s), bh};
        updatePill(upd_.panelRestart, "Restart now", true, kIconBusy);
        upd_.panelLater = {r.right() - pad - std::round(64 * s), by, std::round(64 * s), bh};
        updateLink(upd_.panelLater, "Later", true);
    }
}

}  // namespace ide
