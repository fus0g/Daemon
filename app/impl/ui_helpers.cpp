// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.app / ui_helpers - part of the App implementation (see app.cppm for the class).
module daemon.app;
import std;
import daemon.base.util;
import darksister.input;
import daemon.text.buffer;
import daemon.text.syntax;
import darksister.font;
import darksister.draw;
import darksister.geometry;
import daemon.app.options;
import daemon.app.theme;
import darksister.vulkan;
import darksister.wayland;
import daemon.text.document;
import daemon.services.explorer;
import daemon.app.icons;
import daemon.base.json;
import daemon.base.process;
import daemon.services.cmake;
import daemon.services.project;
import daemon.services.git;
import daemon.services.search;
import daemon.services.gdb;
import daemon.services.terminal;
import daemon.services.lsp;
using namespace darksister;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

namespace ide {

float App::uiLabelR(float xRight, float rowY, float rowH, std::string_view t, Color c) {
    const float w = uiW(t);
    uiLabel(xRight - w, rowY, rowH, t, c);
    return xRight - w;
}

float App::uiLabelC(float cx, float rowY, float rowH, std::string_view t, Color c) {
    const float w = uiW(t);
    uiLabel(cx - w / 2, rowY, rowH, t, c);
    return w;
}

void App::fieldPress(LineEdit& t, float textX) {
    const std::size_t pos = caretFromX(t.text, mx_ - textX);
    const auto now = Clock::now();
    const bool dbl = lastFieldPress_ == &t && now - lastFieldPressAt_ < std::chrono::milliseconds(420);
    lastFieldPress_ = &t;
    lastFieldPressAt_ = dbl ? Clock::time_point{} : now;
    if (dbl) t.selectWordAt(pos);
    else { t.place(pos, win_.shiftDown()); dragField_ = &t; dragTextX_ = textX; }
    dirty_ = true;
}

void App::drawFieldSelection(const LineEdit& t, std::size_t start, float x0, float maxX, float y, float h) {
    if (!t.hasSelection()) return;
    auto [a, b] = t.selection();
    a = std::max(a, start);
    b = std::max(b, start);
    const std::string_view v = t.text;
    const float xa = std::min(maxX, x0 + uiW(v.substr(start, a - start))), xb = std::min(maxX, x0 + uiW(v.substr(start, b - start)));
    if (xb > xa) fill(xa, y, xb - xa, h, theme::accent.alpha(110), 3 * S());
}

bool App::fieldHasSelection() const {
    if (dlg_.kind != DlgKind::None)
        return dlg_.name.hasSelection() || dlg_.location.hasSelection() || dlg_.path.hasSelection() || dlg_.setSearch.hasSelection() || dlg_.setEdit.hasSelection();
    if (prompt_.kind != PromptKind::None && prompt_.active < static_cast<int>(prompt_.fields.size()) && prompt_.fields[static_cast<std::size_t>(prompt_.active)].hasSelection()) return true;
    if (gitMsgFocus_ && gitMsg_.hasSelection()) return true;
    if (dbgConFocus_ && dbgIn_.hasSelection()) return true;
    const TextBox* boxes[4] = {&sQuery_, &sReplace_, &sInclude_, &sExclude_};
    return sFocus_ >= 0 && sFocus_ < 4 && boxes[sFocus_]->hasSelection();
}

}  // namespace ide
