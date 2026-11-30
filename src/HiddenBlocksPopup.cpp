#include "HiddenBlocksPopup.hpp"
#include "ModIcons.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace pause_menu_studio {
namespace {
constexpr size_t kCardsPerPage = 4;
constexpr float GRID_WIDTH = 360.f;
constexpr float GRID_HEIGHT = 208.f;
constexpr float CARD_WIDTH = 174.f;
constexpr float CARD_HEIGHT = 92.f;

std::string entryID(CCObject* sender) {
    auto node = typeinfo_cast<CCNode*>(sender);
    auto value = node ? typeinfo_cast<CCString*>(node->getUserObject()) : nullptr;
    return value ? std::string(value->getCString()) : std::string();
}

}

HiddenBlocksPopup* HiddenBlocksPopup::create(
    std::vector<hidden_blocks::Entry> entries,
    Function<bool(std::string)> restoreCallback,
    Function<CCSprite*(hidden_blocks::Entry const&)> previewCallback
) {
    auto ret = new HiddenBlocksPopup();
    if (ret && ret->init(std::move(entries), std::move(restoreCallback), std::move(previewCallback))) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HiddenBlocksPopup::init(
    std::vector<hidden_blocks::Entry> entries,
    Function<bool(std::string)> restoreCallback,
    Function<CCSprite*(hidden_blocks::Entry const&)> previewCallback
) {
    if (!Popup::init(400.f, 292.f)) return false;
    m_entries = std::move(entries);
    m_restoreCallback = std::move(restoreCallback);
    m_previewCallback = std::move(previewCallback);
    setTitle("Hidden blocks");
    if (auto close = mod_icons::create("close-icon.png", 18.f)) {
        setCloseButtonSpr(close, 1.f);
    }

    m_grid = CCNode::create();
    m_grid->setContentSize({GRID_WIDTH, GRID_HEIGHT});
    m_grid->setPosition({20.f, 39.f});
    m_grid->setID("hidden-blocks-list"_spr);
    m_mainLayer->addChild(m_grid);

    m_pageMenu = CCMenu::create();
    m_pageMenu->setPosition({m_size.width / 2.f, 19.f});
    m_pageMenu->setID("hidden-blocks-pages"_spr);
    auto addArrow = [&](int direction) -> CCMenuItemSpriteExtra* {
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        if (!sprite) return nullptr;
        sprite->setFlipX(direction > 0);
        auto const size = sprite->getContentSize();
        auto const largest = std::max(size.width, size.height);
        if (largest > 0.f) sprite->setScale(18.f / largest);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(HiddenBlocksPopup::onPage)
        );
        button->setTag(direction);
        button->setPositionX(direction * 69.f);
        button->setID(direction < 0 ? "previous-page"_spr : "next-page"_spr);
        m_pageMenu->addChild(button);
        return button;
    };
    m_previous = addArrow(-1);
    m_next = addArrow(1);
    m_mainLayer->addChild(m_pageMenu, 3);

    m_pageLabel = Label::create("", "chatFont.fnt");
    m_pageLabel->setPosition({m_size.width / 2.f, 19.f});
    m_pageLabel->setScale(.42f);
    m_mainLayer->addChild(m_pageLabel, 3);
    rebuildList();
    return true;
}

void HiddenBlocksPopup::rebuildList() {
    m_grid->removeAllChildren();
    constexpr size_t columns = 2;
    auto pageCount = std::max<size_t>(1, (m_entries.size() + kCardsPerPage - 1) / kCardsPerPage);
    m_page = std::min(m_page, pageCount - 1);
    auto start = m_page * kCardsPerPage;
    auto end = std::min(start + kCardsPerPage, m_entries.size());

    if (m_pageMenu) m_pageMenu->setVisible(pageCount > 1);
    if (m_previous) m_previous->setVisible(m_page > 0);
    if (m_next) m_next->setVisible(m_page + 1 < pageCount);
    if (m_pageLabel) {
        m_pageLabel->setString(
            pageCount > 1
                ? fmt::format("{} / {}  -  {} BLOCKS", m_page + 1, pageCount, m_entries.size()).c_str()
                : fmt::format("{} BLOCKS", m_entries.size()).c_str()
        );
    }

    if (m_entries.empty()) {
        auto empty = Label::create("Trash is empty", "bigFont.fnt");
        empty->setScale(.45f);
        empty->setOpacity(150);
        empty->setPosition({GRID_WIDTH / 2.f, GRID_HEIGHT / 2.f});
        m_grid->addChild(empty);
        return;
    }

    for (size_t index = start; index < end; ++index) {
        auto const& entry = m_entries[index];
        auto pageIndex = index - start;
        auto column = pageIndex % columns;
        auto rowIndex = pageIndex / columns;
        auto x = 3.f + static_cast<float>(column) * 180.f;
        auto y = GRID_HEIGHT - CARD_HEIGHT - 3.f - static_cast<float>(rowIndex) * 104.f;
        auto row = CCMenu::create();
        row->ignoreAnchorPointForPosition(false);
        row->setAnchorPoint(CCPointZero);
        row->setContentSize({CARD_WIDTH, CARD_HEIGHT});
        row->setPosition({x, y});

        auto card = CCScale9Sprite::create("GJ_square02.png");
        card->setContentSize({CARD_WIDTH, CARD_HEIGHT});
        card->setPosition({CARD_WIDTH / 2.f, CARD_HEIGHT / 2.f});
        card->setColor({36, 31, 78});
        card->setOpacity(235);
        row->addChild(card, -2);

        auto iconPlate = CCScale9Sprite::create("GJ_square01.png");
        iconPlate->setContentSize({54.f, 54.f});
        iconPlate->setPosition({33.f, CARD_HEIGHT / 2.f});
        iconPlate->setColor({12, 11, 28});
        iconPlate->setOpacity(220);
        row->addChild(iconPlate, -1);
        auto icon = m_previewCallback ? m_previewCallback(entry) : nullptr;
        if (!icon && !entry.iconFrame.empty() && entry.iconFrame != "GJ_infoBtn_001.png") {
            auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();
            if (auto frame = cache->spriteFrameByName(entry.iconFrame.c_str())) {
                icon = CCSprite::createWithSpriteFrame(frame);
            }
        }
        if (icon) {
            auto const size = icon->getContentSize();
            if (auto const largest = std::max(size.width, size.height); largest > 0.f) {
                icon->setScale(38.f / largest);
            }
            icon->setPosition({33.f, CARD_HEIGHT / 2.f});
            row->addChild(icon);
        }

        auto label = Label::create(entry.label, "bigFont.fnt");
        label->setAnchorPoint({0.f, .5f});
        label->setPosition({64.f, 63.f});
        label->setScale(.36f);
        label->setLimitLabelWidth(101.f, .36f, .16f);
        row->addChild(label);

        auto sprite = mod_icons::labeledButton(
            "restore-icon.png", "RESTORE", {100.f, 28.f}, 19.f, {54, 108, 88}
        );
        auto restore = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(HiddenBlocksPopup::onRestore)
        );
        restore->setPosition({114.f, 29.f});
        restore->setUserObject(CCString::create(entry.id));
        row->addChild(restore);
        m_grid->addChild(row);
    }
}

void HiddenBlocksPopup::onPage(CCObject* sender) {
    auto node = typeinfo_cast<CCNode*>(sender);
    if (!node) return;
    if (node->getTag() < 0) {
        if (m_page > 0) --m_page;
    } else {
        auto pageCount = std::max<size_t>(1, (m_entries.size() + kCardsPerPage - 1) / kCardsPerPage);
        if (m_page + 1 < pageCount) ++m_page;
    }
    rebuildList();
}

void HiddenBlocksPopup::onRestore(CCObject* sender) {
    auto id = entryID(sender);
    if (id.empty()) return;
    if (!m_restoreCallback || !m_restoreCallback(id)) return;
    std::erase_if(m_entries, [&id](hidden_blocks::Entry const& entry) { return entry.id == id; });
    rebuildList();
}
}
