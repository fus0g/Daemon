// SPDX-License-Identifier: MIT
// daemon.app.mdview - the Markdown layout lives in darksister (darksister.mdview); this module lays out with Daemon's colours.
export module daemon.app.mdview;
import std;
export import darksister.mdview;
import darksister.font;
import daemon.text.markdown;
using namespace darksister;

export namespace ide {

using darksister::MdItem;
using darksister::MdLink;
using darksister::MdLayout;
using darksister::MdImageSize;
using darksister::MdTheme;

// The Markdown colours of Daemon's theme (app/theme.cppm).
const MdTheme& mdTheme();

// `width` is the viewport width in pixels, `scale` the UI scale factor.
MdLayout mdLayout(const std::vector<md::Block>& blocks, FontAtlas& font, float width, float scale, const MdImageSize& imageSize = {}, bool center = true);

}  // namespace ide
