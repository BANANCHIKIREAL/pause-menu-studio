#pragma once

#include "HiddenBlocks.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Label.hpp>

#include <string>
#include <vector>

namespace pause_menu_studio {
class HiddenBlocksPopup final : public geode::Popup {
public:
    static HiddenBlocksPopup* create(
        std::vector<hidden_blocks::Entry> entries,
        geode::Function<bool(std::string)> restoreCallback,
        geode::Function<cocos2d::CCSprite*(hidden_blocks::Entry const&)> previewCallback
    );

private:
    std::vector<hidden_blocks::Entry> m_entries;
    geode::Function<bool(std::string)> m_restoreCallback;
    geode::Function<cocos2d::CCSprite*(hidden_blocks::Entry const&)> m_previewCallback;
    cocos2d::CCNode* m_grid = nullptr;
    cocos2d::CCMenu* m_pageMenu = nullptr;
    CCMenuItemSpriteExtra* m_previous = nullptr;
    CCMenuItemSpriteExtra* m_next = nullptr;
    geode::Label* m_pageLabel = nullptr;
    size_t m_page = 0;

    bool init(
        std::vector<hidden_blocks::Entry> entries,
        geode::Function<bool(std::string)> restoreCallback,
        geode::Function<cocos2d::CCSprite*(hidden_blocks::Entry const&)> previewCallback
    );
    void rebuildList();
    void onRestore(cocos2d::CCObject* sender);
    void onPage(cocos2d::CCObject* sender);
};
}
