#pragma once

#include <algorithm>
#include <cmath>

namespace pause_menu_studio::transform_panel {

inline constexpr float width = 404.f;
inline constexpr float height = 82.f;
inline constexpr float compactScale = .73f;
inline constexpr float margin = 4.f;

struct Point {
    float x;
    float y;
};

inline float scaleFor(Point viewport) {
    return std::max(0.f, std::min({
        compactScale, (viewport.x - 2 * margin) / width, (viewport.y - 2 * margin) / height,
    }));
}

// Map the available space for the panel's bottom-left corner, not the full screen.
struct Placement {
    float scale;
    Point travel;

    explicit Placement(Point viewport) : scale(scaleFor(viewport)), travel {
        std::max(0.f, viewport.x - width * scale - 2 * margin),
        std::max(0.f, viewport.y - height * scale - 2 * margin),
    } {}

    Point clamp(Point origin) const {
        return {
            std::clamp(origin.x, margin, margin + travel.x),
            std::clamp(origin.y, margin, margin + travel.y),
        };
    }

    Point normalize(Point origin) const {
        origin = clamp(origin);
        return {
            travel.x > 0.f ? (origin.x - margin) / travel.x : .5f,
            travel.y > 0.f ? (origin.y - margin) / travel.y : .5f,
        };
    }

    Point restore(Point normalized) const {
        return clamp({margin + normalized.x * travel.x, margin + normalized.y * travel.y});
    }
};

inline bool validPosition(Point normalized) {
    return std::isfinite(normalized.x) && std::isfinite(normalized.y) &&
        normalized.x >= 0.f && normalized.x <= 1.f && normalized.y >= 0.f && normalized.y <= 1.f;
}

}
