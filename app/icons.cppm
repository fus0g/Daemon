// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.app.icons - Daemon's own icons, built from the UI framework's parts: file and folder icons by type, the toolbar and window
// control icons, and the application mark (the crimson helm).
export module daemon.app.icons;
import std;
import darksister.draw;
export import darksister.icons;
import darksister.font;
using namespace darksister;

namespace fs = std::filesystem;

export namespace ide {

enum class FileKind { Code, Config, Doc, Image, Build, Shader, Archive, Binary, Generic };

struct FileStyle {
    FileKind kind = FileKind::Generic;
    std::uint32_t color = 0x9aa0ab;  // 0xRRGGBB
};

FileStyle fileStyle(std::string_view name);

// Folder colour hints for well-known directory names.
std::uint32_t folderColor(std::string_view name);

namespace app_icons {
using namespace icon_detail;

inline Layer pageLayer() {
    return {rr(8, 8, 5.6f, 7.1f, 1.7f), poly({{8.3f, -0.5f}, {15.0f, -0.5f}, {15.0f, 6.2f}}, true)};
}
inline Layer foldLayer() { return {poly({{9.4f, 0.6f}, {9.4f, 4.4f}, {13.2f, 4.4f}})}; }

// Dark symbol cut into the page, by file kind.
Layer markLayer(FileKind kind);

inline Layer folderBack() { return {rr(8.0f, 8.9f, 7.2f, 5.1f, 1.7f), rr(4.8f, 3.6f, 3.7f, 1.5f, 1.1f)}; }
inline Layer folderFront() { return {rr(8.0f, 9.9f, 7.2f, 4.1f, 1.7f)}; }
inline Layer folderOpenFront() {
    return {poly({{3.2f, 6.9f}, {15.8f, 6.9f}, {13.8f, 14.2f}, {1.4f, 14.2f}}), rr(7.6f, 12.6f, 6.2f, 1.7f, 1.0f)};
}

inline Layer playLayer() {
    return {poly({{4.6f, 2.6f}, {13.0f, 8.0f}, {4.6f, 13.4f}}), cap(4.6f, 2.6f, 13.0f, 8.0f, 0.8f),
            cap(13.0f, 8.0f, 4.6f, 13.4f, 0.8f), cap(4.6f, 13.4f, 4.6f, 2.6f, 0.8f)};
}
inline Layer stopLayer() { return {rr(8.0f, 8.0f, 4.8f, 4.8f, 1.5f)}; }
inline Layer hammerLayer() {
    return {cap(4.4f, 13.4f, 9.8f, 6.2f, 1.3f), poly({{14.74f, 6.38f}, {12.54f, 9.46f}, {6.06f, 4.82f}, {8.26f, 1.74f}}),
            cap(14.74f, 6.38f, 12.54f, 9.46f, 0.5f), cap(8.26f, 1.74f, 6.06f, 4.82f, 0.5f)};
}
inline Layer reloadLayer() {
    return {ring(8.0f, 8.0f, 4.7f, 1.9f), poly({{8.0f, 8.0f}, {10.33f, -0.69f}, {16.7f, 5.67f}}, true),
            poly({{9.6f, 5.3f}, {15.4f, 5.3f}, {12.5f, 9.4f}})};
}
inline Layer panelLayer() {
    return {rr(8.0f, 8.0f, 6.4f, 5.4f, 1.6f), rr(8.0f, 8.0f, 5.1f, 4.1f, 0.8f, true), rr(8.0f, 11.3f, 5.1f, 1.7f, 0.3f)};
}

Layer filesLayer();
Layer terminalLayer();
inline Layer warningLayer() {
    return {poly({{8.0f, 1.6f}, {15.0f, 13.8f}, {1.0f, 13.8f}}),
            poly({{8.0f, 5.0f}, {12.2f, 12.2f}, {3.8f, 12.2f}}, true),
            cap(8.0f, 7.0f, 8.0f, 9.4f, 0.75f), circ(8.0f, 11.0f, 0.85f)};
}
inline Layer minimizeLayer() { return {cap(3.6f, 8.0f, 12.4f, 8.0f, 0.65f)}; }
inline Layer maximizeLayer() {
    Layer l;
    outlineRR(l, 8.0f, 8.0f, 4.8f, 4.8f, 1.2f, 1.3f);
    return l;
}
inline Layer closeLayer() { return {cap(4.0f, 4.0f, 12.0f, 12.0f, 0.75f), cap(12.0f, 4.0f, 4.0f, 12.0f, 0.75f)}; }
// The app mark: a dragon-winged war helm seen from the front - a smooth rounded dome with a ridge, bat-wing
// fins with scalloped edges, narrow slit eyes and a pointed chin guard.
inline Layer logoHelm() {
    auto mirror = [](std::vector<V> v) {
        for (auto& p : v) p.x = 16.0f - p.x;
        std::reverse(v.begin(), v.end());
        return v;
    };
    std::vector<V> wing = {{4.5f, 3.4f}, {3.7f, -0.3f}, {3.3f, 2.5f}, {1.5f, 0.1f}, {2.2f, 3.2f}, {0.0f, 2.2f}, {1.5f, 4.6f}, {4.1f, 6.6f}};
    std::vector<V> eye = {{4.6f, 6.3f}, {7.5f, 7.5f}, {7.4f, 8.5f}, {5.1f, 7.7f}};
    return {rr(8.0f, 7.0f, 3.9f, 5.4f, 3.6f), poly({{4.1f, 9.0f}, {11.9f, 9.0f}, {10.3f, 14.4f}, {8.0f, 15.5f}, {5.7f, 14.4f}}),
            poly(wing), poly(mirror(wing)),
            poly(eye, true), poly(mirror(eye), true),
            rr(8.0f, 11.3f, 0.5f, 2.3f, 0.3f, true), cap(8.0f, 1.9f, 8.0f, 5.0f, 0.2f)};
}

}  // namespace app_icons

char32_t fileGlyph(std::string_view name, FileKind kind);

enum class ToolIcon { Play, Stop, Build, Reload, Panel, Files, Terminal, Warning, Minimize, Maximize, Close };

// The application icon as size*size premultiplied ARGB32: the crimson helm on a dark rounded tile.
// Rendered from the same vector shapes as the in-app logo, so it needs no image files.
std::vector<std::uint32_t> appIconPixels(int size);

class AppIcons {
public:
    // Draw a file icon with its top-left corner at (x, y); `size` is in pixels.
    static void file(DrawList& dl, FontAtlas& font, float x, float y, int size, std::string_view name, float alpha = 1.0f);

    static void folder(DrawList& dl, FontAtlas& font, float x, float y, int size, std::string_view name, bool open,
                       float alpha = 1.0f);

    static void tool(DrawList& dl, FontAtlas& font, float x, float y, int size, ToolIcon icon, Color color);

    // The app mark: a dragon-winged war helm in the accent colour (see app_icons::logoHelm).
    static void logo(DrawList& dl, FontAtlas& font, float x, float y, int size, Color accent) {
        Icons::layer(dl, font, 72, 0, size, x, y, accent, app_icons::logoHelm);
    }
};

}  // namespace ide
