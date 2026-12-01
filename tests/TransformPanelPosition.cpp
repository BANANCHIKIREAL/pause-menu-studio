#include "../src/TransformPanelPosition.hpp"

#include <array>
#include <cassert>
#include <limits>

using namespace pause_menu_studio::transform_panel;

bool near(float left, float right) {
    return std::abs(left - right) < .001f;
}

int main() {
    auto const wide = Placement({569.f, 320.f});
    assert(near(wide.scale, .73f));
    auto const restored = wide.restore({.25f, .8f});
    auto const normalized = wide.normalize(restored);
    assert(near(normalized.x, .25f) && near(normalized.y, .8f));

    for (auto viewport : std::array<Point, 5> {{
        {569.f, 320.f}, {427.f, 320.f}, {320.f, 320.f}, {280.f, 180.f}, {569.f, 60.f},
    }}) {
        auto const placement = Placement(viewport);
        auto const lower = placement.clamp({-500.f, -500.f});
        auto const upper = placement.clamp({10000.f, 10000.f});
        assert(near(lower.x, margin) && near(lower.y, margin));
        assert(near(upper.x + width * placement.scale, viewport.x - margin));
        assert(near(upper.y + height * placement.scale, viewport.y - margin));
        auto const acrossResize = placement.restore(normalized);
        assert(acrossResize.x >= lower.x && acrossResize.x <= upper.x);
        assert(acrossResize.y >= lower.y && acrossResize.y <= upper.y);
        auto const position = placement.normalize(acrossResize);
        assert(validPosition(position));
        if (placement.travel.x > .001f) assert(near(position.x, normalized.x));
        if (placement.travel.y > .001f) assert(near(position.y, normalized.y));
    }

    auto const narrow = Placement({width * compactScale + 2 * margin, 240.f});
    assert(near(narrow.normalize({100.f, 4.f}).x, .5f));
    assert(!validPosition({-.1f, .5f}));
    assert(!validPosition({.5f, 2.f}));
    assert(!validPosition({std::numeric_limits<float>::quiet_NaN(), .5f}));
}
