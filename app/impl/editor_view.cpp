// SPDX-License-Identifier: MIT
// daemon.app / editor_view - part of the App implementation (see app.cppm for the class).
module daemon.app;
import std;
import daemon.base.util;
import darksister.input;
import daemon.text.buffer;
import daemon.text.syntax;
import darksister.font;
import darksister.draw;
import darksister.codeview;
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

void App::miniJump(Document& d) {
    d.targetY = mini_.jumpTarget(d, L_.minimap, S(), maxScroll(d), lh(), L_.editor.h, my_);
    dirty_ = true;
}

void App::drawMinimap(Document& d) {
    auto p = painter();
    mini_.draw(p, d, L_.minimap, lh(), L_.editor.h, maxScroll(d), miniDrag_, theme::codeStyle());
}

}  // namespace ide
