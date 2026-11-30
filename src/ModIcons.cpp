#include "ModIcons.hpp"

#include <Geode/ui/Label.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

using namespace geode::prelude;

namespace pause_menu_studio::mod_icons {
namespace {
CCDrawNode* roundedPlate(CCSize size, ccColor3B color) {
    auto plate = CCDrawNode::create();
    auto const radius = std::min(5.f, std::min(size.width, size.height) / 2.f);
    std::vector<CCPoint> points;
    constexpr int cornerSegments = 6;

    auto appendCorner = [&](CCPoint center, float startDegrees) {
        for (int index = 0; index <= cornerSegments; ++index) {
            auto degrees = startDegrees + 90.f * static_cast<float>(index) / cornerSegments;
            auto radians = degrees * std::numbers::pi_v<float> / 180.f;
            points.emplace_back(
                center.x + std::cos(radians) * radius,
                center.y + std::sin(radians) * radius
            );
        }
    };

    appendCorner({size.width - radius, radius}, -90.f);
    appendCorner({size.width - radius, size.height - radius}, 0.f);
    appendCorner({radius, size.height - radius}, 90.f);
    appendCorner({radius, radius}, 180.f);
    plate->drawPolygon(
        points.data(), static_cast<unsigned int>(points.size()),
        {color.r / 255.f, color.g / 255.f, color.b / 255.f, .92f},
        0.f, {0.f, 0.f, 0.f, 0.f}
    );
    return plate;
}
}

CCSprite* create(std::string_view name, float maxSize) {
    auto path = Mod::get()->expandSpriteName(name);
    auto icon = CCSprite::create(path.c_str());
    if (!icon) return nullptr;
    auto largest = std::max(icon->getContentWidth(), icon->getContentHeight());
    if (largest > .001f) icon->setScale(maxSize / largest);
    icon->setColor(ccWHITE);
    icon->setOpacity(255);
    return icon;
}

CCNode* labeledButton(
    std::string_view iconName,
    std::string_view caption,
    CCSize size,
    float iconSize,
    ccColor3B color
) {
    auto visual = CCNode::create();
    visual->setContentSize(size);

    visual->addChild(roundedPlate(size, color), -1);

    auto iconX = caption.empty() ? size.width / 2.f : 17.f;
    if (auto icon = create(iconName, iconSize)) {
        icon->setPosition({iconX, size.height / 2.f});
        visual->addChild(icon);
    }

    if (!caption.empty()) {
        auto label = Label::create(std::string(caption), "bigFont.fnt");
        label->setPosition({(size.width + 25.f) / 2.f, size.height / 2.f});
        label->setScale(.30f);
        label->setColor(ccWHITE);
        label->setLimitLabelWidth(size.width - 37.f, .30f, .19f);
        visual->addChild(label);
    }
    return visual;
}

CCNode* iconButton(
    std::string_view iconName,
    CCSize size,
    float iconSize,
    ccColor3B color
) {
    auto visual = CCNode::create();
    visual->setContentSize(size);

    // Draw the plate directly so small buttons don't inherit oversized
    // nine-slice borders from the game or a texture pack.
    visual->addChild(roundedPlate(size, color), -1);

    if (auto icon = create(iconName, iconSize)) {
        icon->setPosition({size.width / 2.f, size.height / 2.f});
        visual->addChild(icon);
    }
    return visual;
}
}
