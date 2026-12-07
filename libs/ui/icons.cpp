// SPDX-License-Identifier: GPL-3.0-or-later
// icons - implementation of module daemon.ui.icons.
module daemon.ui.icons;
import std;
import daemon.ui.draw;
import daemon.ui.font;

namespace ide::icon_detail {

bool inside(const Prim& p, float x, float y) {
    switch (p.kind) {
        case Prim::RRect: {
            float qx = std::abs(x - p.a) - (p.c - p.e), qy = std::abs(y - p.b) - (p.d - p.e);
            return std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - p.e < 0;
        }
        case Prim::Circle: return std::hypot(x - p.a, y - p.b) < p.c;
        case Prim::Ring: return std::abs(std::hypot(x - p.a, y - p.b) - p.c) < p.d / 2;
        case Prim::Capsule: {
            const V a = p.pts[0], b = p.pts[1];
            float dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
            float t = l2 > 0 ? std::clamp(((x - a.x) * dx + (y - a.y) * dy) / l2, 0.0f, 1.0f) : 0.0f;
            return std::hypot(x - (a.x + t * dx), y - (a.y + t * dy)) < p.e;
        }
        case Prim::Poly: {
            bool in = false;
            for (std::size_t i = 0, j = p.pts.size() - 1; i < p.pts.size(); j = i++) {
                const V &a = p.pts[i], &b = p.pts[j];
                if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x) in = !in;
            }
            return in;
        }
    }
    return false;
}

void rasterize(const Layer& layer, int size, std::uint8_t* out) {
    constexpr int SS = 6;
    const float scale = 16.0f / static_cast<float>(size);
    for (int py = 0; py < size; ++py)
        for (int px = 0; px < size; ++px) {
            int hits = 0;
            for (int sy = 0; sy < SS; ++sy)
                for (int sx = 0; sx < SS; ++sx) {
                    const float x = (static_cast<float>(px) + (static_cast<float>(sx) + 0.5f) / SS) * scale;
                    const float y = (static_cast<float>(py) + (static_cast<float>(sy) + 0.5f) / SS) * scale;
                    bool v = false;
                    for (const Prim& p : layer)
                        if (inside(p, x, y)) v = !p.sub;
                    hits += v;
                }
            out[py * size + px] = static_cast<std::uint8_t>((hits * 255 + SS * SS / 2) / (SS * SS));
        }
}

}  // namespace ide::icon_detail
