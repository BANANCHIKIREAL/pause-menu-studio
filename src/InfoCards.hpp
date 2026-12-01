#pragma once

#include <string>
#include <unordered_set>

namespace cocos2d {
class CCNode;
}

namespace pause_menu_studio::info_cards {

inline constexpr char const* containerID = "pause-menu-cards";
cocos2d::CCNode* create(std::unordered_set<std::string> const& forcedCards);

}
