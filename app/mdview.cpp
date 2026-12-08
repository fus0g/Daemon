// SPDX-License-Identifier: MIT
// daemon.app.mdview - implementation (see mdview.cppm).
module daemon.app.mdview;
import std;
import daemon.app.theme;
import daemon.text.syntax;

namespace ide {

const MdTheme& mdTheme() {
    static const MdTheme t = [] {
        MdTheme m;
        m.text = theme::text;
        m.dim = theme::dim;
        m.border = theme::border;
        m.accent = theme::accent;
        m.lineNum = theme::lineNum;
        for (std::size_t i = 0; i < m.syntax.size(); ++i) m.syntax[i] = theme::syntax(static_cast<Tok>(i));
        return m;
    }();
    return t;
}

MdLayout mdLayout(const std::vector<md::Block>& blocks, FontAtlas& font, float width, float scale, const MdImageSize& imageSize, bool center) {
    return darksister::mdLayout(blocks, font, width, scale, mdTheme(), imageSize, center);
}

}  // namespace ide
