// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for the ui libraries.
#include <cstdlib>
#include <poll.h>
import std;
import daemon.ui.lineedit;
import daemon.ui.input;
import daemon.base.util;
import daemon.text.buffer;
import daemon.text.syntax;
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
import daemon.ui.font;
import daemon.ui.draw;
#include "check.hpp"

using namespace ide;

static void testIcons() {
    using namespace ide::icon_detail;
    // A rounded rect fills most of the grid; its corners and an empty layer stay clear.
    std::array<std::uint8_t, 18 * 18> px{};
    rasterize({rr(8, 8, 7, 7, 2)}, 18, px.data());
    CHECK(px[9 * 18 + 9] == 255);   // centre fully covered
    CHECK(px[0] < 40);              // rounded corner nearly empty
    int edge = 0;
    for (auto v : px) edge += (v > 0 && v < 255);
    CHECK(edge > 20);               // anti-aliased edge pixels exist
    // Subtraction: a hole in the middle.
    rasterize({rr(8, 8, 7, 7, 1), circ(8, 8, 3, true)}, 18, px.data());
    CHECK(px[9 * 18 + 9] == 0 && px[2 * 18 + 2] == 255);
    // The page icon rasterises into the atlas without overflowing and is cached.
    FontAtlas atlas;
    if (atlas.load()) {
        DrawList dl;
        AppIcons::file(dl, atlas, 0, 0, 18, "main.cpp");
        AppIcons::folder(dl, atlas, 0, 0, 18, "src", true);
        Icons::chevron(dl, atlas, 0, 0, 12, true, Color::rgb(0xffffff));
        const std::size_t perFile = atlas.hasIcons() ? 1 : 3;  // one font glyph, or three vector layers
        CHECK(dl.size() == perFile + (atlas.hasIcons() ? 1 : 2) + 1);
        std::size_t before = dl.size();
        AppIcons::file(dl, atlas, 0, 0, 18, "main.cpp");
        CHECK(dl.size() == before + perFile);
    }
}

static void testLineEdit() {
    LineEdit t;
    std::string clip;
    auto press = [&](Key key, char32_t ch = 0, bool ctrl = false, bool shift = false, std::string text = {}) {
        KeyEvent e;
        e.key = key; e.ch = ch; e.ctrl = ctrl; e.shift = shift; e.text = std::move(text);
        return t.key(e, [&] { return clip; }, [&](const std::string& c) { clip = c; });
    };
    auto type = [&](std::string s) { for (char c : s) press(Key::Char, static_cast<char32_t>(c), false, false, std::string(1, c)); };
    auto ctrl = [&](char c, bool shift = false) { return press(Key::Char, static_cast<char32_t>(c), true, shift); };

    type("my-project name");
    CHECK(t.text == "my-project name" && t.cur == 15 && !t.hasSelection());
    press(Key::Left, 0, false, true);
    press(Key::Left, 0, false, true);
    CHECK(t.selected() == "me");
    press(Key::Home, 0, false, true);
    CHECK(t.selected() == "my-project name");
    press(Key::Left);                                  // collapses to the start of the selection
    CHECK(!t.hasSelection() && t.cur == 0);
    press(Key::Right, 0, true, false);
    CHECK(t.cur == 2);                                  // word right stops at punctuation
    press(Key::End);
    press(Key::Left, 0, true, true);
    CHECK(t.selected() == "name");
    type("x");
    CHECK(t.text == "my-project x");                  // typing replaces the selection
    press(Key::Backspace, 0, true);
    CHECK(t.text == "my-project ");
    CHECK(ctrl('a') && t.selected() == "my-project ");
    CHECK(ctrl('c') && clip == "my-project ");
    CHECK(ctrl('x') && t.text.empty());
    CHECK(ctrl('v') && ctrl('v') && t.text == "my-project my-project ");
    CHECK(ctrl('z') && t.text == "my-project ");
    CHECK(ctrl('y') && t.text == "my-project my-project ");
    CHECK(ctrl('z') && ctrl('z') && t.text.empty());
    CHECK(!ctrl('c'));                                  // nothing selected: not consumed
    CHECK(!ctrl('s') && !LineEdit::wants({Key::Enter}));
    t.set("héllo wörld");
    press(Key::Home);
    press(Key::Right, 0, false, true);
    press(Key::Right, 0, false, true);
    CHECK(t.selected() == "hé");                       // whole UTF-8 characters
    press(Key::Delete);
    CHECK(t.text == "llo wörld");
    t.selectWordAt(6);
    CHECK(t.selected() == "wörld");
    clip = "two\nlines";
    CHECK(ctrl('v') && t.text == "llo two");          // only the first line is pasted
    type("ab");
    CHECK(ctrl('z') && t.text == "llo two");           // a typed run undoes as one step
}

void runUiTests() {
    testLineEdit();
    testIcons();
}
