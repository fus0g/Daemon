// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.ui.icons - icons for any application: Material Design Icons glyphs from the icon font, and a small vector toolkit
// (rounded rects, circles, capsules, polygons, rings on a 16x16 design grid) for icons that are drawn instead of looked up.
//
// A vector icon is rasterised once per pixel size with 6x6 supersampling into the glyph atlas and drawn as a tinted mask, so it
// stays crisp at any scale and costs nothing per frame. The application's own icon designs (file types, toolbar, its logo)
// are built from these parts in the application.
export module daemon.ui.icons;
import std;
import daemon.ui.draw;
import daemon.ui.font;

export namespace ide {

namespace icon_detail {
struct V {
    float x, y;
};

struct Prim {
    enum Kind { RRect, Circle, Capsule, Poly, Ring } kind = Circle;
    bool sub = false;          // subtract from what has been drawn so far
    float a = 0, b = 0, c = 0, d = 0, e = 0;
    std::vector<V> pts;
};
using Layer = std::vector<Prim>;

// Builders (coordinates on the 16x16 design grid).
inline Prim rr(float cx, float cy, float hw, float hh, float r, bool sub = false) {
    return {Prim::RRect, sub, cx, cy, hw, hh, r, {}};
}
inline Prim circ(float cx, float cy, float r, bool sub = false) { return {Prim::Circle, sub, cx, cy, r, 0, 0, {}}; }
inline Prim ring(float cx, float cy, float r, float w) { return {Prim::Ring, false, cx, cy, r, w, 0, {}}; }
inline Prim cap(float x0, float y0, float x1, float y1, float r) { return {Prim::Capsule, false, 0, 0, 0, 0, r, {{x0, y0}, {x1, y1}}}; }
inline Prim poly(std::vector<V> pts, bool sub = false) { return {Prim::Poly, sub, 0, 0, 0, 0, 0, std::move(pts)}; }

bool inside(const Prim& p, float x, float y);

// Renders a layer into a size x size coverage mask (6x6 supersampling).
void rasterize(const Layer& layer, int size, std::uint8_t* out);


// Outline helpers: a rounded rect stroke of thickness t.
inline void outlineRR(Layer& l, float cx, float cy, float hw, float hh, float r, float t) {
    l.push_back(rr(cx, cy, hw, hh, r));
    l.push_back(rr(cx, cy, hw - t, hh - t, std::max(0.2f, r - t), true));
}

inline Layer chevronLayer(bool down) {
    if (down) return {cap(3.8f, 6.0f, 8.0f, 10.2f, 0.95f), cap(8.0f, 10.2f, 12.2f, 6.0f, 0.95f)};
    return {cap(6.0f, 3.8f, 10.2f, 8.0f, 0.95f), cap(10.2f, 8.0f, 6.0f, 12.2f, 0.95f)};
}

}  // namespace icon_detail

// Material Design Icons code points (private-use plane 15) for the icon font (third_party/fonts/materialdesignicons.ttf).
namespace mdi {
inline constexpr char32_t Folder = 0xF024B, FolderOpen = 0xF0770, File = 0xF0224, Doc = 0xF09EE, Code = 0xF102B,
    Image = 0xF0976, CogFile = 0xF107C, Cpp = 0xF0672, C = 0xF0671, Python = 0xF0320, Js = 0xF031E, Ts = 0xF06E6,
    Notebook = 0xF082E, Markdown = 0xF0354, Rust = 0xF1617, Go = 0xF07D3, Java = 0xF0B37, Html = 0xF031D, Css = 0xF031C, Lua = 0xF08B1,
    CSharp = 0xF031B, Kotlin = 0xF1219, Json = 0xF0626, Cog = 0xF08BB, Script = 0xF0BC3, Cube = 0xF01A7,
    Zip = 0xF0FFA, Xml = 0xF05C0, Bash = 0xF1183, Git = 0xF02A2, Docker = 0xF0868, Hammer = 0xF08EA,
    ChevronRight = 0xF0142, ChevronDown = 0xF0140, Play = 0xF040A, Stop = 0xF04DB, Refresh = 0xF0450,
    DockBottom = 0xF10A9, ConsoleLine = 0xF07B7, FileTree = 0xF13D2, Alert = 0xF002A, Minimize = 0xF05B0,
    Maximize = 0xF05AF, Close = 0xF0156, Database = 0xF1632;
}

class Icons {
public:
    // One Material Design Icons glyph in a size x size box with its top-left at (x, y).
    static void glyph(DrawList& dl, FontAtlas& font, float x, float y, int size, char32_t cp, Color color) {
        const Glyph& g = font.icon(cp, size);
        if (g.empty) return;
        dl.glyph(g, x, y + font.iconBaseline(size), color);
    }

    // A chevron: the icon font's when it is loaded, a drawn one otherwise.
    static void chevron(DrawList& dl, FontAtlas& font, float x, float y, int size, bool down, Color color) {
        using namespace icon_detail;
        if (font.hasIcons()) { glyph(dl, font, x, y, size, down ? mdi::ChevronDown : mdi::ChevronRight, color); return; }
        layer(dl, font, down ? 41 : 40, 0, size, x, y, color, [&] { return chevronLayer(down); });
    }

    // Draws a vector icon: `make()` returns its Layer (built from icon_detail's primitives). `id` and `variant` name it in the
    // glyph atlas, so the same icon is rasterised once per size; pick ids that no other icon of the program uses.
    template <class Make>
    static void layer(DrawList& dl, FontAtlas& font, std::uint32_t id, std::uint32_t variant, int size, float x, float y,
                      Color color, Make&& make) {
        const std::uint64_t key = (std::uint64_t{1} << 62) | (std::uint64_t{id} << 32) | (std::uint64_t{variant} << 16) |
                                  static_cast<std::uint64_t>(size);
        const Glyph& g = font.image(key, size, size, [&](std::uint8_t* px) { icon_detail::rasterize(make(), size, px); });
        if (g.empty) return;
        dl.glyph(g, x, y, color);  // glyph offsets are zero, so (x, y) is the top-left corner
    }
};

}  // namespace ide
