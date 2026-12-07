// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for the ui libraries.
#include <cstdlib>
#include <poll.h>
import std;
import darksister.lineedit;
import darksister.input;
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
import darksister.font;
import darksister.draw;
using namespace darksister;
#include "check.hpp"

using namespace ide;

static void testIcons() {
    // Daemon's own file and folder icons (the generic icon toolkit and the line editor are tested in darksister).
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
    CHECK(fileStyle("CMakeLists.txt").kind == FileKind::Build && fileStyle("notes.md").kind == FileKind::Doc);
    CHECK(fileStyle("unknown.zzz").kind == FileKind::Generic);
    const auto px = appIconPixels(64);
    CHECK(px.size() == 64u * 64u && (px[32 * 64 + 32] >> 24) == 255);   // the helm on its tile is opaque at the centre
}

void runUiTests() {
    testIcons();
}
